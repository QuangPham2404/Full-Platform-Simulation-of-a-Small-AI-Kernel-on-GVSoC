# Native Attention Workload

Native FP32 attention sublayer (MQA/GQA/MHA through one KV-head parameter, with a persistent KV cache) and its independent PyTorch reference. The design is defined in [ATTENTION_IMPLEMENTATION_PLAN.md](ATTENTION_IMPLEMENTATION_PLAN.md).

## Setup (Ubuntu 24.04, x86-64)

```bash
cd attention_implementation
./setup_env.sh    # no root needed: creates .venv/ (CPU PyTorch) and .deps/ (OpenBLAS)
make              # builds ./attention
```

If `libopenblas-dev` is installed system-wide, `.deps/` is unnecessary. For another CBLAS library: `make BLAS_CFLAGS="-I..." BLAS_LIBS="-L... -l..."`.

## C program

```bash
./attention test_data        # full sweep: KV heads 1, 2, 4, 8, 16, 32
./attention test_data 8      # one configuration
```

The program needs an existing data set (`config.txt`, `inputs/`, `weights/`). It exits nonzero if the data set's configuration differs from its own, a file has the wrong size, or an error occurs. `OPENBLAS_NUM_THREADS=1` makes it single-threaded.

## Data contract

All `.f32` files are raw little-endian FP32, row-major, without a header. Projection weights are stored `[input][output]` (row-vector convention `XW`). `<G>` is the KV-head count, `<phase>` is `prefill` or `decode0`–`decode4`, `T` is 128 for prefill and 1 for decoding, and `L` is the valid cache length (128 after prefill, 129–133 after decode0–decode4).

| File under `test_data/` | Shape |
| --- | --- |
| `inputs/x_<phase>.f32` | `[T, 2048]` |
| `weights/w_q.f32`, `weights/w_o.f32` | `[2048, 2048]`, shared by all configurations |
| `weights/w_k_kv<G>.f32`, `weights/w_v_kv<G>.f32` | `[2048, G*64]` |
| `<outputs>/kv<G>/<phase>_y.f32` | `[T, 2048]`, output after the residual |
| `<outputs>/kv<G>/<phase>_k.f32`, `<phase>_v.f32` | `[G, L, 64]`, all valid keys/values |
| `<outputs>/kv<G>/<phase>_meta.txt` | Metadata, written last |

`<outputs>` is `c_outputs` for C and `reference_outputs` for PyTorch.

Text files contain one `key value` pair per line:

- `config.txt`: `run_id`, `dtype` (`float32`), `byte_order` (`little`), `batch_size`, `d_model`, `d_head`, `n_q_head`, `initial_token_num`, `decoding_step_num`, `kv_head_sweep` (comma-separated). Further keys are informational.
- `<phase>_meta.txt`: `run_id` (copied from `config.txt`, so outputs can be tied to their data set), `phase`, `n_kv_head`, `cache_len`, `y_shape`, `kv_shape`.

## PyTorch reference

```bash
.venv/bin/python attention_ref.py test_data        # full sweep
.venv/bin/python attention_ref.py test_data 8      # one configuration
```

It recomputes the whole token prefix at every phase with `F.linear` and `scaled_dot_product_attention`, without a KV cache, and uses the native `enable_gqa=True` CPU path when K/V heads are shared. It never reads the C outputs.

## Verification

```bash
.venv/bin/python test_attention.py    # about 7 s; exit status 0 only if everything passes
```

This one command deletes and regenerates `test_data/`, rebuilds `attention`, runs both programs over the full sweep, and compares 36 outputs and 72 K/V caches at `rtol=1e-4`, `atol=1e-5`. Both programs can then be run separately on the generated `test_data/`.

- **Data:** NumPy `default_rng(42)`, FP32. Inputs are N(0, 1); weights are N(0, 1/fan_in). The report prints a SHA-256 of the data. Every run gets a new `run_id`, which all outputs must carry.
- **Results:** `test_data/results/` contains `report.txt` (environment and summary), `comparisons.csv` (one row per comparison) and the build/run logs.
- **`tolerance_used`:** the largest element-wise error as a fraction of `atol + rtol*|ref|`; above 100% is a failure.
