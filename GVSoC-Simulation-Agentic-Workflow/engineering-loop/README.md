# GSAW engineering loop — V1

**Status:** Stage 1 implemented; task/context contracts and package integration pending.

This package defines the LEARNING-mode engineering loop. It complements the separately installed [GVSoC development skill](../gvsoc-development-skill/).

## Current documents

| File | Purpose |
| --- | --- |
| [WORKFLOW.md](WORKFLOW.md) | Roles, task collaboration, flexible execution, and controlled harness evolution |
| [AUTONOMY.md](AUTONOMY.md) | Authority, instruction precedence, verification, Git safety, and escalation |

## Project workflow overrides

`WORKFLOW_OVERRIDES.md` is a project-local document, not a file shipped in this reusable package. Create it in the deployed project root during setup or when the first persistent workflow change is approved. Reference its location directly in the project's `AGENTS.md`.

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

Stage 2 will add the task template (including optional harness feedback) and context management contract. Stage 3 will add the project entry-point template and setup instructions, including mandatory discovery of active overrides. Installation and usage instructions will be completed during package integration.
