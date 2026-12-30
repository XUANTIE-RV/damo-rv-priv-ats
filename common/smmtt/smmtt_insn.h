/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SMMTT_INSN_H
#define SMMTT_INSN_H

/* ===================================================================
 * Smsd -- MFENCE.PA / MINVAL.PA instruction encoding macros
 *
 * Source: SPEC/riscv-smmtt v0.9 (Frozen, 2026-12-14),
 *         modules/ROOT/pages/smsd.adoc.
 *
 * Both instructions share the R-type SYSTEM encoding:
 *   opcode = SYSTEM (0x73), funct3 = PRIV (0), rd = x0,
 *   rs1 = PADDR, rs2 = SDID, funct7 = <instruction>.
 *
 * This header is the single encoding authority for the SMMTT
 * family (Smsd / Smmpt / Smsdia / I-O MPT suites).
 *
 * ------------------------------------------------------------------
 * !!! THE SPECIFICATION DOES NOT DEFINE FUNCT7 !!!
 *
 * smsd.adoc draws MFENCE.PA / MINVAL.PA only as wavedrom field
 * diagrams: line 152 labels the field 'func7 (MFENCE.PA)' and line 251
 * labels 'func7 (MINVAL.PA)', and no numeric funct7 value appears
 * anywhere in the document. This was still true at v0.9 Frozen (commit
 * 69b7da3), i.e. the encoding was never fixed before the spec was
 * frozen. Earlier revisions rendered the same way (v0.9.0, 425006e,
 * when the text lived in chapter3.adoc:149/:204).
 *
 * Meanwhile smsd.adoc:230-232 makes the fence mandatory: after any
 * mmpt.MODE change "an MFENCE.PA with rs1=x0 and rs2 set either to x0
 * or the given SDID must be executed ... even if the old or new MODE is
 * Bare". So a Smsd implementation must accept the fence, but the value
 * is implementation-defined and cannot be derived from the spec.
 *
 * Therefore each platform declares its own values in
 * config/<platform>/platform_config.h:
 *     #define MFENCE_PA_FUNC7 0xNN
 *     #define MINVAL_PA_FUNC7 0xMM
 *
 * A platform that declares nothing has no encoding to issue, so
 * SMSD_INSN_ENCODING_DECLARED is 0 and mpt_table.c leaves the fence out
 * of mpt_activate()/mpt_deactivate() instead of guessing. Guessing is
 * fatal rather than merely wrong: those two functions sit on the
 * per-test baseline path, so one rejected funct7 raises an unarmed
 * illegal instruction before the first case and stalls the whole suite
 * with zero coverage.
 *
 * Suites must therefore report SKIPPED - not PASS - when the encoding
 * is undeclared, because without the fence the MPT ordering guarantee
 * the cases rely on cannot be established.
 *
 * Cases whose subject IS the fence instruction (Smsd test plan Groups
 * 4/5/6) stay gated on the stricter SMSD_INSN_ENCODING_READY, i.e.
 * they still need -DSMSD_INSN_ENCODING_CONFIRMED: a platform-declared
 * encoding says what the DUT accepts, which is no evidence that the DUT
 * conforms to a spec that has not fixed the value yet.
 * ------------------------------------------------------------------
 * =================================================================== */

#include "smmtt_defs.h"

/* Both values must come from the platform config; a partial declaration
 * is treated as no declaration at all. */
#if defined(MFENCE_PA_FUNC7) && defined(MINVAL_PA_FUNC7)
#define SMSD_INSN_ENCODING_DECLARED 1
#else
#define SMSD_INSN_ENCODING_DECLARED 0
#endif

#if !SMSD_INSN_ENCODING_DECLARED
/* Sentinels so the macros below always expand to something the
 * assembler can parse. Nothing may be issued with these: every call
 * site is gated on SMSD_INSN_ENCODING_DECLARED. */
#ifndef MFENCE_PA_FUNC7
#define MFENCE_PA_FUNC7 0x00
#endif
#ifndef MINVAL_PA_FUNC7
#define MINVAL_PA_FUNC7 0x00
#endif
#endif

/* 1 only once official funct7 values exist AND the builder opts in with
 * -DSMSD_INSN_ENCODING_CONFIRMED. */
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
