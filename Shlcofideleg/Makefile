# =====================================================================
# Shlcofideleg Extension Compliance Test
#
# Tests for the Shlcofideleg extension (LCOFI Interrupt Delegation to
# VS-mode). See DOCS/testplan/Shlcofideleg_test_plan.md for the plan.
#
# Shlcofideleg controls whether LCOFI (Local Count Overflow Interrupt)
# can be delegated from HS-mode to VS-mode via hideleg[13].
# =====================================================================

TARGET     = shlcofideleg_test.elf
ENABLE_VM  = 1
ENABLE_HYP = 1

# QEMU CPU / machine come from config/<CONFIG>/platform.mk so that a
# CONFIG=qemu-c9502 run really executes on the C9502 core model instead
# of a generic hart. Override on the command line when needed, e.g.
#   make CONFIG=qemu-c9502 qemu QEMU_CPU=max

# Spike: explicitly request RV64 + H extension support.

EXT_OBJS = \
    main.o \
    shlcofideleg_helpers.o \
    tests/test_register.o

include ../common/Makefile.common
