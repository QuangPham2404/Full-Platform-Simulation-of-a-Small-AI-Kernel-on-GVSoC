# Attention Implementation Plan

**Status:** D1–D8 design locked — 29 December 2026  
**Scope:** Native software implementation and numerical verification, prior to GVSoC integration.  
**Authority:** This document is the source of truth for the attention implementation agents. It refines [the project roadmap](../docs/PLAN.md) and supersedes any provisional or conflicting *software implementation* details in that roadmap. The research roadmap, hardware work and milestones remain unchanged.

## 1. Locked workload parameters (D1)

| Parameter | Symbol / configuration name | Value or rule |
| --- | --- | --- |
| Attention sublayers | `NUM_LAYERS` | 1 |
| Batch size | `BATCH_SIZE` | 1 |
| Model/embedding dimension | `D_MODEL` | 2048 |
| Query heads | `N_Q_HEAD` | 32 |
| Head dimension (Q, K and V) | `D_HEAD` | 64 |
| KV heads (sole experimental sweep variable) | `n_kv_head` | 1, 2, 4, 8, 16, 32 |
| Query heads per KV group | `group_size` | `N_Q_HEAD / n_kv_head` |
| Q projection width | `q_dim` | `N_Q_HEAD * D_HEAD` = `D_MODEL` |
| K/V projection width (each) | `kv_dim` | `n_kv_head * D_HEAD` |
| Initial/prefill tokens | `INITIAL_TOKEN_NUM` | 128 |
| Decoding steps | `DECODING_STEP_NUM` | 5 (one token per step) |
| Maximum cache capacity (tokens) | `max_cache_len` | `INITIAL_TOKEN_NUM + DECODING_STEP_NUM` = 133 |
| Runtime valid cache length | `cache_len` | 0 initially; 128 after prefill; 129–133 after decode0–decode4 |
| Inference phases | — | Prefill → decode0 → decode1 → decode2 → decode3 → decode4 |
| Precision | — | FP32 (C `float`; PyTorch `torch.float32`) |
| Attention | — | Decoder-only causal self-attention |
| Scaling | `scale` | `1 / sqrt(D_HEAD)` = 0.125 |
| Projection bias | — | None for Q, K, V and O |
| Positional encoding | — | None inside the workload (including RoPE) |
| Residual connection | — | Include output + original input |
| Normalization / dropout | — | Excluded / disabled (dropout = 0) |
| Data | — | Deterministic synthetic input embeddings and projection weights |
| Validation | — | Independent PyTorch reference; per-configuration numerical correctness, not language-model accuracy |
| Provisional element-wise tolerance | `rtol`, `atol` | `1e-4`, `1e-5` respectively; review with evidence if needed |
| C linear algebra | — | CBLAS FP32 operations behind a simple interface; portable C fallback or compatible BLAS deferred to hardware integration |

Dimensions satisfy `D_MODEL == N_Q_HEAD * D_HEAD`. The head dimension of 64 is grounded in MobileLLM (Appendices A/B/D, Tables 9/13 and Figure 5). This is a **MobileLLM-inspired controlled experimental workload**, not the published 125M model configuration (576 model dimension, 9 query heads, 3 KV heads). The 32-query-head dimension was chosen to enable a six-point sweep across valid integer group sizes. The original Transformer paper provides the mathematical attention foundation; KV-sharing and persistent KV caching are extensions.

### 1.1 Sweep design

| KV heads | Architecture | Q heads per KV head | K/V width (each) | Total allocated K + V cache (KiB, FP32) |
| ---: | --- | ---: | ---: | ---: |
| 1 | MQA | 32 | 64 | 66.5 |
| 2 | GQA | 16 | 128 | 133 |
| 4 | GQA | 8 | 256 | 266 |
| 8 | GQA | 4 | 512 | 532 |
| 16 | GQA | 2 | 1024 | 1064 |
| 32 | MHA | 1 | 2048 | 2128 |

Cache capacity in bytes = `2 * n_kv_head * max_cache_len * D_HEAD * sizeof(float)` (assuming four-byte FP32). These are unique storage capacities, not measured memory traffic. KV-head sharing must not be implemented by physically repeating K/V in C.

All workload parameters other than the KV-head count are held fixed across the controlled experiment. Sequence length changes within each inference run by design, identically for every configuration; it is **not** a separate sweep variable.

### 1.2 Centralized parameterization

Place the key parameters and sweep list in a clearly identified configuration block near the beginning of the C source. An analogous configuration must be visible in the Python reference and test driver; verify that they agree rather than allowing silent mismatches. Example:

```c
/* Fixed parameters for the current experiment */
enum {
    BATCH_SIZE = 1,
    D_MODEL = 2048,
    D_HEAD = 64,
    N_Q_HEAD = 32,
    INITIAL_TOKEN_NUM = 128,
    DECODING_STEP_NUM = 5
};
static const int KV_HEAD_SWEEP[] = {1, 2, 4, 8, 16, 32};
```

The agent may use equivalent C constants or a small configuration structure. Compute the sweep length from the array size and derive cache capacity, projection widths, group size, scale, array sizes, loop bounds and expected comparison counts from the configuration. Do not scatter hardcoded dimensions, including 133 or 0.125, through computational functions. Validate positive dimensions, integer head divisibility, dimension consistency and cache bounds. The baseline supports batch size 1 only; do not implement generalized batching merely because a named batch constant exists.

## 2. Workload boundary (D2)

The workload begins at synthetic input embeddings X and ends at the projected attention output with residual addition:

```text
X -> K/V/Q projections -> attention -> output projection -> + X -> Y
```

Included:
- Bias-free projections Q, K, V and O.
- Head splitting, grouped query-to-KV head mapping and concatenation.
- Persistent K/V storage, append and direct retrieval.
- Scaled dot-product scores, causal masking where required, stable softmax and weighted sum of values.
- Residual addition of the original input to the projected output.

Excluded:
- Tokenization, learned embedding lookup, sinusoidal positional encoding (PoEn) and RoPE. Synthetic X represents the input to the isolated sublayer, so there is no need to compute embedding or position vectors.
- Layer normalization/RMSNorm, MLP/feed-forward block, cross-attention, dropout, unembedding and next-token sampling.
- Training, trained weights, end-to-end autoregressive token generation and language-model-quality evaluation.

The residual is the final agreed amendment to D2, confirmed during D6. Normalization remains excluded. The sublayer is intentionally simplified and is not claimed to reproduce a full MobileLLM Transformer block.

## 3. Mathematical and computational flow (D5/D6)

### 3.1 Tensor notation

Let T be the number of incoming tokens in a forward call, H = N_Q_HEAD, G = n_kv_head, d = D_HEAD, D = D_MODEL, and L be the valid cache length **after** appending the new K/V. T equals INITIAL_TOKEN_NUM in prefill and 1 in decoding. All formulas omit the singleton batch dimension.

Use the row-vector projection convention XW. Store projection weights in input-by-output order, so that the same serialized data can be read by C and Python. In Python, transpose these weights when calling `F.linear`, whose weight convention is output-by-input.

| Tensor | Logical shape | Meaning |
| --- | --- | --- |
| X | [T, D] | Input, retained for the residual |
| W_Q | [D, H*d] | Query weights |
| W_K, W_V | [D, G*d] each | Key and value weights |
| W_O | [H*d, D] | Output weights |
| Q projected | [T, H*d] | Before head splitting |
| K, V projected | [T, G*d] each | Before head splitting / cache append |
| Q heads | [H, T, d] | Query heads |
| K/V cache | [G, max_cache_len, d] each | Only positions below cache_len are valid |
| Scores, probabilities | [T, L] per query head | Dense, scaled/causally masked scores and normalized weights (can be reused head by head) |
| Per-head output | [H, T, d] | Weighted values |
| Concatenated output Z | [T, H*d] | Query-head order |
| Projected output and final Y | [T, D] each | Y includes residual |

### 3.2 Single forward function

Expose one shared `attention_forward` concept for all architectures and both inference phases. Given X, token count, configuration, weights and mutable cache state, return Y and update cache in place. Exact C signatures and scratch-buffer ownership are implementation details, not a requirement to pass every argument literally as shown.

1. **Project K, V and Q.** Compute K_new = X W_K, V_new = X W_V, Q = X W_Q. Use FP32 BLAS. K/V have G heads, Q has H heads.
2. **Split and append.** Interpret projection columns by head and within-head feature, then append newly projected K/V into their respective caches at the old cache_len. Preserve previous valid entries. Update cache_len once both caches have been written. Split Q into H heads. Cache allocation occurs before the first forward call, not during each projection.
3. **Compute attention scores.** For each query-head index h in [0, H), map to KV head g = h / (H / G) using integer division. Compute the full dense matrix S_h = Q_h K_cache[g, 0:L, :]^T. The shape is [T, L]. Only the valid prefix of the cache is used.
4. **Scale.** S_h <- S_h / sqrt(d). Keep scaling visibly identifiable as a step in the C flow; use an appropriate FP32 BLAS scaling primitive where practical. Do not accidentally apply scaling twice.
5. **Causal mask.** During prefill, set scores whose key position is later than the query position to negative infinity. For prefill from an empty cache, score[i,j] = -INFINITY if j > i. During single-token decoding, all valid keys in the cache are past or current, so no explicit mask is needed. Do not interpret future-token scores of zero as a valid pre-softmax mask. The baseline computes the *full* score matrix, including entries that will be masked; do not substitute a triangular or prefix-restricted score kernel.
6. **Stable softmax.** For each query row, compute its maximum over valid scores, subtract it, exponentiate and sum, then divide each exponential by the sum. Masked probabilities must be exactly zero. With -INFINITY masking and at least one valid score, ordinary stable softmax yields this. Every valid test row has at least one valid key; use defined failure handling if non-finite input or invalid dimensions prevent valid normalization.
7. **Weighted value aggregation.** A_h = P_h V_cache[g, 0:L, :], giving [T, d]. Perform the full dense multiplication; masked probabilities are zero.
8. **Concatenate.** For each token, concatenate A_0 through A_(H-1) in ascending query-head order into Z of shape [T, H*d].
9. **Output projection.** Compute O = Z W_O, shape [T, D].
10. **Residual.** Compute Y = O + X element-wise. Do not modify X before the residual is formed. Return this Y as the primary output.

For each h, the mathematical core is:

```text
g = h / (H / G)
P_h = softmax_causal((Q_h @ K_cache[g]^T) / sqrt(d))
A_h = P_h @ V_cache[g]
Y   = concat(A_0, ..., A_(H-1)) @ W_O + X
```

During decoding, Q_h is the current token's query only. Previously computed queries, score matrices, probabilities and output activations do not carry across steps. Weights, caches and cache length persist. Scratch buffers may be reused or released without changing these semantics.

## 4. C implementation track

### 4.1 Tensor storage (D3)

Prioritize a faithful, readable C port, not memory-layout optimization. Use ordinary row-major contiguous FP32 multidimensional arrays wherever practical:
- Input, weights, projected and concatenated matrices are naturally [row][column].
- Attention tensors and persistent cache are [head][token][head_dim].
- Use straightforward head splitting and concatenation indexing. Explicit data rearrangement is allowed where necessary to represent the tensor naturally or call BLAS, and is part of the workload.
- CBLAS receives contiguous array data, dimensions and correct leading dimensions; avoid jagged `float **` representations that cannot be passed as a single dense matrix.
- Large arrays must not be allocated on the stack. Heap-backed contiguous storage with typed multidimensional views, or equivalent straightforward contiguous indexing if required by the compiler/interface, is acceptable. Check allocation failures and release storage. No manual padding, packing, alignment tuning, or layout optimization in this baseline.

### 4.2 KV cache (D4)

Allocate one K cache and one V cache per sweep configuration, each logically [G, max_cache_len, d]. Use a capacity derived from initial tokens + decoding step count. Maintain a single valid length, initially zero. Append T entries per call, using proper bounds checking. Never allocate two independent full-H cache tensors for GQA/MQA; never physically replicate shared KV heads. Directly select the corresponding shared head when performing attention. Uninitialized or unused capacity must not be read.

For the locked workload:
- Prefill appends 128 entries (indices 0–127).
- decode0 through decode4 append one entry each (indices 128–132).
- At the end of decode4, cache_len = max_cache_len.
- Each configuration starts with a fresh logically empty cache; no state from another sweep configuration is permitted.
- Full-sequence cache snapshots for testing are read-only diagnostic copies and are not inputs to subsequent attention calls or part of timed hardware computation.

### 4.3 Linear algebra interface (D5)

The initial native C track uses CBLAS (`cblas.h` and a compatible linked BLAS library). Use appropriate FP32 primitives:
| Operation | Prefill | Single-token decoding |
| --- | --- | --- |
| K, V, Q and output projections | SGEMM | SGEMV |
| QK^T scores, per query head | SGEMM | SGEMV |
| Score scaling | SSCAL or equivalent explicit FP32 scaling | Same |
| Weighted sum P V, per query head | SGEMM | SGEMV |
| Residual addition | Straightforward element-wise addition or SAXPY | Same |

With stored W=[input,output], a single row XW can be computed as W^T x via SGEMV. For score computation use Q times K^T (K rows are keys); for value aggregation use P times V (V rows are values). For decoding with column-vector BLAS interfaces, this means K q and V^T p. Honor transpose flags, row-major strides, beta=0 for fresh outputs, valid cache length, and the stored capacity stride between heads. Bias is not present.

Use simple named BLAS wrappers or helper functions within the C file; do not embed external-library-specific calls throughout unrelated attention logic. A compatible target BLAS library or portable C fallback will be selected when porting to GVSoC/PULP. The native reference does not assume any BLAS package installed on the host is usable on the target.

Masking, stable softmax, reshaping, concatenation, KV cache management and orchestration are implemented in readable C. Use conventional math functions appropriate for float32 (e.g. `expf`, `sqrtf`). Avoid fast-math assumptions that invalidate negative-infinity masking or expected floating-point behavior. Keep the initial C flow straightforward: no fused attention, FlashAttention, sparse/triangular score skipping, quantization, tiling, hand-written SIMD, multicore/DMA or custom acceleration.

### 4.4 Readable function organization (D6)

The C file should expose clearly named functions corresponding to the mathematical operations, rather than burying the computation inside one large loop.

| Function / role | Responsibility |
| --- | --- |
| `main()` | Entry point; configuration, data loading, sweep, phase execution, output saving and cleanup |
| `attention_forward()` | Orchestrate the full sublayer in the order in Section 3 |
| `proj()` | Bias-free projection; wrap the appropriate BLAS operation |
| `attention_scores()` | QK^T using selected KV head |
| `scaling()` | Score scaling (a distinct readable step) |
| `masking()` | Prefill causal mask |
| `softmax()` | Numerically stable row-wise normalization |
| `weighted_sum()` | Probability-weighted V |
| `concat()` | Join per-head outputs in head order |
| `residual_add()` | Add unchanged X |
| `kv_cache_append()` and supporting routines | Allocate/initialize, append, inspect/reset and release caches |

The exact signatures, supporting helper names and internal allocation strategy are delegated implementation details. The same `attention_forward` accepts [T,D] input and produces [T,D] output for both prefill and decoding; one token is simply a one-row matrix. Do not create separate MHA/GQA/MQA implementations or separate full prefill/decode attention implementations. Switching between GEMM and GEMV or skipping a mask based on the phase is appropriate.

## 5. Python/PyTorch reference track (D7)

Implement an independent, concise reference built from established PyTorch operations, not a Python translation of the C loops.

### 5.1 Required reference operations

- Load exactly the same saved FP32 inputs and weights as C. Disable gradients and dropout; use FP32 on a suitable supported execution backend.
- Use `torch.nn.functional.linear(X, W.T, bias=None)` for each projection given our serialized [input,output] weight convention.
- Use PyTorch reshape/transpose to obtain Q [1,H,T,d], K/V [1,G,T,d] before SDPA; after SDPA convert back to [T,H*d] in query-head order.
- Use `torch.nn.functional.scaled_dot_product_attention` (SDPA) for core attention: `is_causal=True`, `dropout_p=0.0`, scale = 1/sqrt(d). For grouped/multi-query cases, use `enable_gqa=True` where supported. If the selected backend does not support that option, explicitly expand K/V using `repeat_interleave(H // G, dim=1)` so their query-head order matches, and call standard SDPA. This is permitted **only in the reference**; retain unexpanded K/V separately for comparison to the C cache. Prefer a supported, reliable math backend for reproducible correctness checks; no unsupported backend claims.
- Use F.linear for the output projection, then add the original accumulated input X. No normalization, bias, positional encoding or dropout.

Use SDPA rather than `nn.MultiheadAttention` as the single reference path across the KV-head sweep. SDPA handles the attention scores, scaling, causal mask, softmax and weighted sum internally. The Python code only supplies the surrounding projections, tensor operations and residual.

### 5.2 Independent full-sequence recomputation

Do not implement a persistent attention KV cache in the Python reference. At each phase, reconstruct the complete sequence of embeddings from the saved inputs and recompute the entire causal sublayer over that prefix. Full-square causal SDPA is used at every phase, avoiding single-query causal-mask alignment ambiguity.

| Phase | C input | PyTorch accumulated input | Compare output shape | Valid KV length |
| --- | --- | --- | --- | ---: |
| Prefill | [128,2048] | [128,2048] | All rows [128,2048] | 128 |
| decode0 | [1,2048] | [129,2048] | Last row [1,2048] | 129 |
| decode1 | [1,2048] | [130,2048] | Last row [1,2048] | 130 |
| decode2 | [1,2048] | [131,2048] | Last row [1,2048] | 131 |
| decode3 | [1,2048] | [132,2048] | Last row [1,2048] | 132 |
| decode4 | [1,2048] | [133,2048] | Last row [1,2048] | 133 |

Values above illustrate the locked parameters; derive sizes and counts in software. At decode step i, accumulate initial prefill embeddings plus decode0 through decodei, **not** previous attention outputs. The last row of the full causal computation should match the incremental cached C computation, to FP32 tolerance. Save freshly projected unexpanded keys and values for all positions in each prefix and compare them against the C cache. This checks appending, preservation and head mapping without mirroring the C cache algorithm. Input and weights must not be derived from C-computed outputs.

The Python reference is a numerical oracle, not an equivalent-performance implementation. Do not use its recomputation timing or expanded KV footprint for hardware comparisons.

## 6. Verification driver and test data

### 6.1 Data generation and interchange

One separate test script owns deterministic test-data generation, compilation/execution orchestration and comparisons. Generate and save data before C or reference execution:
- One prefill input X_prefill of shape [INITIAL_TOKEN_NUM,D_MODEL].
- DECODING_STEP_NUM predetermined inputs, each [1,D_MODEL]. Reuse the same inputs for every KV configuration.
- One shared W_Q and W_O (fixed across sweep).
- W_K and W_V for each KV-head count, with configuration-dependent output widths. For each configuration, share the exact same serialized weights between C and Python; weights are immutable across all six phases. No identical-output expectation across different KV-head configurations.

The exact seed, distribution, serialization format, filenames and BLAS package were not locked by the researcher. For reproducibility, use one documented fixed seed, nondegenerate bounded or sensibly scaled FP32 synthetic data (e.g. normal inputs and fan-in-scaled projection weights), and a simple lossless shared file format. Record the chosen seed, weight generation rule, shapes, data layout, dtype and phase/configuration identifiers. Ensure the C and Python paths consume the same stored values rather than independently generating values using two different RNGs. Raw row-major FP32 files with known dimensions and documented byte order are a suitable simple choice; use appropriate byte-count and shape validation. Exact logical layout must match Section 3.1. No dependency-heavy serialization is necessary.

### 6.2 Driver execution sequence

The test driver should be runnable as `python test_attention.py` from the software directory (or with a clearly documented equivalent).
1. Read/check the experiment configuration and prepare test/artifact directories.
2. Generate and save shared inputs and projection weights; record configuration and seed.
3. Compile/build the C implementation against a documented native CBLAS backend. Record command, compiler/options and dependency versions.
4. Run the C executable over the entire KV-head sweep. For each configuration, allocate weights/cache/scratch as needed, run prefill then decode0–decode4 sequentially, save phase outputs and snapshots of the valid cache prefix, then release configuration-specific allocations.
5. Independently run the PyTorch reference over the same configurations and prefixes; save primary outputs and fresh K/V projections. The two programs must also be independently executable using the same generated data.
6. Load corresponding artifacts by configuration and phase, check metadata, shapes and valid cache length, verify all numerical outputs and cache entries, and report results.
7. Report an overall pass/fail status. Exit nonzero on build/run errors, incomplete artifacts, numerical failures or invalid metadata. Never reuse stale outputs to report a passing run.

The initial implementation is expected to perform all six configurations with one algorithm in each language. The driver can select a separate run mode/configuration if that makes debugging easier, but the default verification must cover the full sweep automatically.

### 6.3 Numerical acceptance

For each KV-head configuration and phase, compare C Y (after residual) with the corresponding PyTorch Y. There are 6 configurations × (1 prefill + 5 decoding) = 36 primary output matrix comparisons. For each, also compare K and V separately over the entire valid prefix against newly projected unexpanded reference K/V (72 cache tensor comparisons for the locked workload). Verify expected cache length, logical shape and finite values. Do not compare uninitialized cache capacity or the masked intermediate score matrix using a finite-value requirement.

Required numerical results per comparison:
- Maximum absolute error, max(|C - reference|).
- Relative L2 error, ||C - reference||_2 / ||reference||_2 (handle a zero reference norm deterministically, without concealing nonzero error).
- Element-wise agreement with provisional FP32 tolerances `rtol=1e-4`, `atol=1e-5`, e.g. `torch.allclose(C, reference, rtol=..., atol=..., equal_nan=False)`. This requires |C_i - ref_i| <= atol + rtol*|ref_i| for all finite elements.

FP32 algorithms and different BLAS reduction orders need not be bitwise identical. Tolerances are provisional agreed verification criteria, not permission to relax them silently. Investigate failing comparisons and report actual errors; if a change is justified by rounding-error analysis, seek researcher approval before changing acceptance. Record the exact tolerances used and the configuration/phase of any failure. Do not average away a failure in one phase or configuration; all required comparisons must pass.

Additional exploratory/edge-case test suites are deferred for the initial implementation unless needed to investigate a correctness issue. No trained-model accuracy test is required. Where helpful for debugging, intermediate tensors can be saved temporarily; no requirement to implement a second manual Python attention algorithm.

## 7. File organization and logistics (D8)

This directory is reserved for the software-side attention implementation and its documentation. Keep three main source files:

```text
attention_implementation/
├── ATTENTION_IMPLEMENTATION_PLAN.md   # This authoritative design document
├── attention.c                        # C implementation and native executable entry
├── attention_ref.py                   # Independent PyTorch reference
├── test_attention.py                  # Deterministic inputs, orchestration, verification
└── test_data/                         # Generated data (illustrative structure)
    ├── inputs/
    ├── weights/
    ├── c_outputs/
    └── reference_outputs/
```

Supporting build files (e.g. Makefile), dependency/usage documentation, generated binaries and test reports may be added if needed for reproducibility. Do not overengineer modules or add a separate framework. Large generated data, binaries and caches should remain generated artifacts rather than being committed as source; document regeneration. Exact artifact subdirectory/file names are implementation choices so long as inputs/weights, C outputs, reference outputs and verification results are separately identifiable.

Use the repository's [TASK workflow](../TASK/TASK.md) for native software implementation and verification, in the order ATTENTION-01 → ATTENTION-02 → ATTENTION-03; track status and project-lead acceptance in [PLAN.md](../docs/PLAN.md). GSAW is reserved for subsequent GVSoC-specific work and is not required for these native software tasks. The researcher owns the algorithm, study design and acceptance decisions; agents own implementation, debugging and evidence production. Changes to locked parameters, mathematical semantics, experimental controls, workload boundary or numerical acceptance require researcher review. Routine implementation choices (function signatures, I/O format, scratch-buffer ownership, build commands) may be made independently and documented.

## 8. Implementation order and completion criteria

1. Implement the unified C attention sublayer and its native execution path. Confirm projection dimensions, grouped mapping, cache semantics, causal masking and residual addition.
2. Implement the independent PyTorch reference as defined in Section 5.
3. Implement/finish the separate verification driver and run the complete native experiment.
4. Review the generated outputs and numerical evidence. Mark software implementation complete only when all six configurations and phases pass the specified tests, the C and reference paths are independently executable, and the run can be reproduced using documented commands/dependencies.
5. Only then proceed to hardware learning/selection, GVSoC porting and profiling. Confirm target memory capacity, arithmetic support, BLAS portability and instrumentation separately.

Data generation, allocation/setup, file I/O, reference computations and verification must be separable from the computational workload for later profiling. The eventual hardware baseline must include the actual agreed attention operations, including any required tensor rearrangement and residual addition. No hardware performance results are claimed by successful native numerical validation.

## 9. References

- Vaswani et al., [Attention Is All You Need](https://arxiv.org/pdf/1706.03762), §§3.2, 3.5 (scaled dot-product attention, MHA, positional encoding).
- Liu et al., [MobileLLM: Optimizing Sub-billion Parameter Language Models for On-Device Use Cases](https://arxiv.org/abs/2402.14905v2), §2.2.4, Figure 5, Appendices A/B/D and Tables 9/13.
- [MQA: Fast Transformer Decoding: One Write-Head is All You Need](https://arxiv.org/abs/1911.02150).
- [GQA: Training Generalized Multi-Query Transformer Models from Multi-Head Checkpoints](https://arxiv.org/abs/2305.13245).
- [CBLAS interface](https://www.netlib.org/blas/blast-forum/cinterface.pdf).
- PyTorch: [linear](https://docs.pytorch.org/docs/stable/generated/torch.nn.functional.linear.html), [scaled_dot_product_attention](https://docs.pytorch.org/docs/stable/generated/torch.nn.functional.scaled_dot_product_attention.html), [allclose](https://docs.pytorch.org/docs/stable/generated/torch.allclose.html).

**Design lockdown:** D1–D8 approved. This plan is the implementation contract; the source files and test evidence are the next deliverables.
