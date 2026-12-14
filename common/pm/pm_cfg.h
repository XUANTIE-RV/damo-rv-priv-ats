/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef PM_CFG_H
#define PM_CFG_H

/* ===================================================================
 * Pointer Masking (PM) Configuration API
 *
 * Provides per-privilege-mode PM enable/disable helpers plus PMM field
 * measurements.
 *
 * Each privilege mode's PM is controlled by the *next-higher* mode's
 * CSR (spec: norm:pm_config_next_higher):
 *   - U-mode PM  -> senvcfg.PMM   (Ssnpm)
 *   - S-mode PM  -> menvcfg.PMM   (Smnpm)
 *   - M-mode PM  -> mseccfg.PMM   (Smmpm)
 *
 * Whether an extension is present at all is NOT answered here: gate on
 * the compile-time SMMPM_AVAILABLE / SMNPM_AVAILABLE / SSNPM_AVAILABLE
 * macros from common/capabilities.h.
 *
 * All functions assume execution in M-mode unless noted otherwise.
 * =================================================================== */

#include "types.h"
#include "encoding.h"

/* ===================================================================
 * Per-mode PM control
 * =================================================================== */

/* senvcfg.PMM -> controls U-mode PM (Ssnpm) */
void     pm_set_umode(unsigned pmm);
unsigned pm_get_umode(void);

/* menvcfg.PMM -> controls S-mode PM (Smnpm) */
void     pm_set_smode(unsigned pmm);
unsigned pm_get_smode(void);

/* mseccfg.PMM -> controls M-mode PM (Smmpm) */
void     pm_set_mmode(unsigned pmm);
unsigned pm_get_mmode(void);

/* henvcfg.PMM -> controls VS-mode PM (Ssnpm, requires H ext) */
void     pm_set_vsmode(unsigned pmm);
unsigned pm_get_vsmode(void);

/* hstatus.HUPMM -> controls PM for HLV/HSV in U-mode as VU (Ssnpm, H ext) */
void     pm_set_hupmm(unsigned pmm);
unsigned pm_get_hupmm(void);

/* ===================================================================
 * PMM field measurement -- NEVER a capability gate
 *
 * Extension presence is a config declaration: gate on SMMPM_AVAILABLE /
 * SMNPM_AVAILABLE / SSNPM_AVAILABLE (common/capabilities.h).  Do NOT probe
 * mseccfg.PMM / menvcfg.PMM / senvcfg.PMM+henvcfg.PMM writability at
 * runtime to infer support: a WARL readback cannot distinguish an absent
 * extension from a field a closed Smstateen gate makes read-only zero, and
 * mseccfg.PMM is sticky under Smepmp, so each probe risks poisoning the
 * PMM state every later case depends on.
 *
 * The measurements below survive only for cases whose SUBJECT is that
 * writability -- the zpm suites' ZPM-CAP-01/02/03, which assert the DUT
 * matches the declaration.  They must never feed a SKIP or a gate.
 *
 * Each writes a non-zero PMM value and reads it back, using
 * trap_expect_begin/end to survive a missing CSR.
 * =================================================================== */

bool pm_measure_ssnpm(void);      /* senvcfg.PMM writable? */
bool pm_measure_smnpm(void);      /* menvcfg.PMM writable? */
bool pm_measure_smmpm(void);      /* mseccfg.PMM writable? */

/* ===================================================================
 * PMLEN helpers
 * =================================================================== */

/* Convert PMM encoding to PMLEN value */
static inline unsigned pmm_to_pmlen(unsigned pmm) {
    switch (pmm) {
    case PMM_PMLEN7:  return 7;
    case PMM_PMLEN16: return 16;
    default:          return 0;
    }
}

/* Measure which PMLEN values M-mode's mseccfg.PMM accepts.
 * Non-destructive: only PMLEN7 is written, so the sticky field is not
 * poisoned; PMLEN16 is inferred as the superset.  Measurement only --
 * see the block above.
 * Returns a bitmask: bit 0 = PMLEN7 accepted, bit 1 = PMLEN16 accepted. */
unsigned pm_measure_supported_pmlen_mmode(void);

#endif /* PM_CFG_H */
