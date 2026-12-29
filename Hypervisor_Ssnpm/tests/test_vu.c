/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * test_vu.c - Group 3: H x Ssnpm - VU-mode pointer masking
 *
 * HZPM-VU-01 ~ HZPM-VU-07
 *
 * See DOCS/testplan/Hypervisor_Zpm_test_plan.md Group 3.
 *
 * Spec references:
 *   - norm:senvcfg_pmm_Ssnpm (supervisor.adoc): senvcfg.PMM controls
 *     PM for the next-lower privilege mode (U/VU).
 *   - norm:H_scsrs_nomatch (hypervisor.adoc): senvcfg has no VS CSR;
 *     it keeps its usual function and accessibility when V=1.
 *   - norm:pm_ignore_va / norm:pm_ignore_pa / norm:pm_per_mode_control.
 */

/* ----- HZPM-VU-01: PMLEN7 tagged load in VU-mode ----- */
TEST_REGISTER(test_hzpm_vu_01);
bool test_hzpm_vu_01(void) {
    TEST_BEGIN("HZPM-VU-01: PMLEN7 tagged load in VU-mode");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_VSATP_MODE(SUITE_VSATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN7))
        TEST_SKIP("PMLEN=7 not supported for U/VU-mode");

    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    *(volatile uint64_t *)HZPM_DATA1 = HZPM_MAGIC1;
    uintptr_t tagged = pm_tag_address(HZPM_DATA1, pm_max_tag(7), 7);

    uintptr_t r = two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    TEST_ASSERT_EQ("tagged load returns correct value", r, HZPM_MAGIC1);

    ts2_finish(&ctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-02: PMLEN16 tagged load in VU-mode ----- */
TEST_REGISTER(test_hzpm_vu_02);
bool test_hzpm_vu_02(void) {
    TEST_BEGIN("HZPM-VU-02: PMLEN16 tagged load in VU-mode");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_VSATP_MODE(SUITE_VSATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN16))
        TEST_SKIP("PMLEN=16 not supported for U/VU-mode");

    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    /* See test_helpers.h "PMLEN=16 VA-path mapping helper" and HZPM_TAG16:
     * an all-ones tag is a fixed point of the transformation once bit 47 of
     * the base is set, and the transformed VA is then a high-half alias that
     * the identity mapping does not cover when bit 47 is not the paging
     * sign-extension pivot (vsatp=Sv57). Mirror the whole identity range
     * into the alias, not just the data page, with U=1 because the payload
     * runs in VU-mode, and arm the trap window so a DUT which skips the
     * transformation reports the page fault instead of stalling on an
     * address nobody answers. */
    *(volatile uint64_t *)HZPM_DATA1 = HZPM_MAGIC2;
    uintptr_t tagged = pm_tag_address(HZPM_DATA1, HZPM_TAG16, 16);
    uintptr_t xformed = pm_transform_va(tagged, 16);
    TEST_ASSERT("tag is not a fixed point of the transform",
                tagged != xformed);

    int rc = hzpm_map_xformed_mirror(&ctx, tagged, VS_FLAGS_RWXU_AD);
    TEST_ASSERT("transformed alias range mapped", rc == 0);

    trap_expect_begin();
    uintptr_t r = two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    bool trapped = trap_was_triggered();
    trap_expect_end();

    TEST_ASSERT("tagged load must not fault (PM transform not applied?)",
                !trapped);
    if (trapped) {
        LOG_E("cause=0x%lx tval=0x%lx tagged=0x%lx xformed=0x%lx\n",
              (unsigned long)trap_get_cause(), (unsigned long)trap_get_tval(),
              (unsigned long)tagged, (unsigned long)xformed);
    } else {
        TEST_ASSERT_EQ("tagged load returns correct value", r, HZPM_MAGIC2);
    }

    ts2_finish(&ctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-03: PMLEN7 tagged store in VU-mode ----- */
TEST_REGISTER(test_hzpm_vu_03);
bool test_hzpm_vu_03(void) {
    TEST_BEGIN("HZPM-VU-03: PMLEN7 tagged store in VU-mode");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_VSATP_MODE(SUITE_VSATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN7))
        TEST_SKIP("PMLEN=7 not supported for U/VU-mode");

    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    *(volatile uint64_t *)HZPM_DATA2 = 0;
    uintptr_t tagged = pm_tag_address(HZPM_DATA2, pm_alt_tag(7), 7);

    two_stage_run_in_vu(&ctx, hzpm_store64, tagged);
    TEST_ASSERT_EQ("store via tagged VA reached untagged address",
                   *(volatile uint64_t *)HZPM_DATA2, HZPM_STORE_MAGIC);

    ts2_finish(&ctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-04: VU PM disabled -> tagged VA faults ----- */
TEST_REGISTER(test_hzpm_vu_04);
bool test_hzpm_vu_04(void) {
    TEST_BEGIN("HZPM-VU-04: PM disabled, tagged VA page-fault (VU)");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_VSATP_MODE(SUITE_VSATP_MODE);
    pm_set_umode(PMM_DISABLED);

    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    uintptr_t tagged = pm_tag_address(HZPM_DATA1, pm_max_tag(7), 7);

    /* Route the expected VU load page-fault (cause 13) to the HS handler so the
     * framework trap_record can observe it. ts2_setup_full_u maps kernel text
     * U=1 and the resident VS handler cannot fetch U=1 pages at S-level, so if
     * cause 13 stayed delegated to VS the fault would loop as an exec-fault
     * storm. setup_deleg_to_hs keeps medeleg[13]=1 and clears hedeleg[13]. */
    setup_deleg_to_hs(1UL << CAUSE_LOAD_PAGE_FAULT);

    trap_expect_begin();
    two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    TEST_ASSERT("trap triggered", trap_was_triggered());
    if (trap_was_triggered()) {
        TEST_ASSERT_EQ("cause=13 (load page-fault)",
                       trap_get_cause(),
                       (uintptr_t)CAUSE_LOAD_PAGE_FAULT);
    }
    trap_expect_end();

    ts2_finish(&ctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-05: VS-mode writes senvcfg.PMM directly ----- */
TEST_REGISTER(test_hzpm_vu_05);
bool test_hzpm_vu_05(void) {
    TEST_BEGIN("HZPM-VU-05: VS-mode writes senvcfg.PMM (no VS CSR)");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_HGATP_MODE(SUITE_HGATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN7))
        TEST_SKIP("PMLEN=7 not supported for U/VU-mode");

    /* norm:H_scsrs_nomatch: senvcfg has no matching VS CSR and keeps
     * its usual accessibility when V=1. If Smstateen is implemented,
     * open the ENVCFG gates so VS-mode may access senvcfg. */
    if (SMSTATEEN_AVAILABLE) {
        tsbi_csr_set(CSR_MSTATEEN0, STATEEN0_ENVCFG);
        hstateen_set_bits(0, STATEEN0_ENVCFG);
    }

    /* Single context with vsatp=Bare: both VS-mode and VU-mode
     * fetch via G-stage (U=1) pages, so one setup serves both
     * privilege levels, and senvcfg.PMM persists across the two
     * runs (no ts2_finish in between). The tagged access uses the
     * GPA zero-extend path (norm:pm_ignore_pa). */
    two_stage_ctx_t ctx;
    ts2_setup_full(&ctx, SATP_MODE_BARE, SUITE_HGATP_MODE);

    /* Guest OS (VS-mode) configures its own VU-mode PM */
    pm_set_umode(PMM_DISABLED);
    VS_EXPECT_NO_TRAP(
        two_stage_run_in_vs(&ctx, hzpm_write_senvcfg_pmm, PMM_PMLEN7));
    TEST_ASSERT_EQ("senvcfg.PMM written from VS-mode",
                   pm_get_umode(), PMM_PMLEN7);

    /* VU-mode tagged load must now succeed */
    *(volatile uint64_t *)HZPM_DATA1 = HZPM_MAGIC3;
    uintptr_t tagged = pm_tag_address(HZPM_DATA1, pm_max_tag(7), 7);
    uintptr_t r = two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    TEST_ASSERT_EQ("VU tagged load after VS-side senvcfg write",
                   r, HZPM_MAGIC3);

    ts2_finish(&ctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-06: VU PM independent of VS PM ----- */
TEST_REGISTER(test_hzpm_vu_06);
bool test_hzpm_vu_06(void) {
    TEST_BEGIN("HZPM-VU-06: VU PM independent of VS PM");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm hyp controls (henvcfg.PMM/hstatus.HUPMM) not implemented");
    REQUIRE_VSATP_MODE(SUITE_VSATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN7))
        TEST_SKIP("PMLEN=7 not supported for U/VU-mode");

    /* henvcfg.PMM=0 (VS PM off), senvcfg.PMM=PMLEN7 (VU PM on) */
    pm_set_vsmode(PMM_DISABLED);
    TEST_ASSERT_EQ("henvcfg.PMM disabled", pm_get_vsmode(), PMM_DISABLED);

    /* Part 1: U=1 mappings, VU tagged load succeeds (VU PM on) */
    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    *(volatile uint64_t *)HZPM_DATA1 = HZPM_MAGIC1;
    uintptr_t tagged = pm_tag_address(HZPM_DATA1, pm_max_tag(7), 7);

    uintptr_t r = two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    TEST_ASSERT_EQ("VU tagged load works with henvcfg.PMM=0",
                   r, HZPM_MAGIC1);
    ts2_finish(&ctx);

    /* Part 2: S-level mappings (VS-mode cannot fetch from U=1
     * pages), VS tagged load faults (VS PM off): invalid Sv39 VA. */
    two_stage_ctx_t sctx;
    ts2_setup_full(&sctx, SUITE_VSATP_MODE, HGATP_MODE_BARE);

    trap_expect_begin();
    two_stage_run_in_vs(&sctx, hzpm_load64, tagged);
    TEST_ASSERT("VS tagged load trapped", trap_was_triggered());
    if (trap_was_triggered()) {
        TEST_ASSERT_EQ("cause=13 (load page-fault)",
                       trap_get_cause(),
                       (uintptr_t)CAUSE_LOAD_PAGE_FAULT);
    }
    trap_expect_end();

    ts2_finish(&sctx);
    HYP_TEST_END();
}

/* ----- HZPM-VU-07: VU-mode GPA path zero-extend ----- */
TEST_REGISTER(test_hzpm_vu_07);
bool test_hzpm_vu_07(void) {
    TEST_BEGIN("HZPM-VU-07: GPA zero-extend (vsatp=Bare, VU-mode)");
    if (!H_AVAILABLE) TEST_SKIP("H extension not available");
    if (!SSNPM_AVAILABLE) TEST_SKIP("Ssnpm not implemented");
    REQUIRE_HGATP_MODE(SUITE_HGATP_MODE);
    if (!hzpm_try_set_u_pmm(PMM_PMLEN7))
        TEST_SKIP("PMLEN=7 not supported for U/VU-mode");

    two_stage_ctx_t ctx;
    ts2_setup_full_u(&ctx, SATP_MODE_BARE, SUITE_HGATP_MODE);

    /* norm:pm_ignore_pa: with vsatp.MODE=Bare the VU effective
     * address is a GPA; the upper PMLEN bits are replaced with 0. */
    *(volatile uint64_t *)HZPM_DATA1 = HZPM_MAGIC2;
    uintptr_t tagged = pm_tag_address(HZPM_DATA1, pm_max_tag(7), 7);

    uintptr_t r = two_stage_run_in_vu(&ctx, hzpm_load64, tagged);
    TEST_ASSERT_EQ("tagged GPA load returns correct value",
                   r, HZPM_MAGIC2);

    ts2_finish(&ctx);
    HYP_TEST_END();
}
