/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/*
 * test_scountovf_vs.c - Group 10.1: VS-mode scountovf dual gating
 *
 * Tests HCROSS-SSCOFPMF-01 through HCROSS-SSCOFPMF-03
 * (migrated from COFPMF-SOV-08/09/10 in Sscofpmf_test_plan.md).
 *
 * norm:scountovf_vsmode_read_access:
 *   In VS-mode, scountovf bit X is readable when both mcounteren
 *   bit X and hcounteren bit X are set, otherwise reads as zero.
 *
 * mcounteren is an M-level CSR: from the S(HS)-mode normal state it is
 * reached through the tsbi_csr_* proxy. hcounteren is HS-level and stays a
 * direct CSRR/CSRW.
 *
 * All three cases run with menvcfg.CDE=0 (established in main.c): the
 * CDE=1 virtual-instruction path is norm:Ssccfg_virtual_scountovf_vs_vu
 * and is covered by Hypervisor_Ssccfg, not here.
 *
 * See DOCS/testplan/Hypervisor_Ss_test_plan.md Group 10.
 */

/* VS-mode trampoline: read scountovf and return its value */
static uintptr_t _vs_read_scountovf(uintptr_t arg)
{
    (void)arg;
    return CSRR(scountovf);
}

/* ------------------------------------------------------------------ */
/* HCROSS-SSCOFPMF-01: VS-mode both gates allow, real OF visible     */
/* ------------------------------------------------------------------ */
TEST_REGISTER(test_hcross_sscofpmf_01_vs_both_allow);
bool test_hcross_sscofpmf_01_vs_both_allow(void) {
    TEST_BEGIN("HCROSS-SSCOFPMF-01: VS-mode scountovf both gates allow");
    if (!SSCOFPMF_AVAILABLE) TEST_SKIP("Sscofpmf not supported");
    if (!H_AVAILABLE) TEST_SKIP("H extension not supported");
    unsigned n = COFPMF_TEST_COUNTER;

    /* Set both mcounteren and hcounteren bits, and confirm both took effect:
     * the fields are WARL and may be read-only zero
     * (norm:mcounteren_flds_rdonly0), in which case VS-mode reading zero is
     * the specified behaviour and not a scountovf mirroring failure. */
    uintptr_t mc_orig = tsbi_csr_read(CSR_MCOUNTEREN);
    uintptr_t hc_orig = CSRR(hcounteren);
    if (!cofpmf_mcounteren_set(n) || !cofpmf_hcounteren_set(n)) {
        tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
        CSRW(hcounteren, hc_orig);
        TEST_SKIP("mcounteren/hcounteren bit read-only zero: VS-mode cannot observe this counter");
    }

    /* Set OF=1 */
    uint64_t orig = cofpmf_read_event(n);
    cofpmf_write_event(n, orig | MHPMEVENT_OF);

    /* VS-mode read: no trap, and the bit reflects the real OF value */
    trap_expect_begin();
    uintptr_t sovf = run_in_vs_mode(_vs_read_scountovf, 0);
    bool trapped = trap_was_triggered();
    trap_expect_end();

    /* Restore before asserting (so cleanup always runs) */
    cofpmf_write_event(n, orig);
    tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
    CSRW(hcounteren, hc_orig);

    /* On a trap the VS payload never completed, so run_in_vs_mode's return
     * value is meaningless: only value-check a read that really executed.
     * The no-trap requirement itself is asserted either way. */
    TEST_ASSERT("VS-mode scountovf read no trap", !trapped);
    if (!trapped)
        TEST_ASSERT("VS-mode sees real OF value", (sovf & (1UL << n)) != 0);

    TEST_END();
}

/* ------------------------------------------------------------------ */
/* HCROSS-SSCOFPMF-02: VS-mode mcounteren=0 reads bit as zero        */
/* ------------------------------------------------------------------ */
TEST_REGISTER(test_hcross_sscofpmf_02_vs_mc0);
bool test_hcross_sscofpmf_02_vs_mc0(void) {
    TEST_BEGIN("HCROSS-SSCOFPMF-02: VS-mode scountovf mcounteren=0");
    if (!SSCOFPMF_AVAILABLE) TEST_SKIP("Sscofpmf not supported");
    if (!H_AVAILABLE) TEST_SKIP("H extension not supported");
    unsigned n = COFPMF_TEST_COUNTER;

    /* Clear mcounteren bit (hcounteren doesn't matter), set OF=1.  Read both
     * gates back: the masking must really come from mcounteren=0, and a bit
     * that cannot be cleared/set makes the precondition unreachable. */
    uintptr_t mc_orig = tsbi_csr_read(CSR_MCOUNTEREN);
    uintptr_t hc_orig = CSRR(hcounteren);
    if (!cofpmf_mcounteren_clear(n) || !cofpmf_hcounteren_set(n)) {
        tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
        CSRW(hcounteren, hc_orig);
        TEST_SKIP("cannot establish the mcounteren=0 / hcounteren=1 precondition (WARL)");
    }

    uint64_t orig = cofpmf_read_event(n);
    cofpmf_write_event(n, orig | MHPMEVENT_OF);

    /* VS-mode read: no trap, but the bit must be masked to zero */
    trap_expect_begin();
    uintptr_t sovf = run_in_vs_mode(_vs_read_scountovf, 0);
    bool trapped = trap_was_triggered();
    trap_expect_end();

    cofpmf_write_event(n, orig);
    tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
    CSRW(hcounteren, hc_orig);

    /* Value check only when the read really executed (a trapped
     * run_in_vs_mode return value is meaningless, see -01). */
    TEST_ASSERT("VS-mode scountovf read no trap", !trapped);
    if (!trapped)
        TEST_ASSERT("VS-mode bit masked to 0 with mcounteren=0",
                    (sovf & (1UL << n)) == 0);

    TEST_END();
}

/* ------------------------------------------------------------------ */
/* HCROSS-SSCOFPMF-03: VS-mode hcounteren=0 reads bit as zero        */
/* ------------------------------------------------------------------ */
TEST_REGISTER(test_hcross_sscofpmf_03_vs_hc0);
bool test_hcross_sscofpmf_03_vs_hc0(void) {
    TEST_BEGIN("HCROSS-SSCOFPMF-03: VS-mode scountovf hcounteren=0");
    if (!SSCOFPMF_AVAILABLE) TEST_SKIP("Sscofpmf not supported");
    if (!H_AVAILABLE) TEST_SKIP("H extension not supported");
    unsigned n = COFPMF_TEST_COUNTER;

    /* Set mcounteren=1, clear hcounteren, set OF=1.  Read both gates back so
     * the masking is provably due to hcounteren=0 alone. */
    uintptr_t mc_orig = tsbi_csr_read(CSR_MCOUNTEREN);
    uintptr_t hc_orig = CSRR(hcounteren);
    if (!cofpmf_mcounteren_set(n) || !cofpmf_hcounteren_clear(n)) {
        tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
        CSRW(hcounteren, hc_orig);
        TEST_SKIP("cannot establish the mcounteren=1 / hcounteren=0 precondition (WARL)");
    }

    uint64_t orig = cofpmf_read_event(n);
    cofpmf_write_event(n, orig | MHPMEVENT_OF);

    /* VS-mode read: no trap, but the bit must be masked to zero */
    trap_expect_begin();
    uintptr_t sovf = run_in_vs_mode(_vs_read_scountovf, 0);
    bool trapped = trap_was_triggered();
    trap_expect_end();

    cofpmf_write_event(n, orig);
    tsbi_csr_write(CSR_MCOUNTEREN, mc_orig);
    CSRW(hcounteren, hc_orig);

    /* Value check only when the read really executed (a trapped
     * run_in_vs_mode return value is meaningless, see -01). */
    TEST_ASSERT("VS-mode scountovf read no trap", !trapped);
    if (!trapped)
        TEST_ASSERT("VS-mode bit masked to 0 with hcounteren=0",
                    (sovf & (1UL << n)) == 0);

    TEST_END();
}
