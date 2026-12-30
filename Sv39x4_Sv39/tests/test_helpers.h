/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef SV39_SV39X4_TEST_HELPERS_H
#define SV39_SV39X4_TEST_HELPERS_H

/* ===================================================================
 * Forward header for two-stage tests.
 *
 * 本目录（Sv39_Sv39x4）及其 8 个借用目录仅承担 VS+G 两阶段翻译
 * 测试，不包含 G-stage 独立测试。两阶段 group test 文件直接 #include
 * 本头取得：
 *   - 测试框架 (test_framework.h)
 *   - VM/Hypervisor 通用定义 (vm/vm.h, hyp/hyp_*.h)
 *   - 两阶段 helpers (hyp/two_stage*.h, hyp/test_vs_helpers.h)
 *
 * 不再提供 _setup_with_victim() / _vsfault_check() 等 G-stage 局部
 * helper（仅在原 Sv39x4/tests/ 中给 G-stage 独立测试使用）。
 *
 * 注意：与 Sv39x4 共用 kernel.ld 中的 .vm_test_region 布局，因此本
 * 头 extern 出 test_data_area / test_fault_page / test_exec_page /
 * test_exec_target 等 linker 符号。
 * =================================================================== */

#include "test_framework.h"
#include "vm/vm.h"
#include "hyp/hyp_defs.h"
#include "hyp/hyp_csr.h"
#include "hyp/hyp_priv.h"
#include "hyp/hyp_reset.h"
#include "hyp/hyp_test.h"
#include "hyp/gstage_pt.h"
#include "hyp/two_stage.h"
#include "hyp/two_stage_helpers.h"
#include "hyp/test_vs_helpers.h"
#include "hyp/hyp_test_helpers.h"

/* ===================================================================
 * Suite paging-mode identity and availability gates
 *
 * SUITE_VSATP_MODE / SUITE_HGATP_MODE are pinned per directory by each
 * suite's Makefile (-DSUITE_VSATP_MODE=SATP_MODE_SV* and
 * -DSUITE_HGATP_MODE=HGATP_MODE_SV*x4); two_stage_helpers.h supplies the
 * platform-derived fallback when a Makefile omits one. The macros below
 * normalize the selected modes into the reported mode name plus the
 * matching SV39/48/57_AVAILABLE flag that capabilities.h derives from the
 * platform config declaration, so every case gates inline with
 *
 *     if (!SUITE_VS_AVAILABLE) TEST_SKIP(SUITE_VS_MODE_NAME " not ...");
 *     if (!SUITE_GSV_AVAILABLE) TEST_SKIP(SUITE_GMODE_NAME " not ...");
 *
 * A platform that does not declare a mode then reports SKIP per case
 * instead of taking a (guest-)page-fault on an identity mapping whose
 * VA/GPA is non-canonical for that mode. Cross-width cases that exercise
 * a mode other than the suite's own gate that mode directly by name,
 * e.g. `if (!SV48_AVAILABLE) TEST_SKIP("Sv48 not ...");`.
 *
 * Cases whose subject is mode-independent stay ungated on purpose:
 * TS-VSATP-04 asserts the reserved-MODE WARL readback (the readback IS
 * the assertion under test, so gating it would hide a DUT defect) and
 * TS-BARE-02/03/06 run with both stages Bare. Mode support is never
 * runtime-probed (capabilities.h design note 5).
 *
 * An unrecognized mode (e.g. an RV32 Sv32 fallback) degrades to
 * "never available" so the cases SKIP instead of failing the build.
 * =================================================================== */
#if SUITE_VSATP_MODE == SATP_MODE_SV39
#define SUITE_VS_MODE_NAME    "Sv39"
#define SUITE_VS_AVAILABLE    SV39_AVAILABLE
#elif SUITE_VSATP_MODE == SATP_MODE_SV48
#define SUITE_VS_MODE_NAME    "Sv48"
#define SUITE_VS_AVAILABLE    SV48_AVAILABLE
#elif SUITE_VSATP_MODE == SATP_MODE_SV57
#define SUITE_VS_MODE_NAME    "Sv57"
#define SUITE_VS_AVAILABLE    SV57_AVAILABLE
#else
#define SUITE_VS_MODE_NAME    "unsupported VS-stage mode"
#define SUITE_VS_AVAILABLE    0
#endif

#if SUITE_HGATP_MODE == HGATP_MODE_SV39X4
#define SUITE_GMODE_NAME      "Sv39x4"
#define SUITE_GSV_AVAILABLE   SV39_AVAILABLE
#elif SUITE_HGATP_MODE == HGATP_MODE_SV48X4
#define SUITE_GMODE_NAME      "Sv48x4"
#define SUITE_GSV_AVAILABLE   SV48_AVAILABLE
#elif SUITE_HGATP_MODE == HGATP_MODE_SV57X4
#define SUITE_GMODE_NAME      "Sv57x4"
#define SUITE_GSV_AVAILABLE   SV57_AVAILABLE
#else
#define SUITE_GMODE_NAME      "unsupported G-stage mode"
#define SUITE_GSV_AVAILABLE   0
#endif

/* Linker-provided test-region symbols (see kernel.ld). */
extern uint8_t test_data_area[];
extern uint8_t test_fault_page[];
extern uint8_t test_exec_page[];
extern uint8_t test_exec_target[];
extern uint8_t __vm_test_region_start[];
extern uint8_t __vm_test_region_end[];

/* ===================================================================
 * Shared VS-mode SUM-controlled load helper
 *
 * Used by Group 1 (test_vs_only), Group 7 (test_perm_cross), and
 * Group 9 (test_sum). The caller sets g_vs_sum_value before entering
 * VS-mode; the helper configures vsstatus.SUM accordingly then loads.
 * =================================================================== */
static volatile int g_vs_sum_value;

static uintptr_t vs_load_with_sum(uintptr_t va) {
    uintptr_t sm = SSTATUS_SUM_BIT;
    if (g_vs_sum_value)
        asm volatile ("csrs sstatus, %0" :: "r"(sm) : "memory");
    else
        asm volatile ("csrc sstatus, %0" :: "r"(sm) : "memory");
    volatile uint64_t *p = (volatile uint64_t *)va;
    (void)*p;
    return 0;
}

#endif /* SV39_SV39X4_TEST_HELPERS_H */
