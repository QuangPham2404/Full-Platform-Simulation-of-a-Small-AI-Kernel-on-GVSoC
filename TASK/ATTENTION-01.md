# TASK — ATTENTION-01: Native C implementation

## 1. Implementation Instructions

**Task ID:** ATTENTION-01  
**Objective:** Implement the native C attention sublayer for the complete KV-head sweep.  
**Prerequisites / dependencies:** Approved attention design; a host compiler and compatible CBLAS library.

### References

- [Approved implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md) — Sections 1–4, 6–8.
- [Project roadmap](../PLAN.md).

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

<!-- Agent: replace this comment with the report when work begins. Keep Section 1 unchanged. Record:
- Status: Not started / In progress / Blocked / Complete
- Last updated:
- Implementation summary and files changed (paths)
- Verification: commands/tests, actual outcomes, evidence and acceptance criteria covered; identify failures or checks not run
- Remaining work, limitations and blockers
- Handover: next action and any relevant environment/setup notes
- Project-lead acceptance: Pending / Accepted (only record Accepted after explicit confirmation)
Update this section during handover and at task completion. Update ../PROGRESS.md as well. -->
