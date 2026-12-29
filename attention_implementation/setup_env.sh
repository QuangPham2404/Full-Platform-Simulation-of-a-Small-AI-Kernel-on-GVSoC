#!/usr/bin/env bash
# Project-local setup for Ubuntu 24.04 x86-64; needs no root access.
#   .venv/  Python environment with CPU-only PyTorch
#   .deps/  OpenBLAS (cblas.h + library) unpacked from the Ubuntu packages
# Not needed if PyTorch is available and libopenblas-dev is installed system-wide.
set -euo pipefail
cd "$(dirname "$0")"

[ -d .venv ] || python3 -m venv .venv
.venv/bin/python -m pip --version >/dev/null 2>&1 || .venv/bin/python -m ensurepip
.venv/bin/python -m pip install -r requirements.txt

mkdir -p .deps/debs
(cd .deps/debs && apt-get download libopenblas0-pthread libopenblas-pthread-dev libgfortran5)
for package in .deps/debs/*.deb; do dpkg -x "$package" .deps; done
