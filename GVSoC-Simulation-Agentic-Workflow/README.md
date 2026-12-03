# GVSoC Simulation Agentic Workflow (GSAW)

**Status: GSAW V1 implemented; core end-to-end proof of concept successful. Moving into GVSoC learning projects.**

GSAW is a proposed researcher-operated workflow for developing and running GVSoC simulations with AI coding agents. It aims to reduce time spent locating framework-specific APIs, implementing models, and debugging simulation code, while leaving architecture decisions and interpretation of results with the engineer.

The idea arose during the GVSoC tutorial and dot-product accelerator milestones of the URECA project *Full-Platform Simulation of a Small AI Kernel on GVSoC*. GSAW is proposed as a complementary workstream alongside the original SoC, AI-kernel, and roofline-analysis work.

## Progress

### GSAW V1 — Completed (December 2026)

The first proof of concept is complete. Both the GVSoC development skill and the engineering loop are implemented and have been exercised together successfully in a simple matrix-vector multiplication validation project.

- The GVSoC development skill was initially validated independently on the vector dot-product accelerator.
- The integrated engineering loop successfully supported two consecutive tasks: implementing a 4 × 4 matrix-vector multiplication accelerator and extending it to 16 × 16.
- The Strategy and Engineering Layers understood their respective responsibilities, and both initial implementation and incremental development worked as intended.
- The Engineering Layer independently introduced an additional edge-case test beyond the explicit task specification, strengthening correctness verification and demonstrating useful autonomy within scope.
- The Strategy Layer reviewed the returned implementation and evidence.

The core end-to-end engineering loop PoC is considered successful. This establishes initial feasibility, rather than general reliability across complex projects. Persistent context consolidation and context-map maintenance remain to be exercised; the workflow override mechanism was not tested because no persistent workflow change was needed for this simple project.

### Next steps

Shift the primary focus to learning GVSoC, computer architecture, and hardware–software co-design. Use GSAW V1 in real learning projects and progressively refine the skill and engineering loop in response to observed engineering needs, context-management issues, and verification gaps. Avoid further speculative harness development before practical experience justifies it.

## Documents

| File | Purpose |
| --- | --- |
| [TWO_WORKSTREAMS.md](TWO_WORKSTREAMS.md) | Motivation and proposed split of the URECA project into GSAW and the original SoC study |
| [GSAW_INITIAL_IDEA.md](GSAW_INITIAL_IDEA.md) | First-version architecture, workflow, proof of concept, and possible extensions |
| [MOCKUP_SKILLS.md](MOCKUP_SKILLS.md) | Historical draft of the GVSoC-specific knowledge guidance |
| [gvsoc-development-skill/](gvsoc-development-skill/) | Installable GVSoC development skill package |
| [engineering-loop/](engineering-loop/) | GSAW V1 engineering workflow package, installation, and usage |

The immediate proposal is deliberately modest: start with GVSoC-specific knowledge guidance and an engineer-to-agent implementation/simulation loop. More advanced features such as MCP, RAG, and extended agent orchestration can be evaluated later if useful.

## GVSoC development skill — V1

The [GVSoC development skill](gvsoc-development-skill/) is the first implemented component of GSAW. It augments a coding agent with GVSoC-specific knowledge and source-grounding guidance so it can implement, build, simulate, debug, and verify engineer-defined designs. Architectural decisions and experimental objectives remain with the engineer.

The package contains:

- [SKILL.md](gvsoc-development-skill/SKILL.md): core agent instructions.
- [references/SOURCES.md](gvsoc-development-skill/references/SOURCES.md): authoritative GVSoC repositories, documentation, tutorials, and implementation references, consulted as needed.

### Installation (Codex CLI)

Prerequisites: Codex CLI, Node.js/npm (for the download command), and a working GVSoC development environment for simulation tasks.

Install the package in the user-level Codex skills directory (the example uses the `~/.codex/skills` location used in our test; use your Codex installation's configured skill directory if different):

```bash
mkdir -p ~/.codex/skills
cd ~/.codex/skills
npx degit QuangPham2404/Full-Platform-Simulation-of-a-Small-AI-Kernel-on-GVSoC/GVSoC-Simulation-Agentic-Workflow/gvsoc-development-skill#main gvsoc-development-skill
```

This copies the skill package without Git history. Alternatively, if you already have a local clone of this repository, copy the entire `GVSoC-Simulation-Agentic-Workflow/gvsoc-development-skill` directory into your agent's skills directory.

Verify the installed structure:

```text
gvsoc-development-skill/
├── SKILL.md
└── references/
    └── SOURCES.md
```

To update an existing installation, repeat the download command with `--force` after backing up any local modifications.

### Usage

Open a new Codex session from your GVSoC project workspace. Explicitly invoke the skill with `$gvsoc-development-skill`, or select it through the agent's skill picker if available.

Example prompt:

```text
$gvsoc-development-skill

Implement a memory-mapped vector dot-product accelerator in GVSoC.

Use a 16-element unsigned 32-bit vector pair and a 50 MHz accelerator
clock. Execute one multiply-accumulate operation per clock cycle.
Expose MMIO registers for inputs, start, status, and result.

Write the necessary model, system configuration, and test application.
Build and run the simulation. Verify the numerical result, accumulator
progression, state transitions, and timing using actual traces and VCD
waveforms. Report the results, supporting evidence, and any limitations.
```

Provide the design specifications, expected behavior, and acceptance criteria. Let the agent choose suitable GVSoC implementation mechanisms and consult relevant local or online sources. Supply the GVSoC installation path if the agent cannot discover it.

The skill can also be used independently for GVSoC implementation questions or debugging. For other Agent Skills-compatible coding agents, install the complete package in their supported skills directory and follow their activation convention. The initial practical test used Codex; other agents have not yet been validated.

### Initial validation

The [dot-product accelerator SkillTest](../Simple-Vector-Dot-Product-Accelerator-SkillTest/) demonstrates the skill on an independently developed implementation of a heterogeneous RISC-V SoC. The committed [verification report](../Simple-Vector-Dot-Product-Accelerator-SkillTest/REPORT.md) documents successful functional tests, 115 MMIO transactions, 48 accelerator MAC steps, 51 CPU MAC writebacks, and component-level power accounting. The hierarchy-root power reconciliation remains unresolved.

This establishes initial feasibility, not a controlled measurement of the skill's effectiveness. Further refinement will be driven by practical deployment on more complex GVSoC projects. The [engineering loop](engineering-loop/) is a separate GSAW component that has since been implemented and exercised together with the skill in the V1 proof of concept described above.
