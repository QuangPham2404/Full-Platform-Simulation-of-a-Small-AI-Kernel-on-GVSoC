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

<!-- Agent: replace this comment with the report when work begins. Keep Section 1 unchanged. Record:
- Status: Not started / In progress / Blocked / Complete
- Last updated:
- Implementation summary and files changed (paths)
- Verification: commands/tests, actual outcomes, evidence and acceptance criteria covered; identify failures or checks not run
- Remaining work, limitations and blockers
- Handover: next action and any relevant environment/setup notes
- Project-lead acceptance: Pending / Accepted (only record Accepted after explicit confirmation)
Update this section during handover and at task completion. Update ../PROGRESS.md as well. -->
