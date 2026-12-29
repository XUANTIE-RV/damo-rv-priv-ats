# =====================================================================
# Top-level Makefile for RISC-V Privilege Test Framework
#
# Usage:
#   make                    # Print help
#   make <group>_group      # Build one group
#                           #   groups: hyp ss sv
#   make all                # Build ALL extensions
#   make Sv39               # Build a single extension
#   make spike              # Run all on Spike
#   make spike-Sv39         # Run one on Spike
#   make sail-Sv39          # Run one on Sail
#   make qemu-Sv39          # Run one on QEMU
#   make whisper-<ext>      # Run one on Whisper
#   make clean              # Clean all
#   make udb_header CONFIG=<platform>
#                           # Regenerate config/<platform>/rvtest_config.h
#                           #   from config/<platform>/<platform>.yaml
#
# Every recursive build passes -B (unconditional rebuild) by default;
# use FORCE_REBUILD=0 for incremental builds.
# =====================================================================

# =====================================================================
# Extension groups
#
# Only suites that are published to the open-source repository are
# listed here.  A suite that is not published is built directly from
# its own directory (cd <suite> && make).
# =====================================================================

# --- Hypervisor extensions ---
HYP_BASE_GROUP = Hypervisor_CSR Hypervisor_Interrupts Hypervisor_Exceptions Sha Shcounterenw Shgatpa Shlcofideleg Shtvala Shvstvala Shvsatpa Shvstvecd
HYP_VM_GROUP   = Sv39x4 Sv48x4 Sv57x4 \
                 Sv39x4_Sv39 Sv39x4_Sv48 Sv39x4_Sv57 \
                 Sv48x4_Sv39 Sv48x4_Sv48 Sv48x4_Sv57 \
                 Sv57x4_Sv39 Sv57x4_Sv48 Sv57x4_Sv57
HYP_SM_GROUP   = Hypervisor_Smcntrpmf Hypervisor_Smcsrind Hypervisor_Smmpm Hypervisor_Smnpm Hypervisor_Smstateen Hypervisor_PMP
HYP_SS_GROUP   = Hypervisor_Ssccfg Hypervisor_Ssccptr Hypervisor_Sscofpmf Hypervisor_Sscsrind Hypervisor_Ssdbltrp Hypervisor_Ssnpm Hypervisor_Ssqosid Hypervisor_Ssstateen Hypervisor_Sstc Hypervisor_Sstvala
HYP_SV_GROUP   = Hypervisor_Svadu Hypervisor_Svinval Hypervisor_Svnapot Hypervisor_Svpbmt
HYP_ZI_GROUP   = Hypervisor_Zicbom Hypervisor_Zicbop Hypervisor_Zicboz Hypervisor_Zicfilp Hypervisor_Zicfiss Hypervisor_Zkr Hypervisor_Zihintntl Hypervisor_Zicntr Hypervisor_Zihpm Hypervisor_Vector
HYP_ZA_GROUP   = Hypervisor_Zalrsc Hypervisor_Zaamo Hypervisor_Zacas Hypervisor_Zabha Hypervisor_Zalasr Hypervisor_Zawrs
HYP_ZC_GROUP   = Hypervisor_Zca

# Union of all Hypervisor groups
HYP_GROUP = $(HYP_BASE_GROUP) $(HYP_VM_GROUP) $(HYP_SM_GROUP) $(HYP_SS_GROUP) \
            $(HYP_SV_GROUP) $(HYP_ZI_GROUP) $(HYP_ZA_GROUP) $(HYP_ZC_GROUP)

# --- Supervisor extensions ---
SS_GROUP  = Ssccptr Sscsrind Ssdbltrp Ssstateen Sstc Sstvala Sstvecd
SV_GROUP  = Sv39 Sv48 Sv57 Svadu Svnapot Svinval Svpbmt

# All extensions (union of groups)
EXTENSIONS = $(HYP_GROUP) $(SS_GROUP) $(SV_GROUP)

# Forward all variables to sub-makes
MAKE_VARS = $(if $(XLEN),XLEN=$(XLEN)) \
            $(if $(CONFIG),CONFIG=$(CONFIG)) \
            $(if $(CROSS_COMPILER),CROSS_COMPILER=$(CROSS_COMPILER)) \
            $(if $(TOOLCHAIN),TOOLCHAIN=$(TOOLCHAIN)) \
            $(if $(LOG_LEVEL),LOG_LEVEL=$(LOG_LEVEL)) \
            $(if $(SAIL),SAIL=$(SAIL)) \
            $(if $(SPIKE),SPIKE=$(SPIKE)) \
            $(if $(SPIKE_ISA),SPIKE_ISA=$(SPIKE_ISA)) \
            $(if $(WHISPER),WHISPER=$(WHISPER))

# Force a full rebuild inside every extension directory by default.
#
# -B reaches the innermost build because GNU make exports MAKEFLAGS to
# sub-makes, so the suite objects and the shared common/ objects are both
# recompiled with the current flags and written back over any residue.
# Note that -B never deletes anything: stale objects left behind by renamed
# or removed sources, and a .d file that names a vanished prerequisite,
# still require "make clean".
# Set FORCE_REBUILD=0 (or false/no) for incremental builds.
FORCE_REBUILD ?= 1
ifeq ($(filter 0 false no,$(FORCE_REBUILD)),)
REBUILD_FLAG = -B
else
REBUILD_FLAG =
endif

# Generate sail-<ext>, spike-<ext>, qemu-<ext>, and whisper-<ext> targets
SAIL_TARGETS  = $(addprefix sail-,$(EXTENSIONS))
SPIKE_TARGETS = $(addprefix spike-,$(EXTENSIONS))
QEMU_TARGETS  = $(addprefix qemu-,$(EXTENSIONS))
WHISPER_TARGETS = $(addprefix whisper-,$(EXTENSIONS))

.PHONY: help all clean sail spike qemu whisper udb_header \
        hyp_group ss_group sv_group \
        $(EXTENSIONS) $(SAIL_TARGETS) $(SPIKE_TARGETS) $(QEMU_TARGETS) $(WHISPER_TARGETS)

# Default target: print usage help
.DEFAULT_GOAL := help

help:
	@echo "====================================================================="
	@echo "  RISC-V Privilege Test Framework - Build System"
	@echo "====================================================================="
	@echo ""
	@echo "  Group targets:"
	@echo "    make hyp_group        Build all Hypervisor extensions"
	@echo "    make ss_group         Build Supervisor (Ss*) extensions"
	@echo "    make sv_group         Build Supervisor VM (Sv*) extensions"
	@echo "    make all              Build ALL extensions"
	@echo ""
	@echo "  Single extension:"
	@echo "    make <ext>            Build one (e.g., make Sv39, make Sstc)"
	@echo ""
	@echo "  Simulator targets:"
	@echo "    make spike            Run all on Spike"
	@echo "    make spike-<ext>      Run one on Spike (e.g., make spike-Sv39)"
	@echo "    make sail             Run all on Sail"
	@echo "    make sail-<ext>       Run one on Sail"
	@echo "    make qemu-<ext>       Run one on QEMU"
	@echo "    make whisper           Run all on Whisper"
	@echo "    make whisper-<ext>     Run one on Whisper (e.g., make whisper-Sv39)"
	@echo ""
	@echo "  Options:"
	@echo "    XLEN=32|64            Architecture (default: 64)"
	@echo "    CROSS_COMPILER=...    Toolchain prefix (e.g., riscv64-unknown-elf-)"
	@echo "    TOOLCHAIN=gcc|clang   Compiler backend (default: gcc)"
	@echo "    CONFIG=...            Target configuration"
	@echo "    LOG_LEVEL=1-6         Verbosity (default: 3)"
	@echo "    FORCE_REBUILD=0|1     Pass -B to every suite build (default: 1)"
	@echo ""
	@echo "  Maintenance:"
	@echo "    make clean            Clean all build artifacts"
	@echo ""
	@echo "  Config header regeneration:"
	@echo "    make udb_header CONFIG=<platform>"
	@echo "                          Regenerate config/<platform>/rvtest_config.h"
	@echo "                          from the UDB YAML config/<platform>/<platform>.yaml"
	@echo "                          (needs the sibling riscv-arch-test checkout and uv)"
	@echo "====================================================================="

all: $(EXTENSIONS)

# Group build targets
hyp_group: $(HYP_GROUP)
ss_group:  $(SS_GROUP)
sv_group:  $(SV_GROUP)

$(EXTENSIONS):
	$(MAKE) $(REBUILD_FLAG) -C $@ $(MAKE_VARS)

clean:
	@for ext in $(EXTENSIONS); do \
		if [ -d $$ext ]; then \
			$(MAKE) -C $$ext clean $(MAKE_VARS); \
		else \
			echo "Skipping $$ext (directory not found)"; \
		fi; \
	done
	find common -name "*.o" -type f -delete
	# Clean residual build artifacts in directories not listed in EXTENSIONS
	# NOTE: ./SPEC is excluded from all cleanup below (never touch SPEC folder)
	find . -name "*.o" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.d" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.asm" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.sym" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.elf" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.bin" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.trace" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete
	find . -name "*.rvvi" -not -path "./.git/*" -not -path "./SPEC/*" -type f -delete

# Build and run all extensions on Sail simulator (sequentially)
sail:
	@for ext in $(EXTENSIONS); do \
		echo "========== Sail: $$ext =========="; \
		$(MAKE) $(REBUILD_FLAG) -C $$ext sail $(MAKE_VARS) || exit 1; \
	done

# Build and run a single extension on Sail (e.g., make sail-Sv39)
$(SAIL_TARGETS):
	$(MAKE) $(REBUILD_FLAG) -C $(patsubst sail-%,%,$@) sail $(MAKE_VARS)

# Build and run all extensions on Spike simulator (sequentially)
spike:
	@for ext in $(EXTENSIONS); do \
		echo "========== Spike: $$ext =========="; \
		$(MAKE) $(REBUILD_FLAG) -C $$ext spike $(MAKE_VARS) || exit 1; \
	done

# Build and run a single extension on Spike (e.g., make spike-Sv39)
$(SPIKE_TARGETS):
	$(MAKE) $(REBUILD_FLAG) -C $(patsubst spike-%,%,$@) spike $(MAKE_VARS)

# Build and run a single extension on QEMU (e.g., make qemu-Sv39)
$(QEMU_TARGETS):
	$(MAKE) $(REBUILD_FLAG) -C $(patsubst qemu-%,%,$@) qemu $(MAKE_VARS)

# Build and run all extensions on Whisper simulator (sequentially)
whisper:
	@for ext in $(EXTENSIONS); do \
		echo "========== Whisper: $$ext =========="; \
		$(MAKE) $(REBUILD_FLAG) -C $$ext whisper $(MAKE_VARS) || exit 1; \
	done

# Build and run a single extension on Whisper (e.g., make whisper-Sv39)
$(WHISPER_TARGETS):
	$(MAKE) $(REBUILD_FLAG) -C $(patsubst whisper-%,%,$@) whisper $(MAKE_VARS)

# =====================================================================
# UDB config header regeneration
#
# config/<platform>/rvtest_config.h is a generated file: it is derived
# from the UDB config YAML config/<platform>/<platform>.yaml.  This
# target re-runs that generation with the act.parse_udb_config helper
# from the sibling riscv-arch-test checkout and overwrites the C header
# in place, so a YAML edit and the header stay in sync.
#
# The helper writes three files (rvtest_config.h, rvtest_config.svh,
# extensions.txt) into a scratch dir; this repo consumes only the C
# header, the other two stay in the scratch dir for inspection.
#
# CONFIG is mandatory: without it this target does not know which
# platform YAML to read or which header to overwrite.
#
# Usage: make udb_header CONFIG=<platform>
# =====================================================================

# Sibling checkout providing the "act" python package (a uv workspace).
UDB_ACT_REPO ?= ../riscv-arch-test
# Scratch dir for the generated files; tmp/ is git-ignored.
UDB_WORK_DIR ?= tmp/udb/$(CONFIG)/env
# Header consumed by this repo (force-included by common/Makefile.common).
UDB_HEADER   = config/$(CONFIG)/rvtest_config.h
UDB_YAML     = config/$(CONFIG)/$(CONFIG).yaml

udb_header:
	@if [ -z "$(CONFIG)" ]; then \
		echo "ERROR: udb_header requires CONFIG=<platform>"; \
		echo "       e.g. make udb_header CONFIG=qemu-rv64-max"; \
		echo "       platforms with a UDB YAML under config/:"; \
		for d in config/*/; do \
			p=$$(basename $$d); \
			[ -f "config/$$p/$$p.yaml" ] && echo "         $$p"; \
		done; \
		exit 1; \
	fi
	@if [ ! -f "$(UDB_YAML)" ]; then \
		echo "ERROR: UDB config YAML not found: $(UDB_YAML)"; \
		echo "       CONFIG=$(CONFIG) has no <platform>.yaml to regenerate from"; \
		exit 1; \
	fi
	@if [ ! -d "$(UDB_ACT_REPO)" ]; then \
		echo "ERROR: riscv-arch-test checkout not found at $(UDB_ACT_REPO)"; \
		echo "       clone it next to this repo, or pass UDB_ACT_REPO=<path>"; \
		exit 1; \
	fi
	@if ! command -v uv >/dev/null 2>&1; then \
		echo "ERROR: 'uv' not found in PATH; it runs the riscv-arch-test python env"; \
		exit 1; \
	fi
	@mkdir -p $(UDB_WORK_DIR)
	@echo "Generating UDB outputs for CONFIG=$(CONFIG) ..."
	uv run --project $(UDB_ACT_REPO) python -c "from pathlib import Path; from act.parse_udb_config import write_udb_outputs; write_udb_outputs(Path('$(UDB_YAML)'), Path('$(UDB_WORK_DIR)'), 'manual')"
	@cp -f $(UDB_WORK_DIR)/rvtest_config.h $(UDB_HEADER)
	@echo "Updated $(UDB_HEADER) from $(UDB_YAML)"
	@echo "  also generated (left in $(UDB_WORK_DIR)): rvtest_config.svh, extensions.txt"
	@echo "  review with: git diff -- $(UDB_HEADER)"
