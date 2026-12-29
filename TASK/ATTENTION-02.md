# TASK — ATTENTION-02: Independent PyTorch reference

## 1. Implementation Instructions

**Task ID:** ATTENTION-02  
**Objective:** Implement the independent PyTorch reference for every agreed attention configuration and execution phase.  
**Prerequisites / dependencies:** ATTENTION-01 implementation complete and its data/interface contract documented; supported PyTorch environment.

### References

- [Approved implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md) — Sections 1–3, 5–8.
- [ATTENTION-01](ATTENTION-01.md), particularly its interface and progress report.
- `attention_implementation/attention.c` and the associated data/build documentation.

### Implementation requirements

- Produce `attention_implementation/attention_ref.py` using PyTorch's built-in linear and SDPA operations, following the agreed full-sequence recomputation strategy rather than reproducing the C caching logic or loops.
- Load the exact same serialized inputs and weights as C. Save corresponding per-phase reference outputs and freshly projected, unexpanded K/V tensors using the agreed interface.
- Keep the reference independently executable, readable and compatible with the entire sweep. Document any reference-backend compatibility choices permitted by the design.
- Do not derive reference values from the C outputs, change locked semantics or introduce a second manual attention implementation. No final verification script, GSAW or hardware work in this task.

### Acceptance criteria and verification

| ID | Acceptance criterion | Required verification / evidence |
| --- | --- | --- |
| 1 | Reference implements the approved independent mathematical path for all configurations. | Review use of PyTorch primitives, causal full-prefix recomputation, output selection and fresh K/V projection against Section 5. |
| 2 | Reference executes independently with shared data. | Record actual invocation, environment and smoke-test results, including output shapes, finite values and valid K/V lengths. |
| 3 | Artifacts are ready for automated verification. | Demonstrate that the reference output/cache artifacts match the documented data contract by configuration and phase. |

Full numerical comparison against C is ATTENTION-03's acceptance gate. Complete this task when its own criteria are met.

## 2. Progress Report

**Status:** Complete  
**Last updated:** 29 December 2026  
**Project-lead acceptance:** Accepted (29 December 2026)

### Implementation

- `attention_implementation/attention_ref.py`: projections with `F.linear(x, W.T)`, attention with `scaled_dot_product_attention` (`is_causal=True`, `dropout_p=0`, explicit scale), then output projection and residual.
- Each phase concatenates the original input embeddings seen so far and recomputes the full causal sublayer. Only the rows introduced in that phase are saved as Y, plus fresh, unexpanded K/V for the whole prefix. There is no KV cache and no use of C outputs.
- `attention_implementation/README.md`: reference usage.

**Backend choice:** CPU, with native `enable_gqa=True` whenever K/V heads are shared. The `repeat_interleave` fallback allowed by the design was not needed.

### Verification

Environment: Python 3.12.3, PyTorch 2.16.0+cpu, NumPy 2.5.5; same temporary fixture as ATTENTION-01.

| Criterion | Evidence | Result |
| --- | --- | --- |
| 1 | Reviewed against plan Section 5. On random tensors for 1, 2, 4, 8 and 16 KV heads, `enable_gqa=True` gave exactly the same result as `repeat_interleave` plus standard SDPA. | Met |
| 2 | `.venv/bin/python attention_ref.py <data>` exited 0 for the full sweep; the single-configuration mode also ran. A mismatched configuration gave an error and exit 1. | Met |
| 3 | The artifact checker used for the C outputs passed on all 36 phases: metadata, shapes, finite values and valid K/V length 128→133. | Met |

### Limitations and handover

- The reference is a numerical oracle only; its timing and memory use are not meaningful for hardware comparison.
- Numerical comparison against C belongs to ATTENTION-03, which is next.

### Project-lead review and closure (29 December 2026)

Accepted by the project lead on 29 Dec 2026 following the implementation review and independent numerical verification.

The reviewer inspected the independent PyTorch full-sequence reference and its data contract; the reported PyTorch run passed. The reviewer did not rerun PyTorch locally (not installed), but independently verified C against an FP64 NumPy reference; see ATTENTION-03. Reference accepted.
