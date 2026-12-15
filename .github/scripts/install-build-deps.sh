#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Install the host packages needed to BUILD the simulators from source
# (install-spike.sh, install-whisper.sh).
# Usage: install-build-deps.sh
#
# Kept in one shared script rather than inside each installer so that a CI job
# runs `apt-get update` once instead of once per simulator -- that call is the
# step most exposed to Ubuntu mirror flakes (it exits 100 and fails the job when
# a mirror is mid-sync), and every simulator that runs in the same job used to
# duplicate it. ci.yml folds this file's hash into the Spike/Whisper cache keys,
# so changing the dependency set rebuilds both simulators.
#
# Per-simulator needs (union installed below):
#   spike   : build-essential
#             device-tree-compiler  - spike shells out to dtc at RUN time to
#                                     compile the device tree it generates, so
#                                     this is a build-host and runtime dep
#             libboost-dev, libboost-regex-dev - spike links libboost_regex
#                                     dynamically (fails to load without it)
#             libboost-system-dev   - satisfies the AX_BOOST_ASIO autoconf macro
#                                     which probes for libboost_system even
#                                     though ASIO is header-only since Boost
#                                     1.69. See:
#                                     https://github.com/riscv-software-src/riscv-isa-sim/issues/1289
#   whisper : build-essential
#             libboost-dev, libboost-program-options-dev - whisper's GNUmakefile
#                                     defaults to STATIC_LINK=1, so
#                                     libboost_program_options.a is linked
#                                     statically and the binary ends up with no
#                                     Boost runtime dependency
#             zlib1g-dev            - whisper links -lz
#
# Sail is deliberately absent: it is a pre-built binary release whose only
# dynamic dependencies are libc/libm/libpthread.

set -euo pipefail

sudo apt-get update
sudo apt-get install -y \
    build-essential \
    device-tree-compiler \
    libboost-dev \
    libboost-program-options-dev \
    libboost-regex-dev \
    libboost-system-dev \
    zlib1g-dev
