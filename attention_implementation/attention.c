/*
 * Native FP32 attention sublayer with a persistent KV cache.
 *
 * One parameterized implementation covers MQA (1 KV head), GQA and MHA
 * (n_kv_head == N_Q_HEAD), for both prefill and single-token decoding:
 *
 *   X -> K/V/Q projections -> attention -> output projection -> + X -> Y
 *
 * Design: ATTENTION_IMPLEMENTATION_PLAN.md. Usage and file formats: README.md.
 * Shape notation: T = tokens in this call, L = valid cache length after append,
 * H = N_Q_HEAD, G = n_kv_head, d = D_HEAD, D = D_MODEL.
 */
#define _POSIX_C_SOURCE 200809L

#include <cblas.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* ------------------------------------------------------------------------- */
/* Experiment configuration                                                  */
/* ------------------------------------------------------------------------- */

/* Fixed parameters for the current experiment */
enum {
    BATCH_SIZE = 1,
    D_MODEL = 2048,
    D_HEAD = 64,
    N_Q_HEAD = 32,
    INITIAL_TOKEN_NUM = 128,
    DECODING_STEP_NUM = 5
};

/* Sole experimental sweep variable */
static const int KV_HEAD_SWEEP[] = {1, 2, 4, 8, 16, 32};

enum {
    KV_HEAD_SWEEP_LEN = sizeof(KV_HEAD_SWEEP) / sizeof(KV_HEAD_SWEEP[0]),
    PHASE_NUM = 1 + DECODING_STEP_NUM /* prefill, decode0, decode1, ... */
};

_Static_assert(sizeof(float) == 4, "FP32 float required");
_Static_assert(BATCH_SIZE == 1, "only batch size 1 is supported");
_Static_assert(D_HEAD > 0 && N_Q_HEAD > 0, "dimensions must be positive");
_Static_assert(INITIAL_TOKEN_NUM > 0 && DECODING_STEP_NUM >= 0,
               "token counts must be valid");
_Static_assert(D_MODEL == N_Q_HEAD * D_HEAD, "D_MODEL must equal N_Q_HEAD * D_HEAD");

/* Values derived from the parameters above for one sweep point */
typedef struct {
    int n_kv_head;     /* G */
    int group_size;    /* query heads sharing one KV head, H / G */
    int q_dim;         /* H * d */
    int kv_dim;        /* G * d */
    int max_cache_len; /* cache capacity in tokens */
    float scale;       /* 1 / sqrt(d) */
} Config;

/* Projection weights, row-major [input][output] */
typedef struct {
    const float *w_q; /* [D][H*d] */
    const float *w_k; /* [D][G*d] */
    const float *w_v; /* [D][G*d] */
    const float *w_o; /* [H*d][D] */
} Weights;

/* Persistent cache; only token positions below cache_len are valid */
typedef struct {
    float *k; /* [G][max_cache_len][d] */
    float *v; /* [G][max_cache_len][d] */
    int cache_len;
} KVCache;

/* Scratch buffers, sized for the largest call; nothing here outlives a call */
typedef struct {
    float *q_proj;   /* [T][H*d] */
    float *k_proj;   /* [T][G*d] */
    float *v_proj;   /* [T][G*d] */
    float *q_heads;  /* [H][T][d] */
    float *scores;   /* [T][L], reused for each query head */
    float *head_out; /* [H][T][d] */
    float *z;        /* [T][H*d] */
} Scratch;

/* ------------------------------------------------------------------------- */
/* Error handling and allocation                                             */
/* ------------------------------------------------------------------------- */

static void fail(const char *message, const char *detail)
{
    fprintf(stderr, "attention: error: %s%s%s\n", message, detail ? ": " : "",
            detail ? detail : "");
    exit(EXIT_FAILURE);
}

static float *alloc_floats(size_t count)
{
    float *data = malloc(count * sizeof(float));
    if (data == NULL)
        fail("out of memory", NULL);
    return data;
}

static Config make_config(int n_kv_head)
{
    if (n_kv_head <= 0 || N_Q_HEAD % n_kv_head != 0)
        fail("n_kv_head must be a positive divisor of N_Q_HEAD", NULL);

    Config cfg = {
        .n_kv_head = n_kv_head,
        .group_size = N_Q_HEAD / n_kv_head,
        .q_dim = N_Q_HEAD * D_HEAD,
        .kv_dim = n_kv_head * D_HEAD,
        .max_cache_len = INITIAL_TOKEN_NUM + DECODING_STEP_NUM,
        .scale = 1.0f / sqrtf((float)D_HEAD),
    };
    return cfg;
}

/* ------------------------------------------------------------------------- */
/* Linear algebra interface (the only place that calls CBLAS)                */
/* ------------------------------------------------------------------------- */

/* out[rows][cols] = a[rows][inner] * b[inner][cols] */
static void matmul(int rows, int inner, int cols, const float *a, const float *b,
                   float *out)
{
    if (rows == 1) /* row vector: out = b^T a */
        cblas_sgemv(CblasRowMajor, CblasTrans, inner, cols, 1.0f, b, cols, a, 1,
                    0.0f, out, 1);
    else
        cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans, rows, cols, inner,
                    1.0f, a, inner, b, cols, 0.0f, out, cols);
}

/* out[rows][cols] = a[rows][inner] * b[cols][inner]^T */
static void matmul_transposed(int rows, int inner, int cols, const float *a,
                              const float *b, float *out)
{
    if (rows == 1) /* row vector: out = b a */
        cblas_sgemv(CblasRowMajor, CblasNoTrans, cols, inner, 1.0f, b, inner, a, 1,
                    0.0f, out, 1);
    else
        cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasTrans, rows, cols, inner,
                    1.0f, a, inner, b, inner, 0.0f, out, cols);
}

static void scale_in_place(int count, float factor, float *data)
{
    cblas_sscal(count, factor, data, 1);
}

/* ------------------------------------------------------------------------- */
/* KV cache                                                                  */
/* ------------------------------------------------------------------------- */

/* Empty the cache. Unused capacity is NaN so that an accidental read of an
 * invalid position is detected by softmax() instead of passing unnoticed. */
static void kv_cache_reset(const Config *cfg, KVCache *cache)
{
    size_t count = (size_t)cfg->n_kv_head * cfg->max_cache_len * D_HEAD;
    for (size_t i = 0; i < count; i++) {
        cache->k[i] = NAN;
        cache->v[i] = NAN;
    }
    cache->cache_len = 0;
}

static KVCache kv_cache_create(const Config *cfg)
{
    size_t count = (size_t)cfg->n_kv_head * cfg->max_cache_len * D_HEAD;
    KVCache cache = {.k = alloc_floats(count), .v = alloc_floats(count)};
    kv_cache_reset(cfg, &cache);
    return cache;
}

static void kv_cache_free(KVCache *cache)
{
    free(cache->k);
    free(cache->v);
}

/* Split projected K/V [T][G*d] into heads and append them at cache_len. */
static void kv_cache_append(const Config *cfg, int token_num, const float *k_proj,
                            const float *v_proj, KVCache *cache)
{
    const float(*k_new)[cfg->kv_dim] = (const float(*)[cfg->kv_dim])k_proj;
    const float(*v_new)[cfg->kv_dim] = (const float(*)[cfg->kv_dim])v_proj;
    float(*k)[cfg->max_cache_len][D_HEAD] = (float(*)[cfg->max_cache_len][D_HEAD])cache->k;
    float(*v)[cfg->max_cache_len][D_HEAD] = (float(*)[cfg->max_cache_len][D_HEAD])cache->v;

    if (token_num <= 0 || token_num > cfg->max_cache_len - cache->cache_len)
        fail("KV cache capacity exceeded", NULL);

    for (int g = 0; g < cfg->n_kv_head; g++) {
        for (int t = 0; t < token_num; t++) {
            for (int i = 0; i < D_HEAD; i++) {
                k[g][cache->cache_len + t][i] = k_new[t][g * D_HEAD + i];
                v[g][cache->cache_len + t][i] = v_new[t][g * D_HEAD + i];
            }
        }
    }
    cache->cache_len += token_num;
}

/* ------------------------------------------------------------------------- */
/* Attention operations                                                      */
/* ------------------------------------------------------------------------- */

/* Bias-free projection: out[T][out_dim] = x[T][in_dim] * w[in_dim][out_dim] */
static void proj(int token_num, int in_dim, int out_dim, const float *x,
                 const float *w, float *out)
{
    matmul(token_num, in_dim, out_dim, x, w, out);
}

/* q_heads[h][t][i] = q_proj[t][h*d + i] */
static void split_q_heads(const Config *cfg, int token_num, const float *q_proj,
                          float *q_heads)
{
    const float(*q)[cfg->q_dim] = (const float(*)[cfg->q_dim])q_proj;
    float(*heads)[token_num][D_HEAD] = (float(*)[token_num][D_HEAD])q_heads;

    for (int h = 0; h < N_Q_HEAD; h++)
        for (int t = 0; t < token_num; t++)
            for (int i = 0; i < D_HEAD; i++)
                heads[h][t][i] = q[t][h * D_HEAD + i];
}

/* Full dense scores[T][L] = q_head[T][d] * k_head[L][d]^T */
static void attention_scores(int token_num, int cache_len, const float *q_head,
                             const float *k_head, float *scores)
{
    matmul_transposed(token_num, D_HEAD, cache_len, q_head, k_head, scores);
}

/* scores[T][L] *= 1 / sqrt(d) */
static void scaling(int token_num, int cache_len, float scale, float *scores)
{
    scale_in_place(token_num * cache_len, scale, scores);
}

/* Set scores of future keys to -infinity. Row t of this call is the token at
 * absolute position first_pos + t (first_pos is 0 for prefill). */
static void masking(int token_num, int cache_len, int first_pos, float *scores)
{
    float(*s)[cache_len] = (float(*)[cache_len])scores;

    for (int t = 0; t < token_num; t++)
        for (int j = first_pos + t + 1; j < cache_len; j++)
            s[t][j] = -INFINITY;
}

/* Numerically stable softmax of each row, in place. Masked entries become 0. */
static void softmax(int token_num, int cache_len, float *scores)
{
    float(*s)[cache_len] = (float(*)[cache_len])scores;

    for (int t = 0; t < token_num; t++) {
        float max = -INFINITY;
        for (int j = 0; j < cache_len; j++)
            if (s[t][j] > max)
                max = s[t][j];

        float sum = 0.0f;
        for (int j = 0; j < cache_len; j++) {
            s[t][j] = expf(s[t][j] - max);
            sum += s[t][j];
        }
        /* A NaN or +infinity score, or a fully masked row, makes sum NaN. */
        if (!isfinite(sum))
            fail("softmax received non-finite scores", NULL);

        for (int j = 0; j < cache_len; j++)
            s[t][j] /= sum;
    }
}

/* Full dense head_out[T][d] = probs[T][L] * v_head[L][d] */
static void weighted_sum(int token_num, int cache_len, const float *probs,
                         const float *v_head, float *head_out)
{
    matmul(token_num, cache_len, D_HEAD, probs, v_head, head_out);
}

/* z[t][h*d + i] = head_out[h][t][i], in ascending query-head order */
static void concat(const Config *cfg, int token_num, const float *head_out, float *z)
{
    const float(*heads)[token_num][D_HEAD] = (const float(*)[token_num][D_HEAD])head_out;
    float(*joined)[cfg->q_dim] = (float(*)[cfg->q_dim])z;

    for (int t = 0; t < token_num; t++)
        for (int h = 0; h < N_Q_HEAD; h++)
            for (int i = 0; i < D_HEAD; i++)
                joined[t][h * D_HEAD + i] = heads[h][t][i];
}

/* y[T][D] += x[T][D] */
static void residual_add(int token_num, const float *x, float *y)
{
    for (int i = 0; i < token_num * D_MODEL; i++)
        y[i] += x[i];
}

/*
 * Full attention sublayer for token_num new tokens: x[T][D] -> y[T][D].
 * Appends the tokens' K/V to the cache. Used unchanged for every KV-head count
 * and for both prefill (T = INITIAL_TOKEN_NUM) and decoding (T = 1).
 */
static void attention_forward(const Config *cfg, const Weights *weights, int token_num,
                              const float *x, KVCache *cache, Scratch *scratch, float *y)
{
    const int first_pos = cache->cache_len; /* absolute position of x[0] */

    /* 1. Projections */
    proj(token_num, D_MODEL, cfg->kv_dim, x, weights->w_k, scratch->k_proj);
    proj(token_num, D_MODEL, cfg->kv_dim, x, weights->w_v, scratch->v_proj);
    proj(token_num, D_MODEL, cfg->q_dim, x, weights->w_q, scratch->q_proj);

    /* 2. Head splitting and cache append */
    kv_cache_append(cfg, token_num, scratch->k_proj, scratch->v_proj, cache);
    split_q_heads(cfg, token_num, scratch->q_proj, scratch->q_heads);

    const int cache_len = cache->cache_len;
    float(*q_heads)[token_num][D_HEAD] = (float(*)[token_num][D_HEAD])scratch->q_heads;
    float(*head_out)[token_num][D_HEAD] = (float(*)[token_num][D_HEAD])scratch->head_out;
    float(*k_cache)[cfg->max_cache_len][D_HEAD] =
        (float(*)[cfg->max_cache_len][D_HEAD])cache->k;
    float(*v_cache)[cfg->max_cache_len][D_HEAD] =
        (float(*)[cfg->max_cache_len][D_HEAD])cache->v;

    /* 3-7. Scaled dot-product attention, one query head at a time */
    for (int h = 0; h < N_Q_HEAD; h++) {
        const int g = h / cfg->group_size; /* shared KV head */

        attention_scores(token_num, cache_len, &q_heads[h][0][0], &k_cache[g][0][0],
                         scratch->scores);
        scaling(token_num, cache_len, cfg->scale, scratch->scores);
        if (token_num > 1) /* a single new token has no future keys */
            masking(token_num, cache_len, first_pos, scratch->scores);
        softmax(token_num, cache_len, scratch->scores);
        weighted_sum(token_num, cache_len, scratch->scores, &v_cache[g][0][0],
                     &head_out[h][0][0]);
    }

    /* 8-10. Concatenation, output projection and residual */
    concat(cfg, token_num, scratch->head_out, scratch->z);
    proj(token_num, cfg->q_dim, D_MODEL, scratch->z, weights->w_o, y);
    residual_add(token_num, x, y);
}

static Scratch scratch_create(const Config *cfg)
{
    const size_t max_tokens = INITIAL_TOKEN_NUM; /* the longest single call */
    Scratch scratch = {
        .q_proj = alloc_floats(max_tokens * cfg->q_dim),
        .k_proj = alloc_floats(max_tokens * cfg->kv_dim),
        .v_proj = alloc_floats(max_tokens * cfg->kv_dim),
        .q_heads = alloc_floats(max_tokens * cfg->q_dim),
        .scores = alloc_floats(max_tokens * cfg->max_cache_len),
        .head_out = alloc_floats(max_tokens * cfg->q_dim),
        .z = alloc_floats(max_tokens * cfg->q_dim),
    };
    return scratch;
}

static void scratch_free(Scratch *scratch)
{
    free(scratch->q_proj);
    free(scratch->k_proj);
    free(scratch->v_proj);
    free(scratch->q_heads);
    free(scratch->scores);
    free(scratch->head_out);
    free(scratch->z);
}

/* ------------------------------------------------------------------------- */
/* File I/O (outside the computational workload; formats in README.md)       */
/* ------------------------------------------------------------------------- */

enum { PATH_LEN = 4096, VALUE_LEN = 256 };

/* Read the value of "key value" from a config file into value[VALUE_LEN]. */
static void read_config_value(const char *path, const char *key, char *value)
{
    char line[2 * VALUE_LEN];
    size_t key_len = strlen(key);
    FILE *file = fopen(path, "r");
    if (file == NULL)
        fail("cannot open", path);

    while (fgets(line, sizeof line, file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, key, key_len) == 0 && line[key_len] == ' ') {
            snprintf(value, VALUE_LEN, "%.*s", VALUE_LEN - 1, line + key_len + 1);
            fclose(file);
            return;
        }
    }
    fclose(file);
    fail("missing configuration key", key);
}

static void check_config_value(const char *path, const char *key, const char *expected)
{
    char value[VALUE_LEN];
    read_config_value(path, key, value);
    if (strcmp(value, expected) != 0) {
        fprintf(stderr, "attention: %s: data has '%s', program expects '%s'\n", key,
                value, expected);
        fail("configuration mismatch", path);
    }
}

static void check_config_int(const char *path, const char *key, int expected)
{
    char text[32];
    snprintf(text, sizeof text, "%d", expected);
    check_config_value(path, key, text);
}

/* Require the data set to have been generated for this exact configuration. */
static void check_data_config(const char *path)
{
    const unsigned one = 1;
    if (*(const unsigned char *)&one != 1)
        fail("little-endian host required", NULL);

    check_config_value(path, "dtype", "float32");
    check_config_value(path, "byte_order", "little");
    check_config_int(path, "batch_size", BATCH_SIZE);
    check_config_int(path, "d_model", D_MODEL);
    check_config_int(path, "d_head", D_HEAD);
    check_config_int(path, "n_q_head", N_Q_HEAD);
    check_config_int(path, "initial_token_num", INITIAL_TOKEN_NUM);
    check_config_int(path, "decoding_step_num", DECODING_STEP_NUM);

    char sweep[VALUE_LEN] = "";
    for (int i = 0; i < KV_HEAD_SWEEP_LEN; i++) {
        size_t used = strlen(sweep);
        snprintf(sweep + used, sizeof sweep - used, "%s%d", i ? "," : "",
                 KV_HEAD_SWEEP[i]);
    }
    check_config_value(path, "kv_head_sweep", sweep);
}

/* Load exactly rows*cols floats; a shorter or longer file is an error. */
static float *load_matrix(const char *path, int rows, int cols)
{
    size_t count = (size_t)rows * cols;
    float *data = alloc_floats(count);
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        fail("cannot open", path);
    if (fread(data, sizeof(float), count, file) != count || fgetc(file) != EOF)
        fail("unexpected file size", path);
    fclose(file);
    return data;
}

static FILE *open_output(const char *path, const char *mode)
{
    FILE *file = fopen(path, mode);
    if (file == NULL)
        fail("cannot create", path);
    return file;
}

static void write_floats(FILE *file, const char *path, const float *data, size_t count)
{
    if (fwrite(data, sizeof(float), count, file) != count)
        fail("write failed", path);
}

static void close_output(FILE *file, const char *path)
{
    if (fclose(file) != 0)
        fail("write failed", path);
}

static void save_matrix(const char *path, const float *data, int rows, int cols)
{
    FILE *file = open_output(path, "wb");
    write_floats(file, path, data, (size_t)rows * cols);
    close_output(file, path);
}

/* Diagnostic copy of the valid prefix of one cache: [G][cache_len][d] */
static void save_cache(const char *path, const Config *cfg, const float *data,
                       int cache_len)
{
    FILE *file = open_output(path, "wb");
    for (int g = 0; g < cfg->n_kv_head; g++)
        write_floats(file, path, data + (size_t)g * cfg->max_cache_len * D_HEAD,
                     (size_t)cache_len * D_HEAD);
    close_output(file, path);
}

static void make_directory(const char *path)
{
    if (mkdir(path, 0777) != 0 && errno != EEXIST)
        fail("cannot create directory", path);
}

static void phase_name(int phase, char *name, size_t size)
{
    if (phase == 0)
        snprintf(name, size, "prefill");
    else
        snprintf(name, size, "decode%d", phase - 1);
}

/* Save Y, the valid cache prefix, and (last) the metadata describing them. */
static void save_phase(const char *out_dir, const char *run_id, const Config *cfg,
                       const char *phase, int token_num, const float *y,
                       const KVCache *cache)
{
    char path[PATH_LEN];

    snprintf(path, sizeof path, "%s/%s_y.f32", out_dir, phase);
    save_matrix(path, y, token_num, D_MODEL);
    snprintf(path, sizeof path, "%s/%s_k.f32", out_dir, phase);
    save_cache(path, cfg, cache->k, cache->cache_len);
    snprintf(path, sizeof path, "%s/%s_v.f32", out_dir, phase);
    save_cache(path, cfg, cache->v, cache->cache_len);

    snprintf(path, sizeof path, "%s/%s_meta.txt", out_dir, phase);
    FILE *file = open_output(path, "w");
    fprintf(file, "run_id %s\nphase %s\nn_kv_head %d\ncache_len %d\n", run_id, phase,
            cfg->n_kv_head, cache->cache_len);
    fprintf(file, "y_shape %d,%d\nkv_shape %d,%d,%d\n", token_num, D_MODEL,
            cfg->n_kv_head, cache->cache_len, D_HEAD);
    close_output(file, path);
}

/* ------------------------------------------------------------------------- */
/* Experiment execution                                                      */
/* ------------------------------------------------------------------------- */

/* Prefill followed by all decoding steps for one KV-head count. */
static void run_configuration(const char *data_dir, const char *run_id, int n_kv_head,
                              float *const inputs[PHASE_NUM], const float *w_q,
                              const float *w_o)
{
    char path[PATH_LEN], out_dir[PATH_LEN - 64];
    const Config cfg = make_config(n_kv_head);

    snprintf(path, sizeof path, "%s/weights/w_k_kv%d.f32", data_dir, n_kv_head);
    float *w_k = load_matrix(path, D_MODEL, cfg.kv_dim);
    snprintf(path, sizeof path, "%s/weights/w_v_kv%d.f32", data_dir, n_kv_head);
    float *w_v = load_matrix(path, D_MODEL, cfg.kv_dim);
    const Weights weights = {.w_q = w_q, .w_k = w_k, .w_v = w_v, .w_o = w_o};

    snprintf(out_dir, sizeof out_dir, "%s/c_outputs/kv%d", data_dir, n_kv_head);
    make_directory(out_dir);

    KVCache cache = kv_cache_create(&cfg);
    Scratch scratch = scratch_create(&cfg);
    float *y = alloc_floats((size_t)INITIAL_TOKEN_NUM * D_MODEL);

    for (int phase = 0; phase < PHASE_NUM; phase++) {
        const int token_num = phase == 0 ? INITIAL_TOKEN_NUM : 1;
        char name[32];
        phase_name(phase, name, sizeof name);

        attention_forward(&cfg, &weights, token_num, inputs[phase], &cache, &scratch, y);

        save_phase(out_dir, run_id, &cfg, name, token_num, y, &cache);
        printf("n_kv_head=%-2d %-8s y=[%d,%d] cache_len=%d\n", n_kv_head, name,
               token_num, D_MODEL, cache.cache_len);
    }

    free(y);
    scratch_free(&scratch);
    kv_cache_free(&cache);
    free(w_k);
    free(w_v);
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: %s DATA_DIR [N_KV_HEAD]\n", argv[0]);
        return EXIT_FAILURE;
    }
    const char *data_dir = argv[1];
    char path[PATH_LEN], run_id[VALUE_LEN];
    if (strlen(data_dir) > PATH_LEN / 2)
        fail("data directory path too long", NULL);

    /* Optional second argument restricts the run to one sweep point */
    int selected = 0;
    if (argc == 3) {
        for (int i = 0; i < KV_HEAD_SWEEP_LEN; i++) {
            char text[32];
            snprintf(text, sizeof text, "%d", KV_HEAD_SWEEP[i]);
            if (strcmp(argv[2], text) == 0)
                selected = KV_HEAD_SWEEP[i];
        }
        if (selected == 0)
            fail("N_KV_HEAD is not in the configured sweep", argv[2]);
    }

    snprintf(path, sizeof path, "%s/config.txt", data_dir);
    check_data_config(path);
    read_config_value(path, "run_id", run_id);

    /* Inputs, W_Q and W_O are shared by every sweep point */
    float *inputs[PHASE_NUM];
    for (int phase = 0; phase < PHASE_NUM; phase++) {
        char name[32];
        phase_name(phase, name, sizeof name);
        snprintf(path, sizeof path, "%s/inputs/x_%s.f32", data_dir, name);
        inputs[phase] = load_matrix(path, phase == 0 ? INITIAL_TOKEN_NUM : 1, D_MODEL);
    }
    snprintf(path, sizeof path, "%s/weights/w_q.f32", data_dir);
    float *w_q = load_matrix(path, D_MODEL, N_Q_HEAD * D_HEAD);
    snprintf(path, sizeof path, "%s/weights/w_o.f32", data_dir);
    float *w_o = load_matrix(path, N_Q_HEAD * D_HEAD, D_MODEL);

    snprintf(path, sizeof path, "%s/c_outputs", data_dir);
    make_directory(path);

    for (int i = 0; i < KV_HEAD_SWEEP_LEN; i++)
        if (selected == 0 || selected == KV_HEAD_SWEEP[i])
            run_configuration(data_dir, run_id, KV_HEAD_SWEEP[i], inputs, w_q, w_o);

    for (int phase = 0; phase < PHASE_NUM; phase++)
        free(inputs[phase]);
    free(w_q);
    free(w_o);
    return EXIT_SUCCESS;
}
