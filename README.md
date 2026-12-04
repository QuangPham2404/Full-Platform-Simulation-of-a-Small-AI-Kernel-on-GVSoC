# Full-Platform-Simulation-of-a-Small-AI-Kernel-on-GVSoC

## Project overview
GVSoC [1] is a fast, cycle-accurate simulator widely used for RISC-V IoT processors and is central to the group's plan to characterise embodied-AI workloads at the architecture level. Before more advanced trace-driven studies can start, the team needs a well-documented internal setup that runs a small, well-understood AI kernel on GVSoC and produces sensible numbers. This URECA project ports a small MobileLLM-style [2] block and one attention kernel to GVSoC, produces baseline throughput and memory-hierarchy statistics, and writes them up as an internal reference. Key tasks:

- Install GVSoC [1] and reproduce one of its shipped examples on a PULP-style RISC-V system. 
- Port a small linear layer and one attention block (as C code) that mimic a MobileLLM-scale [2] transformer. 
- Collect per-kernel cycle counts, L1 cache miss ratios, and DMA traffic; produce plots. 
- Cross-check the GVSoC numbers against a rough analytical model (roofline) and document any divergence. 

Expected outcome: 
- A documented GVSoC setup and one sanity-checked characterisation of a small transformer kernel, ready to be extended to VLA workloads in later theses. 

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
