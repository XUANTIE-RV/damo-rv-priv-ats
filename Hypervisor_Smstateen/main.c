/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "test_framework.h"

/* Linker-provided test table */
extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void) {
    uart_init();
    reset_state();

    /* PMP full-space RWX for lower-privilege access is installed once by
     * common/entry.S at boot (M-mode, before privilege is dropped), so the
     * former inline csrw pmpaddr0/pmpcfg0 here is redundant and removed. */
    test_print_banner("RISC-V Hypervisor x Smstateen Cross Test");

    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);


    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
