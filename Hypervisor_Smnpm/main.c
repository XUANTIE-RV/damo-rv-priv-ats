/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * main.c - Hypervisor x Smnpm Cross Test entry point
 *
 * See DOCS/testplan/Hypervisor_Zpm_test_plan.md Group 6.
 *
 * This suite verifies the Smnpm pointer-masking extension behavior
 * in Hypervisor scenarios:
 *   Group 6: HS-mode pointer masking via menvcfg.PMM and its
 *            independence from VS/VU PM settings (HZPM-HS)
 */

#include "test_framework.h"
#include "vm/vm.h"
#include "hyp/hyp_defs.h"
#include "hyp/hyp_reset.h"
#include "pm/pm_cfg.h"

extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void) {
    uart_init();
    reset_state();

    test_print_banner("Hypervisor x Smnpm Cross Test");

    /* Capability lines report what the platform config declares
     * (capabilities.h <EXT>_AVAILABLE), not a runtime PMM writability
     * probe: a readback cannot distinguish an absent extension from a
     * field a closed Smstateen gate makes read-only zero. */
    printf("  Smnpm (menvcfg.PMM):        %s\n",
           SMNPM_AVAILABLE ? "declared" : "not declared");
    printf("  Ssnpm (senvcfg.PMM):        %s\n",
           SSNPM_AVAILABLE ? "declared" : "not declared");
    printf("  Ssnpm hyp (henvcfg/HUPMM):  %s\n",
           (SSNPM_AVAILABLE && H_AVAILABLE) ? "declared" : "not declared");


    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);

    printf("======================================================\n\n");

    /* Clean H-ext baseline before the first test. */
    hyp_reset_state();

    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
