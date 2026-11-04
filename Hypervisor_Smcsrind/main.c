/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * main.c - Hypervisor × Smcsrind Cross Test entry point
 *
 * Verifies Smcsrind extension behavior in Hypervisor scenarios:
 *   - mstateen0[60] (CSRIND) control over S-mode (HS-mode) access
 *     to vsiselect/vsireg*
 *   - M-mode access not affected by mstateen0
 *
 * See DOCS/testplan/Hypervisor_Sm_test_plan.md Group 1.
 */

#include "test_framework.h"
#include "hyp/hyp_reset.h"

extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void)
{
    uart_init();
    reset_state();

    /* PMP full-space RWX for S/U/VS/VU access is installed once by
     * common/entry.S at boot (M-mode) and re-asserted by hyp_reset_state()
     * below, so the former inline csrw pmpaddr0/pmpcfg0 here is redundant
     * and removed. */

    test_print_banner("Hypervisor × Smcsrind Cross Test");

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
