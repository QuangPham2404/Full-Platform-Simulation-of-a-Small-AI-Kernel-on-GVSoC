# URECA — Project Plan

**Current period:** 14 December 2026 – 11 January 2027  
**Priority:** Track B — attention workload simulation and analysis. Track A (GSAW) supports Track B and is improved through actual usage.  
**Target:** Complete the entire MHA research cycle, from mathematical understanding and C porting to validated GVSoC execution and analytical performance characterization, by 11 January 2027.

The purpose is not just to obtain simulation results, but to develop the technical knowledge and engineering judgment required for hardware–software co-design. MHA will establish a reusable baseline for GQA and MQA.

## 1. Overall research roadmap

| Phase | Focus | Main activities | Exit milestone | Status |
| --- | --- | --- | --- | --- |
| **I — MHA baseline** (14 Dec–11 Jan) | Establish the complete research methodology | Understand attention; define workloads; port and verify MHA; select an existing open-source GVSoC platform after PULP Open and Snitch case studies; integrate, profile and analyze. | Validated MHA baseline and reproducible analysis methodology. | ◐ |
| **II — GQA and MQA** (after Phase I) | Extend the baseline | Reuse the parameterizable attention implementation and SoC; validate and characterize GQA and MQA individually. | Comparable numerical and performance results for all three mechanisms. | ☐ |
| **III — Comparative analysis** (after Phase II) | Explain architectural trade-offs | Compare operation counts, memory footprint and traffic, latency, throughput, arithmetic intensity and roofline efficiency; explain bottlenecks and implications of KV-head sharing. | Complete comparative research report. | ☐ |

Phase II and III dates will be determined after the Phase I review. Do not begin implementing GQA or MQA during Phase I unless the MHA baseline is complete.

> **Progress note (29 Dec 2026):** The native software implementation and numerical validation will now cover MHA, GQA and MQA together, through one parameterized attention block, before moving to hardware. This is an exception to the original sequencing rule above, not a change to the three-phase research roadmap. The MHA hardware baseline and subsequent comparative characterization remain distinct milestones.

## 2. Phase I — Weekly roadmap

Use this table as the main progress tracker. Complete tasks in dependency order, work in parallel where appropriate, and review the exit milestone at the end of each week.

**Status:** ☐ Not started · ◐ In progress · ☑ Complete · ⚠ Blocked.

| Period | Focus | Main activities | Exit milestone | Status |
| --- | --- | --- | --- | --- |
| **Week 1 — 14–20 Dec** | Software learning and workload design | Attention mathematics, inference, computational and memory characteristics; define preliminary MHA workload; begin reference and C implementation. | **M1:** Workload understood and specified; initial implementation underway. | ◐ |
| **Week 2 — 21–27 Dec** | Hardware learning, SoC design and porting | Study computer architecture through PULP Open (Mr. Wolf) and Snitch case studies; compare designs, select a baseline, and finalize workload and mapping; complete C verification; validate simulator and begin integration. | **M2:** Validated C MHA and functioning, documented SoC with profiling feasibility established. | ◐ |
| **Week 3 — 28 Dec–3 Jan** | End-to-end integration and profiling | Run MHA on GVSoC; verify correctness and measurement boundaries; establish roofline ceilings; conduct pilot experiments and finalize the experiment matrix. | **M3:** Verified end-to-end MHA execution and trusted experimental methodology. | ☐ |
| **Week 4 — 4–10 Jan** | Experimentation, analysis and reporting | Execute workload sweeps; calculate analytical bounds; compare simulated results, explain bottlenecks and document findings. | **M4:** Complete baseline MHA characterization and reproducible report. | ☐ |
| **11 Jan 2027** | Phase I review | Check evidence, consolidate limitations and decide the GQA/MQA extension plan. | **M5:** Phase I reviewed and next phase ready to plan. | ☐ |

**Planning rule:** The weekly milestones are fixed targets, not rigid daily deadlines. Refine implementation tasks after the relevant technical decisions are made; do not prematurely fix the SoC, precision or tensor dimensions. Preserve time in Weeks 3–4 for unexpected integration or measurement issues.

> **Scheduling note (29 Dec 2026):** Week numbers, dates and intermediate milestones are retained as a roadmap for task dependencies, not binding weekly deadlines. Timing is flexible across the four weeks; the objective is to complete the Week 1–4 objectives by the end of Week 4, with the 11 Jan review retained.

## 3. Week 1 — Software learning and workload design

**14–20 December 2026**

**Objective:** Understand attention from a mathematical and computer architecture perspective, then define a concrete workload that the native software implementation agent can implement and verify through the TASK workflow.

### Stage 1 — Targeted learning

The intuitive neural-network, Transformer and attention foundations from 3Blue1Brown have already been completed. Move directly to the mathematics, tensor operations and computational implications.

| ID | Task | What to learn / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W1.1 | LLM and attention intuition | Completed 3Blue1Brown neural network, Transformer and attention material. | Intuitive understanding of embeddings, linear layers and self-attention. | Researcher | ☑ |
| W1.2 | MHA mathematics | Derive Q, K and V projections, head splitting, scaled dot-product attention, masking, softmax, weighted sum, head concatenation and output projection. Work through a small numerical example. | Explain the complete MHA computation and tensor shapes without relying on code. | Researcher | ☑ |
| W1.3 | GQA and MQA | Study KV-head sharing, query-to-KV head mapping, projection dimensions and parameter counts. Understand how these differ from MHA. | Understand all three mechanisms sufficiently to design a shared implementation. | Researcher | ☑ |
| W1.4 | Inference and KV cache | Understand causal prefill versus single-token decoding, cache creation, append, reads and reuse; distinguish current-token projections from cached K/V. | Explain the decoding data path and why KV sharing matters. | Researcher | ☑ |
| W1.5 | Computational characteristics | Derive operation counts, GEMM versus GEMV, tensor footprints, intermediate storage, data dependencies and parallelism; distinguish theoretical bytes from actual traffic. | A mathematical/computational breakdown of the MHA module. | Researcher | ◐ |
| W1.6 | Reference workload | Inspect MobileLLM paper, model configuration and attention implementation. Identify representative dimensions, architectural choices and any operations (e.g. RoPE) relevant to the workload boundary. | Justified reference dimensions and awareness of differences from the isolated baseline. | Researcher | ◐ |

**Learning progress (29 Dec 2026):** MHA, GQA, MQA, prefill/decode, KV-cache behavior, and the main attention operations (matrix multiplication, stable softmax, scaling/masking, tensor layout and head mapping) have been studied. W1.2–W1.4 are complete at the conceptual level; small numerical cases will be exercised during verification. W1.5 remains in progress pending quantitative operation/byte counts and the detailed computational breakdown. W1.6 has covered MobileLLM Figure 5 and Tables 9/13: final models use a head dimension of 64, and the paper studies head counts of 8, 16 and 32. Source-implementation inspection remains open; positional-operation decisions are now locked (no positional encoding or RoPE in the isolated workload).

For each operation, answer five questions: **Mathematics** — what equation? **Dimensions** — what tensor shapes? **Computation** — how many operations? **Memory** — what data is stored, accessed or transferred? **Parallelism** — what can execute independently?

### Stage 2 — Workload design and initial implementation

| ID | Task | What to decide / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W1.7 | Define workload boundary | Specify batch-1 prefill and incremental decoding, Q/K/V and output projections, cache update, masking, residual addition and exclusions (positional encoding, normalization, MLP). | Locked attention-module contract and computational graph. | Researcher | ☑ |
| W1.8 | Define parameterization | Specify query-head count, KV-head count, head dimension, model dimension, context length, precision candidates, tensor layouts and interfaces. Set small validation dimensions and candidate representative dimensions. | Shared design covering MHA, GQA and MQA through one KV-head parameter. | Researcher | ☑ |
| W1.9 | Define correctness | Agree deterministic test inputs, independent reference outputs, numerical tolerances, shape/head-mapping checks and cache-update checks. | Explicit verification criteria before accepting generated code. | Researcher + implementation agent | ☑ |
| W1.10 | Prepare reference and C routines | Delegate independent host reference and foundational C routines for projections, score computation, stable softmax and weighted sum; test each component. | Reproducible reference cases and tested routines. | Implementation agent | ☑ |
| W1.11 | Review design and progress | Review loop structure, data layout, reuse and numerical choices. Identify hardware-dependent decisions and prepare next tasks through the existing GSAW workflow. | **M1 — Workload specification and initial porting progress.** | Researcher | ◐ |

**Current porting design (29 Dec 2026):**

- Implement one native C attention block first, then construct the equivalent independent PyTorch reference. MHA, GQA and MQA are configurations of the same implementation, not separate code paths or separately maintained kernels.
- Define fixed workload parameters as C constants; `n_KV_head` is the only swept architectural parameter. Derive the KV projection width and group size from it. Use `kv_head = query_head / (n_Q_head / n_KV_head)` and share K/V directly; do not materialize repeated K/V heads in the C implementation.
- Include Q/K/V projections, head layout, scaled dot-product attention with causal masking, numerically stable softmax, weighted value aggregation, output projection, residual addition and persistent KV-cache append/retrieval. Exclude positional encoding (including RoPE), normalization and MLP. The layout and interface are locked in the [implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md).
- Use deterministic synthetic inputs and weights, identical between C and PyTorch for each configuration, with the same input embeddings and Q/O weights across configurations. Generate the 128-token prefill input and all five single-token decode inputs beforehand; no tokenizer, autoregressive token selection or full language model is needed.
- Use PyTorch built-in linear projections and `torch.nn.functional.scaled_dot_product_attention` as the core reference, with GQA enabled where supported (or explicit KV-head expansion in the reference only). Independently recompute the full causal sequence at each phase rather than maintaining a persistent PyTorch cache; disable dropout.
- Validate each configuration against its own PyTorch reference, not against another attention configuration. Compare the block output at prefill and decode0–decode4 (36 comparisons across six configurations), and check cache contents, shape/head mapping and append behavior. The accepted run passed all output and cache comparisons at `rtol=1e-4`, `atol=1e-5`; further investigative cases are optional.

**Week 1 deliverables:** Mathematical/computational notes; preliminary workload specification and computational graph; reference test cases; initial tested C routines. The native workload dimensions and precision are locked; their hardware feasibility and mapping remain to be evaluated in Week 2.

## 4. Week 2 — Hardware learning, SoC selection and C porting

**21–27 December 2026**

**Objective:** Build relevant computer engineering and PULP hardware knowledge through two concrete SoC case studies, compare their architecture and design rationale, and select a defensible baseline for the attention workload. Finalize the hardware mapping and establish a working simulation platform after native numerical validation.

### Stage 1 — Hardware learning and technical design

| ID | Task | What to learn / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W2.1 | Targeted computer engineering and PULP foundations | Establish a top-down architectural map using the [SoC learning resources](SOC_LEARNING_RESOURCES.md). Learn or review the relevant RISC-V ISA, core pipeline, FPU, registers, memory hierarchy (cache vs. scratchpad/TCDM, L2 and external memory), interconnects, arbitration, DMA, synchronization and parallelism in context rather than as isolated exhaustive topics. | Explain the fundamental compute, control, memory and communication subsystems and how they interact during attention execution. | Researcher | ☐ |
| W2.2 | Primary case study — Mr. Wolf / PULP Open | Read the Mr. Wolf paper and architecture slides; understand design motivation, fabric controller, cluster, shared FPUs, memory hierarchy, DMA and synchronization. Trace the existing `pulp-open` and relevant `pulp-open-ddr` GVSoC models against the published architecture; record differences between the chip and simulator. Revisit GVSoC modeling concepts; optionally run small learning experiments or implement isolated components and cross-check against existing models. | Annotated architecture diagram, component-level understanding, design rationale and documented virtual-platform configuration. | Researcher | ☐ |
| W2.3 | Comparative case study — Snitch | Read the Snitch paper and official cluster documentation; use W2.2 as the foundation, focusing on differences in core/FPU organization, SSR/FREP, memory banking, interconnect, DMA and compute utilization. Inspect the existing Snitch GVSoC platform and cluster implementations, including the FP32 target if available locally; optionally run small learning experiments. Distinguish published hardware from simulated configuration. | Annotated Snitch architecture diagram and explanation of core design decisions, their implications and simulator representation. | Researcher | ☐ |
| W2.4 | Comparative analysis and baseline selection | Compare the two designs using the same criteria: design goals, compute/control organization, FP32 arithmetic and FPU throughput, parallelism, memory capacity and bandwidth, data movement, synchronization, workload suitability, toolchain/BLAS/runtime, timing fidelity and profiling feasibility. Select an existing runnable GVSoC target from the PULP Open (Mr. Wolf-related) or Snitch family; exceptionally consider another existing open-source GVSoC implementation only if justified by feasibility or scientific requirements. Record revision/configuration, clocks, compute resources, memory/interconnect and rationale; flag assumptions for W2.8–W2.9 verification. | Comparative architectural analysis, justified baseline selection and actual simulated SoC specification/block diagram. | Researcher + GSAW | ☐ |
| W2.5 | Finalize workload and mapping | Check the locked FP32 workload and dimensions against the selected platform's memory capacity; map weights, KV cache, activations and intermediate tensors, and decide loop ordering, layout, memory placement and core count. Establish a transparent single-core baseline; evaluate DMA and multicore options without requiring optimization. Propose any necessary workload or mapping changes for researcher approval. | Approved workload specification and software-to-hardware mapping. | Researcher | ☐ |

**W2.1 foundation study note (31 Dec 2026):** Before the Mr. Wolf case study, use the 2016 PULP paper as the primary learning backbone. The detailed two-day curriculum, reading sequence and exit checks are in [PULP_FOUNDATION_LEARNING_PLAN.md](PULP_FOUNDATION_LEARNING_PLAN.md); paper references are in [SOC_LEARNING_RESOURCES.md](SOC_LEARNING_RESOURCES.md). This supplements W2.1 without changing the roadmap, milestones or task status.

**Case-study approach (30 Dec 2026):** Study each architecture top-down: published design and motivation → system block diagram → relevant component concepts → corresponding GVSoC implementation → optional small, isolated learning experiments. Make PULP Open the deeper foundational case study and make Snitch comparative rather than repeating the same fundamentals. The two case studies are for hardware understanding and platform selection, not a requirement to run the full attention benchmark on both. See [SOC_LEARNING_RESOURCES.md](SOC_LEARNING_RESOURCES.md) for papers, source directories and supplementary material.

### Stage 2 — Implementation and platform verification

| ID | Task | What to do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W2.6 | Complete native attention port | Assemble shared routines into a configurable C attention module covering MHA, GQA and MQA; include KV-cache behavior and all agreed operations. | Complete native C implementation. | Implementation agent | ☑ |
| W2.7 | Verify native implementation | Compare C outputs and valid caches against the independent reference across the locked KV-head sweep and all six phases. Review evidence and deviations. | Numerically validated MHA, GQA and MQA with reproducible tests. | Implementation agent + Researcher | ☑ |
| W2.8 | Configure and smoke-test SoC | Reuse the selected existing GVSoC design; set up toolchain/build/run instructions; run a small arithmetic and memory-access test workload. | Working GVSoC execution and documented configuration. | GSAW | ☐ |
| W2.9 | Investigate profiling early | Check cycle measurement, memory traffic counters/traces, timing model assumptions and availability of compute/bandwidth microbenchmarks. Identify a defensible measurement boundary and any limitations. | Evidence that the proposed metrics are obtainable, or a documented alternative. | GSAW + Researcher | ☐ |
| W2.10 | Begin end-to-end integration | Cross-compile the small validated MHA case, integrate with the platform runtime and attempt the first run. Review blockers and prepare Week 3. | **M2 — Verified native MHA and working SoC; integration attempted.** | GSAW + Researcher | ☐ |

**Porting note:** W1.10 and W2.6–W2.7 should be completed together as a unified native implementation and verification effort for the entire KV-head sweep, before focusing on the hardware. **Completed and accepted (29 Dec 2026).** The unified C implementation, independent PyTorch reference and verification driver meet the locked [implementation plan](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md). All 36 output and 72 cache comparisons passed against PyTorch as reported by the agent, and all 108 comparisons passed independently against an FP64 NumPy reference. The project lead accepted ATTENTION-01–03. See the task acceptance record below and the [verification report](../TASK/ATTENTION-03.md). W2.1–W2.5 and W2.8–W2.10 remain open; no hardware execution or profiling has been completed.

### Native software task acceptance record

| Task | Objective | Status | Project-lead acceptance |
| --- | --- | --- | --- |
| [ATTENTION-01](../TASK/ATTENTION-01.md) | Native C implementation | Complete | Accepted (29 Dec 2026) |
| [ATTENTION-02](../TASK/ATTENTION-02.md) | Independent PyTorch reference | Complete | Accepted (29 Dec 2026) |
| [ATTENTION-03](../TASK/ATTENTION-03.md) | Automated verification and full numerical validation | Complete | Accepted (29 Dec 2026) |

The full sweep passed with unchanged `rtol=1e-4`, `atol=1e-5`: 36/36 attention outputs and 72/72 K/V cache comparisons in the reported PyTorch run, and 108/108 comparisons in the independent FP64 NumPy review. Reproduction instructions are in the [software README](../attention_implementation/README.md); detailed evidence and limitations are in the individual task reports.

**Week 2 deliverables:** Hardware learning notes and two case-study architecture diagrams; comparative design analysis; justified baseline selection and actual SoC specification/block diagram; final workload mapping; validated native C MHA; reproducible simulator smoke test and profiling feasibility findings. Small isolated learning experiments are permitted, but avoid custom hardware development for the research baseline.

## 5. Week 3 — Integration, profiling and experimental design

**28 December 2026 – 3 January 2027**

**Objective:** Establish a trustworthy end-to-end MHA simulation and measurement methodology before running the full experiment sweep.

| ID | Task | What to decide / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W3.1 | Integrate MHA | Resolve cross-compilation, runtime, memory placement and execution issues; execute the small workload on the selected SoC. | Successful simulated MHA execution. | GSAW | ☐ |
| W3.2 | Verify simulated correctness | Use the same deterministic inputs and compare outputs/cache updates against the independent reference and native implementation. | End-to-end numerical correctness evidence. | GSAW + Researcher | ☐ |
| W3.3 | Understand execution behavior | Inspect kernel-level timing, loops, memory accesses and traces; explain how operations map onto compute and memory resources. | Understand actual execution, not just the intended design. | Researcher | ☐ |
| W3.4 | Validate performance instrumentation | Establish measurement start/end, initialization exclusions, core/clock interpretation, per-stage timing and memory traffic scope. Check counters/traces against simple known workloads. | Trusted cycles, latency and available traffic statistics. | GSAW + Researcher | ☐ |
| W3.5 | Establish hardware ceilings | Study roofline basics; derive peak compute throughput and theoretical bandwidth for the selected precision and memory boundary; run suitable microbenchmarks where supported. | Documented theoretical and/or measured sustainable ceilings, clearly distinguished. | GSAW + Researcher | ☐ |
| W3.6 | Scale and run pilot experiments | Increase context length and dimensions within memory limits; confirm output correctness and collect pilot timing/traffic data. | Feasible representative configurations and initial performance trends. | GSAW | ☐ |
| W3.7 | Define experiment matrix | Form hypotheses; choose context-length sweep, fixed parameters, metrics, test configurations and data collection procedure. Decide whether optional experiments fit the schedule. | Approved reproducible experiment protocol. | Researcher | ☐ |
| W3.8 | Review methodology | Verify correctness, metric provenance, bandwidth boundary, hardware ceilings and limitations before accepting results. | **M3 — Validated simulation and experimental methodology.** | Researcher | ☐ |

**Experiment note:** The initial representative workload uses the fixed context length and KV-head sweep defined in Section 8. Any context-length scaling for hardware feasibility or pilot tests is separate from the controlled comparison; context length is not an independent variable in that comparison.

**Week 3 deliverables:** Verified simulated MHA; pilot measurements; validated instrumentation; documented roofline ceilings; experiment matrix and reproducible run procedure.

## 6. Week 4 — MHA characterization, analysis and reporting

**4–10 January 2027**

**Objective:** Complete the MHA analysis, understand the observed behavior and produce a reusable baseline for the other mechanisms.

| ID | Task | What to decide / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W4.1 | Analytical workload model | Derive projection and attention FLOPs, parameter counts, KV-cache footprint, intermediate storage and expected traffic across the chosen boundary. State conventions (e.g. MAC = 2 FLOPs; treatment of softmax). | Auditable analytical model for each configuration. | Researcher | ☐ |
| W4.2 | Execute experiments | Run the approved context-length sweep; capture raw logs, configuration, commands, outputs, cycles, traffic and available architectural counters. Repeat/check reproducibility as appropriate. | Complete validated experimental dataset. | GSAW | ☐ |
| W4.3 | Calculate performance metrics | Compute latency, throughput, bandwidth, arithmetic intensity, roofline bound and achieved/bound ratio. Generate plots and stage-level breakdowns. | Consistent, traceable results and visualizations. | GSAW + Researcher | ☐ |
| W4.4 | Interpret results | Compare analytical predictions with simulation; investigate effects of context length, cache/weight traffic, execution mapping, stalls and utilization where observable. Distinguish evidence from hypotheses. | Reasoned explanation of bottlenecks and performance trends. | Researcher | ☐ |
| W4.5 | Resolve issues and preserve buffer | Address correctness or measurement discrepancies; rerun affected experiments. Drop optional experiments rather than compromise baseline reliability. | Reliable baseline results and explicit remaining limitations. | Researcher + GSAW | ☐ |
| W4.6 | Document findings and reproducibility | Consolidate workload/SoC design, derivations, verification, commands, data, plots, results, limitations and possible future optimization directions. | **M4 — Complete MHA characterization and reproducible report.** | Researcher + GSAW | ☐ |

Use a consistent roofline model: arithmetic intensity = operations / bytes transferred; achieved performance = operations / execution time; roofline bound = min(peak compute performance, bandwidth × arithmetic intensity). Use matching precision, operation conventions and memory boundary for the workload and hardware ceiling.

Measured traffic, trace-derived traffic and analytical traffic estimates must be labeled separately. If reliable traffic or timing cannot be established, report the limitation and any estimated roofline points explicitly; do not claim a measured result or definitive bottleneck from unsupported statistics.

## 7. January 11 — Phase I review

| ID | Task | Expected outcome | Status |
| --- | --- | --- | --- |
| R1 | Review MHA understanding and design | Explain the computation, hardware architecture, software mapping and key design rationale. | ☐ |
| R2 | Review implementation and evidence | Verify numerical correctness, simulation configuration, raw results and reproducibility. | ☐ |
| R3 | Review analysis | Confirm analytical derivations, measurement provenance, roofline assumptions, findings and limitations. | ☐ |
| R4 | Prepare GQA/MQA extension | Identify reusable routines and tests, changes to KV-head mapping, experiment controls and outstanding blockers. | ☐ |
| R5 | Review GSAW feedback | Consolidate real usage issues and prioritize improvements based on research impact. | ☐ |

**M5 — Phase I reviewed.** Any incomplete baseline milestone must be recorded with its blocker and next action before proceeding to the comparative study.

## 8. Experimental scope and controls

| Variable | Phase I baseline |
| --- | --- |
| Workload | Isolated attention module with Q/K/V and output projections; specify exact cache and positional-operation boundaries in Week 1. |
| Inference mode | Batch-1, single-token decoding with KV caching. Prefill is optional. |
| Dimensions | Small validation case first; scale toward representative MobileLLM dimensions within SoC capacity. |
| Data | Deterministic synthetic weights, inputs and initial cache; no model accuracy evaluation. |
| Precision | One supported precision, selected with the SoC in Week 2. |
| Hardware | One existing GVSoC platform selected after PULP Open and Snitch case studies (another open-source GVSoC implementation only with justified exception); no custom accelerator. |
| Mapping | Transparent single-core baseline first; multicore/DMA optimization only if justified and time permits. |
| Primary sweep | Context length; hold other experimental variables fixed within each sweep. |
| Metrics | Cycles, latency, FLOP/s, memory footprint, traffic, bandwidth, arithmetic intensity, roofline efficiency and per-stage timing; cache/DMA/stall metrics if supported. |
| Deferred | Full-model inference, training, model accuracy, quantization, custom accelerators and extensive optimization. |

**Current controlled workload (29 Dec 2026; supersedes the provisional inference mode, dimensions, precision and primary sweep above):**

| Parameter | Fixed value / sweep |
| --- | --- |
| Attention blocks / batch size | 1 / 1 |
| Model dimension / head dimension | 2048 / 64 (32 × 64; MobileLLM-inspired experimental dimensions, not the published 125M configuration) |
| Query heads | 32 |
| KV heads (`n_KV_head`) | **1, 2, 4, 8, 16, 32** (sole sweep variable; 1 = MQA, 2–16 = GQA, 32 = MHA) |
| Prefill input | 128 tokens; shape `[128, 2048]` |
| Decode inputs | 5 predetermined single-token embeddings; shape `[1, 2048]` each |
| Inference sequence | Prefill → decode0 → decode1 → decode2 → decode3 → decode4; valid KV-cache lengths after each phase: 128, 129, 130, 131, 132, 133 |
| Precision | FP32 |
| Attention | Decoder-only causal self-attention; scaling = `1/sqrt(64)` = 0.125 |
| Correctness | Per-configuration PyTorch reference; no model-quality/accuracy evaluation |

The native software sweep has been verified and accepted; hardware memory capacity and mapping feasibility must still be checked for the representative dimensions. Context-length sweeps in the original roadmap are not part of the current controlled experiment (defer unless explicitly revisited). Hardware choice and instrumentation remain open.

For Phase II, keep the SoC, precision, inference mode, query-head count, head dimension, context lengths and comparable implementation/mapping strategy fixed. Vary KV-head count as the main experimental variable. Reuse the same profiling procedure, operation-count convention and hardware roofline. KV sharing reduces unique KV storage but actual memory traffic savings depend on the implementation's data reuse; do not assume them without evidence.

## 9. Working principles and GSAW delegation

The researcher owns learning, technical design decisions, experimental hypotheses and scientific interpretation. GSAW owns implementation execution within agreed boundaries. Delegate code production, not ownership of the computational behavior.

| Area | Researcher | GSAW |
| --- | --- | --- |
| Mathematics and algorithms | Derive equations, tensor shapes, costs and data flow. | Generate exercises, references and verification cases. |
| Software design | Decide workload interfaces, important layouts, mapping and computational strategy. | Implement, build, debug and test C code. |
| Computer architecture / SoC | Understand resources and select/justify the architecture. | Inspect source/configuration, configure and integrate existing components. |
| Verification | Define acceptance criteria and review evidence. | Implement/run tests and record actual outputs. |
| Experiments | Form hypotheses, select controls and measurement boundaries. | Execute runs, collect statistics and maintain reproducible commands. |
| Analysis | Own derivations, explanations, limitations and conclusions. | Process data, automate calculations and generate plots. |
| Documentation | Own design rationale and research findings. | Maintain implementation documentation and evidence. |

For native attention software porting and verification (W1.9–W1.11 and W2.6–W2.7), use the repository's [TASK workflow](../TASK/TASK.md) and track progress and project-lead acceptance in this plan, with the [locked attention design](../attention_implementation/ATTENTION_IMPLEMENTATION_PLAN.md) as source of truth. This replaces the GSAW assignment for those software tasks only. Use the existing [GSAW workflow](../GVSoC-Simulation-Agentic-Workflow/) for GVSoC-specific implementation tasks. Provide an objective, relevant design context, boundaries, acceptance criteria and required verification evidence. Escalate consequential changes to algorithms, mapping, hardware configuration, experiment definitions or measurement semantics. Accept work based on independent tests and actual execution evidence, not agent claims.

Track B is the priority (roughly 90% of effort); Track A is opportunistic (roughly 10%, not a rigid allocation). Record each GSAW issue encountered, its evidence/root cause if known, proposed improvement and whether it blocks Track B. Fix blocking issues promptly; defer non-blocking enhancements to the existing GSAW backlog. Do not turn GSAW improvements into a separate scheduled development stream during Phase I.

## 10. Learning references

| Resource | Focus |
| --- | --- |
| [3Blue1Brown — Neural networks](https://www.youtube.com/watch?v=aircAruvnKk), [Transformers](https://www.youtube.com/watch?v=wjZofJX0v4M), [Attention](https://www.youtube.com/watch?v=eMlx5fFNoYc) | Completed intuitive foundations; revisit only as needed. |
| [Attention Is All You Need](https://arxiv.org/abs/1706.03762) | Scaled dot-product attention and MHA. |
| [Fast Transformer Decoding: One Write-Head is All You Need](https://arxiv.org/abs/1911.02150) | MQA and decoding memory considerations. |
| [GQA: Training Generalized Multi-Query Transformer Models from Multi-Head Checkpoints](https://arxiv.org/abs/2305.13245) | GQA and KV-head sharing. |
| [MobileLLM paper](https://arxiv.org/abs/2402.14905), [implementation](https://github.com/facebookresearch/mobilellm/blob/main/utils/modeling_llama.py), [125M configuration](https://github.com/facebookresearch/mobilellm/blob/main/configs/125M/config.json) | Representative attention workload dimensions and implementation reference. |
| [SoC learning resources](SOC_LEARNING_RESOURCES.md), existing gvsoc-pulp designs and [GVSoC usage notes](../How-To-Use-GVSoC/) | Hardware architecture, configuration, simulation and profiling. |
| [Roofline model paper](https://doi.org/10.1145/1498765.1498785) | Compute/bandwidth ceilings and arithmetic intensity. |

Learn unfamiliar concepts in the context of the actual workload or selected SoC. Understand positional embeddings/RoPE and normalization only to the extent needed to define the module boundary. Tokenization, backpropagation, training and fine-tuning are not current priorities.

---

**Immediate next step:** Begin targeted hardware learning and the Mr. Wolf/PULP Open primary case study, followed by the Snitch comparative study and justified baseline selection (W2.1–W2.5), including target memory capacity, FP32/BLAS feasibility and workload mapping. Start with [SOC_LEARNING_RESOURCES.md](SOC_LEARNING_RESOURCES.md). Complete the remaining quantitative learning/reference work (W1.5–W1.6) and prepare hardware tasks to finish the review (W1.11). Native attention design, implementation and numerical verification (W1.7–W1.10, W2.6–W2.7) are complete and accepted; do not mark the GVSoC milestones complete until the corresponding evidence exists.
