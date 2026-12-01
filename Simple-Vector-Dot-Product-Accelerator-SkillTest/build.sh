#!/usr/bin/env bash
set -euo pipefail
project=$(cd -- "$(dirname -- "$0")" && pwd)
framework=$(cd -- "${GVSOC_ROOT:-$project/..}" && pwd)
work=$project/build
mkdir -p "$work/core"
export PATH="$framework/.venv/bin:$framework/riscv/bin:$PATH"
export PYTHONDONTWRITEBYTECODE=1
export CCACHE_DIR="$work/ccache"
# Use the committed framework core to isolate the decoder from local edits.
git -C "$framework/core" archive HEAD | tar -x -C "$work/core"
modules="$framework/engine/python;$work/core/models;$framework/pulp;$framework/pulp/targets;$framework/gvrun/python;$framework/config_tree;$project"
make -C "$framework" build TARGETS=dpc_soc MODULES="$project" \
    GVSOC_MODULES="$modules" BUILDDIR="$work/framework" INSTALLDIR="$work/install" \
    CMAKE_FLAGS="-j ${JOBS:-8}"
riscv64-unknown-elf-gcc -march=rv64im_zicsr -mabi=lp64 -O2 -g -ffreestanding \
    -nostdlib -nostartfiles -mno-relax -Wl,--build-id=none -T "$project/link.ld" \
    "$project/start.S" "$project/main.c" -o "$work/dot.elf"
riscv64-unknown-elf-objdump -d "$work/dot.elf" > "$project/artifacts/disassembly.txt"
