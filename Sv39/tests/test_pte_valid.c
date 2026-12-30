/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * test_pte_valid.c - Group 3: PTE Validity Check (VALID-01 ~ VALID-05)
 *
 * Tests:
 *   VALID-01: V=0 PTE triggers load page fault
 *   VALID-02: V=0 PTE triggers store page fault
 *   VALID-03: V=0 PTE triggers instruction page fault
 *   VALID-04: R=0,W=1 reserved encoding triggers load page fault
 *   VALID-05: R=0,W=1 reserved encoding triggers store page fault
 */

SV_REGISTER(valid01);
bool SVFN(valid01)(void) {
    TEST_BEGIN("VALID-01: V=0 PTE triggers load page fault");
    if (!SUITE_SV_AVAILABLE) TEST_SKIP(SUITE_MODE_NAME " not declared by platform config");

    pt_context_t ctx;
    pt_pool_reset();
    pt_init(&ctx, SUITE_SATP_MODE);
    TEST_ASSERT("code mapping", setup_code_mapping(&ctx) == 0);

    uintptr_t test_va = (uintptr_t)test_fault_page;
    pt_map_page(&ctx, test_va, test_va,
                PTE_R | PTE_W | PTE_A | PTE_D,  /* no PTE_V */
                PT_LEVEL_4K);

    uintptr_t result = vm_run_in_smode(&ctx, probe_load, test_va);
    TEST_ASSERT("V=0 triggers load page fault", result == CAUSE_LPF);

    pt_pool_reset();
    TEST_END();
}

SV_REGISTER(valid02);
bool SVFN(valid02)(void) {
    TEST_BEGIN("VALID-02: V=0 PTE triggers store page fault");
    if (!SUITE_SV_AVAILABLE) TEST_SKIP(SUITE_MODE_NAME " not declared by platform config");

    pt_context_t ctx;
    pt_pool_reset();
    pt_init(&ctx, SUITE_SATP_MODE);
    TEST_ASSERT("code mapping", setup_code_mapping(&ctx) == 0);

    uintptr_t test_va = (uintptr_t)test_fault_page;
    pt_map_page(&ctx, test_va, test_va,
                PTE_R | PTE_W | PTE_A | PTE_D,
                PT_LEVEL_4K);

    uintptr_t result = vm_run_in_smode(&ctx, probe_store, test_va);
    TEST_ASSERT("V=0 triggers store page fault", result == CAUSE_SPF);

    pt_pool_reset();
    TEST_END();
}

SV_REGISTER(valid03);
bool SVFN(valid03)(void) {
    TEST_BEGIN("VALID-03: V=0 PTE triggers instruction page fault");
    if (!SUITE_SV_AVAILABLE) TEST_SKIP(SUITE_MODE_NAME " not declared by platform config");

    pt_context_t ctx;
    pt_pool_reset();
    pt_init(&ctx, SUITE_SATP_MODE);
    TEST_ASSERT("code mapping", setup_code_mapping(&ctx) == 0);

    uintptr_t test_va = (uintptr_t)test_exec_page;
    init_exec_page();
    pt_map_page(&ctx, test_va, test_va,
                PTE_R | PTE_X | PTE_A | PTE_D,  /* no PTE_V */
                PT_LEVEL_4K);

    uintptr_t result = vm_run_in_smode(&ctx, probe_exec, test_va);
    TEST_ASSERT("V=0 triggers instruction page fault", result == CAUSE_IPF);

    pt_pool_reset();
    TEST_END();
}

SV_REGISTER(valid04);
bool SVFN(valid04)(void) {
    TEST_BEGIN("VALID-04: R=0,W=1 reserved encoding triggers load page fault");
    if (!SUITE_SV_AVAILABLE) TEST_SKIP(SUITE_MODE_NAME " not declared by platform config");

    pt_context_t ctx;
    pt_pool_reset();
    pt_init(&ctx, SUITE_SATP_MODE);
    TEST_ASSERT("code mapping", setup_code_mapping(&ctx) == 0);

    uintptr_t test_va = (uintptr_t)test_fault_page;
    pt_map_page(&ctx, test_va, test_va,
                PTE_V | PTE_W | PTE_A | PTE_D,  /* R=0, W=1 */
                PT_LEVEL_4K);

    uintptr_t result = vm_run_in_smode(&ctx, probe_load, test_va);
    TEST_ASSERT("R=0,W=1 triggers load page fault", result == CAUSE_LPF);

    pt_pool_reset();
    TEST_END();
}

SV_REGISTER(valid05);
bool SVFN(valid05)(void) {
    TEST_BEGIN("VALID-05: R=0,W=1 reserved encoding triggers store page fault");
    if (!SUITE_SV_AVAILABLE) TEST_SKIP(SUITE_MODE_NAME " not declared by platform config");

    pt_context_t ctx;
    pt_pool_reset();
    pt_init(&ctx, SUITE_SATP_MODE);
    TEST_ASSERT("code mapping", setup_code_mapping(&ctx) == 0);

    uintptr_t test_va = (uintptr_t)test_fault_page;
    pt_map_page(&ctx, test_va, test_va,
                PTE_V | PTE_W | PTE_A | PTE_D,  /* R=0, W=1 */
                PT_LEVEL_4K);

    uintptr_t result = vm_run_in_smode(&ctx, probe_store, test_va);
    TEST_ASSERT("R=0,W=1 triggers store page fault", result == CAUSE_SPF);

    pt_pool_reset();
    TEST_END();
}
