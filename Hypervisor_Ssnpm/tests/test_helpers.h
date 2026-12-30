/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef HZPM_SSNPM_TEST_HELPERS_H
#define HZPM_SSNPM_TEST_HELPERS_H

/* ===================================================================
 * Shared helpers for Hypervisor x Ssnpm cross tests
 *
 * See DOCS/testplan/Hypervisor_Zpm_test_plan.md Groups 1-5 and 8.
 *
 * Provides:
 *   - Capability gates (H extension, Ssnpm, Ssnpm hyp controls)
 *   - Scratch data addresses inside .vm_test_region
 *   - Shared VS/VU-mode payload functions (tagged load/store/AMO,
 *     senvcfg/henvcfg access, ecall)
 * =================================================================== */

#include "test_framework.h"
#include "encoding.h"
#include "hyp/two_stage_helpers.h"
#include "hyp/hyp_test_helpers.h"
#include "pm/pm_cfg.h"
#include "pm/pm_addr.h"

/* ===================================================================
 * Scratch data addresses (inside .vm_test_region)
 *
 * ts2_setup_full() maps the whole region at 4KB granularity in both
 * VS-stage and G-stage (identity), so these addresses are usable as
 * VA (vsatp != Bare), GPA (vsatp == Bare) and SPA alike.
 * =================================================================== */

#define HZPM_DATA1      (TEST_REGION_BASE + 0x0200)
#define HZPM_DATA2      (TEST_REGION_BASE + 0x1000)
#define HZPM_DATA3      (TEST_REGION_BASE + 0x2000)
#define HZPM_DATA4      (TEST_REGION_BASE + 0x3000)

/* An address inside the region's 2MB superpage but beyond the mapped
 * 4KB pages: usable as "unmapped" VA/GPA for fault tests. */
#define HZPM_UNMAPPED   (TEST_REGION_END + 0x10000)

#define HZPM_MAGIC1     0xDEADBEEFCAFE1234ULL
#define HZPM_MAGIC2     0x1234567890ABCDEFULL
#define HZPM_MAGIC3     0x0F0F0F0FF0F0F0F0ULL
#define HZPM_STORE_MAGIC 0xA5A5A5A55A5A5A5AULL
#define HZPM_AMO_ADDEND 42ULL

/* ===================================================================
 * PMM configuration helpers (return false instead of skipping so
 * that TEST_SKIP stays in the test body)
 * =================================================================== */

/* Set henvcfg.PMM; returns true iff the encoding read back. */
static bool hzpm_try_set_vs_pmm(unsigned pmm) {
    pm_set_vsmode(pmm);
    return pm_get_vsmode() == pmm;
}

/* Set senvcfg.PMM; returns true iff the encoding read back. */
static bool hzpm_try_set_u_pmm(unsigned pmm) {
    pm_set_umode(pmm);
    return pm_get_umode() == pmm;
}

/* Set hstatus.HUPMM; returns true iff the encoding read back. */
static bool hzpm_try_set_hupmm(unsigned pmm) {
    pm_set_hupmm(pmm);
    return pm_get_hupmm() == pmm;
}

/* ===================================================================
 * PMLEN=16 VA-path mapping helper
 *
 * norm:pm_ignore_va replaces the upper PMLEN bits of a VA with copies
 * of bit (XLEN-PMLEN-1), which is bit 47 for PMLEN=16 on RV64. The
 * resulting VA equals the identity-mapped one only when bit 47 is also
 * the paging sign-extension pivot, i.e. vsatp=Sv48. With vsatp=Sv57 the
 * pivot is bit 56, so a base address carrying bit 47 (a MEM_BASE at or
 * above 2^47) transforms into a high-half alias: a distinct, canonical
 * VA that the identity mapping built by ts2_setup_full() does not cover.
 *
 * Two rules follow for every PMLEN=16 VA-path case:
 *
 * 1. Do not use an all-ones tag. When bit 47 of the base is set, the
 *    transformation replicates ones into bits[63:48], so an all-ones tag
 *    is a fixed point: tagged == transformed, and the case can no longer
 *    tell "PM applied" from "PM not applied". pm_alt_tag(16) is not a
 *    fixed point on any base.
 * 2. Map the transformed VA explicitly with the helper below. Where it
 *    coincides with the identity VA (Sv39/Sv48 bases with bit 47 clear,
 *    or Sv48 bases with it set) pt_map_page() re-installs the same leaf
 *    PTE, so calling it unconditionally is safe on every paging mode.
 * =================================================================== */

/* Tag value for every PMLEN=16 VA-path case. It has to satisfy two
 * constraints at once, which rules out both pm_max_tag(16) and
 * pm_alt_tag(16):
 *
 * - Not a fixed point of the transformation. With bit 47 of the base set
 *   the transform fills bits[63:48] with ones, so an all-ones tag leaves
 *   the address unchanged and the case cannot tell "PM applied" from "PM
 *   not applied".
 * - Still a canonical Sv57 VA, so that a DUT which skips the
 *   transformation is handed an address whose handling IS architecturally
 *   defined. bits[63:57] must all equal bit 56; a non-canonical address
 *   leaves the DUT free to do anything, and on a platform that returns no
 *   response for an access it cannot resolve the hart simply stalls, so
 *   the case reports nothing at all instead of failing.
 *
 * 0xFF00 has bit 56 = 1 with bits[63:57] all ones (canonical), and its
 * Sv57 root index bits[56:48] = 0x100 differs from the transformed
 * address's 0x1FF, so it stays unmapped and faults cleanly. Under
 * Sv39/Sv48 no non-zero PMLEN=16 tag can be canonical (Sv39 needs
 * bits[63:39] == bit 38, forcing the tag to zero), so there only the
 * non-fixed-point property is achievable; those platforms do report the
 * resulting page fault, which HZPM-VS-06 already relies on. */
#define HZPM_TAG16   0xFF00ULL

/* Mirror the VS-stage identity mapping into the address range the PMLEN=16
 * transformation produces, at the same granularities ts2_setup_full()/_u()
 * use: 2MiB for low memory (payload code, stack, page-table pool) and 4KiB
 * for the test region.
 *
 * Mirroring only the single data page is NOT enough, and that is what made
 * this case stall the board while its single-stage counterparts passed.
 * If the DUT applies the masking to an implicit access as well --
 * instruction fetch or the page-table walk, which
 * norm:pm_not_apply_implicit forbids -- then the transformed PC or
 * page-table address lands in the alias range too. A one-page alias leaves
 * those unresolvable, and the VS-level handler cannot fetch either, so the
 * hart stalls without reporting anything. Covering the whole range keeps
 * the case reportable; whether implicit accesses are wrongly masked is a
 * separate question, covered by HZPM-TRAP-06.
 *
 * The mirror is skipped when the transformation leaves the range alone
 * (base bit 47 clear, so the alias coincides with the identity VA), which
 * keeps the existing mapping and its U-bit layout untouched on those
 * platforms. @vs_flags must match what the setup call used:
 * VS_FLAGS_RWX_S_AD for VS-mode, VS_FLAGS_RWXU_AD for VU-mode.
 * Returns the number of leaf mappings that failed (0 on success), so a
 * page-table pool exhaustion stays reportable instead of silent. */
static int hzpm_map_xformed_mirror(two_stage_ctx_t *ctx, uintptr_t tagged,
                                   uintptr_t vs_flags) {
    uintptr_t xformed = pm_transform_va(tagged, 16);
    uintptr_t delta = xformed - HZPM_DATA1;

    if (delta == 0)
        return 0;

    uintptr_t lo_base = PLATFORM_MEM_BASE & ~(uintptr_t)(PAGE_SIZE_2M - 1);
    uintptr_t lo_end = TEST_REGION_BASE & ~(uintptr_t)(PAGE_SIZE_2M - 1);
    int fails = 0;

    for (uintptr_t a = lo_base; a < lo_end; a += PAGE_SIZE_2M)
        if (pt_map_page(&ctx->vs_ctx, a + delta, a, vs_flags,
                        PT_LEVEL_2M) != 0)
            fails++;

    for (uintptr_t a = TEST_REGION_BASE; a < TEST_REGION_END;
         a += PAGE_SIZE_4K)
        if (pt_map_page(&ctx->vs_ctx, a + delta, a, vs_flags,
                        PT_LEVEL_4K) != 0)
            fails++;

    return fails;
}

/* ===================================================================
 * Shared VS/VU-mode payload functions
 *
 * Executed via two_stage_run_in_vs() / two_stage_run_in_vu() /
 * run_in_vs_mode() / run_in_vu_mode(). They perform a single memory
 * or CSR operation against the (possibly tagged) address in arg.
 * =================================================================== */

static uintptr_t hzpm_load64(uintptr_t addr) {
    return (uintptr_t)*(volatile uint64_t *)addr;
}

static uintptr_t hzpm_store64(uintptr_t addr) {
    *(volatile uint64_t *)addr = HZPM_STORE_MAGIC;
    return 0;
}

static uintptr_t hzpm_amoadd64(uintptr_t addr) {
    uint64_t old_val;
    uint64_t addend = HZPM_AMO_ADDEND;
    asm volatile("amoadd.d %0, %1, (%2)"
                 : "=r"(old_val) : "r"(addend), "r"(addr) : "memory");
    return (uintptr_t)old_val;
}

/* Write senvcfg.PMM from VS-mode (norm:H_scsrs_nomatch: senvcfg has
 * no VS CSR and keeps its usual accessibility when V=1). */
static uintptr_t hzpm_write_senvcfg_pmm(uintptr_t pmm) {
    uintptr_t v = CSRR(CSR_SENVCFG);
    v &= ~SENVCFG_PMM_MASK;
    v |= ((uintptr_t)(pmm & 0x3) << SENVCFG_PMM_OFF);
    CSRW(CSR_SENVCFG, v);
    return 0;
}

/* Access henvcfg from VS-mode: must raise virtual-instruction. */
static uintptr_t hzpm_write_henvcfg(uintptr_t val) {
    CSRW(CSR_HENVCFG, val);
    return 0;
}

#endif /* HZPM_SSNPM_TEST_HELPERS_H */
