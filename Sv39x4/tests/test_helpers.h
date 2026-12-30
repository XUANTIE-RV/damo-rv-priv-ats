/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef GSTAGE_TEST_HELPERS_H
#define GSTAGE_TEST_HELPERS_H

/* ===================================================================
 * Shared declarations for all Sv*x4 G-stage test files (.c files
 * included by test_register.c).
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
#include "hyp/test_vs_helpers.h"

/* ===================================================================
 * Suite G-stage mode identity and its availability gate
 *
 * SUITE_HGATP_MODE is pinned per directory by the suite Makefile
 * (-DSUITE_HGATP_MODE=HGATP_MODE_SV39X4/48X4/57X4). SUITE_GSV_AVAILABLE
 * normalizes the matching SV39/48/57_AVAILABLE flag that capabilities.h
 * derives from the platform config declaration, and SUITE_GMODE_NAME is
 * the reported mode name.
 *
 * Every case that walks a G-stage built in the suite mode gates inline
 * with
 *
 *     if (!SUITE_GSV_AVAILABLE) TEST_SKIP(SUITE_GMODE_NAME " not ...");
 *
 * so a platform that does not declare the mode reports SKIP per case
 * instead of taking a guest-page-fault on an identity mapping whose GPA
 * is non-canonical for that mode. Cases whose assertions hold regardless
 * of which mode is enabled stay ungated on purpose: the Bare, WARL and
 * fallback members of the hgatp CSR group (GHCSR-01, 03..05, 07..09) and
 * the dual-Bare pass-through group (GBARE-01..05) keep covering the DUT
 * on any H-extension platform. Cases that assert the suite mode itself is
 * enabled -- GHCSR-02 (MODE=SUITE_HGATP_MODE sticks), GHCSR-06 and
 * GROOT-01 (PPN[1:0] masked to zero in Sv*x4) -- gate like the
 * table-walking cases: with the mode write dropped by WARL, hgatp reads
 * back all-zero and their readback checks would pass vacuously.
 * Mode support is never runtime-probed
 * (capabilities.h design note 5).
 * =================================================================== */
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
#error "SUITE_HGATP_MODE must be HGATP_MODE_SV39X4, SV48X4 or SV57X4"
#endif

/* Linker-provided test-region symbols (see kernel.ld). */
extern uint8_t test_data_area[];
extern uint8_t test_fault_page[];
extern uint8_t test_exec_page[];
extern uint8_t test_exec_target[];
extern uint8_t __vm_test_region_start[];
extern uint8_t __vm_test_region_end[];

/* The test region base address is the start of the .vm_test_region
 * section. It is 2MB-aligned. */
#define TEST_REGION_BASE   ((uintptr_t)__vm_test_region_start)

/* G_FLAGS_RWXU_AD (identity-mapping flags with U=1, since all G-stage
 * accesses are treated as U-mode; norm:H_vm_gpapriv) is provided by
 * common/hyp/gstage_pt.h. Do NOT redefine it locally. */

/* ===================================================================
 * Shared helpers (defined in test_helpers.c) for cross-group reuse.
 * Originally lived in test_pte_valid.c; extracted to break implicit
 * include-order coupling between Group files.
 * =================================================================== */

/* Build a G-stage that:
 *   1. identity-maps low-mem (kernel + UART) at 2MB,
 *   2. identity-maps the .vm_test_region pages at 4KB,
 *   3. installs the caller-supplied flags as the leaf for the 4KB
 *      page that contains victim_gpa.
 *
 * After this returns, the M-mode caller can two_stage_run_in_vs() to
 * trigger the desired fault on victim_gpa. */
void _setup_with_victim(two_stage_ctx_t *ctx,
                        uintptr_t victim_gpa,
                        uintptr_t victim_flags);

/* Run helper(target) inside VS-mode under a G-stage built with the
 * supplied victim flags. Returns true iff a guest-page-fault fires
 * with cause == expected_cause. */
bool _vsfault_check(uintptr_t (*helper)(uintptr_t),
                    uintptr_t target,
                    uintptr_t victim_flags,
                    uintptr_t expected_cause);

#endif /* GSTAGE_TEST_HELPERS_H */
