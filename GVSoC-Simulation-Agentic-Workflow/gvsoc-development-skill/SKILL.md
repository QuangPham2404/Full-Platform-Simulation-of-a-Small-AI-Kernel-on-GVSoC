---
name: gvsoc-development-skill
description: Ground GVSoC simulation and model development in authoritative, version-relevant evidence. Use when answering GVSoC-specific questions or designing, implementing, configuring, debugging, or analyzing GVSoC systems, models, interfaces, timing, traces, power, ISS extensions, or simulator operation.
---

# GVSoC development

## Objective

Provide accurate, version-aware GVSoC engineering assistance grounded in authoritative sources and relevant project evidence.

## Core requirements

- Verify GVSoC-specific APIs, signatures, configuration fields, commands and semantics when they materially affect correctness.
- Do not invent framework behavior or present unverified assumptions as established facts.
- Distinguish framework requirements, generic programming rules and project-specific architectural decisions.
- Account for version differences, local patches and configuration when relevant.
- Identify material uncertainty, conflicting evidence and verification limitations. Never claim to have inspected sources or run tests that were not inspected or run.

## Investigation guidance

- Prefer the active local GVSoC checkout and relevant project files for version-sensitive questions. Identify the actual dependency revision or installation when necessary.
- Discover available sources using the workspace, build configuration, environment and repository metadata as appropriate. Use accessible official sources when local sources are unavailable; obtain additional access only where authorized. Ask the user for missing access when it materially blocks progress.
- Use the source catalogue to select and combine relevant evidence. Choose investigation order, tools and depth according to the task; no mandatory source sequence or exhaustive search is required.
- Distinguish actual simulator behavior (active implementation and observations) from intended behavior (specifications, official documentation and relevant tests). Investigate meaningful discrepancies rather than assuming either is universally correct.
- Use tutorials and existing models as implementation references, checking their applicability to the active version and design.
- Support material conclusions with relevant source locations, symbols, documentation or observed evidence, as appropriate to the task.
- When proposing or diagnosing model behavior, distinguish functional correctness from simulated architectural properties such as timing, concurrency and power. Use appropriate validation evidence when available.

Apply normal engineering reasoning to aspects that do not depend on GVSoC. Adapt the investigation to the user's objective and scope; this skill does not prescribe an engineering workflow or mandate code changes, simulations or reports for informational questions.

## Resources

- [Source catalogue](references/SOURCES.md): authoritative repositories, documentation, tutorials, implementation references, academic background and evidence roles. Consult selectively when locating or evaluating GVSoC-specific evidence.
