/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef PLATFORM_SPIKE_RV64_MAX_H
#define PLATFORM_SPIKE_RV64_MAX_H

/* This header is included via CFLAGS -include for C code only.
 * Assembly-only constants are in rvmodel_macros.h (included via ASFLAGS). */

/* ===== Spike RISC-V ISA simulator platform address map ===== */

/* UART: Spike does not have an MMIO UART device.
 * Terminal output uses HTIF (Host-Target Interface) via tohost/fromhost.
 * PLATFORM_UART0_BASE is retained as a placeholder because other code
 * (e.g. page_table.c, smepmp) references it; the HTIF UART driver in
 * uart.c does not use this address. */
#define PLATFORM_UART0_BASE     0x10000000UL

/* Select HTIF-based UART driver (see uart.c UART_TYPE_SAIL) */
#define PLATFORM_UART_TYPE      1

/* Memory */
#ifndef PLATFORM_MEM_BASE
#define PLATFORM_MEM_BASE       0x80000000UL
#endif

#define PLATFORM_MEM_SIZE       0x10000000UL    /* 256 MB */

/* Spike uses tohost/fromhost for termination (no test device) */

/* Platform name */
#define CONFIG_NAME           "Spike RV64 RISC-V ISA simulator"

/* ===== CLINT / Machine Timer =====
 * Addresses (CLINT_BASE_ADDRESS / RVMODEL_MSIP_ADDRESS /
 * RVMODEL_MTIMECMP_ADDRESS / RVMODEL_MTIME_ADDRESS) live in
 * rvmodel_macros.h, the single source for both C and assembly. */
/* Interrupt-controller / software-interrupt device capabilities (consumed by
 * common/capabilities.h to derive MSWI_AVAILABLE). */
#define CLINT_SUPPORTED            /* SiFive CLINT: MSIP@+0x0, MTIMECMP@+0x4000, MTIME@+0xBFF8 */
#define MSWI_SUPPORTED             /* machine software-interrupt device (msip MMIO) present */

/* ===== AIA =====
 * With Smaia/Ssaia in the ISA, Spike models an IMSIC per hart fed by an
 * APLIC in MSI mode. Device presence declarations below are consumed by
 * common/capabilities.h to derive the *_AVAILABLE gates. */

/* AIA implementation characteristic (compile-time, NOT a runtime probe).
 * Consumed by the aia.Smaia / aia.Ssaia suites. */
#define PLATFORM_AIA_IPRIO_SIMPLIFIED   1  /* iprio array all read-only zero (measured) */

/* AIA VS-level virtual-interrupt implementation characteristics consumed by
 * the aia.Hypervisor suite (normalized in common/capabilities.h). Both are
 * intentionally NOT declared here because the installed Spike models them
 * as the legal minimal implementation (measured):
 *   AIA_HVIEN_BIT13_SUPPORTED - hvien is entirely read-only zero, so bit 13
 *                               is not writable; hvien/hvip injection cases
 *                               SKIP (AIA_HVIEN_BIT13_AVAILABLE=0).
 *   AIA_HVIPRIO_SUPPORTED     - hviprio1/hviprio2 are entirely read-only
 *                               zero; VS priority-configuration cases SKIP
 *                               (AIA_HVIPRIO_AVAILABLE=0).
 * hvictl is fully writable (IID implements 6 bits); hideleg/hvip expose only
 * bits 2/6/10 (bit 13 read-only zero, no Shlcofideleg). */

/* --- IMSIC --- */
/* IMSIC layout parameters consumed by the aia.imsic suite. File bases and
 * GEILEN come from rvmodel_macros.h; the strides and identity count below
 * complete the layout description (model characteristics, verified against
 * the IMSIC model):
 *   M-level: one 4 KiB page per hart, stride 2^12.
 *   S-level: 64 pages (S file + guests + infill hole) per hart, stride 2^18;
 *            guest file g sits at S_base + hart*2^18 + g*2^12.
 *   Identity count: 32 even eip/eie registers of 64 bits -> N = 2047.
 * Optional characteristics intentionally NOT declared (suite cases SKIP):
 *   IMSIC_BE_SUPPORTED            - little-endian only; seteipnum_be writes
 *                                   may be ignored (MSI-02).
 *   IMSIC_EIDELIVERY_PLIC_SUPPORTED - eidelivery holds only {0,1}; the
 *                                   0x40000000 PLIC/APLIC mode is absent
 *                                   (IFILE-25).
 *   IMSIC_INFILL_SUPPORTED        - unoccupied pages inside the IMSIC address
 *                                   ranges are not backed by read-only-zero
 *                                   devices (ADDR-04/05/11). */
#define IMSIC_SUPPORTED            /* IMSIC interrupt files + *topei CSRs present */
#define IMSIC_M_STRIDE_LOG2        12
#define IMSIC_S_STRIDE_LOG2        18
#define IMSIC_MAX_IDENTITY         2047

/* --- APLIC ---
 * APLIC layout / delivery parameters consumed by the aia.aplic suite.
 * Derived from the Spike APLIC model (riscv/aplic.cc, riscv/platform.h)
 * and confirmed by measurement. File bases for the IMSIC side come from
 * rvmodel_macros.h (IMSIC_M_FILE / IMSIC_S_FILE).
 *
 * Model characteristics (compile-time declarations, NOT runtime probes):
 *   - Two domains: machine root at APLIC_M_BASE, supervisor child at
 *     APLIC_S_BASE; control region size APLIC_DOMAIN_SIZE.
 *   - domaincfg.DM is read-only 1 (MSI delivery only); direct delivery
 *     and IDC structures are not modeled -> APLIC_DIRECT_MODE_SUPPORTED
 *     intentionally omitted (Group 4 skips).
 *   - domaincfg.BE is read-only 0 (little-endian only) ->
 *     APLIC_BE_SUPPORTED intentionally omitted.
 *   - sourcecfg.SM forces any nonzero value to Level1 (6); only
 *     Inactive (0) and Level1 (6) are supported -> SM mask bit0|bit6.
 *   - mmsiaddrcfgh resets with L=1 and hidden fields (hardwired MSI
 *     addressing) -> APLIC_MSIADDR_SW_CFG intentionally omitted.
 *   - APLIC Hart Index equals mhartid (0-based).
 *   - The only software-drivable wired input is the ns16550 UART, wired
 *     to supervisor-domain source 1; no generic controllable wire ->
 *     APLIC_TEST_SOURCE_WIRE_CTRL intentionally omitted (Level-source
 *     dynamic cases skip; UART-driven MSI cases use source 1). */
#define APLIC_SUPPORTED            /* Advanced PLIC in MSI mode feeds the IMSICs */
#define APLIC_M_BASE              0x0c000000UL  /* machine root domain */
#define APLIC_S_BASE              0x0d000000UL  /* supervisor child domain */
#define APLIC_DOMAIN_SIZE         0x8000UL      /* control region size per domain */
#define APLIC_NUM_DOMAINS         2
#define APLIC_NUM_SOURCES         1023          /* model accessible source range 1..1023 */
#define APLIC_IPRIOLEN            8             /* target IPRIO field width */
#define APLIC_TEST_SOURCE         1             /* general test source (also UART source) */
#define APLIC_TEST_SOURCE_SM_MASK 0x41          /* supported SM: Inactive(0) | Level1(6) */
#define APLIC_CHILD_INDEX_S       0             /* root Child Index selecting the S domain */
#define APLIC_HART_INDEX_BASE     0             /* Hart Index == mhartid (0-based) */
#define APLIC_MSI_MODE_SUPPORTED                /* domaincfg.DM holds 1 (MSI delivery) */
/* UART-backed MSI stimulus: the ns16550 UART (interrupt-parent = APLIC_S,
 * interrupts = <1>) drives supervisor-domain source 1. Enabling its IER
 * THRI bit raises the source input level; clearing IER lowers it. This is
 * the platform facility the MSI-forwarding cases use to pend a source. */
#define APLIC_UART_STIMULUS                     /* ns16550 drives S-domain source 1 */
#define APLIC_UART_BASE         0x10000000UL
#define APLIC_UART_SOURCE       1
#define APLIC_UART_DOMAIN       1               /* supervisor domain */
/* APLIC_DIRECT_MODE_SUPPORTED intentionally omitted: DM read-only 1, no IDC. */
/* APLIC_BE_SUPPORTED intentionally omitted: BE read-only 0 (little-endian). */
/* APLIC_MSIADDR_SW_CFG intentionally omitted: mmsiaddrcfgh.L resets to 1. */
/* APLIC_TEST_SOURCE_WIRE_CTRL intentionally omitted: no generic controllable wire. */


/* Breakpoint exceptions (cause 3) can be delegated to S/HS/VS-mode:
 * medeleg[3] is writable (measured). Consumed by common/capabilities.h
 * to derive BREAKPOINT_DELEG_AVAILABLE. */
#define BREAKPOINT_DELEG_SUPPORTED

/* Sdtrig mcontrol (type=2, deprecated) triggers are implemented
 * (measured: Sdtrig MC2-01 detects type=2). No UDB parameter exists for
 * this type, so it is declared by hand. Consumed by common/capabilities.h
 * to derive SDTRIG_MCONTROL2_AVAILABLE. */
#define SDTRIG_MCONTROL2_SUPPORTED


#endif /* PLATFORM_SPIKE_RV64_MAX_H */
