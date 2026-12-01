#!/usr/bin/env bash
set -euo pipefail
project=$(cd -- "$(dirname -- "$0")" && pwd)
framework=$(cd -- "${GVSOC_ROOT:-$project/..}" && pwd)
work=$project/build
results=$project/artifacts
export PATH="$framework/.venv/bin:$work/install/bin:$PATH"
export PYTHONDONTWRITEBYTECODE=1
mkdir -p "$results"
cd "$results"
timeout "${RUN_TIMEOUT:-60s}" "$work/install/bin/gvrun" \
    --target-dir="$project" --target=dpc_soc --work-dir="$results" \
    --parameter binary="$work/dot.elf" run --power --vcd --event-format=vcd \
    --trace='/cpu/insn$' --trace='/cpu/mac_timing$' --trace='/dpc/trace$' --trace-level=debug \
    --event='/cpu/pc$' --event='/cpu/asm$' --event='/cpu/label$' \
    --event='/cpu/mac_.*' --event='/cpu/regfile/x5$' --event='/dpc/.*' \
    --event='/cpu_clock/period$' --event='/dpc_clock/period$' --event='/cpu/.*power_trace$' \
    > simulation.log 2>&1
