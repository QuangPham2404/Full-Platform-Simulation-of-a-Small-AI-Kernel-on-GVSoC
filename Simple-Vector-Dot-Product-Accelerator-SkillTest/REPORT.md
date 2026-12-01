# GVSoC vector dot-product verification report

The simulation passed the three numerical tests. The instruction trace and VCD agree on all 51 CPU MAC completions, 115 DPC MMIO transactions and 48 DPC MAC steps. The CPU MAC result became available after 20 ns. Each DPC computation took 320 ns and each legal DPC MMIO transaction took 100 ns.

## Architecture and implementation

| Component | Configuration |
|---|---|
| CPU | Timed, in-order GVSoC RV64IM ISS with CSR support and a project-local MAC extension, 100 MHz |
| RAM | 1 MiB at `0x00000000`; ELF entry `0x1000`; stack grows down from `0x00100000` |
| Interconnect | GVSoC router shared by CPU instruction fetch, data accesses, debug access and the ELF loader |
| Accelerator | DPC at `0x20000000`, 50 MHz, two 16-word input banks and a 32-bit unsigned accumulator |

The DPC accepts aligned 32-bit accesses to the following offsets.

| Offset | Access | Meaning |
|---|---|---|
| `0x00–0x3c` | Write | Vector A, indices 0–15 |
| `0x40–0x7c` | Write | Vector B, indices 0–15 |
| `0x80` | Write | 1 starts a job while idle or done. 0 acknowledges completion and returns to idle. Vector and control writes during BUSY have no side effects. |
| `0x84` | Read | IDLE = 0, BUSY = 1, DONE = 2 |
| `0x88` | Read | Final result in DONE, zero in other states |

The DPC returns a deferred GVSoC I/O response. A time event applies a transport delay of five periods of the DPC clock, so requests arriving on either CPU phase see the same 100 ns delay. Register accesses take effect at the response. START sets BUSY and schedules the next DPC edge to begin computation. The first MAC result appears one edge after computation starts. Every following edge produces one accumulation, and the 16th edge makes the result and DONE visible.

The CPU decodes `mac rd, rs1, rs2` as a custom-0 R-type instruction with funct7 `0x2a` and funct3 `0`. The handler reads the old destination as an implicit operand and computes an XLEN-wide unsigned multiply and add modulo 2⁶⁴. The handler samples operands at issue and marks the destination unavailable. A CPU clock callback writes the register and restores its availability exactly two edges later, before dependent instructions issue on that edge. Writes to `x0` are discarded. The application independently runs the CPU MAC loop and reduces its result modulo 2³² before comparing with the DPC and a C reference. This implements the CPU instruction's architectural width while preserving 32-bit wraparound for the dot-product comparison.

## Functional results

| Test | Inputs | Expected | CPU | DPC | Status |
|---|---|---:|---:|---:|---|
| Baseline | A = 1 through 16, B = all ones | 136 | 136 | 136 | Passed |
| Wraparound | A[i] = `0xffffffff - i`, B[i] = `0x80000001 + i` | `0xfffffa28` | `0xfffffa28` | `0xfffffa28` | Passed |
| Zero vector | A = 1 through 16, B = all zeros | 0 | 0 | 0 | Passed |
| CPU register probe | 64-bit operand, `rd = rs1` alias, implicit old-destination RAW dependency, explicit ADDI consumer, and `x0` write | `0x000000040000000a` | `0x000000040000000a` | — | Passed |

The baseline accumulator trace is `1, 3, 6, 10, 15, 21, 28, 36, 45, 55, 66, 78, 91, 105, 120, 136`. The verifier checks all intermediate values for all three cases against independently computed Python results, including every unchanged zero accumulation. It checks the actual MMIO vector writes, returned statuses and result values, and all CPU MAC writeback values. [Instruction and application log](artifacts/simulation.log) · [DPC MAC evidence](artifacts/dpc_mac.csv) · [CPU MAC evidence](artifacts/cpu_mac.csv)

## Timing and waveform evidence

| Requirement | Expected | Observed | Status |
|---|---|---|---|
| Clock periods | CPU 10 ns, DPC 20 ns | Both period signals match | Passed |
| MMIO service latency | 5 DPC cycles, 100 ns | 115 of 115 requests, issued on both CPU phases relative to the DPC | Passed |
| DPC computation | 16 steps, one per 20 ns, total 320 ns | 48 steps across three 320 ns windows | Passed |
| DPC states | IDLE → BUSY → DONE, then IDLE on acknowledge | All observed transitions match. Software sampled all three states. | Passed |
| CPU MAC result availability | 2 CPU cycles, 20 ns | 51 out of 51 writeback events at issue + 20 ns. Dependent instructions consume results on the writeback edge. | Passed |
| Trace and VCD agreement | CPU instructions, MMIO, states, accumulator and compute boundaries observable | Matched raw VCD changes and instruction/component log events by timestamp and value | Passed |

| Case | START issued (ns) | BUSY and START response (ns) | Compute start (ns) | DONE (ns) | Compute (ns) |
|---|---:|---:|---:|---:|---:|
| Baseline | 10,000 | 10,100 | 10,120 | 10,440 | 320 |
| Wraparound | 23,890 | 23,990 | 24,000 | 24,320 | 320 |
| Zero vector | 37,590 | 37,690 | 37,700 | 38,020 | 320 |

In the baseline, the first DPC MAC step appears at 10,140 ns and the last at 10,440 ns. A status read completing at 10,440 ns samples BUSY because its response callback runs before the final DPC edge callback at that timestamp. The next status read completes at 10,650 ns and samples DONE. VCD `dpc.mmio_data` records the returned BUSY value alongside the transition to DONE at the same timestamp. The baseline result read returns 136 at 10,880 ns. [MMIO evidence](artifacts/mmio.csv) · [VCD](artifacts/all.vcd)

At 190 ns the first probe MAC issues at PC `0x105c`. The `x5` waveform still holds `0x0000000100000000` at 200 ns. At 210 ns it changes to `0x0000000400000000` and the dependent MAC at PC `0x1060` consumes that value as old `rd`. At 230 ns the second writeback produces `0x0000000400000009`, and the ADDI at PC `0x1064` reads it on the same edge. The stock instruction trace displays registers at issue, so the dedicated writeback events and `x5` waveform provide the completion evidence. [CPU MAC evidence](artifacts/cpu_mac.csv) · [VCD](artifacts/all.vcd)

## Illustrative power

The models use a fixed 1.2 V and 25 °C, matching the engine's default operating point and the single entry in each illustrative power table. CPU dynamic power comes from a fixed 10 pJ charge per executed instruction, including MAC, and leakage is 200 µW. The DPC charges 4 pJ per completed MMIO transaction, draws 1.00 mW of dynamic background power during computation, and leaks 50 µW throughout the run. The model uses uniform instruction/MMIO energy and a constant compute plateau. It abstracts data-dependent switching and regulator or clock-tree losses.

Averages cover the 42,510 ns simulation from time zero through program exit.

| Component | Static (mW) | Dynamic (mW) | Total (mW) |
|---|---:|---:|---:|
| CPU | 0.200000000 | 0.595859798 | 0.795859798 |
| DPC | 0.050000000 | 0.033403905 | 0.083403905 |
| CPU + DPC | 0.250000000 | 0.629263703 | 0.879263703 |

The CPU instruction trace counts 2,533 instructions, yielding 25,330 pJ of modeled dynamic energy. The DPC computation windows contribute 320 pJ per job and 960 pJ across the run. Its 115 MMIO completions contribute 460 pJ. These energies divided by the run duration reproduce the native component averages to their printed precision. The DPC dynamic-power waveform shows 1.00 mW during the compute windows and rises to 1.20 mW for overlapping MMIO activity. The DPC's modeled total during compute without an MMIO pulse is 1.05 mW. [Native report](artifacts/power_report.csv) · [VCD](artifacts/all.vcd) · [Verification output](artifacts/verification.log)

The combined figure sums the two validated component rows and covers the CPU and DPC only. These values are illustrative simulation estimates. The raw GVSoC hierarchy-root row reports 0.876440837 mW, which is 0.002822866 mW below the component sum (120 pJ over the run). The aggregate row fails reconciliation. The discrepancy's root cause remains unverified. The component rows independently reconcile with their modeled energies, and the project does not use the hierarchy-root row for its combined result.

## Framework versions and sources

| Repository | Revision |
|---|---|
| GVSoC checkout | `d66f7587c4b7709ffcc805c960acc18f994614be` |
| GVSoC core | `6ea97f10fc7142b1a7891261b8e916e172edf9f9` |
| GVSoC engine | `9254729cda81dc7eae88d9e4057c319bd53feb4d` |
| gvrun | `e9030b5b9aa963dd4e820ad71676cc02ddb` |

The build used Python 3.12.3, CMake 3.28.3, host GCC 13.3.0 and RISC-V GCC 14.2.0. Local framework sources consulted include the official clock, I/O request, ISA timing and power tutorials and the runtime implementations below.

- System bindings and ELF boot. [ISS generator](../core/models/cpu/iss/riscv.py) · [Router](../core/models/interco/router.py) · [ELF loader](../core/models/utils/loader/loader.py)
- Decoder and in-order issue. [ISA generator](../core/models/cpu/iss/isa_gen/isa_gen.py) · [In-order execution](../core/models/cpu/iss/src/exec/exec_inorder.cpp) · [Register scoreboard](../core/models/cpu/iss/include/regfile_implem.hpp)
- Scheduling and deferred I/O. [Clock engine](../engine/engine/src/clock/clock_engine.cpp) · [Time events](../engine/engine/src/time/block_time.cpp) · [Deferred I/O tutorial](../engine/docs/developer_manual/tutorials/7_how_to_use_the_io_request_interface/solution/my_comp.cpp)
- Native energy accounting. [ISS timing sources](../core/models/cpu/iss/src/timing.cpp) · [Block power](../engine/engine/src/power/block_power.cpp) · [Power trace](../engine/engine/src/power/power_trace.cpp)

## Issues and verification limits

- The first build hit a read-only compiler-cache path. `build.sh` now assigns a cache inside the project. [Initial build log](artifacts/build-initial.log)
- This GVSoC revision emits ISA-subset implementation includes under an ISS v2 guard. The ISS v1 model uses `Isa.add_include` for the MAC declaration and a local wrapper for the implementation. No GVSoC framework source changes were required. The build uses committed core sources to isolate the project from pre-existing local edits. [Handler build log](artifacts/build-handler-include.log)
- RISC-V binutils required the explicit `zicsr` architecture suffix for the firmware's `mtvec` initialization. The build now specifies `rv64im_zicsr`. [Toolchain build log](artifacts/build-toolchain.log)
- GVSoC's command-line trace filter uses basic regular expressions in this version. Separate trace selectors enabled the CPU instruction and MAC timing streams, which the verifier requires alongside their VCD signals.
- Invalid accesses, writes while BUSY, reset during an in-flight transaction, and multiple bus masters contending for the DPC were outside the exercised test cases. The project uses a single CPU initiator for accelerator traffic. The modeled clock crossing uses event timing and does not implement RTL synchronizers.
- The hierarchy-root power aggregate is the only failed reconciliation. Physical power, voltage scaling and thermal behavior were unverified and are outside the scope of the illustrative models.

Build and rerun commands are in [README.md](README.md). The verifier parses the generated outputs and exits nonzero on a mismatch. [Verification script](verify.py)
