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

<!-- Agent: replace this comment with the report when work begins. Keep Section 1 unchanged. Record:
- Status: Not started / In progress / Blocked / Complete
- Last updated:
- Implementation summary and files changed (paths)
- Verification: commands/tests, actual outcomes, evidence and acceptance criteria covered; identify failures or checks not run
- Remaining work, limitations and blockers
- Handover: next action and any relevant environment/setup notes
- Project-lead acceptance: Pending / Accepted (only record Accepted after explicit confirmation)
Update this section during handover and at task completion. Update ../PROGRESS.md as well. -->
