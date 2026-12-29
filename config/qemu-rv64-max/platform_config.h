/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef PLATFORM_QEMU_RV64_MAX_H
#define PLATFORM_QEMU_RV64_MAX_H

/* This header is included via CFLAGS -include for C code only.
 * Assembly-only constants are in rvmodel_macros.h (included via ASFLAGS). */

/* ===== QEMU virt platform address map ===== */

/* UART (NS16550 compatible) */
#define PLATFORM_UART0_BASE     0x10000000UL


/* Memory */
#ifndef PLATFORM_MEM_BASE
#define PLATFORM_MEM_BASE       0x80000000UL
#endif

#define PLATFORM_MEM_SIZE       0x10000000UL    /* 256 MB */

/* QEMU test device address (used by PMP rules that need to cover the
 * finisher region; the actual halt behavior is in rvmodel_macros.h) */
#define PLATFORM_TEST_DEVICE            0x100000UL

/* Platform name */
#define CONFIG_NAME           "QEMU RV64 MAX"


/* Some Case will crash qemu，mark those test as SKIP */
#define QEMU_SKIP_TESTS  1

/* ===== HPM counting capability (consumed by common/capabilities.h) =====
 * Sscofpmf/Zihpm leave the mhpmevent event-selector encoding
 * implementation-defined, and the SPEC never requires a given selector to
 * count.  Declare here only an encoding measured to really increment
 * mhpmcounterN on this platform; capabilities.h derives
 * SSCOFPMF_COUNTING_AVAILABLE from it, and counting-dependent cases skip
 * when it is absent.  QEMU maps mhpmcounterN to a host-level free-running
 * quantity: selectors 1 and 2 both increment (measured ~1e4 per nop).
 * Do NOT declare this on a platform whose counters never increment. */
#define SSCOFPMF_COUNT_EVENT  2

/* ===== CLINT / Machine Timer =====
 * Addresses (CLINT_BASE_ADDRESS / RVMODEL_MSIP_ADDRESS /
 * RVMODEL_MTIMECMP_ADDRESS / RVMODEL_MTIME_ADDRESS) live in
 * rvmodel_macros.h, the single source for both C and assembly. */
/* Interrupt-controller / software-interrupt device capabilities (consumed by
 * common/capabilities.h to derive MSWI_AVAILABLE). */
#define CLINT_SUPPORTED            /* SiFive CLINT: MSIP@+0x0, MTIMECMP@+0x4000, MTIME@+0xBFF8 */
#define MSWI_SUPPORTED             /* machine software-interrupt device (msip MMIO) present */

/* ===== AIA =====
 * QEMU virt with aia=aplic-imsic,aia-guests=7: an APLIC in MSI mode feeds
 * an IMSIC per hart (M/S files + 7 guest files, GEILEN=7). No original
 * PLIC. Device declarations consumed by common/capabilities.h. */

/* --- IMSIC --- (file bases / GEILEN from rvmodel_macros.h)
 * Identity count measured: N=255 (aia.imsic IFILE-26). eidelivery holds
 * only {0,1} on this machine (measured: 0x40000000 write does not hold),
 * so IMSIC_EIDELIVERY_PLIC_SUPPORTED is intentionally omitted and
 * IFILE-25 skips. Even eip/eie registers above N trap on access, so
 * IMSIC_EI_REGS_BEYOND_N_ROZ is intentionally omitted (IFILE-14 skips). */
#define IMSIC_SUPPORTED            /* IMSIC interrupt files + *topei CSRs present */
#define IMSIC_M_STRIDE_LOG2        12
#define IMSIC_S_STRIDE_LOG2        15      /* measured: guests=7 -> 8 pages/hart (ADDR-02/03) */
#define IMSIC_MAX_IDENTITY         255     /* measured: M=S=255 */

/* --- APLIC ---
 * APLIC layout / delivery parameters consumed by the aia.aplic suite.
 * Derived from the installed QEMU virt machine dumpdtb (aia=aplic-imsic,
 * aia-guests=7) and the QEMU APLIC model (hw/intc/riscv_aplic.c),
 * confirmed by measurement. IMSIC file bases / GEILEN come from
 * rvmodel_macros.h.
 *
 * Model characteristics (compile-time declarations, NOT runtime probes):
 *   - Two domains: machine root at APLIC_M_BASE (0xc000000), supervisor
 *     child at APLIC_S_BASE (0xd000000); control region size 0x8000;
 *     num-sources 96 (0x60); Child Index 0 selects the supervisor domain;
 *     Hart Index == mhartid (0-based).
 *   - aia=aplic-imsic ties the APLIC to MSI delivery: domaincfg.DM is
 *     read-only 1 (the domaincfg write only takes IE), so direct delivery
 *     is not available -> APLIC_DIRECT_MODE_SUPPORTED intentionally omitted.
 *   - domaincfg.BE is read-only 0 (little-endian only) -> APLIC_BE_SUPPORTED
 *     intentionally omitted.
 *   - All source modes supported (Inactive/Detached/Edge1/Edge0/Level1/
 *     Level0) -> SM mask bits 0,1,4,5,6,7.
 *   - IPRIOLEN = 8 (target IPRIO mask 0xff).
 *   - mmsiaddrcfgh resets to 0 (L=0) and the model computes outgoing MSI
 *     addresses from mmsiaddrcfg/smsiaddrcfg -> APLIC_MSIADDR_SW_CFG
 *     declared (the suite programs a linear layout at boot).
 *   - The UART is wired to a machine-domain source (UART0_IRQ), not the
 *     supervisor-domain source 1 used by the Spike UART stimulus, and no
 *     generic runtime wire drive is declared -> APLIC_UART_STIMULUS and
 *     APLIC_TEST_SOURCE_WIRE_CTRL intentionally omitted (UART-stimulated
 *     MSI forwarding and Level-dynamic cases skip; Detached/Edge sources
 *     still pend via setipnum, genmsi cases drive an extempore MSI). */
#define APLIC_SUPPORTED            /* Advanced PLIC in MSI mode */
#define APLIC_M_BASE              0x0c000000UL  /* machine root domain */
#define APLIC_S_BASE              0x0d000000UL  /* supervisor child domain */
#define APLIC_DOMAIN_SIZE         0x8000UL      /* control region size per domain */
#define APLIC_NUM_DOMAINS         2
#define APLIC_NUM_SOURCES         96            /* dumpdtb riscv,num-sources = 0x60 */
#define APLIC_IPRIOLEN            8             /* target IPRIO field width */
#define APLIC_TEST_SOURCE         1             /* general test source */
#define APLIC_TEST_SOURCE_SM_MASK 0xF3          /* SM: Inactive|Detached|Edge1|Edge0|Level1|Level0 */
#define APLIC_CHILD_INDEX_S       0             /* root Child Index selecting the S domain */
#define APLIC_HART_INDEX_BASE     0             /* Hart Index == mhartid (0-based) */
#define APLIC_MSI_MODE_SUPPORTED                /* domaincfg.DM read-only 1 (MSI delivery) */
#define APLIC_MSIADDR_SW_CFG                    /* mmsiaddrcfgh.L resets 0, software-configurable */
/* APLIC_DIRECT_MODE_SUPPORTED intentionally omitted: DM read-only 1 (MSI). */
/* APLIC_BE_SUPPORTED intentionally omitted: BE read-only 0 (little-endian). */
/* APLIC_UART_STIMULUS intentionally omitted: UART wired to M-domain UART0_IRQ. */
/* APLIC_TEST_SOURCE_WIRE_CTRL intentionally omitted: no runtime wire drive. */

/* No original (legacy) PLIC: PLIC_SUPPORTED intentionally omitted ->
 * PLIC_AVAILABLE=0, iprio reset-to-zero cases (PRIO-38/81) skip. */

/* AIA implementation characteristic (PROVISIONAL - verify on qemu). */
#define PLATFORM_AIA_IPRIO_SIMPLIFIED   0  /* PROVISIONAL - verify on qemu */

/* Breakpoint exceptions (cause 3) can be delegated to S/HS/VS-mode:
 * medeleg[3] is writable (measured). Consumed by common/capabilities.h
 * to derive BREAKPOINT_DELEG_AVAILABLE. */
#define BREAKPOINT_DELEG_SUPPORTED

/* Sdtrig mcontrol (type=2, deprecated) triggers are implemented
 * (measured: Sdtrig MC2-01 detects type=2). No UDB parameter exists for
 * this type, so it is declared by hand. Consumed by common/capabilities.h
 * to derive SDTRIG_MCONTROL2_AVAILABLE. */
#define SDTRIG_MCONTROL2_SUPPORTED

#endif /* PLATFORM_QEMU_RV64_MAX_H */
