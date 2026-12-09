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

## Planning

| Section | Milestone | Objective |
| --- | --- | --- |
| Software | S1 — Understand LLM fundamentals | Understand the mathematics and implementation of linear layers and attention mechanisms. |
| Software | S2 — Understand MobileLLM | Study its architectural innovations and their implications for linear layers and attention. |
| Software | S3 — Define target workloads | Identify and specify the representative linear layer and attention block to port. |
| Porting | P1 — Study computational details | Investigate the detailed mathematics and relevant reference implementations. |
| Porting | P2 — Implement in C | Develop straightforward, hardware-independent implementations of both workloads. |
| Porting | P3 — Software preflight testing | Verify numerical correctness against a trusted reference implementation. |
| Hardware | H1 — Understand PULP architecture | Study PULP architectural fundamentals and available designs in gvsoc-pulp. |
| Hardware | H2 — Select and study baseline SoC | Choose a suitable SoC and understand its architectural characteristics. |
| Hardware | H3 — Hardware preflight testing | Configure, build and validate the baseline SoC in GVSoC. |
| Integration | I1 — Software–hardware integration | Deploy the C workloads onto the simulated SoC and resolve integration issues. |
| Integration | I2 — Simulation and data collection | Collect per-kernel cycle counts, applicable L1 cache miss statistics, DMA traffic and other relevant performance metrics; produce plots. |
| Integration | I3 — Performance analysis | Construct a roofline model, compare analytical and simulated performance, document divergences and identify bottlenecks. |

The software and porting milestones and the hardware milestones can progress in parallel, with hardware constraints informing workload specifications. Both streams converge at integration. Hardware acceleration and optimization are deferred to a subsequent research phase informed by the baseline characterization.

## Documents and Links

Project master doc: https://docs.google.com/document/d/1LZnBdEvRDB4BJf7hiUtCkrMXXYdT8scSYpM83jVa9sc/edit?tab=t.0
