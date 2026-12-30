# Full-Platform-Simulation-of-a-Small-AI-Kernel-on-GVSoC

## Project overview

### Motivation

Transformer-based large language models (LLMs) rely heavily on attention mechanisms, whose computational and memory requirements are particularly important on resource-constrained hardware. Multi-Head Attention (MHA), Grouped-Query Attention (GQA), and Multi-Query Attention (MQA) differ in the degree of key-value head sharing, resulting in different projection parameter counts, computational requirements, memory footprints, and opportunities for data reuse.

This URECA project investigates how these architectural choices affect hardware execution performance on a PULP-style RISC-V SoC using GVSoC [1]. The motivation is to establish a well-understood simulation and analysis framework that can support future hardware–software co-design and embodied-AI workload studies.

### Objectives

- Select, configure, and validate an existing PULP-style SoC in GVSoC.
- Implement and numerically validate MHA, GQA, and MQA in C using a shared, parameterizable attention implementation, including the associated linear projections.
- Simulate each attention mechanism and collect execution cycles, latency, computational throughput, memory traffic, and applicable cache and DMA statistics.
- Characterize each workload analytically using operation counts, memory requirements, arithmetic intensity, and roofline modeling; compare simulated performance against the corresponding analytical bounds.
- Conduct a controlled comparative analysis of MHA, GQA, and MQA to identify the hardware performance implications of key-value head sharing and explain observed bottlenecks.

### Reference architecture and scope

MobileLLM [2] serves as a reference for representative small-scale transformer dimensions and GQA configurations, rather than as a model to reproduce in full. Its architectural choices and published model-quality findings motivate the workload selection and provide context for the comparative analysis.

The study focuses on hardware execution characteristics of isolated attention workloads. Full-model inference, training, and model accuracy evaluation are outside the scope. Workload dimensions and numerical precision will be selected with consideration of the target SoC's capabilities.

### Expected outcome

A documented GVSoC simulation platform, numerically validated C implementations of the three attention mechanisms, and an analytical and simulation-based comparative characterization of their computational and memory performance. The findings will establish a foundation for future hardware optimization and more advanced AI workload studies.

References:
- [1] Bruschi et al., "GVSoC," IEEE ICCD 2021.
- [2] Liu et al., "MobileLLM: Optimizing Sub-Billion Parameter Language Models for On-Device Use Cases," ICML 2024, arXiv:2402.14905.
- [3] Zhang et al., "1024 RV-Cores Shared-L1 Cluster," arXiv:2408.08882, 2024.
- [4] Kim et al., "OpenVLA," CoRL 2024, arXiv:2406.09246.

## Project tracks and execution strategy

| Track | Role | Current priority |
| --- | --- | --- |
| **Track A — GVSoC Simulation Agentic Workflow (GSAW)** | Agentic infrastructure for GVSoC development, implementation and verification. | Supporting track; improve based on issues encountered during Track B. |
| **Track B — Attention workload simulation and analysis** | Mathematical understanding, workload design, C porting, SoC simulation and performance characterization of MHA, GQA and MQA. | Primary research focus. |

The researcher leads technical learning, architectural and experimental design, verification criteria and scientific interpretation. GSAW handles implementation, debugging, test execution and data collection within approved design boundaries.

## Research roadmap

| Phase | Objective |
| --- | --- |
| **I — MHA baseline (14 December 2026 – 11 January 2027)** | Complete the end-to-end MHA research cycle on an existing PULP SoC, including numerical validation, profiling and roofline analysis. |
| **II — GQA and MQA** | Extend the validated software and simulation baseline to the other attention mechanisms under controlled experimental conditions. |
| **III — Comparative analysis** | Compare the three mechanisms and explain the hardware performance implications of KV-head sharing. |

The initial baseline prioritizes single-token decoding with KV caching, a fixed supported precision and a transparent implementation on an existing SoC. Prefill, custom hardware acceleration and extensive optimization are deferred.

**Current milestone:** Phase I — complete MHA characterization by 11 January 2027.

See [PLAN.md](docs/PLAN.md) for the detailed weekly roadmap, learning objectives, milestone tracker, experimental controls and GSAW delegation strategy.

## Documents and Links

- [Project plan and milestone tracker](docs/PLAN.md)
- [SoC learning resources](docs/SOC_LEARNING_RESOURCES.md)
- [GVSoC Simulation Agentic Workflow (GSAW)](GVSoC-Simulation-Agentic-Workflow/)
- [GVSoC installation notes](How-To-Install-GVSoC/)
- [GVSoC usage notes](How-To-Use-GVSoC/)

Project master doc: https://docs.google.com/document/d/1LZnBdEvRDB4BJf7hiUtCkrMXXYdT8scSYpM83jVa9sc/edit?tab=t.0
