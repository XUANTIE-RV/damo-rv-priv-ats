/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "test_framework.h"
#include "vm/vm.h"

/* Linker-provided test table */
extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void) {
    uart_init();
    reset_state();

    /* Force the Svade path by clearing menvcfg.ADUE.
     *
     * AD-01/02/03 assert that an access to a page with A=0 (or A=1,D=0 on a
     * store) raises a page fault, i.e. that the hardware does NOT update A/D
     * itself.  A platform may declare both Svade and Svadu; menvcfg.ADUE then
     * selects which semantics apply, and its reset value is
     * implementation-defined.  Clearing it here puts every platform on the
     * Svade path the AD cases are written against, so an AD-01/02/03 failure
     * means a real A/D defect rather than a leftover ADUE=1.
     *
     * SPEC/hypervisor.adoc requires SFENCE.VMA after modifying ADUE on
     * non-Hyp platforms.  menvcfg is an M-level CSR and main() runs in S-mode
     * under the T-SBI S-mode-normal model, so the bit is cleared through the
     * T-SBI CSR proxy instead of a bare csrc. */
    tsbi_csr_clear(CSR_MENVCFG, MENVCFG_ADUE);
    asm volatile ("sfence.vma zero, zero" ::: "memory");

#if SUITE_SATP_MODE == SATP_MODE_SV39
    test_print_banner("RISC-V Sv39 Virtual Memory Compliance Test");
#elif SUITE_SATP_MODE == SATP_MODE_SV48
    test_print_banner("RISC-V Sv48 Virtual Memory Compliance Test");
#elif SUITE_SATP_MODE == SATP_MODE_SV57
    test_print_banner("RISC-V Sv57 Virtual Memory Compliance Test");
#else
    test_print_banner("RISC-V Sv* Virtual Memory Compliance Test");
#endif

    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);


    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
