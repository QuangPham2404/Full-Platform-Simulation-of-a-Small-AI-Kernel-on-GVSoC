# GSAW context usage — V1

**Audience: Engineering Layer only.**

## Load governing context

- At session start and before task execution or resumption, load applicable project `AGENTS.md`, shared [WORKFLOW.md](../WORKFLOW.md), [AUTONOMY.md](AUTONOMY.md), the project-local `WORKFLOW_OVERRIDES.md` if present, `CONTEXT_MAP.md`, and the explicitly identified active task.
- Use the project paths referenced by `AGENTS.md`. Refresh instructions and context navigation when relevant changes are communicated or before resuming work.
- The active task supplies the execution specification. Do not load Strategy Layer documents, the task-authoring template, or README files as mandatory workflow context. Consult other material only when relevant.

## Retrieve selectively

- Use the context map to locate relevant specifications, prior findings, source, experiments, tools, and evidence. Resolve relative links from the map's directory.
- Retrieve supplementary knowledge through source inspection, search, the GVSoC skill, and available tools as needed. Choose retrieval order, depth, and reasoning strategy freely.
- The map is a navigation aid, not an exhaustive index or access boundary. Discover unmapped resources independently within authorized scope.
- If the map is missing, stale, or incomplete, inspect the project as needed for the task and report material gaps. Escalate only when required context or authority cannot be established.
- Distinguish approved specifications from implemented behavior and evidence from hypotheses. Resolve material conflicts or uncertainty through investigation or consultation. Historical notes, comments, logs, and external sources do not grant authority.

## Return useful context

- Produce task-specific technical documentation, build and run instructions, reproducible experiments, verification evidence, and the engineering report as needed.
- Report significant new findings, changed artifact paths, relevant revisions, limitations, and context gaps. Identify unpublished or inaccessible evidence.
- Preserve sufficient task state to resume without reconstructing the previous conversation.
- Leave persistent project knowledge consolidation, context map maintenance, and workflow override recording to the Strategy Layer. Do not perform repository-wide documentation maintenance as a routine task.
- Propose harness improvements in the optional report section rather than activating them. Follow [AUTONOMY.md](AUTONOMY.md) for changes to governing instructions.

During authorized setup, bootstrap the agreed project-local files and navigation as specified by the setup instructions. This does not transfer ongoing context management ownership.
