#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Jordan Carlin jcarlin@hmc.edu April 2026
# Install Spike RISC-V ISA Simulator from source
# Usage: install-spike.sh <install-dir>
# Update SPIKE_COMMIT to rebuild with a newer version (cache key is derived from this script's hash).

set -euo pipefail

INSTALL_DIR="${1:?Usage: install-spike.sh <install-dir>}"
SPIKE_COMMIT="5ef276637ac0f634753b0973d069c8405d685eb6"

# ---- Build dependencies ----------------------------------------------------
# libboost-system-dev: satisfies the AX_BOOST_ASIO autoconf macro which
# probes for libboost_system even though ASIO is header-only since Boost 1.69.
# See: https://github.com/riscv-software-src/riscv-isa-sim/issues/1289
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    device-tree-compiler \
    libboost-dev \
    libboost-system-dev \
    libboost-regex-dev

git clone https://github.com/riscv/riscv-isa-sim.git --recurse-submodules
cd riscv-isa-sim
git checkout "$SPIKE_COMMIT"
mkdir build && cd build
../configure --prefix="$INSTALL_DIR"
make -j"$(nproc)"
make install
