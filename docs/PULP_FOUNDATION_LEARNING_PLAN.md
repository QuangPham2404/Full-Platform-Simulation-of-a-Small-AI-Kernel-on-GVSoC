# PULP Foundation Learning Plan

**Parent task:** W2.1 in [PLAN.md](PLAN.md)  
**Time budget:** Two days, four focused hours per day (eight hours total; suggested pacing).  
**Primary resource:** Conti et al., *PULP: A Ultra-Low Power Parallel Accelerator for Energy-Efficient and Flexible Embedded Vision* (2016), [DOI](https://doi.org/10.1007/s11265-015-1070-9). See [SOC_LEARNING_RESOURCES.md](SOC_LEARNING_RESOURCES.md) for the paper and subsequent case-study resources.  
**Status:** Not started.

## 1. Objective and scope

Develop a systematic, intuitive understanding of PULP's compute, memory, communication and control subsystems before beginning the Mr. Wolf/PULP Open case study (W2.2). The goal is to read architecture papers, interpret block diagrams, trace workload execution and reason about architectural trade-offs, not to master circuit design or implement a new SoC.

Use the 2016 paper as our learning backbone, supplementing specific concepts where necessary. Use matrix multiplication and the already validated FP32 attention workload as running examples; do not study the vision algorithms in the paper in detail.

Learning progression:

1. **PULP (2016):** foundational architecture and workload execution.
2. **Mr. Wolf (2019):** evolution into an integrated RISC-V SoC, including control and shared floating-point resources.
3. **Snitch (2020):** comparative study of floating-point utilization and data movement.
4. **W2.4–W2.5:** select a GVSoC platform and map the attention workload.

The 2016 reference design uses OpenRISC cores and private instruction caches, not the later RISC-V cluster with shared FPUs. Its published results and parameters are not automatically those of Mr. Wolf, PULP Open or GVSoC. Study FP32 execution concepts here, but establish actual hardware support, capacity and throughput during the case studies and simulator verification.

## 2. Day 1 — Understanding the PULP architecture

**Objective:** Build a mental model of the static architecture by studying Figure 1 of the 2016 paper.

| ID | Topic | Essential concepts and activities | Paper reference | Time | Status |
| --- | --- | --- | --- | ---: | --- |
| F1 | PULP design philosophy | Motivation; power vs. energy; voltage, frequency and parallelism; flexibility vs. specialization. Explain the motivation for simple parallel cores. | §1; selected §4.2 | 30 min | ☐ |
| F2 | SoC-level organization | SoC and cluster domains, cores/processing elements, peripherals, host vs. stand-alone operation and system buses. Identify each major block in Fig. 1. | §3.1; Fig. 1 | 35 min | ☐ |
| F3 | Processor and compute architecture | ISA vs. microarchitecture, registers, datapath, pipeline, ALU, MAC, FPU, instruction execution and stalls. Trace a simple multiply-accumulate; supplement the paper as needed. | §3.2; targeted supplementary explanation | 50 min | ☐ |
| F4 | Memory hierarchy and organization | Registers, SRAM and DRAM, instruction cache, scratchpad, L1/TCDM, L2, locality, memory banking, bank conflicts and the rationale for sharing memory. | §3.2; §4.1 | 75 min | ☐ |
| F5 | Interconnects and addressing | System/cluster buses, memory-mapped addressing, routing, arbitration, contention and word-level interleaving. Trace paths between cores, memory and peripherals. | §3.1–3.2; Fig. 1 | 50 min | ☐ |
| | **Total** | | | **240 min** | |

**Day 1 exit:** Redraw a simplified Figure 1 from memory and explain what each major component does, why it exists, how it communicates with other components and what limitations it introduces.

## 3. Day 2 — Understanding workload execution on PULP

**Objective:** Trace the dynamic operation of the system and connect architectural design choices to performance.

| ID | Topic | Essential concepts and activities | Paper reference | Time | Status |
| --- | --- | --- | --- | ---: | --- |
| F6 | Data movement and tiling | CPU load/store vs. DMA, explicit memory management, transfers, tiling, double buffering, data reuse and overlap. Trace an L2-to-TCDM tile transfer. | §3.2; §4.3; §4.4.3 | 60 min | ☐ |
| F7 | Parallel computation and synchronization | Work partitioning, multicore execution, shared resources, barriers, reductions, load balance, Amdahl's law and non-ideal speedup. | §4.3; Fig. 5a | 45 min | ☐ |
| F8 | Power and clock management | Clock/voltage domains, clock gating, power gating, DVFS and near-threshold computing; focus on intuition and design motivation. | §3.3; §4.2; Fig. 3 | 30 min | ☐ |
| F9 | Performance characterization | Cycles, latency, IPC, throughput, speedup, utilization, bandwidth, energy efficiency and compute vs. memory bottlenecks. Interpret benchmark curves, especially the impact of DMA. | Selected §4.1–4.4; Fig. 8 | 50 min | ☐ |
| F10 | End-to-end execution and Mr. Wolf preview | Trace a matrix multiplication from L2 through the cluster to results; identify potential bottlenecks and preview how Mr. Wolf evolves the design. Reserve detailed Mr. Wolf analysis for W2.2. | PULP Fig. 1; Mr. Wolf §I and Figs. 1–2 | 55 min | ☐ |
| | **Total** | | | **240 min** | |

**Day 2 exit:** Explain how a C operation becomes instructions, data transfers, computation, synchronization and measurable performance; reason qualitatively about why a workload may fail to scale.

## 4. Selective reading guide — 2016 PULP paper

| Section | Priority | Focus |
| --- | --- | --- |
| §1 Introduction | Essential | Motivation and energy/performance goals. |
| §2 Related Work | Skip | Not needed for the foundational study. |
| §3.1 PULP SoC Overview | Essential | System organization and operating modes. |
| §3.2 Cluster Architecture | Essential | Processing elements, instruction cache, TCDM, interconnect and DMA. |
| §3.3 Power Management | Selective | Design rationale, clock/voltage domains and gating; skip implementation detail. |
| §4.1 Implementation Results | Selective | Reference configuration and Table 1; distinguish capacity, frequency and evidence assumptions. |
| §4.2 Energy Efficiency Analysis | Selective | Interpret Fig. 3 and the voltage/performance/energy trade-off. |
| §4.3 Motion Estimation Benchmark | Essential | Tiling, double buffering, reductions and parallel speedup; skip image-processing details. |
| §4.4.1 Convolution-Accumulation Optimization | Optional | Register reuse, loop unrolling, reference throughput. |
| §4.4.2 Use case: CNN for Visual Surveillance | Skip | Application-specific details. |
| §4.4.3 Tiled CNNs | Essential | Memory capacity, computation/communication ratio and DMA impact (Fig. 8). |
| §4.5 Optical Flow Benchmark | Skip | Application-specific details. |
| §5 Conclusions | Skim | Consolidate the main findings. |

Prioritize §3.2 and §4.4.3 for subsequent hardware–software co-design.

## 5. Learning method and workload connection

For each topic:

1. Read the relevant paper section and figure.
2. Explain unfamiliar terms intuitively with focused supplementary material.
3. Establish what the component does, why it exists, how it interacts with the rest of the system and its performance trade-offs.
4. Connect the concept to GEMM/GEMV or attention execution.
5. Perform a brief understanding check; record concise notes and mark the topic complete only after the researcher confirms understanding.

Aim for conceptual understanding of operation and trade-offs rather than internal implementation. Defer detailed RTL, transistor/body-bias circuitry, instruction encodings, advanced out-of-order microarchitecture, cache-coherence protocols, signal-level AXI, physical design and architecture-specific optimizations such as SSR/FREP until relevant.

**Attention example:** The 2016 paper's reference TCDM is 32 KiB (8,192 FP32 values). A fully materialized 128 × 128 prefill score matrix for one attention head occupies 64 KiB (16,384 FP32 values). This is a capacity illustration, not a claim about FP32 support on the original platform or a proposed final mapping. It motivates questions about tensor placement, tiling, reuse, data movement and computation/communication overlap. Leave actual workload placement, precision feasibility, core count and optimization decisions to W2.4–W2.5 and subsequent verification.

## 6. Transition to Mr. Wolf — W2.2

After W2.1, use the Mr. Wolf paper to compare changes in architectural decisions instead of repeating the fundamentals.

| Foundation | Case-study question |
| --- | --- |
| SoC and cluster organization | Why use a separate fabric controller? |
| Processing elements | What changes with RISC-V and DSP extensions? |
| Arithmetic hardware | Why share floating-point resources; what are the throughput and contention trade-offs? |
| Memory hierarchy | Why change TCDM/L2 capacities and instruction cache organization? |
| Memory interconnect | How are concurrent accesses and memory bandwidth supported? |
| DMA | How does autonomous peripheral µDMA complement cluster DMA? |
| Synchronization | Why introduce a dedicated hardware event unit? |
| Performance | How close are benchmarks to theoretical compute/memory limits, and why? |

Read Mr. Wolf §I and preview Figs. 1–2 only during F10; reserve detailed architectural analysis and GVSoC source tracing for W2.2. The published chips and simulator configurations must be distinguished throughout.

## 7. W2.1 readiness checklist

- [ ] Explain PULP's design philosophy and motivation.
- [ ] Draw and explain the fundamental PULP architecture.
- [ ] Trace instruction execution inside a processor core.
- [ ] Explain memory hierarchy, scratchpads and memory banking.
- [ ] Trace data movement through interconnects and DMA.
- [ ] Explain multicore execution, synchronization and resource contention.
- [ ] Reason about performance bottlenecks in a numerical workload.
- [ ] Explain why tiling and overlapping data transfers can improve performance.

**Completion rule:** When the researcher can satisfy these checks, close W2.1 and transition to W2.2 in [PLAN.md](PLAN.md). Do not treat the two-day schedule as a mandate to rush understanding, or expand it into an exhaustive architecture course. No new simulator implementation is required to complete W2.1.
