/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/* ===================================================================
 * Group 6.3: TW priority and instruction scope (VS/VU-mode)
 *
 * HZWRS-08 ~ HZWRS-12
 *
 * Spec anchors:
 *   norm:Zawrs_priv_illegal_instr_excp (zawrs.adoc)
 *     - mstatus.TW=1 + wrs.nto in a non-M mode not completing within
 *       the bounded time limit -> illegal-instruction (2). The TW
 *       clause takes precedence over VTW, so VS/VU-mode report
 *       illegal-instruction, not virtual-instruction (same semantics
 *       as the WFI case HSTAT-06 in Hypervisor_CSR_test_plan.md).
 *   norm:Zawrs_virtual_instr_excp
 *     - the VTW clause names wrs.nto only; wrs.sto is bounded by its
 *       own short timeout and is never VTW-gated.
 *     - VTW only applies when V=1, so HS-mode is unaffected.
 *
 * The illegal-instruction exception is the product of a stall that
 * outlives the bounded time limit, so every case here builds its
 * reservation set in place (EXEC_RSRV_WRS_NTO/STO: the LR and the wrs
 * share one asm block in the executing privilege mode). The
 * bounded-time cases are watchdog-guarded and classified three ways by
 * hz_check_timeout_trap(), so a DUT that never intercepts fails
 * instead of hanging.
 * =================================================================== */

/* ---- HZWRS-08: VTW=1 + TW=1 VS-mode -> illegal-instruction ---- */

TEST_REGISTER(test_hzwrs_08);
bool test_hzwrs_08(void)
{
    TEST_BEGIN("HZWRS-08: VTW=1 + TW=1 VS-mode wrs.nto -> illegal");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    uintptr_t saved_mie = hz_quiet_interrupts();
    hstatus_set_vtw(true);
    tsbi_csr_set(CSR_MSTATUS, MSTATUS_TW_BIT);

    hz_vs_expect("HZWRS-08 VS-mode VTW=1/TW=1 wrs.nto", _vs_wrs_nto, true,
                 CAUSE_ILLEGAL_INST);

    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    HYP_TEST_END();
}

/* ---- HZWRS-09: VTW=1 + TW=1 VU-mode -> illegal-instruction ---- */

TEST_REGISTER(test_hzwrs_09);
bool test_hzwrs_09(void)
{
    TEST_BEGIN("HZWRS-09: VTW=1 + TW=1 VU-mode wrs.nto -> illegal");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    uintptr_t saved_mie = hz_quiet_interrupts();
    hstatus_set_vtw(true);
    tsbi_csr_set(CSR_MSTATUS, MSTATUS_TW_BIT);

    hz_vu_expect("HZWRS-09 VU-mode VTW=1/TW=1 wrs.nto", _vu_wrs_nto, true,
                 CAUSE_ILLEGAL_INST);

    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    HYP_TEST_END();
}

/* ---- HZWRS-10: VTW=1 applies only to wrs.nto (wrs.sto normal) ---- */

TEST_REGISTER(test_hzwrs_10);
bool test_hzwrs_10(void)
{
    TEST_BEGIN("HZWRS-10: VTW=1 VS-mode wrs.sto completes normally");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    /* The VTW clause names wrs.nto only. wrs.sto is bounded by its
     * implementation-defined short timeout and must not raise
     * virtual-instruction. No pending wake source is used (a pending
     * interrupt risks being taken mid-test), so now that the
     * reservation set is established in place the stall condition may
     * genuinely hold and wrs.sto may run to its short timeout: arm the
     * watchdog as the hang guard, mirroring WRS-11 in the Zawrs
     * suite. A recorded M-timer interrupt is therefore a legitimate
     * completion path here; a synchronous cause means wrs.sto trapped. */
    uintptr_t saved_mie = hz_quiet_interrupts();
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);

    uintptr_t wd_mie = hz_arm_watchdog();
    trap_expect_begin();
    (void)run_in_vs_mode(_vs_wrs_sto, 0);
    trap_expect_end();
    hz_disarm_watchdog(wd_mie);

    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    TEST_ASSERT("VS-mode wrs.sto completed without exception",
                hz_trap_is_watchdog_only());

    HYP_TEST_END();
}

/* ---- HZWRS-11: VTW does not affect HS-mode wrs.nto ---- */

TEST_REGISTER(test_hzwrs_11);
bool test_hzwrs_11(void)
{
    TEST_BEGIN("HZWRS-11: VTW=1 HS-mode wrs.nto completes normally");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    /* VTW gates only V=1 execution; HS-mode (V=0) is unaffected. */
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);
    hz_suppress_globals();
    uintptr_t saved_mideleg = hz_set_m_soft_pending();

    /* S-mode-normal: run natively in HS-mode (the M-native goto_priv
     * scaffolding is removed -- see the Hypervisor_Interrupts migration). */
    PRIV_DO(EXEC_RSRV_WRS_NTO());
    /* Clear before the assertion so the wake-source teardown stays on
     * the unconditional path regardless of the record content. */
    hz_clear_m_soft_pending(saved_mideleg);
    CHECK_NO_TRAP("HS-mode wrs.nto with VTW=1");

    hstatus_set_vtw(false);

    HYP_TEST_END();
}

/* ---- HZWRS-12: VS-mode TW=1 alone -> illegal-instruction ---- */

TEST_REGISTER(test_hzwrs_12);
bool test_hzwrs_12(void)
{
    TEST_BEGIN("HZWRS-12: VS-mode TW=1/VTW=0 wrs.nto -> illegal");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    /* Control case against HSTAT-06 (WFI semantics): mstatus.TW
     * alone intercepts wrs.nto in VS-mode with illegal-instruction. */
    uintptr_t saved_mie = hz_quiet_interrupts();
    hstatus_set_vtw(false);
    tsbi_csr_set(CSR_MSTATUS, MSTATUS_TW_BIT);

    hz_vs_expect("HZWRS-12 VS-mode TW=1/VTW=0 wrs.nto", _vs_wrs_nto, true,
                 CAUSE_ILLEGAL_INST);

    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    tsbi_csr_write(CSR_MIE, saved_mie);

    HYP_TEST_END();
}
