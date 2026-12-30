/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COMMON_AIA_APLIC_HELPERS_H
#define COMMON_AIA_APLIC_HELPERS_H

/* ===================================================================
 * Shared APLIC memory-mapped register access helpers (AdvPLIC.adoc).
 *
 * Plain MMIO accessors for the APLIC domain control region and IDC
 * structures, built on mem_ops.h. These do NOT probe hardware
 * capability for gating: gating is compile-time via APLIC_AVAILABLE
 * (capabilities.h) and the config declarations. WARL/WLRL write-back
 * reads here are the verification assertions of the cases themselves.
 *
 * Domain bases / layout parameters come from the platform config
 * (rvmodel_macros.h first, platform_config.h for additions). The
 * architectural fallbacks keep non-APLIC configs compiling; the suite
 * skips at run time via APLIC_AVAILABLE.
 *
 * Reference: RISC-V AIA Specification, Version 1.0, Chapter 4 (APLIC).
 * =================================================================== */

#include "test_framework.h"
#include "mem_ops.h"
#include "aia/aia_defs.h"

/* -------------------------------------------------------------------
 * Layout parameters (config overrides; architectural fallbacks).
 * ------------------------------------------------------------------- */
#ifndef APLIC_M_BASE
#define APLIC_M_BASE            0x0c000000UL
#endif
#ifndef APLIC_S_BASE
#define APLIC_S_BASE            0x0d000000UL
#endif
#ifndef APLIC_DOMAIN_SIZE
#define APLIC_DOMAIN_SIZE       0x8000UL    /* control region size */
#endif
#ifndef APLIC_NUM_DOMAINS
#define APLIC_NUM_DOMAINS       2
#endif
#ifndef APLIC_NUM_SOURCES
#define APLIC_NUM_SOURCES       1023
#endif
#ifndef APLIC_IPRIOLEN
#define APLIC_IPRIOLEN          8
#endif
#ifndef APLIC_TEST_SOURCE
#define APLIC_TEST_SOURCE       1
#endif
#ifndef APLIC_CHILD_INDEX_S
#define APLIC_CHILD_INDEX_S     0
#endif
#ifndef APLIC_HART_INDEX_BASE
#define APLIC_HART_INDEX_BASE   0
#endif

/* -------------------------------------------------------------------
 * Control-region register offsets (AdvPLIC.adoc Table 4.1).
 * ------------------------------------------------------------------- */
#define APLIC_DOMAINCFG         0x0000
#define APLIC_SOURCECFG_BASE    0x0004      /* sourcecfg[1] */
#define APLIC_MMSIADDRCFG       0x1BC0
#define APLIC_MMSIADDRCFGH      0x1BC4
#define APLIC_SMSIADDRCFG       0x1BC8
#define APLIC_SMSIADDRCFGH      0x1BCC
#define APLIC_SETIP_BASE        0x1C00      /* setip[0] */
#define APLIC_SETIPNUM          0x1CDC
#define APLIC_IN_CLRIP_BASE     0x1D00      /* in_clrip[0] */
#define APLIC_CLRIPNUM          0x1DDC
#define APLIC_SETIE_BASE        0x1E00      /* setie[0] */
#define APLIC_SETIENUM          0x1EDC
#define APLIC_CLRIE_BASE        0x1F00      /* clrie[0] */
#define APLIC_CLRIENUM          0x1FDC
#define APLIC_SETIPNUM_LE       0x2000
#define APLIC_SETIPNUM_BE       0x2004
#define APLIC_GENMSI            0x3000
#define APLIC_TARGET_BASE       0x3004      /* target[1] */
#define APLIC_IDC_BASE          0x4000
#define APLIC_IDC_SIZE          32

/* IDC register offsets within a 32-byte structure. */
#define APLIC_IDC_IDELIVERY     0x00
#define APLIC_IDC_IFORCE        0x04
#define APLIC_IDC_ITHRESHOLD    0x08
#define APLIC_IDC_TOPI          0x18
#define APLIC_IDC_CLAIMI        0x1C

/* domaincfg fields. */
#define APLIC_DOMAINCFG_HIGH    0x80000000UL  /* bits 31:24 read-only 0x80 */
#define APLIC_DOMAINCFG_IE      (1UL << 8)
#define APLIC_DOMAINCFG_DM      (1UL << 2)
#define APLIC_DOMAINCFG_BE      (1UL << 0)

/* sourcecfg fields. */
#define APLIC_SOURCECFG_D       (1UL << 10)
#define APLIC_SOURCECFG_CHILD   0x3FFUL       /* bits 9:0 Child Index */
#define APLIC_SOURCECFG_SM      0x7UL         /* bits 2:0 Source Mode */

/* Source mode encodings (D = 0). */
#define APLIC_SM_INACTIVE       0
#define APLIC_SM_DETACHED       1
#define APLIC_SM_EDGE1          4
#define APLIC_SM_EDGE0          5
#define APLIC_SM_LEVEL1         6
#define APLIC_SM_LEVEL0         7

/* target fields (direct mode). */
#define APLIC_TARGET_HART_SHIFT 18
#define APLIC_TARGET_HART_MASK  0xFFFC0000UL  /* bits 31:18 */
#define APLIC_TARGET_IPRIO_MASK 0xFFUL        /* bits 7:0 */
/* target fields (MSI mode). */
#define APLIC_TARGET_GUEST_SHIFT 12
#define APLIC_TARGET_GUEST_MASK 0x3F000UL     /* bits 17:12 */
#define APLIC_TARGET_EIID_MASK  0x7FFUL       /* bits 10:0 */

/* genmsi fields. */
#define APLIC_GENMSI_HART_MASK  0xFFFC0000UL  /* bits 31:18 */
#define APLIC_GENMSI_BUSY       (1UL << 12)
#define APLIC_GENMSI_EIID_MASK  0x7FFUL       /* bits 10:0 */

/* mmsiaddrcfgh fields. */
#define APLIC_MMSIADDRCFGH_L    (1UL << 31)
#define APLIC_MMSIADDRCFGH_HHXS_SHIFT 24
#define APLIC_MMSIADDRCFGH_LHXS_SHIFT 20
#define APLIC_MMSIADDRCFGH_HHXW_SHIFT 16
#define APLIC_MMSIADDRCFGH_LHXW_SHIFT 12
#define APLIC_MMSIADDRCFGH_HPPN_MASK  0xFFFUL /* bits 11:0 */

/* topi / claimi fields. */
#define APLIC_TOPI_ID_SHIFT     16
#define APLIC_TOPI_ID_MASK      0x3FF0000UL   /* bits 25:16 */
#define APLIC_TOPI_PRIO_MASK    0xFFUL        /* bits 7:0 */

/* -------------------------------------------------------------------
 * Domain base address. Domain 0 is the machine-level root, domain 1
 * the supervisor-level child; further domains (if any) stride from the
 * root by the control-region size.
 * ------------------------------------------------------------------- */
static inline uintptr_t aplic_domain_base(unsigned int domain)
{
    if (domain == 0)
        return APLIC_M_BASE;
    if (domain == 1)
        return APLIC_S_BASE;
    return APLIC_M_BASE + (uintptr_t)domain * APLIC_DOMAIN_SIZE;
}

/* -------------------------------------------------------------------
 * Plain 32-bit register read / write (naturally aligned). A fence
 * orders the MMIO access against surrounding memory operations.
 * ------------------------------------------------------------------- */

/* Byte-swap a 32-bit value without relying on libgcc (__bswapsi2 is not
 * linked in the bare-metal runtime). Used for big-endian MSI ports. */
static inline uint32_t aplic_bswap32(uint32_t v)
{
    return ((v & 0x000000FFu) << 24) | ((v & 0x0000FF00u) << 8) |
           ((v & 0x00FF0000u) >> 8)  | ((v & 0xFF000000u) >> 24);
}

static inline uint32_t aplic_rd(unsigned int domain, uintptr_t off)
{
    uint32_t v = mem_load32(aplic_domain_base(domain) + off);
    asm volatile("fence" ::: "memory");
    return v;
}
static inline void aplic_wr(unsigned int domain, uintptr_t off, uint32_t val)
{
    mem_store32(aplic_domain_base(domain) + off, val);
    asm volatile("fence" ::: "memory");
}

/* sourcecfg[i] / target[i] (i >= 1). */
static inline uint32_t aplic_sourcecfg(unsigned int d, unsigned int i)
{ return aplic_rd(d, APLIC_SOURCECFG_BASE + 4UL * (i - 1)); }
static inline void aplic_set_sourcecfg(unsigned int d, unsigned int i, uint32_t v)
{ aplic_wr(d, APLIC_SOURCECFG_BASE + 4UL * (i - 1), v); }
static inline uint32_t aplic_target(unsigned int d, unsigned int i)
{ return aplic_rd(d, APLIC_TARGET_BASE + 4UL * (i - 1)); }
static inline void aplic_set_target(unsigned int d, unsigned int i, uint32_t v)
{ aplic_wr(d, APLIC_TARGET_BASE + 4UL * (i - 1), v); }

/* Bitmap registers: bit for source i lives in word i/32, bit i%32. */
static inline uint32_t aplic_setip_word(unsigned int d, unsigned int k)
{ return aplic_rd(d, APLIC_SETIP_BASE + 4UL * k); }
static inline uint32_t aplic_in_clrip_word(unsigned int d, unsigned int k)
{ return aplic_rd(d, APLIC_IN_CLRIP_BASE + 4UL * k); }
static inline uint32_t aplic_setie_word(unsigned int d, unsigned int k)
{ return aplic_rd(d, APLIC_SETIE_BASE + 4UL * k); }
static inline uint32_t aplic_clrie_word(unsigned int d, unsigned int k)
{ return aplic_rd(d, APLIC_CLRIE_BASE + 4UL * k); }

/* Single-source pending / enable / rectified-input readers. */
static inline unsigned int aplic_pending(unsigned int d, unsigned int i)
{ return (aplic_setip_word(d, i / 32) >> (i % 32)) & 1; }
static inline unsigned int aplic_enable(unsigned int d, unsigned int i)
{ return (aplic_setie_word(d, i / 32) >> (i % 32)) & 1; }
static inline unsigned int aplic_rectified(unsigned int d, unsigned int i)
{ return (aplic_in_clrip_word(d, i / 32) >> (i % 32)) & 1; }

/* By-number ports. */
static inline void aplic_set_pending(unsigned int d, unsigned int i)
{ aplic_wr(d, APLIC_SETIPNUM, i); }
static inline void aplic_clear_pending(unsigned int d, unsigned int i)
{ aplic_wr(d, APLIC_CLRIPNUM, i); }
static inline void aplic_set_enable(unsigned int d, unsigned int i)
{ aplic_wr(d, APLIC_SETIENUM, i); }
static inline void aplic_clear_enable(unsigned int d, unsigned int i)
{ aplic_wr(d, APLIC_CLRIENUM, i); }

/* domaincfg convenience. */
static inline uint32_t aplic_domaincfg(unsigned int d)
{ return aplic_rd(d, APLIC_DOMAINCFG); }
static inline void aplic_set_domaincfg(unsigned int d, uint32_t v)
{ aplic_wr(d, APLIC_DOMAINCFG, v); }

/* -------------------------------------------------------------------
 * IDC structure access (direct delivery mode). hart is the hart index
 * within the domain; structure sits at 0x4000 + hart*32.
 * ------------------------------------------------------------------- */
static inline uintptr_t aplic_idc_base(unsigned int d, unsigned int hart)
{ return aplic_domain_base(d) + APLIC_IDC_BASE + (uintptr_t)hart * APLIC_IDC_SIZE; }
static inline uint32_t aplic_idc_rd(unsigned int d, unsigned int hart, uintptr_t off)
{
    uint32_t v = mem_load32(aplic_idc_base(d, hart) + off);
    asm volatile("fence" ::: "memory");
    return v;
}
static inline void aplic_idc_wr(unsigned int d, unsigned int hart, uintptr_t off, uint32_t val)
{
    mem_store32(aplic_idc_base(d, hart) + off, val);
    asm volatile("fence" ::: "memory");
}

#endif /* COMMON_AIA_APLIC_HELPERS_H */
