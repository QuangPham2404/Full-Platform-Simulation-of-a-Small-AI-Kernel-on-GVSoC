# RV64 vector dot-product accelerator in GVSoC

The project runs a bare-metal RISC-V test application on a timed RV64 ISS. The SoC uses a 100 MHz CPU, a 1 MiB RAM, a router and a 50 MHz memory-mapped dot-product accelerator (DPC). See [REPORT.md](REPORT.md) for design decisions and validation results.

## Build and run

Use the GVSoC checkout identified in the report, initialized with its submodules and build dependencies. The scripts use its `.venv/bin` and `riscv/bin` when present. A separately configured environment works if the GVSoC Python dependencies and GNU RV64 cross-compiler are already available. The tested toolchain is GNU RISC-V GCC 14.2.0.

Run from this project directory.

```bash
./build.sh > artifacts/build.log 2>&1
./run.sh
python3 verify.py | tee artifacts/verification.log
```

`GVSOC_ROOT` defaults to the project directory's parent. Set it to an alternate GVSoC checkout as needed. Set `JOBS` to change build parallelism (default 8) and `RUN_TIMEOUT` to change the simulation timeout (default 60 seconds). The build uses a project-local snapshot of the committed GVSoC core, plus the framework engine and other modules from the selected checkout. Generated binaries, model libraries, CMake state and compiler cache live in `build/`. The simulator refreshes files in `artifacts/`.

## Inspect the outputs

| File | Contents |
|---|---|
| [simulation.log](artifacts/simulation.log) | Application output, full CPU instruction trace, MAC issue/writeback and DPC activity |
| [all.vcd](artifacts/all.vcd) | CPU instruction and register events, MMIO, DPC state and accumulator, clocks and power |
| [mmio.csv](artifacts/mmio.csv) | Cross-checked MMIO requests, responses, addresses and values |
| [dpc_mac.csv](artifacts/dpc_mac.csv) | Cross-checked DPC step times and accumulator values |
| [cpu_mac.csv](artifacts/cpu_mac.csv) | Cross-checked CPU MAC issue and writeback times and values |
| [power_report.csv](artifacts/power_report.csv) | GVSoC's native power report |
| [disassembly.txt](artifacts/disassembly.txt) | ELF disassembly. Binutils renders the custom instruction as an encoded word |
| [verification.log](artifacts/verification.log) | Automated checks and measured simulation values |

Open `artifacts/all.vcd` in a VCD viewer. For the CPU dependency probe, inspect `cpu.pc`, `cpu.label`, `cpu.mac_issue`, `cpu.mac_writeback`, `cpu.mac_value` and `cpu.regfile.x5` around 190–230 ns. For the baseline accelerator run, inspect the `dpc` scope around 10,000–10,880 ns. MMIO issue and response signals carry matching transaction IDs. `dpc.computing` delimits each compute window, and `dpc.mac_count` marks every step even when the accumulator value repeats.

Use `dot_dpc.cpp` for the accelerator, `dpc_soc.py` for topology and power configuration, `dot_cpu.cpp` and `dot_mac.hpp` for the ISA extension, and `start.S` and `main.c` for the application.
