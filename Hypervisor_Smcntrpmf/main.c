/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * main.c - Hypervisor x Smcntrpmf Cross Test entry point
 *
 * Verifies Smcntrpmf extension behavior in Hypervisor scenarios:
 *   - VSINH/VUINH read-only zero when H ext not implemented
 *   - VSINH/VUINH inhibit VS/VU-mode cycle counting
 *   - VSINH/VUINH inhibit VS/VU-mode instret counting
 *   - hcounteren.CY control of VS-mode cycle access
 *   - VSINH inhibition orthogonal to hcounteren access control
 *
 * See DOCS/testplan/Hypervisor_cross_test_plan.md Group 16.
 */

#include "test_framework.h"
#include "hyp/hyp_reset.h"

extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void)
{
    uart_init();
    reset_state();

    /* Allow S/U/VS/VU-mode counter access by default; individual tests
     * clear hcounteren/mcounteren bits as needed. */
    CSRW(mcounteren, 0xFFFFFFFF);

    /* Clear mcountinhibit so cycle/instret count (trap-protected in case
     * the CSR is not implemented on some platforms). */
    trap_expect_begin();
    asm volatile("csrw " CSR_STR(CSR_MCOUNTINHIBIT) ", zero" ::: "memory");  /* mcountinhibit */
    trap_expect_end();

    /* PMP full-space RWX for S/U/VS/VU access is installed once by
     * common/entry.S at boot (M-mode) and re-asserted by hyp_reset_state()
     * below, so the former inline csrw pmpaddr0/pmpcfg0 here is redundant
     * and removed. */

    test_print_banner("Hypervisor x Smcntrpmf Cross Test");

    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);


    /* Clean H-ext baseline before the first test. */
    hyp_reset_state();

    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
