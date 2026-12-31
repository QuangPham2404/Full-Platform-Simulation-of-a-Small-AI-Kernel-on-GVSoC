# SoC Learning Resources

**Scope:** Hardware learning and comparative case studies for W2.1–W2.5 in the [project plan](PLAN.md). Study two existing GVSoC platforms before choosing a baseline for the attention workload. Use published design explanations for architectural reasoning and the actual GVSoC source/configuration for simulated parameters. Do not assume that a simulator target exactly reproduces the corresponding fabricated chip.

## 1. PULP (2016) — foundational study

### Overview

Conti et al.'s 2016 paper, *PULP: A Ultra-Low Power Parallel Accelerator for Energy-Efficient and Flexible Embedded Vision*, introduces a scalable clustered many-core architecture designed to balance energy efficiency, performance and programmability. Its OpenRISC processing elements, private instruction caches, shared banked L1/TCDM scratchpad, L2 memory, interconnect and DMA provide the foundational architectural model for learning Mr. Wolf and Snitch. Its reference configuration and post-layout estimates are distinct from later fabricated chips and their GVSoC models.

Use this paper as the primary backbone of W2.1, not as a modern FP32 simulation target. Follow the two-day [PULP Foundation Learning Plan](PULP_FOUNDATION_LEARNING_PLAN.md) for the step-by-step curriculum, selective reading, workload examples and readiness checks before beginning Mr. Wolf.

### Key resources

| Name | Link | Concise description |
| --- | --- | --- |
| **PULP: A Ultra-Low Power Parallel Accelerator for Energy-Efficient and Flexible Embedded Vision (Conti et al., Journal of Signal Processing Systems, 2016, 84:339–354)** | [Paper / DOI](https://doi.org/10.1007/s11265-015-1070-9) | Primary foundation: design philosophy (§1), SoC and cluster architecture (§3, Fig. 1), reference configuration and energy trade-offs (§4.1–4.2), tiling, parallel scaling and DMA overhead (§4.3, §4.4.3). |
| PULP foundation learning plan | [PULP_FOUNDATION_LEARNING_PLAN.md](PULP_FOUNDATION_LEARNING_PLAN.md) | Two-day paper-led curriculum, selected readings, attention-oriented examples and readiness criteria for W2.1. |

## 2. Mr. Wolf / PULP Open — primary case study

### Overview

Mr. Wolf is a silicon-proven, parallel ultra-low-power (PULP) SoC designed for IoT edge processing. Its hierarchical organization combines a small RISC-V fabric controller and autonomous peripheral I/O with an eight-core compute cluster, shared floating-point resources, tightly coupled data memory (TCDM), a larger L2 memory and DMA. It is a useful foundation for studying how computation, control, memory and data movement interact in a complete embedded SoC.

OpenPULP is the open-source hardware release associated with this generation of PULP designs. For hands-on GVSoC work, use the existing `pulp-open` target and investigate `pulp-open-ddr` for workloads needing external memory. Mr. Wolf is the architectural reading reference, **not an assertion that the GVSoC PULP Open target is an exact replica of the chip**: memory capacities, FPU configuration, clocks and other parameters can differ. Verify the simulated configuration from the source at the installed revision.

### Key resources

| Name | Link | Concise description |
| --- | --- | --- |
| **Mr. Wolf: An Energy-Precision Scalable Parallel Ultra Low Power SoC for IoT Edge Processing (Pullini et al., IEEE JSSC, 2019)** | [Full paper (PDF)](https://pulp-platform.org/docs/publications/08715500.pdf) · [DOI](https://doi.org/10.1109/JSSC.2019.2912307) | Main reading: design motivation, complete SoC architecture, compute cluster, memory hierarchy, DMA, power management and measured performance/energy results. |
| PULP architecture lecture slides | [Slide deck, p. 20 onward](https://pulp-platform.org/docs/lugano2023/PULP_EVENT_DR.pdf#page=20) | Mr. Wolf block diagram, fabric controller, compute cluster, shared FPUs and DMA. |
| PULP DATE 2024 tutorial slides | [Slide deck, p. 19](https://pulp.ethz.ch/docs/date2024/tutorial/01_ODLTutorial_Embedded.pdf#page=19) | Visual overview of PULP memory hierarchy, compute resources and the software stack. |
| Mr. Wolf — ETH Zurich Chip Gallery | [Chip page](https://asic.ethz.ch/2017/Mr.Wolf.html) | Fabricated chip specifications, architecture and measured performance. |
| **GVSoC PULP Open implementation directory** | [pulp/chips/pulp_open/](https://github.com/gvsoc/gvsoc-pulp/tree/master/pulp/chips/pulp_open) | Main simulation design: board, chip, SoC, compute cluster, L2 and configuration files. |
| Standard PULP Open target | [pulp-open.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp-open.py) | Top-level runnable GVSoC target entry point. |
| PULP Open with external DRAM | [pulp-open-ddr.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp-open-ddr.py) | Existing external-memory variant using DRAMSys; candidate for the full-size FP32 attention workload. |
| PULP Open board and chip | [pulp_open_board.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/pulp_open_board.py) · [pulp_open.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/pulp_open.py) | Board-level peripherals, chip topology, clocks and component bindings. |
| Cluster, SoC and L2 models | [cluster.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/cluster.py) · [soc.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/soc.py) · [l2_subsystem.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/l2_subsystem.py) | Compute and memory subsystems, interconnects and data paths. |
| PULP Open configuration | [cluster.json](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/cluster.json) · [soc.json](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/pulp_open/soc.json) | Core ISA, core count, TCDM, memory mapping and peripherals; corroborate against Python attributes and actual effective configuration. |
| OpenPULP hardware repository | [pulp-platform/pulp](https://github.com/pulp-platform/pulp) | Actual open-source RTL system, dependencies and software/platform setup. Consult when deeper design details are needed. |
| CV32E40P (formerly RI5CY) user manual | [Reference manual](https://docs.openhwgroup.org/projects/cv32e40p-user-manual/en/latest/) | Core architecture, pipeline, ISA, instruction timings and floating-point support; check the relevant core revision/configuration. |
| GVSoC DRAMSys guide | [DRAMSys.md](https://github.com/gvsoc/gvsoc/blob/main/DRAMSys.md) | Build and configuration instructions for external DRAM co-simulation. |

## 3. Snitch — comparative case study

### Overview

Snitch is an energy-efficient RISC-V compute architecture designed to increase floating-point utilization while reducing the overhead of instruction execution and data movement. A small integer control core coordinates floating-point computation; Stream Semantic Registers (SSR) and the Floating-Point Repetition (FREP) extension reduce explicit load/store and loop-control instructions. The cluster incorporates shared banked scratchpad memory, interconnects and DMA. It is particularly relevant to GEMM, GEMV and other numerical workloads.

The comparative case study should emphasize how Snitch differs from PULP Open, including the compute/control balance, FPU organization, streaming, memory banking and data movement. The original paper describes an architecture with a double-precision FPU; the existing `snitch_v2_fp32` GVSoC target is a later, specific FP32 configuration. Verify the exact target and memory/timing model at the installed revision rather than assuming paper parameters apply directly.

### Key resources

| Name | Link | Concise description |
| --- | --- | --- |
| **Snitch: A Tiny Pseudo Dual-Issue Processor for Area and Energy Efficient Execution of Floating-Point Intensive Workloads (Zaruba et al., 2020)** | [Paper](https://arxiv.org/abs/2002.10143) · [PDF](https://arxiv.org/pdf/2002.10143) | Main reading: architectural motivation, integer/FPU decoupling, SSR, FREP, cluster evaluation and performance/energy trade-offs. |
| Snitch Cluster official documentation | [Documentation](https://pulp-platform.github.io/snitch_cluster/) | Architecture overview, user guide, runtime and hardware/software reference manuals. |
| Snitch Cluster hardware reference manual | [Cluster overview](https://pulp-platform.github.io/snitch_cluster/rm/hw/snitch_cluster.html) | Cluster organization, interfaces, memory map and configuration details. |
| **GVSoC Snitch platform implementation directory** | [pulp/chips/snitch/](https://github.com/gvsoc/gvsoc-pulp/tree/master/pulp/chips/snitch) | Board and SoC-level simulation designs. |
| **GVSoC Snitch compute cluster implementation directory** | [pulp/snitch/snitch_cluster/](https://github.com/gvsoc/gvsoc-pulp/tree/master/pulp/snitch/snitch_cluster) | Core, scratchpad, interconnect and DMA simulation composition. |
| Standard Snitch target | [snitch.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/snitch.py) | Existing standard virtual board entry point. |
| Snitch v2 target | [snitch_v2.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/snitch_v2.py) | Newer simulation target based on the v2 ISS and I/O stack. |
| Dedicated Snitch FP32 target | [snitch_v2_fp32.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/snitch_v2_fp32.py) | Existing FP32 configuration specifically relevant to our workload. |
| Snitch v2 board | [snitch_v2_board.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/chips/snitch/snitch_v2_board.py) | Board, boot path, narrow/wide AXI interconnect and external testbench memory model. |
| Snitch v2 cluster | [snitch_v2_cluster.py](https://github.com/gvsoc/gvsoc-pulp/blob/master/pulp/snitch/snitch_cluster/snitch_v2_cluster.py) | Compute and DMA cores, TCDM banking, FPU configuration and cluster interconnect. |
| Snitch hardware repository | [pulp-platform/snitch_cluster](https://github.com/pulp-platform/snitch_cluster) | Actual RTL, runtime and example applications. |

## 4. Additional resources

| Name | Link | Concise description |
| --- | --- | --- |
| PULP Platform official website | [Website](https://pulp-platform.org/) | Research ecosystem, processors, systems, publications and related projects. |
| PULP implementation overview | [Implementation](https://pulp-platform.org/implementation.html) | Hardware landscape, processor families, single-core and cluster-based designs; establishes the Mr. Wolf/OpenPULP relationship. |
| PULP official training | [Training](https://pulp-platform.org/pulp_training.html) | Developer-led lectures and slides on architecture, cores, SDK/toolchain and hardware/software integration. |
| PULP SDK | [pulp-sdk](https://github.com/pulp-platform/pulp-sdk) | Software runtime, programming interfaces and examples for PULP targets. |
| GVSoC top-level repository | [gvsoc/gvsoc](https://github.com/gvsoc/gvsoc) | Simulator setup and submodules; use the pinned submodule revisions in the local installation. |
| GVSoC PULP platform models | [gvsoc/gvsoc-pulp](https://github.com/gvsoc/gvsoc-pulp) | Collection of existing simulated designs and platform-specific component models. |
| GVSoC generic component models | [gvsoc/gvsoc-core](https://github.com/gvsoc/gvsoc-core) | Reusable memory, interconnect and other simulation components. |
| GVSoC engine | [gvsoc/gvsoc-engine](https://github.com/gvsoc/gvsoc-engine) | Simulator infrastructure, component framework and developer tutorials. |
| GVSoC runtime and runner | [pulpos](https://github.com/gvsoc/pulpos) · [gvrun](https://github.com/gvsoc/gvrun) | Target software support and build/run orchestration. |
| GVSoC user documentation | [User guide](https://gvsoc.readthedocs.io/) | Configuration, running simulations and extracting results. |
| GVSoC developer documentation | [Developer guide](https://gvsoc-developer.readthedocs.io/en/latest/) | Modeling systems and components, bindings, instrumentation and hands-on tutorials. |
| GVSoC research paper (Bruschi et al.) | [Paper](https://arxiv.org/abs/2201.08166) | Simulator design, timing methodology, calibration and limitations. |
| Local learning notes | [Installation guide](../How-To-Install-GVSoC/) · [GVSoC tutorials](../How-To-Use-GVSoC/) | Previously completed hands-on installation and modeling work. |
| Roofline model | [Original paper](https://doi.org/10.1145/1498765.1498785) | Connect compute throughput and memory bandwidth to workload arithmetic intensity during later analysis. |

**Usage notes:** Read the papers and architecture diagrams first; consult the reference manuals and source files when a specific question arises. The online GVSoC paths are upstream references, not a guarantee of identical availability in the local installation. Check `git submodule status pulp` and the local target files before running, and avoid unnecessary upgrades. Existing targets are confirmed in upstream source, but attention porting, FP32/BLAS support, full-workload memory placement, runtime and profiling feasibility still require validation. Snitch v2's large addressable memory is a testbench model, not automatically realistic HBM timing.
