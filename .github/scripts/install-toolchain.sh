#!/usr/bin/env bash
# Install a pre-built RISC-V cross toolchain (GCC or Clang/LLVM) from
# riscv-collab/riscv-gnu-toolchain releases.
# Usage: install-toolchain.sh <gcc|clang> <install-dir>
# Update TOOLCHAIN_VERSION to track a newer release; the CI cache key is
# derived from this script's content hash, so any edit auto-invalidates it.

set -euo pipefail

TOOL="${1:?Usage: install-toolchain.sh <gcc|clang> <install-dir>}"
INSTALL_DIR="${2:?Usage: install-toolchain.sh <gcc|clang> <install-dir>}"
TOOLCHAIN_VERSION="2026.06.06"
# Upstream publishes one prebuilt tarball per Ubuntu LTS it builds on. Track the
# CI runner image (see .github/workflows/ci.yml) so the cross toolchain matches
# the glibc/libstdc++ generation of the runner it executes on.
TOOLCHAIN_HOST_OS="ubuntu-24.04"

# Map toolchain name to release asset suffix:
#   gcc   -> riscv64-elf-ubuntu-24.04-gcc.tar.xz
#   clang -> riscv64-elf-ubuntu-24.04-llvm.tar.xz
if [ "$TOOL" = "clang" ]; then
    ASSET_SUFFIX="llvm"
else
    ASSET_SUFFIX="$TOOL"
fi

# ---- Dependencies -----------------------------------------------------------
# None to install: curl, tar and xz-utils (what `tar xvJ` needs) are all
# preinstalled on the GitHub ubuntu-24.04 image, so this script deliberately has
# no apt step. The `apt-get update` that used to sit here was a pure flake
# source: it only ever ran on a toolchain cache miss, which is exactly when all
# six matrix jobs hit the Ubuntu mirror at once, and a mid-sync mirror made it
# exit 100 and fail the job before the download even started.

# ---- Download and extract ---------------------------------------------------
mkdir -p "$INSTALL_DIR"
curl --fail --location --retry 5 --retry-all-errors --retry-delay 5 \
    "https://github.com/riscv-collab/riscv-gnu-toolchain/releases/download/${TOOLCHAIN_VERSION}/riscv64-elf-${TOOLCHAIN_HOST_OS}-${ASSET_SUFFIX}.tar.xz" \
    | tar xvJ --directory="$INSTALL_DIR" --strip-components=1
