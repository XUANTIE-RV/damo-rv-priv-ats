/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 *
 * sdsec_defs.h - Sdsec (Secure Debug / Secure Trace) register definitions
 *
 * Single authoritative source for the register layout, availability
 * composites and accessors shared by the Sdsec.* suites
 * (Sdsec.Smmedbgsec / Smsedbgsec / Smvsedbgsec / Smuedbgsec /
 * Smmetrcsec / Smsetrcsec / Smvsetrcsec / Smuetrcsec / Dmsec).
 *
 * Source: SPEC/riscv-external-debug-security (Development draft,
 * revnumber 0.7.7). That specification is an unratified draft, so two
 * things must be kept in mind when editing:
 *
 *  1. Every CSR address is "address TBD". The numbers are therefore NOT
 *     defined here: the platform declares them in
 *     config/<platform>/platform_config.h (SDSEC_MDTCFG_CSR,
 *     SDSEC_SDCSR_CSR, SDSEC_SDPC_CSR, SDSEC_UDCSR_CSR, SDSEC_UDPC_CSR)
 *     and common/capabilities.h normalizes each into
 *     SDSEC_<reg>_ADDR_AVAILABLE plus SDSEC_<reg>_CSR_VALUE. A suite must
 *     never hard-code a guessed address, and must never probe at run time
 *     to discover one: an absent CSR and a debug-security gate that
 *     refuses the access both raise illegal-instruction, so a probe cannot
 *     tell them apart.
 *
 *  2. The bit layouts below encode the CURRENT draft snapshot. sdsec.adoc
 *     states explicitly that the mdtcfg bit positions "are tentative and
 *     have not been officially allocated". When the specification is
 *     ratified these masks must be re-derived from the final text, not
 *     from a DUT readback.
 *
 * This header is C-only (it defines static inline accessors). Include it
 * from a suite's tests/test_helpers.h, after test_framework.h.
 */

#ifndef COMMON_SDSEC_DEFS_H
#define COMMON_SDSEC_DEFS_H

#include "types.h"
#include "encoding.h"
#include "test_framework.h"   /* M_TRAP_EXPECT_BEGIN / trap_was_triggered */

/* ===================================================================
 * Family-availability composites
 *
 * Both are pure compile-time expressions over the <EXT>_AVAILABLE flags
 * from common/capabilities.h, so a suite can state "no family member is
 * declared" without enumerating the eight flags at every call site.
 * =================================================================== */

/* Any member of either Sdsec family. mdtcfg must exist iff this holds
 * (sdsec.adoc:51). */
#define SDSEC_ANY_FAMILY_AVAILABLE \
    (SMMEDBGSEC_AVAILABLE || SMSEDBGSEC_AVAILABLE || \
     SMVSEDBGSEC_AVAILABLE || SMUEDBGSEC_AVAILABLE || \
     SMMETRCSEC_AVAILABLE || SMSETRCSEC_AVAILABLE || \
     SMVSETRCSEC_AVAILABLE || SMUETRCSEC_AVAILABLE)

/* Any trigger-delegation extension of the same specification. Neither
 * Sdsec family requires them (sdsec.adoc:22). */
#define SDSEC_ANY_DELEG_AVAILABLE \
    (SMTDELEG_AVAILABLE || SSTCFG_AVAILABLE || \
     SUCSRIND_AVAILABLE || SUTCFG_AVAILABLE)

/* ===================================================================
 * mdtcfg -- Machine Debug and Trace Configuration
 *
 * A single CSR shared by both families. Debug-related and trace-related
 * fields are independent: implementing one family must not couple the
 * other through this CSR (sdsec.adoc:49). mdbgen and mtrcen are NOT
 * fields of mdtcfg and are not writable by M-mode software
 * (sdsec.adoc:53).
 *
 * The layout diagram covers 32 bits while the register width is XLEN, so
 * bits 63:32 on RV64 are left undefined rather than assumed WPRI.
 * =================================================================== */
#define MDTCFG_SEDBGEN          ((uintptr_t)1U << 0)
#define MDTCFG_VSEDBGEN         ((uintptr_t)1U << 1)
#define MDTCFG_UEDBGEN          ((uintptr_t)1U << 2)
#define MDTCFG_VUEDBGEN         ((uintptr_t)1U << 3)
#define MDTCFG_SETRCEN          ((uintptr_t)1U << 8)
#define MDTCFG_VSETRCEN         ((uintptr_t)1U << 9)
#define MDTCFG_UETRCEN          ((uintptr_t)1U << 10)
#define MDTCFG_VUETRCEN         ((uintptr_t)1U << 11)

#define MDTCFG_DEBUG_MASK       ((uintptr_t)0x00FU)       /* bits 3:0    */
#define MDTCFG_TRACE_MASK       ((uintptr_t)0xF00U)       /* bits 11:8   */
#define MDTCFG_ENABLE_MASK      ((uintptr_t)0xFFFU)       /* bits 11:0   */
#define MDTCFG_WPRI_LO_MASK     ((uintptr_t)0x0F0U)       /* bits 7:4    */
#define MDTCFG_WPRI_HI_MASK     ((uintptr_t)0xFFFFF000U)  /* bits 31:12  */
#define MDTCFG_WPRI_MASK        (MDTCFG_WPRI_LO_MASK | MDTCFG_WPRI_HI_MASK)

/* Fields whose owning optional extension the platform config declares.
 * Smmedbgsec and Smmetrcsec introduce mdtcfg itself but no enable field,
 * so an undeclared optional extension's field is read-only 0
 * (sdsec.adoc:45) and the writable set is exactly this mask. */
#define MDTCFG_IMPL_DEBUG_MASK \
    ((SMSEDBGSEC_AVAILABLE  ? MDTCFG_SEDBGEN  : (uintptr_t)0) | \
     (SMVSEDBGSEC_AVAILABLE ? MDTCFG_VSEDBGEN : (uintptr_t)0) | \
     (SMUEDBGSEC_AVAILABLE  ? (MDTCFG_UEDBGEN | MDTCFG_VUEDBGEN) : (uintptr_t)0))

#define MDTCFG_IMPL_TRACE_MASK \
    ((SMSETRCSEC_AVAILABLE  ? MDTCFG_SETRCEN  : (uintptr_t)0) | \
     (SMVSETRCSEC_AVAILABLE ? MDTCFG_VSETRCEN : (uintptr_t)0) | \
     (SMUETRCSEC_AVAILABLE  ? (MDTCFG_UETRCEN | MDTCFG_VUETRCEN) : (uintptr_t)0))

#define MDTCFG_IMPL_MASK \
    (MDTCFG_IMPL_DEBUG_MASK | MDTCFG_IMPL_TRACE_MASK)

/* ===================================================================
 * sdcsr -- S/HS-mode shadow of dcsr (sdsec.adoc:243-263)
 *
 * sdcsr preserves dcsr's bit positions: bit3 (NMIP), bit9 (STOPTIME),
 * bit10 (STOPCOUNT), bit15 (EBREAKM) and bit19 (CETRIG) are the dcsr
 * fields that only M-mode may configure, and they read as 0 here. The
 * MPRVEN bit position (bit4) is repurposed as DMPRV.
 *
 * Under VS-mode privilege the EBREAKS/EBREAKU fields are redirected to
 * dcsr.EBREAKVS/EBREAKVU and writes to EBREAKVS/EBREAKVU/V are discarded;
 * that redirection is asserted by Sdsec.Smvsedbgsec.
 * =================================================================== */
#define SDCSR_PRV0              ((uintptr_t)1U << 0)
#define SDCSR_PRV1_ROZ          ((uintptr_t)1U << 1)   /* PRV[1] hardwired 0 */
#define SDCSR_STEP              ((uintptr_t)1U << 2)
#define SDCSR_DMPRV             ((uintptr_t)1U << 4)
#define SDCSR_V                 ((uintptr_t)1U << 5)
#define SDCSR_CAUSE_MASK        ((uintptr_t)0x7U << 6)
#define SDCSR_CAUSE_SHIFT       6
#define SDCSR_STEPIE            ((uintptr_t)1U << 11)
#define SDCSR_EBREAKU           ((uintptr_t)1U << 12)
#define SDCSR_EBREAKS           ((uintptr_t)1U << 13)
#define SDCSR_EBREAKVU          ((uintptr_t)1U << 16)
#define SDCSR_EBREAKVS          ((uintptr_t)1U << 17)
#define SDCSR_PELP              ((uintptr_t)1U << 18)
#define SDCSR_EXTCAUSE_MASK     ((uintptr_t)0x7U << 24)
#define SDCSR_EXTCAUSE_SHIFT    24
#define SDCSR_DEBUGVER_MASK     ((uintptr_t)0xFU << 28)
#define SDCSR_DEBUGVER_SHIFT    28

/* The dcsr fields that sdcsr masks because only M-mode configures them:
 * NMIP(3), STOPTIME(9), STOPCOUNT(10), EBREAKM(15), CETRIG(19). */
#define SDCSR_MASKED_M_MASK \
    ((uintptr_t)0x8U | (uintptr_t)0x200U | (uintptr_t)0x400U | \
     (uintptr_t)0x8000U | (uintptr_t)0x80000U)

/* Every bit hardwired to 0 in the sdcsr layout: 1, 3, 9:10, 14:15, 19:23,
 * 27. This is a superset of SDCSR_MASKED_M_MASK. */
#define SDCSR_ROZ_MASK          ((uintptr_t)0x08F8C60AU)

/* ===================================================================
 * udcsr -- U/VU-mode shadow of dcsr (sdsec.adoc:410-422)
 *
 * Unlike sdcsr, udcsr does NOT preserve dcsr's bit positions: dcsr puts
 * CAUSE at 8:6, STEPIE at 11 and EBREAKU at 12, while udcsr places them at
 * 9:7, 12 and 13 -- a uniform +1 shift. STEP (bit2), EXTCAUSE (26:24) and
 * DEBUGVER (31:28) stay put. Cases must assert against this layout and
 * must not reuse the dcsr or sdcsr bit numbers. udcsr exposes no PRV, no
 * V, no DMPRV and no PELP, so a U/VU debugger cannot switch between
 * U-mode and VU-mode.
 * =================================================================== */
#define UDCSR_STEP              ((uintptr_t)1U << 2)
#define UDCSR_CAUSE_MASK        ((uintptr_t)0x7U << 7)
#define UDCSR_CAUSE_SHIFT       7
#define UDCSR_STEPIE            ((uintptr_t)1U << 12)
#define UDCSR_EBREAKU           ((uintptr_t)1U << 13)
#define UDCSR_EXTCAUSE_MASK     ((uintptr_t)0x7U << 24)
#define UDCSR_EXTCAUSE_SHIFT    24
#define UDCSR_DEBUGVER_MASK     ((uintptr_t)0xFU << 28)
#define UDCSR_DEBUGVER_SHIFT    28

/* Every bit hardwired to 0 in the udcsr layout: 1:0, 6:3, 11:10, 23:14,
 * 27. */
#define UDCSR_ROZ_MASK          ((uintptr_t)0x083FFC0FU)

/* ===================================================================
 * Accessors
 *
 * The CSR numbers are platform declarations, not fixed architectural
 * addresses, so they cannot go through the csr_read()/csr_write() dispatch
 * table in common/csr_accessors.c. Use bare asm with CSR_STR(), the same
 * form as PROBE_CSR: the number must be declared WITHOUT parentheses so it
 * stringifies into a valid csrr/csrw immediate.
 *
 * When an address is undeclared the matching _CSR_VALUE is 0 and these
 * helpers still compile. Every call site must be behind an
 * `if (!SDSEC_<reg>_ADDR_AVAILABLE) TEST_SKIP(...)` gate, which returns, so
 * the fallback encoding is never executed.
 * =================================================================== */

#define SDSEC_DEFINE_CSR_ACCESSORS(name, REG)                                 \
static inline uintptr_t name##_read(void)                                     \
{                                                                             \
    uintptr_t v;                                                              \
    asm volatile("csrr %0, " CSR_STR(SDSEC_##REG##_CSR_VALUE)                 \
                 : "=r"(v) :: "memory");                                      \
    return v;                                                                 \
}                                                                             \
static inline void name##_write(uintptr_t v)                                  \
{                                                                             \
    asm volatile("csrw " CSR_STR(SDSEC_##REG##_CSR_VALUE) ", %0"              \
                 :: "r"(v) : "memory");                                       \
}                                                                             \
/* Trap-armed read for cases whose subject IS the CSR's existence or the      \
 * exception an access from a forbidden privilege raises. Returns false when  \
 * the access trapped. */                                                     \
static inline bool name##_probe(uintptr_t *out)                               \
{                                                                             \
    uintptr_t v = 0;                                                          \
    bool ok;                                                                  \
    M_TRAP_EXPECT_BEGIN();                                                    \
    asm volatile("csrr %0, " CSR_STR(SDSEC_##REG##_CSR_VALUE)                 \
                 : "=r"(v) :: "memory");                                      \
    ok = !trap_was_triggered();                                               \
    trap_expect_end();                                                        \
    if (ok && out)                                                            \
        *out = v;                                                             \
    return ok;                                                                \
}

SDSEC_DEFINE_CSR_ACCESSORS(mdtcfg, MDTCFG)
SDSEC_DEFINE_CSR_ACCESSORS(sdcsr,  SDCSR)
SDSEC_DEFINE_CSR_ACCESSORS(sdpc,   SDPC)
SDSEC_DEFINE_CSR_ACCESSORS(udcsr,  UDCSR)
SDSEC_DEFINE_CSR_ACCESSORS(udpc,   UDPC)

#undef SDSEC_DEFINE_CSR_ACCESSORS

/* Per-case save/restore for mdtcfg: the common reset baseline does not know
 * this draft CSR, so a case that writes an enable field must put it back or
 * it leaks into every later case. */
static inline uintptr_t mdtcfg_save(void)
{
    return mdtcfg_read();
}

static inline void mdtcfg_restore(uintptr_t saved)
{
    mdtcfg_write(saved);
}

/* Read-modify-write of one enable field, leaving every other field -- in
 * particular the fields belonging to the OTHER family -- untouched. This is
 * what mdtcfg_family_independent (sdsec.adoc:49) requires and what the
 * non-coupling cases assert, so a suite must never drive an enable field
 * with a whole-register write. */
static inline void mdtcfg_set_field(uintptr_t field, bool on)
{
    uintptr_t v = mdtcfg_read();

    if (on)
        v |= field;
    else
        v &= ~field;
    mdtcfg_write(v);
}

/* Field-group readers, used by the non-coupling assertions to capture one
 * family's fields before and after stimulating the other. */
static inline uintptr_t mdtcfg_get_trace_fields(void)
{
    return mdtcfg_read() & MDTCFG_TRACE_MASK;
}

static inline uintptr_t mdtcfg_get_debug_fields(void)
{
    return mdtcfg_read() & MDTCFG_DEBUG_MASK;
}

/* Quiesce the interrupt sources before dropping privilege. An asynchronous
 * interrupt taken inside a PRIV_DO window is recorded as the stimulus's
 * trap and turns a cause assertion into a false failure. */
static inline void sdsec_quiesce_interrupts(void)
{
    CSRW(CSR_MIE, 0);
    CSRW(CSR_SIE, 0);
    CSRW(CSR_MIP, 0);
    CSRC(CSR_MSTATUS, MSTATUS_MIE_BIT);
}

#endif /* COMMON_SDSEC_DEFS_H */
