/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/* ===================================================================
 * Group 6.2: hstatus.VTW gating (VS/VU-mode wrs.nto)
 *
 * HZWRS-04 ~ HZWRS-07
 *
 * Spec anchors:
 *   norm:Zawrs_virtual_instr_excp
 *     - VS/VU + hstatus.VTW=1 + mstatus.TW=0 + wrs.nto not completing
 *       within the bounded time limit -> virtual-instruction (22).
 *   norm:vtw_virtinstr (hypervisor.adoc)
 *     - implementations MAY always raise virtual-instruction for
 *       VTW=1, even with pending globally-disabled interrupts; hence
 *       HZWRS-06 is a record-only case.
 *   norm:H_virtinst_xtval
 *     - on a virtual-instruction trap, stval is written the same as
 *       for an illegal-instruction trap (instruction encoding or 0).
 *   hstatus.SPV
 *     - written to 1 on trap entry into HS-mode from V=1; verified
 *       via the delegated-to-HS delivery path (HZWRS-07).
 *
 * The virtual-instruction exception is the product of a stall that
 * outlives the bounded time limit, not a decode-time check, so every
 * case here builds its reservation set in place (EXEC_RSRV_WRS_NTO:
 * the LR and the wrs share one asm block inside the VS/VU callback).
 * An LR issued in HS-mode before run_in_vs/vu_mode() would sit behind
 * two mret, and machine.adoc norm:xret_clr_lr_resv lets the DUT clear
 * it - stall condition (a) of norm:Zawrs_wrs-nto_stall_exec would then
 * be unmet, wrs.nto would legitimately complete at once and the
 * exception could never fire. The bounded-time cases are additionally
 * watchdog-guarded and classified three ways by
 * hz_check_timeout_trap(), so a DUT that never intercepts fails
 * instead of hanging.
 * =================================================================== */

/* ---- HZWRS-04: VS + VTW=1/TW=0 wrs.nto -> virtual-instruction ---- */

TEST_REGISTER(test_hzwrs_04);
bool test_hzwrs_04(void)
{
    TEST_BEGIN("HZWRS-04: VS-mode VTW=1 wrs.nto -> virtual-instruction");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    uintptr_t saved_mie = hz_quiet_interrupts();
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);

    hz_vs_expect("HZWRS-04 VS-mode VTW=1 wrs.nto", _vs_wrs_nto, true,
                 CAUSE_VIRTUAL_INSTRUCTION);

    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    HYP_TEST_END();
}

/* ---- HZWRS-05: VU + VTW=1/TW=0 wrs.nto -> virtual-instruction ---- */

TEST_REGISTER(test_hzwrs_05);
bool test_hzwrs_05(void)
{
    TEST_BEGIN("HZWRS-05: VU-mode VTW=1 wrs.nto -> virtual-instruction");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    uintptr_t saved_mie = hz_quiet_interrupts();
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);

    hz_vu_expect("HZWRS-05 VU-mode VTW=1 wrs.nto", _vu_wrs_nto, true,
                 CAUSE_VIRTUAL_INSTRUCTION);

    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    HYP_TEST_END();
}

/* ---- HZWRS-06: VTW=1 with pending locally enabled IRQ (record) ---- */

TEST_REGISTER(test_hzwrs_06);
bool test_hzwrs_06(void)
{
    TEST_BEGIN("HZWRS-06: VTW=1 + pending locally enabled IRQ (record)");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    /* Record-only case (norm:vtw_virtinstr): both completing
     * immediately (norm:Zawrs_exec_resume_rules) and trapping with
     * virtual-instruction (the VTW interception permission) are legal
     * implementations. Record the choice; constrain only the trap
     * type when a trap is taken. The wake source is a VS-level
     * software interrupt: hvip.VSSIP injected, routed to VS-level by
     * hideleg[2] and locally enabled by vsie.SSIE. */
    uintptr_t saved_mie = hz_quiet_interrupts();
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);
    hz_suppress_globals();
    hz_set_vs_soft_pending();

    trap_expect_begin();
    (void)run_in_vs_mode(_vs_wrs_nto, 0);
    bool trapped = trap_was_triggered();
    uintptr_t cause = trap_get_cause();
    trap_expect_end();

    hz_clear_vs_soft_pending();
    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);

    if (trapped) {
        LOG_I("implementation takes the VTW interception: wrs.nto "
              "raised an exception despite the pending locally enabled "
              "VS-level IRQ\n");
        TEST_ASSERT_EQ("VTW interception trap type", cause,
                       (uintptr_t)CAUSE_VIRTUAL_INSTRUCTION);
    } else {
        /* The reservation set is established in place (the LR shares
         * the callback's asm block, so no xRET sits between it and the
         * wrs), so this immediate completion is a genuine
         * norm:Zawrs_exec_resume_rules outcome: a locally enabled VS
         * interrupt was pending, stall condition (c) never held and the
         * implementation correctly did not stall. It is NOT an artifact
         * of a reservation cleared by the mode transition. */
        LOG_I("implementation completes wrs.nto immediately with "
              "the pending locally enabled IRQ (no VTW interception); "
              "the reservation set was established in place in VS-mode, "
              "so the wake source - not a lost reservation - explains "
              "the completion\n");
        TEST_ASSERT("wrs.nto completed without exception", true);
    }

    HYP_TEST_END();
}

/* ---- HZWRS-07: VTW trap report (cause/stval/SPV) ---- */

TEST_REGISTER(test_hzwrs_07);
bool test_hzwrs_07(void)
{
    TEST_BEGIN("HZWRS-07: VTW trap report (cause=22, stval, SPV=1)");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!ZAWRS_AVAILABLE) TEST_SKIP("Zawrs not implemented");

    /* Delegate virtual-instruction to HS-mode so hstatus.SPV is
     * written by hardware on trap entry (SPV is only written for
     * traps taken into HS-mode) and captured by the framework's
     * HS-mode handler (trap_get_spv). */
    tsbi_deleg_or((1UL << CAUSE_VIRTUAL_INSTRUCTION), 0);

    uintptr_t saved_mie = hz_quiet_interrupts();
    tsbi_csr_clear(CSR_MSTATUS, MSTATUS_TW_BIT);
    hstatus_set_vtw(true);

    hz_vs_expect("HZWRS-07 VS-mode VTW=1 wrs.nto", _vs_wrs_nto, true,
                 CAUSE_VIRTUAL_INSTRUCTION);

    if (trap_was_triggered()) {
        /* norm:H_virtinst_xtval: stval written as for an
         * illegal-instruction trap - the trapping instruction
         * encoding, or zero if the implementation writes zero. */
        uintptr_t tv = trap_get_tval();
        TEST_ASSERT("stval is 0 or the wrs.nto encoding",
                    tv == 0 || tv == WRS_NTO_ENC);
        TEST_ASSERT("hstatus.SPV=1 (trap taken from V=1 into HS)",
                    trap_get_spv());
    }

    hstatus_set_vtw(false);
    tsbi_csr_write(CSR_MIE, saved_mie);
    tsbi_deleg_clear((1UL << CAUSE_VIRTUAL_INSTRUCTION), 0);

    HYP_TEST_END();
}
