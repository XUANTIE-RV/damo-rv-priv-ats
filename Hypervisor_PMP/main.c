/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "test_framework.h"
#include "vm/vm.h"
#include "hyp/hyp_defs.h"
#include "hyp/hyp_reset.h"

extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void) {
    uart_init();
    reset_state();

    test_print_banner("RISC-V Hypervisor x PMP Cross Test");

    printf("  VS-stage:     %s\n", SUITE_VSATP_MODE_NAME);
    printf("  G-stage:      %s\n", SUITE_HGATP_MODE_NAME);
    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);

    /* Make sure all H-ext state is in a clean baseline before the
     * first test. hyp_reset_state() also installs the wide-open PMP
     * entry 0 required for V=1 execution. */
    hyp_reset_state();

    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
