# GSAW engineering loop — V1

**Status:** Stages 1–2 implemented and reorganized by layer; Stage 3 integration pending.

This package defines the LEARNING-mode engineering loop. It complements the separately installed [GVSoC development skill](../gvsoc-development-skill/). This README is human-facing, not required agent startup context.

## Package navigation

| File | Audience | Purpose |
| --- | --- | --- |
| [WORKFLOW.md](WORKFLOW.md) | Both layers | Shared roles, collaboration, and handoff contract |
| [strategy/STRATEGY.md](strategy/STRATEGY.md) | Strategy | Research, task generation, technical review, governance |
| [strategy/TASK_TEMPLATE.md](strategy/TASK_TEMPLATE.md) | Strategy | Authoring template for task specifications and reports |
| [strategy/CONTEXT_MANAGEMENT.md](strategy/CONTEXT_MANAGEMENT.md) | Strategy | Persistent context, map maintenance, and approved overrides |
| [engineering/AUTONOMY.md](engineering/AUTONOMY.md) | Engineering | Authority, verification, Git safety, and escalation |
| [engineering/CONTEXT_USAGE.md](engineering/CONTEXT_USAGE.md) | Engineering | Selective context retrieval and technical handoff |

Stage 3 will add `engineering/AGENTS_TEMPLATE.md` and `engineering/SETUP.md`. The Engineering Layer consumes the instantiated task, not the authoring template or Strategy Layer contracts. The Strategy Layer may inspect engineering guidance for review when relevant, but need not load it routinely.

## Project-local configuration

Default deployment layout (not mandatory):

```text
project/
├── AGENTS.md                    # Engineering entry point
├── README.md                    # Human-facing
└── workflow/
    ├── WORKFLOW_OVERRIDES.md     # Engineer-approved; Strategy-maintained
    ├── CONTEXT_MAP.md           # Strategy-maintained navigation
    └── engineering-loop/       # reusable package
        ├── README.md
        ├── WORKFLOW.md
        ├── strategy/
        │   ├── STRATEGY.md
        │   ├── TASK_TEMPLATE.md
        │   └── CONTEXT_MANAGEMENT.md
        └── engineering/
            ├── AUTONOMY.md
            └── CONTEXT_USAGE.md
```

Both project-local files are initialized outside the reusable package. Setup establishes their locations and a minimal initial map; the Strategy Layer owns subsequent map maintenance and knowledge consolidation. The project's `AGENTS.md` references their actual locations.

### Context map

`CONTEXT_MAP.md` is a concise index of existing specifications, decisions, tasks, source, experiments, evidence, and tools. Both layers consume it selectively; the Engineering Layer may discover unmapped resources freely and report gaps. The Strategy Layer maintains navigation and consolidates useful knowledge when meaningful changes occur. The map contains no governing instructions.

### Workflow overrides

`WORKFLOW_OVERRIDES.md` records active, explicitly Engineer-approved persistent deviations from base GSAW guidance, such as artifact placement and reporting conventions. It is not shipped in the reusable package.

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

Both layers load applicable overrides. The Strategy Layer records approved changes; temporary instructions belong in the relevant task. Replace or remove obsolete overrides with authorization and preserve Git history. Overrides do not grant new permissions implicitly.

## Harness evolution

Engineering produces technical deliverables, evidence, and optional harness feedback. Strategy reviews results, maintains persistent project context, and discusses proposals with the Engineer. Changes to governing instructions, shared harness components, or verification requirements require explicit Engineer approval.

## Remaining integration

Stage 3 will complete the Engineering Layer entry-point template, setup, and installation/usage instructions for both layers. Practical deployment and empirical evaluation remain pending.
