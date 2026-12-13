# URECA — Project Plan

**Current period:** 14 December 2026 – 11 January 2027  
**Priority:** Track B — attention workload simulation and analysis. Track A (GSAW) supports Track B and is improved through actual usage.  
**Target:** Complete the entire MHA research cycle, from mathematical understanding and C porting to validated GVSoC execution and analytical performance characterization, by 11 January 2027.

The purpose is not just to obtain simulation results, but to develop the technical knowledge and engineering judgment required for hardware–software co-design. MHA will establish a reusable baseline for GQA and MQA.

## 1. Overall research roadmap

| Phase | Focus | Main activities | Exit milestone | Status |
| --- | --- | --- | --- | --- |
| **I — MHA baseline** (14 Dec–11 Jan) | Establish the complete research methodology | Understand attention; define workloads; port and verify MHA; select an existing PULP SoC; integrate, profile and analyze. | Validated MHA baseline and reproducible analysis methodology. | ☐ |
| **II — GQA and MQA** (after Phase I) | Extend the baseline | Reuse the parameterizable attention implementation and SoC; validate and characterize GQA and MQA individually. | Comparable numerical and performance results for all three mechanisms. | ☐ |
| **III — Comparative analysis** (after Phase II) | Explain architectural trade-offs | Compare operation counts, memory footprint and traffic, latency, throughput, arithmetic intensity and roofline efficiency; explain bottlenecks and implications of KV-head sharing. | Complete comparative research report. | ☐ |

Phase II and III dates will be determined after the Phase I review. Do not begin implementing GQA or MQA during Phase I unless the MHA baseline is complete.

## 2. Phase I — Weekly roadmap

Use this table as the main progress tracker. Complete tasks in dependency order, work in parallel where appropriate, and review the exit milestone at the end of each week.

**Status:** ☐ Not started · ◐ In progress · ☑ Complete · ⚠ Blocked.

| Period | Focus | Main activities | Exit milestone | Status |
| --- | --- | --- | --- | --- |
| **Week 1 — 14–20 Dec** | Software learning and workload design | Attention mathematics, inference, computational and memory characteristics; define preliminary MHA workload; begin reference and C implementation. | **M1:** Workload understood and specified; initial implementation underway. | ☐ |
| **Week 2 — 21–27 Dec** | Hardware learning, SoC design and porting | Study and select an existing PULP SoC; finalize workload and mapping; complete C verification; validate simulator and begin integration. | **M2:** Validated C MHA and functioning, documented SoC with profiling feasibility established. | ☐ |
| **Week 3 — 28 Dec–3 Jan** | End-to-end integration and profiling | Run MHA on GVSoC; verify correctness and measurement boundaries; establish roofline ceilings; conduct pilot experiments and finalize the experiment matrix. | **M3:** Verified end-to-end MHA execution and trusted experimental methodology. | ☐ |
| **Week 4 — 4–10 Jan** | Experimentation, analysis and reporting | Execute workload sweeps; calculate analytical bounds; compare simulated results, explain bottlenecks and document findings. | **M4:** Complete baseline MHA characterization and reproducible report. | ☐ |
| **11 Jan 2027** | Phase I review | Check evidence, consolidate limitations and decide the GQA/MQA extension plan. | **M5:** Phase I reviewed and next phase ready to plan. | ☐ |

**Planning rule:** The weekly milestones are fixed targets, not rigid daily deadlines. Refine implementation tasks after the relevant technical decisions are made; do not prematurely fix the SoC, precision or tensor dimensions. Preserve time in Weeks 3–4 for unexpected integration or measurement issues.

## 3. Week 1 — Software learning and workload design

**14–20 December 2026**

**Objective:** Understand attention from a mathematical and computer architecture perspective, then define a concrete workload that GSAW can implement and verify.

### Stage 1 — Targeted learning

The intuitive neural-network, Transformer and attention foundations from 3Blue1Brown have already been completed. Move directly to the mathematics, tensor operations and computational implications.

| ID | Task | What to learn / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W1.1 | LLM and attention intuition | Completed 3Blue1Brown neural network, Transformer and attention material. | Intuitive understanding of embeddings, linear layers and self-attention. | Researcher | ☑ |
| W1.2 | MHA mathematics | Derive Q, K and V projections, head splitting, scaled dot-product attention, masking, softmax, weighted sum, head concatenation and output projection. Work through a small numerical example. | Explain the complete MHA computation and tensor shapes without relying on code. | Researcher | ☐ |
| W1.3 | GQA and MQA | Study KV-head sharing, query-to-KV head mapping, projection dimensions and parameter counts. Understand how these differ from MHA. | Understand all three mechanisms sufficiently to design a shared implementation; no GQA/MQA porting yet. | Researcher | ☐ |
| W1.4 | Inference and KV cache | Understand causal prefill versus single-token decoding, cache creation, append, reads and reuse; distinguish current-token projections from cached K/V. | Explain the decoding data path and why KV sharing matters. | Researcher | ☐ |
| W1.5 | Computational characteristics | Derive operation counts, GEMM versus GEMV, tensor footprints, intermediate storage, data dependencies and parallelism; distinguish theoretical bytes from actual traffic. | A mathematical/computational breakdown of the MHA module. | Researcher | ☐ |
| W1.6 | Reference workload | Inspect MobileLLM paper, model configuration and attention implementation. Identify representative dimensions, architectural choices and any operations (e.g. RoPE) relevant to the workload boundary. | Justified reference dimensions and awareness of differences from the isolated baseline. | Researcher | ☐ |

For each operation, answer five questions: **Mathematics** — what equation? **Dimensions** — what tensor shapes? **Computation** — how many operations? **Memory** — what data is stored, accessed or transferred? **Parallelism** — what can execute independently?

### Stage 2 — Workload design and initial implementation

| ID | Task | What to decide / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W1.7 | Define workload boundary | Prioritize batch-1, single-token decoding with a populated KV cache; decide inclusion of Q/K/V and output projections, cache update, masking and positional operations. Explicitly record exclusions (e.g. normalization, residual, MLP). | Preliminary attention-module contract and computational graph. | Researcher | ☐ |
| W1.8 | Define parameterization | Specify query-head count, KV-head count, head dimension, model dimension, context length, precision candidates, tensor layouts and interfaces. Set small validation dimensions and candidate representative dimensions. | Shared design supporting MHA now and GQA/MQA later; MHA uses equal query and KV head counts. | Researcher | ☐ |
| W1.9 | Define correctness | Agree deterministic test inputs, independent reference outputs, numerical tolerances, shape/head-mapping checks and cache-update checks. | Explicit verification criteria before accepting generated code. | Researcher + GSAW | ☐ |
| W1.10 | Prepare reference and C routines | Delegate independent host reference and foundational C routines for projections, score computation, stable softmax and weighted sum; test each component. | Reproducible small reference cases and tested initial routines. | GSAW | ☐ |
| W1.11 | Review design and progress | Review loop structure, data layout, reuse and numerical choices. Identify hardware-dependent decisions and prepare next tasks through the existing GSAW workflow. | **M1 — Workload specification and initial porting progress.** | Researcher | ☐ |

**Week 1 deliverables:** Mathematical/computational notes; preliminary workload specification and computational graph; reference test cases; initial tested C routines. Keep final workload size and precision provisional until Week 2.

## 4. Week 2 — Hardware learning, SoC selection and C porting

**21–27 December 2026**

**Objective:** Understand the target hardware and make defensible architecture and mapping decisions. Complete numerical validation of MHA and establish a working simulation platform.

### Stage 1 — Hardware learning and technical design

| ID | Task | What to learn / do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W2.1 | RISC-V cores and clusters | Study candidate gvsoc-pulp designs: core ISA, arithmetic/FPU capabilities, pipeline/throughput, core count, synchronization and cluster organization. | Understand how attention arithmetic can execute on candidate cores. | Researcher | ☐ |
| W2.2 | Memory hierarchy and interconnect | Study registers, shared L1/TCDM or other scratchpad, L2, external memory if present, banks, arbitration and contention. | Understand capacities, access paths and potential data-movement bottlenecks. | Researcher | ☐ |
| W2.3 | DMA and workload mapping | Understand DMA transfers, synchronization and compute/communication overlap; map weights, KV cache, activations and intermediate tensors onto candidate memory levels. | Explain how the workload would be executed and moved through the SoC. | Researcher | ☐ |
| W2.4 | Select baseline SoC | Evaluate available existing designs against arithmetic support, memory capacity, toolchain, timing fidelity and available profiling. Select one; document rationale, clocks, compute resources, memory/interconnect and relevant configuration. | Baseline SoC specification and actual architecture block diagram. | Researcher + GSAW | ☐ |
| W2.5 | Finalize workload and mapping | Confirm precision, dimensions, memory budget, core count, data layout, loop ordering and memory placement. Establish a transparent single-core baseline; decide whether multicore is necessary or optional. | Approved workload specification and software-to-hardware mapping. | Researcher | ☐ |

### Stage 2 — Implementation and platform verification

| ID | Task | What to do | Expected outcome | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| W2.6 | Complete native MHA port | Assemble shared routines into a configurable C MHA module; include KV-cache behavior and all agreed operations. | Complete native C implementation. | GSAW | ☐ |
| W2.7 | Verify native implementation | Compare C outputs against the independent reference for small and representative feasible cases, including relevant edge cases. Review evidence and deviations. | Numerically validated MHA with reproducible tests. | GSAW + Researcher | ☐ |
| W2.8 | Configure and smoke-test SoC | Reuse the selected PULP design; set up toolchain/build/run instructions; run a small arithmetic and memory-access test workload. | Working GVSoC execution and documented configuration. | GSAW | ☐ |
| W2.9 | Investigate profiling early | Check cycle measurement, memory traffic counters/traces, timing model assumptions and availability of compute/bandwidth microbenchmarks. Identify a defensible measurement boundary and any limitations. | Evidence that the proposed metrics are obtainable, or a documented alternative. | GSAW + Researcher | ☐ |
| W2.10 | Begin end-to-end integration | Cross-compile the small validated MHA case, integrate with the platform runtime and attempt the first run. Review blockers and prepare Week 3. | **M2 — Verified native MHA and working SoC; integration attempted.** | GSAW + Researcher | ☐ |

**Week 2 deliverables:** SoC specification/block diagram; final workload design; validated native C MHA; reproducible simulator smoke test and profiling feasibility findings. Avoid custom hardware development at this stage.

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
| Hardware | One existing PULP SoC in GVSoC; no custom accelerator. |
| Mapping | Transparent single-core baseline first; multicore/DMA optimization only if justified and time permits. |
| Primary sweep | Context length; hold other experimental variables fixed within each sweep. |
| Metrics | Cycles, latency, FLOP/s, memory footprint, traffic, bandwidth, arithmetic intensity, roofline efficiency and per-stage timing; cache/DMA/stall metrics if supported. |
| Deferred | Full-model inference, training, model accuracy, quantization, custom accelerators and extensive optimization. |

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

Use the existing [GSAW workflow](GVSoC-Simulation-Agentic-Workflow/) for implementation tasks. Provide an objective, relevant design context, boundaries, acceptance criteria and required verification evidence. Escalate consequential changes to algorithms, mapping, hardware configuration, experiment definitions or measurement semantics. Accept work based on independent tests and actual execution evidence, not agent claims.

Track B is the priority (roughly 90% of effort); Track A is opportunistic (roughly 10%, not a rigid allocation). Record each GSAW issue encountered, its evidence/root cause if known, proposed improvement and whether it blocks Track B. Fix blocking issues promptly; defer non-blocking enhancements to the existing GSAW backlog. Do not turn GSAW improvements into a separate scheduled development stream during Phase I.

## 10. Learning references

| Resource | Focus |
| --- | --- |
| [3Blue1Brown — Neural networks](https://www.youtube.com/watch?v=aircAruvnKk), [Transformers](https://www.youtube.com/watch?v=wjZofJX0v4M), [Attention](https://www.youtube.com/watch?v=eMlx5fFNoYc) | Completed intuitive foundations; revisit only as needed. |
| [Attention Is All You Need](https://arxiv.org/abs/1706.03762) | Scaled dot-product attention and MHA. |
| [Fast Transformer Decoding: One Write-Head is All You Need](https://arxiv.org/abs/1911.02150) | MQA and decoding memory considerations. |
| [GQA: Training Generalized Multi-Query Transformer Models from Multi-Head Checkpoints](https://arxiv.org/abs/2305.13245) | GQA and KV-head sharing. |
| [MobileLLM paper](https://arxiv.org/abs/2402.14905), [implementation](https://github.com/facebookresearch/mobilellm/blob/main/utils/modeling_llama.py), [125M configuration](https://github.com/facebookresearch/mobilellm/blob/main/configs/125M/config.json) | Representative attention workload dimensions and implementation reference. |
| Existing gvsoc-pulp designs and [GVSoC usage notes](How-To-Use-GVSoC/) | Hardware architecture, configuration, simulation and profiling. |
| [Roofline model paper](https://doi.org/10.1145/1498765.1498785) | Compute/bandwidth ceilings and arithmetic intensity. |

Learn unfamiliar concepts in the context of the actual workload or selected SoC. Understand positional embeddings/RoPE and normalization only to the extent needed to define the module boundary. Tokenization, backpropagation, training and fine-tuning are not current priorities.

---

**Immediate next step:** W1.2 — derive MHA mathematically and trace the tensor shapes through a small numerical example; then study GQA/MQA and the KV-cache decoding path.
