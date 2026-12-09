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

| Section | Milestone | Objective / completion criterion |
| --- | --- | --- |
| Software | S1 — Understand attention fundamentals | Understand linear projections, scaled dot-product attention, causal masking, softmax, and tensor dimensions. Implement small numerical exercises to verify understanding. |
| Software | S2 — Understand MHA, GQA, and MQA | Derive their head mappings, projection parameter counts, operation counts, and KV-cache requirements. Understand prefill and decoding. |
| Software | S3 — Define target workloads | Specify the attention-module boundary, inference mode, tensor dimensions, precision, and controlled experimental variables using MobileLLM as a reference and accounting for SoC constraints. |
| Porting | P1 — Implement shared attention routines | Develop and verify foundational C routines for linear projections, matrix operations, masking, and softmax. |
| Porting | P2 — Implement and validate MHA | Assemble the baseline attention module with configurable query and KV head counts; verify outputs against an independent numerical reference. |
| Porting | P3 — Extend and validate GQA and MQA | Reuse the shared implementation with grouped and single KV-head configurations; independently verify numerical correctness for each mechanism. |
| Hardware | H1 — Understand PULP architecture | Study RISC-V cores, compute clusters, memory hierarchy, interconnect, and DMA in available gvsoc-pulp designs. |
| Hardware | H2 — Select and configure baseline SoC | Choose an existing SoC, document its compute resources, frequencies, memory capacities, and bandwidth limits, and establish the software toolchain. |
| Hardware | H3 — Validate simulation and profiling | Run a representative C test workload and verify execution, cycle measurement, and available memory-traffic statistics; establish compute and bandwidth ceilings for roofline analysis. |
| Analysis | A1 — Characterize MHA | Port the validated MHA workload to the baseline SoC, collect execution and memory statistics, calculate arithmetic intensity, and compare achieved performance against the roofline bound. |
| Analysis | A2 — Characterize GQA | Run the validated GQA workload on the same SoC under controlled conditions, collect equivalent statistics, and compare against its analytical performance bound. |
| Analysis | A3 — Characterize MQA | Repeat the simulation and roofline analysis for MQA using the same experimental methodology. |
| Analysis | A4 — Conduct comparative analysis | Compare all three mechanisms in terms of latency, throughput, operation counts, memory footprint, traffic, arithmetic intensity, and roofline efficiency; explain differences and document architectural bottlenecks. |

### Execution strategy

- Software and hardware learning may progress in parallel. Final workload specifications must account for the selected SoC's capabilities.
- Follow an incremental implementation and analysis cycle: MHA (P2 → A1), then GQA and MQA (P3 → A2 → A3), followed by comparative analysis (A4). H3 must be completed before simulated workload characterization.
- Use the same SoC, precision, inference mode, query-head count, head dimension, context lengths, and comparable implementation strategy across mechanisms. Vary KV-head count as the primary experimental variable.
- Start with a small validation configuration and scale toward representative MobileLLM dimensions as hardware resources permit. Prioritize single-token decoding with KV caching; extend to prefill only if time permits.
- Use a common hardware roofline for a fixed precision and memory level, with workload-specific arithmetic intensities and achieved performance. Document the traffic boundary and assumptions consistently.

### Initial four-week target

| Week | Target |
| --- | --- |
| 1 | Complete S1–S2 and H1; begin foundational C exercises (P1). |
| 2 | Complete H2–H3 and S3; finish shared computational routines (P1). |
| 3 | Complete MHA implementation and numerical validation (P2); begin GVSoC integration. |
| 4 | Complete baseline MHA simulation, roofline analysis, and documentation (A1). |

The initial four-week target is MHA characterization, not completion of the entire comparative study. GQA, MQA, and cross-mechanism analysis follow once the baseline methodology is established. Hardware acceleration and optimization remain outside the baseline scope.

## Documents and Links

Project master doc: https://docs.google.com/document/d/1LZnBdEvRDB4BJf7hiUtCkrMXXYdT8scSYpM83jVa9sc/edit?tab=t.0
