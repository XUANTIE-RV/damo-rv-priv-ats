/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * main.c - Hypervisor x Ssccfg Cross Test entry point
 *
 * Verifies Smcdeleg/Ssccfg counter-delegation behavior in Hypervisor
 * scenarios:
 *   - scountovf / scountinhibit VS/VU-mode virtualization
 *   - hvip/hvien LCOFI bit (bit 13) implementation
 *   - vsiselect/vsireg* multi-privilege access rules
 *   - hstateen0 bit 60 gating of VS-mode indirect access
 *
 * See DOCS/testplan/Hypervisor_Ss_test_plan.md Group 11.
 */

#include "test_framework.h"
#include "hyp/hyp_reset.h"
#include "hyp/hyp_csr.h"

extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void)
{
    uart_init();
    reset_state();

    /* PMP full-space RWX for S/U is already installed by entry.S during the
     * M-mode boot phase (before dropping to S), so no per-suite PMP setup is
     * needed here; a raw csrw pmpaddr0/pmpcfg0 from S-mode would trap. */
    test_print_banner("Hypervisor x Ssccfg Cross Test");

    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);

    /* Clean H-ext baseline before the first test. */
    hyp_reset_state();

    /* This suite reads/writes hstateen0 (bit 60 CSRIND) from S(HS)-mode. Under
     * Smstateen, HS-mode access to hstateen0 is gated by mstateen0.SE0 (bit 63),
     * which spike resets to 0, so hstateen_read() would trap. Open the stateen
     * master gate once here (hyp_reset_state does not clear mstateen0, so it
     * persists). Not done in the shared baseline: the Smstateen/Ssstateen
     * suites test that gate and set it themselves. */
    hyp_enable_envcfg_access();

    /* Ssccfg also drives the vsiselect/vsireg indirect CSRs from HS-mode. Under
     * Smstateen those need mstateen0.CSRIND (bit 60), but the per-test
     * stateen_allow_csrind() only sets it AFTER vsireg_preconditions() has
     * already probed vsiselect. Open CSRIND once here so the delegated-counter
     * rules (not the state-enable gate) are what get exercised. */
    tsbi_csr_set(CSR_MSTATEEN0, STATEEN0_CSRIND);

    /* The LCOFI group drives hvien from HS-mode. AIA places hvien (together
     * with hviph, hvictl, hviprio1/2, stopi, vstopi and the siph/sieh/vsiph/
     * vsieh aliases) under mstateen0.AIA (bit 59); with that bit clear an
     * access from any mode less privileged than M raises illegal-instruction.
     * Open it here so the hvien/hvip writability rules are what get
     * exercised rather than the state-enable gate. */
    tsbi_csr_set(CSR_MSTATEEN0, STATEEN0_AIA);

    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
