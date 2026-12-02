# GSAW engineering loop — V1

**Status:** Stages 1–2 implemented; package integration pending.

This package defines the LEARNING-mode engineering loop. It complements the separately installed [GVSoC development skill](../gvsoc-development-skill/).

## Current documents

| File | Purpose |
| --- | --- |
| [WORKFLOW.md](WORKFLOW.md) | Roles, task collaboration, flexible execution, and controlled harness evolution |
| [AUTONOMY.md](AUTONOMY.md) | Authority, instruction precedence, verification, Git safety, and escalation |
| [TASK_TEMPLATE.md](TASK_TEMPLATE.md) | Task specification and engineering report |
| [CONTEXT.md](CONTEXT.md) | Context map, progressive retrieval, and maintenance |

## Project-local workflow configuration

The following is the default deployed layout, not a mandatory project structure:

```text
project/
├── AGENTS.md
├── README.md
└── workflow/
    ├── WORKFLOW_OVERRIDES.md
    ├── CONTEXT_MAP.md
    └── engineering-loop/  # reusable package
```

Both configuration files are initialized in the project, outside the reusable package. `AGENTS.md` references their actual locations. The README is human-facing and is not required agent startup reading.

### Project context map

`CONTEXT_MAP.md` is a concise project-specific index of existing specifications, decisions, tasks, source code, experiments, evidence, and tools. The agent loads the map at startup, retrieves relevant resources selectively, and maintains factual navigation as the project evolves. It does not contain governing instructions. See [CONTEXT.md](CONTEXT.md) for the contract.

### Project workflow overrides

`WORKFLOW_OVERRIDES.md` is a project-local document, not a file shipped in this reusable package. Initialize it alongside `CONTEXT_MAP.md` during setup, using the project's configured workflow directory (default `workflow/`). Reference its location directly in the project's `AGENTS.md`.

Use it to record active, explicitly Engineer-approved deviations from base GSAW guidance, such as artifact placement, repository conventions, and reporting formats. Do not copy the entire base workflow into this file.

Example:

```markdown
# Project Workflow Overrides

## Active overrides

### OVR-001 — Simulation artifact storage

- Scope: All simulation tasks.
- Instruction: Store simulation artifacts under experiments/artifacts/.
- Overrides: Default artifact placement guidance.
- Approved: YYYY-MM-DD, Engineer.
```

Read the overrides when starting or resuming engineering work. Apply them according to the instruction precedence in [AUTONOMY.md](AUTONOMY.md). Keep temporary instructions in the relevant task. Replace or remove obsolete overrides with Engineer approval; use Git history for traceability. Overrides cannot grant new permissions without explicit authorization.

## Harness evolution

The Engineering Layer may propose improvements in its task report. The Strategy Layer and Engineer review them before any change to governing instructions becomes active. Routine factual context maintenance and task-local tooling remain autonomous within scope.

## Remaining integration

Stage 3 will add the project entry-point template and setup instructions, including initialization and mandatory discovery of the context map and active overrides. Installation and usage instructions will be completed during package integration.
