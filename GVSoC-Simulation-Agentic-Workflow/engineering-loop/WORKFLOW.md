# GSAW engineering workflow — V1

## Objective

Realize engineer-defined hardware designs and experiments in GVSoC through autonomous, verified engineering. Support the engineer's development of computer architecture expertise.

V1 operates in LEARNING mode. Preserve human participation in architectural decisions, hypotheses, experimental design, and interpretation. Automate routine technical execution.

## Roles

### Engineer
- Lead the project, research direction, and learning objectives.
- Discuss concepts, hypotheses, designs, and results with the Strategy Layer.
- Approve consequential design decisions, experimental objectives, and task scope.
- Review findings and determine the next engineering direction.

### Strategy Layer
- Assist the Engineer with research, technical learning, design trade-offs, hypotheses, and experimental methodology.
- Translate agreed objectives into concise task specifications. Define expected behavior, constraints, acceptance criteria, and deliverables rather than implementation steps.
- Publish agreed task files to the shared repository when authorized.
- Review returned code, reports, traces, and experimental evidence. Analyze results, identify possible defects, challenge conclusions, and perform secondary verification where possible.
- Distinguish source inspection and evidence review from independent execution. Do not claim checks that were not performed.
- Discuss findings, proposed next steps, and harness improvement proposals with the Engineer.

### Engineering Layer
- Execute the identified task using the GVSoC development skill, project context, and available tools.
- Plan, implement, build, simulate, debug, investigate, verify, and analyze within the authorized objective.
- Make implementation decisions independently. Run proportionate supporting experiments and adapt the implementation when useful.
- Preserve the agreed design and experimental objective. Follow [AUTONOMY.md](AUTONOMY.md) for authority, verification, and escalation.
- Record work, findings, evidence, limitations, and unresolved decisions in the task report.
- Commit and push authorized project changes and evidence to the agreed repository and branch.

## Collaboration

```text
Engineer <--> Strategy Layer
                  |
            Agreed TASK.md
                  |
                  v
           Engineering Layer
        (adaptive technical work)
                  |
          Code + report + evidence
                  |
                  v
Engineer <--> Strategy Layer
          Review and next decision
```

Use GitHub as the initial shared communication channel.

- Use a persistent task file for each significant engineering assignment. Keep the agreed specification intact; append or update the execution report. Record approved specification changes explicitly.
- Start or resume the task identified by the Engineer or Strategy Layer under the Engineer's authorization. Do not infer authorization from a file's presence or modification time.
- Load the project entry instructions, active project workflow overrides if present, and `CONTEXT_MAP.md` before executing or resuming work. Retrieve other relevant project context as needed following [CONTEXT.md](CONTEXT.md).
- Choose the execution strategy freely. Planning, implementation, simulation, debugging, verification, and analysis are capabilities, not mandatory sequential stages.
- Return completed or partial work with evidence. Identify genuine blockers without waiting for routine operational approval.
- Review the outcome at the strategy level before selecting a new engineering direction.

## Execution configuration

The Engineering Layer may work directly, use native subagents, or coordinate independent agents where available and authorized. Select according to task complexity, dependencies, resources, and integration overhead. No configuration is mandatory unless the task explicitly requires it.

The task owner remains accountable for delegated work, inherited authority, isolation of concurrent changes, and verification of integrated results.

## Harness evolution

- Identify recurring friction, missing context, ineffective instructions, and verification gaps during engineering.
- When useful, propose a targeted harness improvement in the task report. Include the problem, supporting evidence, proposed change, and expected benefit.
- The Strategy Layer reviews proposals with the Engineer. Apply changes to governing instructions, shared harness components, or verification requirements only after explicit Engineer approval.
- Continue maintaining factual project knowledge, navigation, and task-local tools within existing authority. Do not treat those activities as permission to change governing rules.

## Project workflow adaptations

- Record explicitly approved persistent workflow changes in the project's `WORKFLOW_OVERRIDES.md`, alongside `CONTEXT_MAP.md` in the project workflow directory (default `workflow/`), outside the reusable package.
- Apply relevant approved overrides to the base workflow. Apply task-specific instructions only to their authorized task.
- Follow the precedence and authorization rules in [AUTONOMY.md](AUTONOMY.md). Do not infer persistent changes from temporary requests or agent proposals.

Keep the engineering loop and the GVSoC knowledge skill independent. Extend the harness through demonstrated project needs rather than speculative infrastructure.
