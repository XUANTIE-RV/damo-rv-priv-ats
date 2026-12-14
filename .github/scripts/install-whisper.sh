#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Jordan Carlin jcarlin@hmc.edu April 2026
# Install Whisper RISC-V ISA Simulator from source
# Usage: install-whisper.sh <install-dir>
# Update WHISPER_COMMIT to rebuild with a newer version (cache key is derived from this script's hash).

set -euo pipefail

INSTALL_DIR="${1:?Usage: install-whisper.sh <install-dir>}"
WHISPER_COMMIT="f989924823fa6fb8c5c1116b8a81930a813a5a15"

# ---- Build dependencies ------------------------------------------------------
# g++ >= 11 (whisper builds with -std=c++20), Boost headers + program_options,
# and zlib (whisper links -lz). Whisper's GNUmakefile defaults to STATIC_LINK=1,
# so libboost_program_options.a is linked statically and the resulting binary
# has no Boost runtime dependency.
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    libboost-dev \
    libboost-program-options-dev \
    zlib1g-dev

git clone https://github.com/tenstorrent/whisper.git
cd whisper
git checkout "$WHISPER_COMMIT"
make -j"$(nproc)"
mkdir -p "$INSTALL_DIR/bin"
cp build-Linux/whisper "$INSTALL_DIR/bin/"
