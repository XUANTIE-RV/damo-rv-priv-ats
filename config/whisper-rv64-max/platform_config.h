/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef PLATFORM_WHISPER_RV64_MAX_H
#define PLATFORM_WHISPER_RV64_MAX_H

/* This header is included via CFLAGS -include for C code only.
 * Assembly-only constants are in rvmodel_macros.h (included via ASFLAGS). */

/* ===== Whisper RISC-V simulator platform address map ===== */

/* UART: Whisper does not have an MMIO UART device.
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

/* Platform name */
#define CONFIG_NAME           "Whisper RV64 RISC-V simulator"

/* ===== CLINT / Machine Timer =====
 * Addresses (CLINT_BASE_ADDRESS / RVMODEL_MSIP_ADDRESS /
 * RVMODEL_MTIMECMP_ADDRESS / RVMODEL_MTIME_ADDRESS) live in
 * rvmodel_macros.h, the single source for both C and assembly. */
/* Interrupt-controller / software-interrupt device capabilities (consumed by
 * common/capabilities.h to derive MSWI_AVAILABLE). */
#define CLINT_SUPPORTED            /* SiFive CLINT: MSIP@+0x0, MTIMECMP@+0x4000, MTIME@+0xBFF8 */
#define MSWI_SUPPORTED             /* machine software-interrupt device (msip MMIO) present */

/* ===== AIA =====
 * Whisper models an IMSIC per hart (M/S files + 63 guest files) and an
 * APLIC. Unlike Spike, the APLIC runs in DIRECT mode (not MSI): the M/S
 * IMSIC files accept APLIC delivery via eidelivery=0x40000000 (maplic/
 * saplic=true in whisper.json). Device declarations consumed by
 * common/capabilities.h to derive the *_AVAILABLE gates. */

/* --- IMSIC ---
 * Layout from whisper.json (mbase 0x24000000 / sbase 0x28000000, file
 * bases and GEILEN=63 come from rvmodel_macros.h): M stride 2^12, S
 * stride 2^18. Identity count measured on whisper: M=S=63 (one 64-bit
 * eip/eie register on RV64). The M/S files support APLIC/PLIC delivery
 * mode (eidelivery=0x40000000); guest files do not.
 * Optional characteristics intentionally NOT declared (suite cases SKIP):
 *   IMSIC_BE_SUPPORTED     - big-endian MSI write support not verified.
 *   IMSIC_INFILL_SUPPORTED - unoccupied-page read-only-zero infill not
 *                            verified. */
#define IMSIC_SUPPORTED            /* IMSIC interrupt files + *topei CSRs present */
#define IMSIC_M_STRIDE_LOG2        12
#define IMSIC_S_STRIDE_LOG2        18
#define IMSIC_MAX_IDENTITY         63      /* measured: M=S=63 */
#define IMSIC_EIDELIVERY_PLIC_SUPPORTED  /* M/S files support eidelivery=0x40000000 */
#define IMSIC_EI_REGS_BEYOND_N_ROZ /* measured: even eip/eie regs above N read 0, no trap */

/* --- APLIC ---
 * APLIC layout / delivery parameters consumed by the aia.aplic suite.
 * Derived from whisper.json (aplic section) and the Whisper APLIC model
 * (aplic/Domain.hpp DomainParams defaults), confirmed by measurement.
 * File bases for the IMSIC side come from rvmodel_macros.h.
 *
 * Model characteristics (compile-time declarations, NOT runtime probes):
 *   - Two domains: machine root (maplic) at APLIC_M_BASE, supervisor child
 *     (saplic) at APLIC_S_BASE; control region size APLIC_DOMAIN_SIZE.
 *   - num_sources = 2 (source 1 -> MEXT, source 2 -> SEXT); Child Index 0
 *     selects the supervisor domain; Hart Index == mhartid (0-based).
 *   - Both delivery modes supported (domaincfg.DM WARL, direct + MSI);
 *     the boot configures direct mode, but MSI is also writable.
 *   - domaincfg.BE is read-only 0 on the installed model (little-endian
 *     only, measured) -> APLIC_BE_SUPPORTED intentionally omitted.
 *   - All source modes supported (Inactive/Detached/Edge1/Edge0/Level1/
 *     Level0) -> SM mask bits 0,1,4,5,6,7.
 *   - IPRIOLEN = 8, EIIDLEN = 11 (model defaults).
 *   - mmsiaddrcfgh resets to 0 (L=0): MSI address config is software-
 *     configurable -> APLIC_MSIADDR_SW_CFG declared.
 *   - No runtime software-drivable wired input (source state is set via
 *     snapshot/IoDevice, not MMIO) -> APLIC_TEST_SOURCE_WIRE_CTRL and
 *     APLIC_UART_STIMULUS intentionally omitted (Level-dynamic and UART-
 *     stimulated MSI cases skip; Detached/Edge sources still pend via
 *     setipnum). */
#define APLIC_SUPPORTED            /* Advanced PLIC present (direct + MSI) */
#define APLIC_M_BASE              0x0c000000UL  /* machine root domain (maplic) */
#define APLIC_S_BASE              0x0d000000UL  /* supervisor child domain (saplic) */
#define APLIC_DOMAIN_SIZE         0x100000UL    /* control region size per domain */
#define APLIC_NUM_DOMAINS         2
#define APLIC_NUM_SOURCES         2             /* whisper.json num_sources */
#define APLIC_IPRIOLEN            8             /* target IPRIO field width */
#define APLIC_TEST_SOURCE         1             /* general test source (M-domain MEXT) */
#define APLIC_TEST_SOURCE_SM_MASK 0xF3          /* SM: Inactive|Detached|Edge1|Edge0|Level1|Level0 */
#define APLIC_CHILD_INDEX_S       0             /* root Child Index selecting the S domain */
#define APLIC_HART_INDEX_BASE     0             /* Hart Index == mhartid (0-based) */
#define APLIC_DIRECT_MODE_SUPPORTED             /* domaincfg.DM holds 0 (direct delivery) */
#define APLIC_MSI_MODE_SUPPORTED                /* domaincfg.DM holds 1 (MSI delivery) */
#define APLIC_MSIADDR_SW_CFG                    /* mmsiaddrcfgh.L resets 0, software-configurable */
/* APLIC_BE_SUPPORTED intentionally omitted: BE read-only 0 (measured). */
/* APLIC_TEST_SOURCE_WIRE_CTRL intentionally omitted: no runtime wire drive. */
/* APLIC_UART_STIMULUS intentionally omitted: no UART-backed source stimulus. */

/* No original (legacy) PLIC: PLIC_SUPPORTED intentionally omitted ->
 * PLIC_AVAILABLE=0, iprio reset-to-zero cases (PRIO-38/81) skip. */

/* AIA implementation characteristic (compile-time, NOT a runtime probe).
 * Consumed by the aia.Smaia / aia.Ssaia suites. */
#define PLATFORM_AIA_IPRIO_SIMPLIFIED   1  /* iprio array all read-only zero (measured) */

/* BREAKPOINT_DELEG_SUPPORTED is intentionally NOT declared: whisper
 * implements Sdtrig reentrancy option 2 (tcontrol.mte/mpte), which
 * hard-wires medeleg[3] to 0, so breakpoint exceptions cannot be
 * delegated to S/HS/VS-mode. Cases gating on BREAKPOINT_DELEG_AVAILABLE
 * skip on this platform. */

#endif /* PLATFORM_WHISPER_RV64_MAX_H */
