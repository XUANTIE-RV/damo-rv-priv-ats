# Spike RISC-V ISA simulator platform configuration

# Cross compiler
CROSS_COMPILER ?= riscv64-unknown-elf-

# Spike simulator configuration
SPIKE ?= spike

# The launch ISA string is the unified SPIKE_ISA in common/Makefile.common
# (single source for every suite; it must carry smaia/ssaia/h for the AIA
# boot path). SPIKE_OPTS is a framework hook for extra launch options
# (e.g. aia.imsic sets -p2); do not assemble --isa/$(TARGET) here.

# Memory base (Spike default)
MEM_BASE ?= 0x80000000
