# Implementation Progress

This tracker covers the native attention software tasks. The broader research roadmap remains in [PLAN.md](PLAN.md). Update this file and each task's Section 2 during handover and completion, following [TASK/TASK.md](TASK/TASK.md).

**Source of truth:** [Attention implementation plan](attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md).

| Task | Objective | Status | Project-lead acceptance |
| --- | --- | --- | --- |
| [ATTENTION-01](TASK/ATTENTION-01.md) | Native C implementation | Complete | Pending |
| [ATTENTION-02](TASK/ATTENTION-02.md) | Independent PyTorch reference | Complete | Pending |
| [ATTENTION-03](TASK/ATTENTION-03.md) | Automated verification and full numerical validation | Complete | Pending |

**Execution order:** ATTENTION-01 → ATTENTION-02 → ATTENTION-03. Advance once the current task's implementation and evidence meet its own acceptance criteria; explicit researcher acceptance remains Pending until confirmed. Hardware/GVSoC work is outside these tasks.

**Latest result (29 Dec 2026):** all six KV-head configurations match the PyTorch reference: 36/36 outputs and 72/72 K/V cache comparisons within `rtol=1e-4`, `atol=1e-5`. Evidence is in [ATTENTION-03](TASK/ATTENTION-03.md); setup and rerun instructions are in the [software README](attention_implementation/README.md).

**Next action:** project-lead review of the three tasks.
