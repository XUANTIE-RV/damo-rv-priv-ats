/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SMMTT_INSN_H
#define SMMTT_INSN_H

/* ===================================================================
 * Smsd -- MFENCE.PA / MINVAL.PA instruction encoding macros
 *
 * Source: SPEC/riscv-smmtt/chapter3.adoc.
 *
 * Both instructions share the R-type SYSTEM encoding:
 *   opcode = SYSTEM (0x73), funct3 = PRIV (0), rd = x0,
 *   rs1 = PADDR, rs2 = SDID, funct7 = <instruction>.
 *
 * This header is the single encoding authority for the whole SMMTT
 * family (Smsd / Smmpt / Smsdia / I-O MPT suites).
 *
 * ------------------------------------------------------------------
 * !!! FUNCT7 IS DUT-OBSERVED, NOT SPEC-CONFIRMED !!!
 *
 * chapter3.adoc draws MFENCE.PA / MINVAL.PA only as wavedrom field
 * diagrams; it labels the funct7 field with the instruction NAME but
 * never prints a numeric value, and the upstream spec renders the same
 * way (checked at tag v0.9.0, commit 425006e).
 *
 * The defaults below were measured on XuanTie QEMU 8.2.94 (cskysim
 * V5.5.0-rc2, -cpu xt-c9502fdvkt): sweeping funct7 over the R-type
 * SYSTEM/funct3=0 form showed 0x19 and 0x1b execute without trapping,
 * and QEMU's own disassembler names 0x32000073 `mfence.pa` and
 * 0x36000073 `minval.pa`. The legacy draft names `mfence.spa`/
 * `minval.spa` (funct7 0x43/0x03) trap as illegal there.
 *
 * So these encode what ONE DUT implements; they are not spec authority.
 * Re-verify against any other DUT, and override per build rather than
 * editing this file when the official values land:
 *   make EXTRA_CFLAGS='-DMFENCE_PA_FUNC7=0xNN -DMINVAL_PA_FUNC7=0xMM'
 *
 * Cases whose subject IS the fence instruction (Smsd test plan Groups
 * 4/5/6) stay gated on SMSD_INSN_ENCODING_READY, i.e. they still need
 * -DSMSD_INSN_ENCODING_CONFIRMED: a DUT-observed encoding is no
 * evidence that the DUT conforms. Suites that merely issue the fence
 * while activating/deactivating an MPT are gated by their own
 * <EXT>_AVAILABLE capability and do use these defaults.
 * ------------------------------------------------------------------
 * =================================================================== */

#include "smmtt_defs.h"

#ifndef MFENCE_PA_FUNC7
#define MFENCE_PA_FUNC7 0x19   /* DUT-observed on XuanTie QEMU -- see above */
#endif

#ifndef MINVAL_PA_FUNC7
#define MINVAL_PA_FUNC7 0x1B   /* DUT-observed on XuanTie QEMU -- see above */
#endif

/* 1 only once the official funct7 values are supplied AND the builder
 * opts in with -DSMSD_INSN_ENCODING_CONFIRMED. */
#ifdef SMSD_INSN_ENCODING_CONFIRMED
#define SMSD_INSN_ENCODING_READY 1
#else
#define SMSD_INSN_ENCODING_READY 0
#endif

#ifndef __ASSEMBLER__

#include "types.h"

#define _SMMTT_STR(x)  #x
#define SMMTT_STR(x)   _SMMTT_STR(x)

/* Statement-expression form so the macros work inside PRIV_DO(...) and
 * EXPECT_NO_TRAP(...). "x0" is written literally for the rs1/rs2 = x0
 * cases: a general register holding 0 would mean rs!=x0 (a specific
 * PA/SDID of 0), which is a DIFFERENT architectural case. */

/* ---- MFENCE.PA: four rs1/rs2 combinations (norm:mfence_pa_cases) ---- */

/* rs1=x0, rs2=x0 : all levels of the MPTs for all supervisor domains */
#define MFENCE_PA_GG() \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MFENCE_PA_FUNC7) \
                    ", x0, x0, x0" ::: "memory"); })

/* rs1=PA, rs2=x0 : leaf MPT entries for PA, all supervisor domains */
#define MFENCE_PA_PA(pa) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MFENCE_PA_FUNC7) \
                    ", x0, %0, x0" :: "r"((uintptr_t)(pa)) : "memory"); })

/* rs1=x0, rs2=SDID : all levels of the MPT for one supervisor domain */
#define MFENCE_PA_SDID(sdid) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MFENCE_PA_FUNC7) \
                    ", x0, x0, %0" :: "r"((uintptr_t)(sdid)) : "memory"); })

/* rs1=PA, rs2=SDID : leaf MPT entries for PA of one supervisor domain */
#define MFENCE_PA_PA_SDID(pa, sdid) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MFENCE_PA_FUNC7) \
                    ", x0, %0, %1" \
                    :: "r"((uintptr_t)(pa)), "r"((uintptr_t)(sdid)) : "memory"); })

/* ---- MINVAL.PA: same operand forms, batched invalidation ---- */

#define MINVAL_PA_GG() \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MINVAL_PA_FUNC7) \
                    ", x0, x0, x0" ::: "memory"); })

#define MINVAL_PA_PA(pa) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MINVAL_PA_FUNC7) \
                    ", x0, %0, x0" :: "r"((uintptr_t)(pa)) : "memory"); })

#define MINVAL_PA_SDID(sdid) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MINVAL_PA_FUNC7) \
                    ", x0, x0, %0" :: "r"((uintptr_t)(sdid)) : "memory"); })

#define MINVAL_PA_PA_SDID(pa, sdid) \
    ({ asm volatile(".insn r 0x73, 0, " SMMTT_STR(MINVAL_PA_FUNC7) \
                    ", x0, %0, %1" \
                    :: "r"((uintptr_t)(pa)), "r"((uintptr_t)(sdid)) : "memory"); })

#endif /* __ASSEMBLER__ */

#endif /* SMMTT_INSN_H */
