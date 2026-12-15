/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "pm_cfg.h"
#include "encoding.h"
#include "uart.h"

/* Trap API from trap.c */
extern void trap_expect_begin(void);
extern void trap_expect_end(void);
extern bool trap_was_triggered(void);

/* ===================================================================
 * U-mode PM control (via senvcfg.PMM, Ssnpm)
 * =================================================================== */

void pm_set_umode(unsigned pmm) {
    uintptr_t val = CSRR(CSR_SENVCFG);
    val &= ~SENVCFG_PMM_MASK;
    val |= ((uintptr_t)(pmm & 0x3) << SENVCFG_PMM_OFF);
    CSRW(CSR_SENVCFG, val);
}

unsigned pm_get_umode(void) {
    uintptr_t val = CSRR(CSR_SENVCFG);
    return (unsigned)((val >> SENVCFG_PMM_OFF) & 0x3);
}

/* ===================================================================
 * S-mode PM control (via menvcfg.PMM, Smnpm)
 * =================================================================== */

void pm_set_smode(unsigned pmm) {
    uintptr_t val = CSRR(CSR_MENVCFG);
    val &= ~MENVCFG_PMM_MASK;
    val |= ((uintptr_t)(pmm & 0x3) << MENVCFG_PMM_OFF);
    CSRW(CSR_MENVCFG, val);
}

unsigned pm_get_smode(void) {
    uintptr_t val = CSRR(CSR_MENVCFG);
    return (unsigned)((val >> MENVCFG_PMM_OFF) & 0x3);
}

/* ===================================================================
 * M-mode PM control (via mseccfg.PMM, Smmpm)
 * =================================================================== */

void pm_set_mmode(unsigned pmm) {
    uintptr_t val = CSRR(CSR_MSECCFG);
    val &= ~MSECCFG_PMM_MASK;
    val |= ((uintptr_t)(pmm & 0x3) << MSECCFG_PMM_OFF);
    CSRW(CSR_MSECCFG, val);
}

unsigned pm_get_mmode(void) {
    uintptr_t val = CSRR(CSR_MSECCFG);
    return (unsigned)((val >> MSECCFG_PMM_OFF) & 0x3);
}

/* ===================================================================
 * VS-mode PM control (via henvcfg.PMM, Ssnpm + H extension)
 *
 * Only meaningful when the hypervisor extension is implemented.
 * Compiled unconditionally: callers must gate on H availability.
 * =================================================================== */

void pm_set_vsmode(unsigned pmm) {
    uintptr_t val = CSRR(CSR_HENVCFG);
    val &= ~HENVCFG_PMM_MASK;
    val |= ((uintptr_t)(pmm & 0x3) << HENVCFG_PMM_OFF);
    CSRW(CSR_HENVCFG, val);
}

unsigned pm_get_vsmode(void) {
    uintptr_t val = CSRR(CSR_HENVCFG);
    return (unsigned)((val >> HENVCFG_PMM_OFF) & 0x3);
}

/* ===================================================================
 * HUPMM control (via hstatus.HUPMM, Ssnpm + H extension)
 *
 * hstatus.HUPMM controls pointer masking for HLV/HSV instructions
 * executed in U-mode when their explicit memory access is performed
 * as though in VU-mode.
 * =================================================================== */

void pm_set_hupmm(unsigned pmm) {
    uintptr_t val = CSRR(CSR_HSTATUS);
    val &= ~HSTATUS_HUPMM_MASK;
    val |= ((uintptr_t)(pmm & 0x3) << HSTATUS_HUPMM_OFF);
    CSRW(CSR_HSTATUS, val);
}

unsigned pm_get_hupmm(void) {
    uintptr_t val = CSRR(CSR_HSTATUS);
    return (unsigned)((val >> HSTATUS_HUPMM_OFF) & 0x3);
}

/* ===================================================================
 * PMM field measurement -- NEVER a capability gate
 *
 * Whether Smmpm / Smnpm / Ssnpm is present comes from the platform config
 * declaration (common/capabilities.h SMMPM_AVAILABLE / SMNPM_AVAILABLE /
 * SSNPM_AVAILABLE).  The functions below do NOT answer that question and
 * must not be used to: a PMM writability readback cannot distinguish an
 * absent extension from a field a closed Smstateen gate makes read-only
 * zero, and mseccfg.PMM is sticky under Smepmp (new_val |= old_val), so
 * once PMM=3 is written PMM=2 can never be achieved again and a non-zero
 * PMM can never be cleared -- every probe risks poisoning the state the
 * rest of the suite depends on.
 *
 * They survive only for cases whose SUBJECT is that writability (the zpm
 * suites' ZPM-CAP-01/02/03, which assert the DUT matches the declaration).
 *
 * Measurement strategy: try PMLEN7 (PMM=0b10) first, then PMLEN16
 * (PMM=0b11).  Either acceptance shows the PMM field is writable; the
 * ordering matters for mseccfg, where writing 0b10 first is safe (0|2=2)
 * and can still be upgraded to 0b11, while writing 0b11 first would be
 * irreversible.  trap_expect covers a missing CSR.
 * =================================================================== */

bool pm_measure_ssnpm(void) {
    trap_expect_begin();
    unsigned saved = pm_get_umode();
    if (trap_was_triggered()) {
        trap_expect_end();
        return false;
    }

    /*
     * Try PMLEN7 (PMM=0b10) first, then PMLEN16 (PMM=0b11).  A WARL
     * implementation may accept only one of these encodings; either
     * acceptance shows the field is writable.
     */
    pm_set_umode(PMM_PMLEN7);
    bool pmlen7 = (pm_get_umode() == PMM_PMLEN7);

    pm_set_umode(PMM_PMLEN16);
    bool pmlen16 = (pm_get_umode() == PMM_PMLEN16);

    pm_set_umode(saved);
    trap_expect_end();

    return pmlen7 || pmlen16;
}

bool pm_measure_smnpm(void) {
    trap_expect_begin();
    unsigned saved = pm_get_smode();
    if (trap_was_triggered()) {
        trap_expect_end();
        return false;
    }

    /*
     * Try PMLEN7 (PMM=0b10) first, then PMLEN16 (PMM=0b11).  A WARL
     * implementation may accept only one of these encodings; either
     * acceptance shows the field is writable.
     */
    pm_set_smode(PMM_PMLEN7);
    bool pmlen7 = (pm_get_smode() == PMM_PMLEN7);

    pm_set_smode(PMM_PMLEN16);
    bool pmlen16 = (pm_get_smode() == PMM_PMLEN16);

    pm_set_smode(saved);
    trap_expect_end();

    return pmlen7 || pmlen16;
}

bool pm_measure_smmpm(void) {
    trap_expect_begin();
    unsigned saved = pm_get_mmode();
    if (trap_was_triggered()) {
        trap_expect_end();
        return false;
    }

    /*
     * Try PMLEN7 (PMM=0b10) first, then PMLEN16 (PMM=0b11).  Either
     * acceptance shows the field is writable.
     *
     * PMLEN7 goes first because mseccfg.PMM is sticky when ext_smepmp is
     * enabled (new |= old): once 0b11 is written, the field can never
     * return to 0b10 (3|2=3), poisoning later PMLEN7 tests.  Writing 0b10
     * first is safe because 0|2=2 and the field can still be upgraded to
     * 0b11.  The PMLEN16 fallback covers implementations that only support
     * PMLEN=16.
     */
    pm_set_mmode(PMM_PMLEN7);
    bool pmlen7 = (pm_get_mmode() == PMM_PMLEN7);

    if (!pmlen7) {
        pm_set_mmode(PMM_PMLEN16);
    }
    bool pmlen16 = (pm_get_mmode() == PMM_PMLEN16);

    pm_set_mmode(saved);
    trap_expect_end();

    return pmlen7 || pmlen16;
}

/* ===================================================================
 * Supported PMLEN measurement
 *
 * Which PMLEN values (7 and/or 16) mseccfg.PMM accepts, measured by
 * writing each encoding and reading it back.  Measurement only -- see the
 * block above for why this must never gate a case.
 *
 * IMPORTANT: mseccfg.PMM is sticky when ext_smepmp is enabled
 * (new_val = new_val | old_val). This means:
 *   - Once PMM=3 is written, PMM=2 can never be achieved (3|2=3)
 *   - Once any non-zero PMM is written, it cannot be cleared (N|0=N)
 *
 * So only PMLEN7 (PMM=0b10) is written here, to avoid permanently
 * poisoning the field.  PMLEN16 support is inferred: if the PMM field is
 * writable at all, PMLEN16 (PMM=0b11) is always reachable (it is the OR of
 * all bits).
 *
 * Returns a bitmask:
 *   bit 0 = PMLEN=7  accepted (PMM=0b10)
 *   bit 1 = PMLEN=16 accepted (PMM=0b11)
 * =================================================================== */

unsigned pm_measure_supported_pmlen_mmode(void) {
    if (!SMMPM_AVAILABLE)
        return 0;

    unsigned saved = pm_get_mmode();
    unsigned supported = 0;

    /* Only test PMLEN7 (PMM=0b10) to avoid sticky pollution */
    pm_set_mmode(PMM_PMLEN7);
    if (pm_get_mmode() == PMM_PMLEN7) {
        supported |= (1U << 0);  /* PMLEN7 supported */
        supported |= (1U << 1);  /* PMLEN16 also supported (superset) */
    } else {
        /* PMLEN7 failed, try PMLEN16 directly */
        pm_set_mmode(PMM_PMLEN16);
        if (pm_get_mmode() == PMM_PMLEN16)
            supported |= (1U << 1);
    }

    /* Restore (best effort, may not clear due to sticky) */
    pm_set_mmode(saved);

    return supported;
}
