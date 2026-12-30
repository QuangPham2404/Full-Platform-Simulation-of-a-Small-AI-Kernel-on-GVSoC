# TASK — ATTENTION-01: Native C implementation

## 1. Implementation Instructions

**Task ID:** ATTENTION-01  
**Objective:** Implement the native C attention sublayer for the complete KV-head sweep.  
**Prerequisites / dependencies:** Approved attention design; a host compiler and compatible CBLAS library.

### References

- [Approved implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md) — Sections 1–4, 6–8.
- [Project roadmap](../docs/PLAN.md).

### Implementation requirements

- Produce `attention_implementation/attention.c` implementing the locked forward flow, persistent KV cache and parameterized sweep. Follow the design's CBLAS, tensor layout, readability and parameterization requirements rather than optimizing the kernel.
- Establish and document a simple shared data/artifact format and independently executable interface that ATTENTION-02 and ATTENTION-03 can reuse. Support the agreed inputs, weights, per-phase outputs and valid K/V cache snapshots.
- Add minimal build/setup documentation or supporting files as necessary. Handle ordinary implementation decisions independently.
- Do not implement the Python reference or final verification driver in this task. Temporary local smoke-test fixtures are permitted; do not commit large generated data. No GSAW, GVSoC porting or hardware optimization.

### Acceptance criteria and verification

| ID | Acceptance criterion | Required verification / evidence |
| --- | --- | --- |
| 1 | C implementation follows the approved mathematical flow and architecture sweep. | Review the implemented functions, parameter derivation, shared KV mapping and cache behavior against the design. |
| 2 | Native build and execution work. | Record compiler/CBLAS setup, build command and actual smoke-test run using valid deterministic input data; check output shapes, finite values and cache progression. |
| 3 | Interface is ready for the next task. | Document shared data layout, filenames/metadata and how to invoke the executable and obtain outputs/cache snapshots. |

Full cross-implementation numerical acceptance is deferred to ATTENTION-03; do not claim it here. Complete this task when its own criteria are met.

## 2. Progress Report

**Status:** Complete  
**Last updated:** 29 December 2026  
**Project-lead acceptance:** Accepted (29 December 2026)

### Implementation

All files are in `attention_implementation/`:

- `attention.c`: one `attention_forward()` for MQA/GQA/MHA and for prefill/decode; configuration block at the top; CBLAS calls confined to three wrappers (SGEMM for multi-token calls, SGEMV for a single token, SSCAL for scaling).
- `Makefile`, `setup_env.sh`, `requirements.txt`, `.gitignore`: build and project-local, root-free dependencies.
- `README.md`: build, usage and shared data contract.

Implementation choices within the approved scope:

- Unused cache capacity is filled with NaN at allocation, so an accidental read of an invalid position fails in `softmax()` rather than passing unnoticed.
- The causal mask uses absolute positions; from an empty cache this is exactly `j > i`.
- Scratch buffers, data loading and saving are outside `attention_forward()`.

### Verification

Environment: Ubuntu 24.04 (WSL2), GCC 13.3.0, OpenBLAS 0.3.26 (Ubuntu package, pthread build). Input was a temporary deterministic NumPy fixture kept outside the repository.

| Criterion | Evidence | Result |
| --- | --- | --- |
| 1 | Reviewed against plan Sections 1–4: derived dimensions, `g = h / group_size` sharing without K/V replication, one cache pair per configuration, full dense scores, operation order and residual. | Met |
| 2 | `make` completed with no warnings (`-Wall -Wextra -Wpedantic`). `./attention <data>` exited 0 for all 6 configurations × 6 phases. All 36 phases had the expected shapes and metadata, finite values, cache length 128→133, and earlier cache entries unchanged. An AddressSanitizer/UBSan build also ran the full sweep with exit 0. | Met |
| 3 | Data contract and invocation documented in `README.md`. An invalid KV-head count, a mismatched configuration and a truncated weight file each produced an error and exit 1. | Met |

`setup_env.sh` followed by `make` was also run successfully in an empty directory.

### Limitations and handover

- These checks do not establish numerical correctness; comparison against PyTorch belongs to ATTENTION-03.
- `setup_env.sh` targets Ubuntu 24.04 x86-64. Other systems need their own CBLAS through `BLAS_CFLAGS`/`BLAS_LIBS`.
- Next: ATTENTION-02, using the data contract in `README.md`.

### Project-lead review and closure (29 December 2026)

Accepted by the project lead on 29 Dec 2026 following the implementation review and independent numerical verification.

The reviewer inspected the C implementation against D1–D8, independently compiled it with OpenBLAS 0.3.24 and executed the full six-configuration sweep successfully. See ATTENTION-03 for independent numerical results. Native C port accepted; hardware integration is not included.
