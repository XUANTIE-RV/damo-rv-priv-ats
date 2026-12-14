/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#include "test_framework.h"
#include "vm/vm.h"
#include "encoding.h"
#include "cmo/cmo.h"

/* Linker-provided test table */
extern test_func_t _test_table[];
extern test_func_t _test_table_end[];

int main(void) {
    uart_init();
    reset_state();

    /* Enable Svpbmt: set menvcfg.PBMTE (bit 62) = 1.
     * This is required for Spike and other implementations that
     * gate Svpbmt behind menvcfg.PBMTE. Without this, any PTE
     * with non-zero PBMT bits will trigger a page fault.
     *
     * menvcfg is an M-level CSR and main() runs in S-mode under the
     * T-SBI S-mode-normal model, so the bit is set through the T-SBI
     * CSR proxy instead of a bare csrr/csrw pair. */
    tsbi_csr_set(CSR_MENVCFG, MENVCFG_PBMTE);

#if ZICBOM_AVAILABLE
    /* Open the Zicbom S-mode gate for the cacheable->NC/IO coherence
     * sequence (fence iorw,iorw + cbo.flush + fence iorw,iorw) used by
     * fill_exec_page() and the ALIAS flush tests. cbo.flush/cbo.clean are
     * gated by menvcfg.CBCFE; without it they raise illegal-instruction in
     * S-mode (norm:cbo-clean_cbo-flush). CBIE is opened too so the Zicbom
     * management ops are fully usable from S-mode. */
    menvcfg_set_cbcfe(1);
    menvcfg_set_cbie(CBIE_INVAL);
#endif

    test_print_banner("RISC-V Svpbmt Extension Compliance Test");

    unsigned int test_count = (unsigned int)(
        (uintptr_t)_test_table_end - (uintptr_t)_test_table
    ) / sizeof(test_func_t);


    for (unsigned int i = 0; i < test_count; i++) {
        _test_table[i]();
    }

    return test_print_summary();
}
