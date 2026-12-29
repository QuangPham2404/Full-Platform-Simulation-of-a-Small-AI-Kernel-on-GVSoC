# TASK — ATTENTION-03: Verification driver and end-to-end validation

## 1. Implementation Instructions

**Task ID:** ATTENTION-03  
**Objective:** Implement the reproducible verification driver and establish numerical correctness of the complete native C attention implementation against the independent PyTorch reference.  
**Prerequisites / dependencies:** ATTENTION-01 and ATTENTION-02 implementation complete; both executable paths and shared data contract available.

### References

- [Approved implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md) — especially Sections 5–8, including the numerical acceptance criteria.
- [ATTENTION-01](ATTENTION-01.md) and [ATTENTION-02](ATTENTION-02.md), including their progress reports.
- `attention_implementation/attention.c` and `attention_implementation/attention_ref.py`.

### Implementation requirements

- Produce `attention_implementation/test_attention.py` to generate deterministic shared data, build and execute both independent implementations, compare corresponding outputs and valid caches, and report pass/fail with actual numerical evidence.
- Run the full locked sweep using the acceptance criteria in Section 6 of the design. Preserve the original configuration and tolerances; investigate and fix implementation defects when necessary, then rerun the verification. Seek researcher approval before changing the design or acceptance criteria.
- Document the reproducible execution command, dependencies, seed/data contract and results. Keep generated data and binaries out of source control.
- Only add further investigative tests if needed to diagnose a problem; no unrelated test expansion, GSAW, GVSoC work or kernel optimization.

### Acceptance criteria and verification

| ID | Acceptance criterion | Required verification / evidence |
| --- | --- | --- |
| 1 | A single documented command runs the verification from generated data through results. | Actual clean run, build/run commands, environment and exit status; missing/stale artifacts or failure must not produce a pass. |
| 2 | Every required numerical and structural check passes. | Full six-configuration, six-phase results: 36 residual-inclusive output comparisons and 72 K/V tensor comparisons, expected shapes/lengths and finite values; report maximum absolute error, relative L2 error and element-wise tolerance results as specified in Section 6.3. |
| 3 | Native software baseline is reproducible and ready for researcher review. | Report actual results, changed files, remaining limitations and exact rerun instructions. Both implementations remain independently executable. |

If any required check fails or cannot be executed, mark the task blocked or incomplete, report evidence, and do not claim successful verification.

## 2. Progress Report

**Status:** Complete  
**Last updated:** 29 December 2026  
**Project-lead acceptance:** Accepted (29 December 2026)

### Implementation

- `attention_implementation/test_attention.py`: generates data, rebuilds and runs both programs, checks metadata, shapes and finite values, compares all tensors and writes the results.
- `attention_implementation/README.md`: verification command, data generation and results.
- No defects were found in `attention.c` or `attention_ref.py`; the locked design and tolerances are unchanged.

### Verification

Command, from `attention_implementation/`: `.venv/bin/python test_attention.py` → **exit 0, PASS** (about 7 s).

Environment: Ubuntu 24.04 (WSL2), GCC 13.3.0 `-O2`, OpenBLAS 0.3.26, Python 3.12.3, PyTorch 2.16.0+cpu, NumPy 2.5.5. Seed 42; data SHA-256 `647371741af40232f557b423d11b0bb79716e172fd8678c1aed16eb0c83f397e`. Tolerances `rtol=1e-4`, `atol=1e-5`.

**Outputs 36/36 and K/V caches 72/72 passed.** Worst value over the six phases:

| KV heads | Y max abs error | Y rel. L2 | K max abs error | K rel. L2 | V max abs error | V rel. L2 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 1.907e-06 | 1.886e-07 | 1.788e-06 | 3.569e-07 | 1.669e-06 | 3.553e-07 |
| 2 | 1.907e-06 | 1.931e-07 | 2.146e-06 | 3.574e-07 | 1.907e-06 | 3.492e-07 |
| 4 | 2.027e-06 | 1.932e-07 | 1.729e-06 | 3.502e-07 | 2.146e-06 | 3.512e-07 |
| 8 | 2.146e-06 | 1.974e-07 | 1.907e-06 | 3.495e-07 | 2.623e-06 | 3.502e-07 |
| 16 | 2.146e-06 | 1.954e-07 | 2.265e-06 | 3.505e-07 | 2.623e-06 | 3.501e-07 |
| 32 | 1.907e-06 | 1.952e-07 | 2.146e-06 | 3.515e-07 | 2.861e-06 | 3.511e-07 |

The largest element-wise error in any comparison was 15.6% of its allowed tolerance. The per-phase results are regenerated in `test_data/results/comparisons.csv`.

**Can the driver fail?** Nine faults were injected into temporary copies of `attention.c`; each run exited 1:

| Injected fault | Outputs passed | Caches passed |
| --- | ---: | ---: |
| No causal mask | 30/36 | 72/72 |
| Wrong query-to-KV head mapping | 12/36 | 72/72 |
| No scaling | 0/36 | 72/72 |
| No residual | 0/36 | 72/72 |
| Last V cache append written to the wrong position | 30/36 | 66/72 |
| K snapshots missing | 36/36 | 36/72 |
| Outputs carrying an old `run_id` | 0/36 | 0/72 |
| Different decoding step count | Stopped at the C run | — |
| Build error | Stopped at the build | — |

**Reproducibility:** a second run produced an identical `comparisons.csv`. A run with single-threaded OpenBLAS also passed 36/36 and 72/72.

| Criterion | Result |
| --- | --- |
| 1. Single command, clean run; missing or stale artifacts cannot pass | Met |
| 2. All numerical and structural checks | Met |
| 3. Reproducible, both programs independently executable | Met |

### Limitations and handover

- Verified on one x86-64 machine with one synthetic data set (seed 42). The exact errors may differ with another CPU or BLAS.
- Synthetic weights test numerical correctness only, not language-model quality. No performance claims are made.
- The workload still depends on CBLAS; a target library or portable fallback is needed for the hardware stage.
- Next action: project-lead review. GVSoC work has not been started.

### Project-lead review and closure (29 December 2026)

Accepted by the project lead on 29 Dec 2026 following the implementation review and independent numerical verification.

Independent reviewer check: C compiled and ran all six configurations with OpenBLAS 0.3.24; an FP64 NumPy full-sequence causal attention oracle passed all 36 Y, 36 K and 36 V comparisons using the unchanged `rtol=1e-4`, `atol=1e-5`. Local NumPy 2.3.5 produced a different deterministic fixture from the agent's original NumPy version (SHA-256 `a1a066235c229d5259bae3ddf07355c9b37a0b2e9bda6cd97a2a9806b622903c`).

| Tensor | Worst max abs error | Worst relative L2 | Worst fraction of allowed error |
| --- | ---: | ---: | ---: |
| Y | 1.744e-6 | 1.591e-7 | 11.84% |
| K | 3.021e-6 | 3.025e-7 | 13.02% |
| V | 3.436e-6 | 2.999e-7 | 11.75% |

The original agent PyTorch validation reported 108/108 passes and nine detected fault injections. PyTorch, fault-injection and sanitizer suites were reviewed from the reports rather than rerun locally. No blocking issues identified; all three native software tasks accepted. No hardware performance or GVSoC correctness claim is made.
