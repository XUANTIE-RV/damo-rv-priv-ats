#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Jordan Carlin jcarlin@hmc.edu April 2026
# Install Whisper RISC-V ISA Simulator from source
# Usage: install-whisper.sh <install-dir>
# Requires an ubuntu-24.04 (or newer) host: see the compiler note below.
# Update WHISPER_COMMIT to rebuild with a newer version (cache key is derived from this script's hash).

set -euo pipefail

INSTALL_DIR="${1:?Usage: install-whisper.sh <install-dir>}"
WHISPER_COMMIT="f989924823fa6fb8c5c1116b8a81930a813a5a15"

# ---- Build dependencies ------------------------------------------------------
# g++ >= 13 per whisper's README for the pinned commit; the hard floor is
# libstdc++ 12, because whisper.cpp constructs a std::string from a
# std::views::split subrange and that only compiles against the P2210R2
# split_view (inner range = subrange, so begin()/end() share a type) which
# libstdc++ 12+ provides even in C++20 mode. libstdc++ 11 leaves the inner
# end() as default_sentinel_t and basic_string has no (iterator, sentinel)
# constructor, so the build dies on whisper.cpp with exit code 2. This script
# therefore runs on ubuntu-24.04 (g++ 13.3) and uses the image default compiler.
# Boost >= 1.75 headers + program_options (noble ships 1.83) and zlib (whisper
# links -lz). Whisper's GNUmakefile defaults to STATIC_LINK=1, so
# libboost_program_options.a is linked statically and, together with
# -static-libstdc++ from EXTRA_LIBS, the binary has no Boost/libstdc++ runtime
# dependency.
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
