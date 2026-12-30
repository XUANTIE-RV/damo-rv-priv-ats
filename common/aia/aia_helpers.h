/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COMMON_AIA_HELPERS_H
#define COMMON_AIA_HELPERS_H

/* ===================================================================
 * Shared AIA CSR access helpers (Smaia / Ssaia suites).
 *
 * Single authoritative inline-accessor layer for the AIA-added CSRs,
 * built on the framework CSRR/CSRW/CSRS/CSRC macros (encoding.h) and the
 * architectural constants in aia/aia_defs.h. These are plain accesses:
 * they do NOT swallow traps. A case that expects an exception wraps the
 * access in EXPECT_TRAP / PRIV_DO + CHECK_TRAP itself, so the assertion
 * stays explicit and no "trap-or-not both pass" workaround hides here.
 *
 * Reference: RISC-V AIA Specification, Version 1.0 (CSRs.adoc,
 * MSLevel.adoc, IMSIC.adoc).
 * =================================================================== */

#include "test_framework.h"
#include "aia/aia_defs.h"

/* -------------------------------------------------------------------
 * Machine-level indirect window: miselect / mireg
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_miselect(void)  { return CSRR(CSR_MISELECT); }
static inline void aia_write_miselect(uintptr_t v) { CSRW(CSR_MISELECT, v); }
static inline uintptr_t aia_read_mireg(void)     { return CSRR(CSR_MIREG); }
static inline void aia_write_mireg(uintptr_t v)  { CSRW(CSR_MIREG, v); }
static inline uintptr_t aia_swap_mireg(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrw %0, " CSR_STR(CSR_MIREG) ", %1"
                 : "=r"(r) : "rK"(v) : "memory");
    return r;
}

/* -------------------------------------------------------------------
 * Supervisor-level indirect window: siselect / sireg
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_siselect(void)  { return CSRR(CSR_SISELECT); }
static inline void aia_write_siselect(uintptr_t v) { CSRW(CSR_SISELECT, v); }
static inline uintptr_t aia_read_sireg(void)     { return CSRR(CSR_SIREG); }
static inline void aia_write_sireg(uintptr_t v)  { CSRW(CSR_SIREG, v); }
static inline uintptr_t aia_swap_sireg(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrw %0, " CSR_STR(CSR_SIREG) ", %1"
                 : "=r"(r) : "rK"(v) : "memory");
    return r;
}

/* -------------------------------------------------------------------
 * VS-level indirect window: vsiselect / vsireg (H extension)
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_vsiselect(void) { return CSRR(CSR_VSISELECT); }
static inline void aia_write_vsiselect(uintptr_t v) { CSRW(CSR_VSISELECT, v); }
static inline uintptr_t aia_read_vsireg(void)    { return CSRR(CSR_VSIREG); }
static inline void aia_write_vsireg(uintptr_t v) { CSRW(CSR_VSIREG, v); }

/* -------------------------------------------------------------------
 * Top external interrupt CSRs: mtopei / stopei / vstopei (IMSIC)
 * A write claims the currently-reported identity (value written ignored);
 * the swap form returns the pre-claim value in one atomic CSR instruction.
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_mtopei(void)    { return CSRR(CSR_MTOPEI); }
static inline void aia_write_mtopei(uintptr_t v) { CSRW(CSR_MTOPEI, v); }
static inline uintptr_t aia_swap_mtopei(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrw %0, " CSR_STR(CSR_MTOPEI) ", %1"
                 : "=r"(r) : "rK"(v) : "memory");
    return r;
}
static inline uintptr_t aia_read_stopei(void)    { return CSRR(CSR_STOPEI); }
static inline void aia_write_stopei(uintptr_t v) { CSRW(CSR_STOPEI, v); }
static inline uintptr_t aia_swap_stopei(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrw %0, " CSR_STR(CSR_STOPEI) ", %1"
                 : "=r"(r) : "rK"(v) : "memory");
    return r;
}
static inline uintptr_t aia_read_vstopei(void)   { return CSRR(CSR_VSTOPEI); }
static inline void aia_write_vstopei(uintptr_t v) { CSRW(CSR_VSTOPEI, v); }
static inline uintptr_t aia_swap_vstopei(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrw %0, " CSR_STR(CSR_VSTOPEI) ", %1"
                 : "=r"(r) : "rK"(v) : "memory");
    return r;
}

/* -------------------------------------------------------------------
 * Top interrupt CSRs (read-only): mtopi / stopi / vstopi
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_mtopi(void)     { return CSRR(CSR_MTOPI); }
static inline uintptr_t aia_read_stopi(void)     { return CSRR(CSR_STOPI); }
static inline uintptr_t aia_read_vstopi(void)    { return CSRR(CSR_VSTOPI); }

/* -------------------------------------------------------------------
 * Virtual interrupt enables / pending: mvien / mvip
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_mvien(void)     { return CSRR(CSR_MVIEN); }
static inline void aia_write_mvien(uintptr_t v)  { CSRW(CSR_MVIEN, v); }
static inline void aia_set_mvien(uintptr_t b)    { CSRS(CSR_MVIEN, b); }
static inline void aia_clear_mvien(uintptr_t b)  { CSRC(CSR_MVIEN, b); }
static inline uintptr_t aia_read_mvip(void)      { return CSRR(CSR_MVIP); }
static inline void aia_write_mvip(uintptr_t v)   { CSRW(CSR_MVIP, v); }
static inline void aia_set_mvip(uintptr_t b)     { CSRS(CSR_MVIP, b); }
static inline void aia_clear_mvip(uintptr_t b)   { CSRC(CSR_MVIP, b); }

/* -------------------------------------------------------------------
 * State-enable CSRs: mstateen0 / hstateen0
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_mstateen0(void) { return CSRR(CSR_MSTATEEN0); }
static inline void aia_write_mstateen0(uintptr_t v) { CSRW(CSR_MSTATEEN0, v); }
static inline void aia_set_mstateen0(uintptr_t b) { CSRS(CSR_MSTATEEN0, b); }
static inline void aia_clear_mstateen0(uintptr_t b) { CSRC(CSR_MSTATEEN0, b); }
static inline uintptr_t aia_read_hstateen0(void) { return CSRR(CSR_HSTATEEN0); }
static inline void aia_write_hstateen0(uintptr_t v) { CSRW(CSR_HSTATEEN0, v); }
static inline void aia_set_hstateen0(uintptr_t b) { CSRS(CSR_HSTATEEN0, b); }
static inline void aia_clear_hstateen0(uintptr_t b) { CSRC(CSR_HSTATEEN0, b); }

/* -------------------------------------------------------------------
 * Hypervisor virtual-interrupt CSRs (H extension): hvien / hvip /
 * hvictl / hideleg / hgeip. Provided here so non-HYP-linked AIA suites
 * can still name them; cases using them gate on H_AVAILABLE.
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_hvien(void)     { return CSRR(CSR_HVIEN); }
static inline void aia_write_hvien(uintptr_t v)  { CSRW(CSR_HVIEN, v); }
static inline uintptr_t aia_read_hvip(void)      { return CSRR(CSR_HVIP); }
static inline void aia_write_hvip(uintptr_t v)   { CSRW(CSR_HVIP, v); }
static inline void aia_set_hvip(uintptr_t b)     { CSRS(CSR_HVIP, b); }
static inline void aia_clear_hvip(uintptr_t b)   { CSRC(CSR_HVIP, b); }
static inline uintptr_t aia_read_hvictl(void)    { return CSRR(CSR_HVICTL); }
static inline void aia_write_hvictl(uintptr_t v) { CSRW(CSR_HVICTL, v); }
static inline uintptr_t aia_read_hideleg(void)   { return CSRR(CSR_HIDELEG); }
static inline void aia_write_hideleg(uintptr_t v) { CSRW(CSR_HIDELEG, v); }
static inline void aia_set_hideleg(uintptr_t b)  { CSRS(CSR_HIDELEG, b); }
static inline void aia_clear_hideleg(uintptr_t b) { CSRC(CSR_HIDELEG, b); }
static inline uintptr_t aia_read_hgeip(void)     { return CSRR(CSR_HGEIP); }

/* ===================================================================
 * iprio array addressing (MSLevel.adoc)
 *
 * The priority byte for major interrupt `irq` lives in:
 *   RV64: iselect = IMSIC_IPRIO0 + 2*(irq/8), byte shift = (irq%8)*8
 *         (only even-numbered iprio registers exist)
 *   RV32: iselect = IMSIC_IPRIO0 + (irq/4),   byte shift = (irq%4)*8
 * ------------------------------------------------------------------- */
static inline unsigned int iprio_iselect_for_irq(unsigned int irq)
{
#if __riscv_xlen == 64
    return IMSIC_IPRIO0 + 2 * (irq / 8);
#else
    return IMSIC_IPRIO0 + (irq / 4);
#endif
}

static inline unsigned int iprio_byte_shift_for_irq(unsigned int irq)
{
#if __riscv_xlen == 64
    return (irq % 8) * 8;
#else
    return (irq % 4) * 8;
#endif
}

/* M-level iprio byte read / write (read-modify-write, plain access). */
static inline uint8_t aia_m_read_iprio(unsigned int irq)
{
    aia_write_miselect(iprio_iselect_for_irq(irq));
    uintptr_t reg = aia_read_mireg();
    return (uint8_t)(reg >> iprio_byte_shift_for_irq(irq));
}

static inline void aia_m_write_iprio(unsigned int irq, uint8_t prio)
{
    unsigned int shift = iprio_byte_shift_for_irq(irq);
    aia_write_miselect(iprio_iselect_for_irq(irq));
    uintptr_t reg = aia_read_mireg();
    reg &= ~((uintptr_t)0xFF << shift);
    reg |= (uintptr_t)prio << shift;
    aia_write_mireg(reg);
}

/* S-level iprio byte read / write (read-modify-write, plain access). */
static inline uint8_t aia_s_read_iprio(unsigned int irq)
{
    aia_write_siselect(iprio_iselect_for_irq(irq));
    uintptr_t reg = aia_read_sireg();
    return (uint8_t)(reg >> iprio_byte_shift_for_irq(irq));
}

static inline void aia_s_write_iprio(unsigned int irq, uint8_t prio)
{
    unsigned int shift = iprio_byte_shift_for_irq(irq);
    aia_write_siselect(iprio_iselect_for_irq(irq));
    uintptr_t reg = aia_read_sireg();
    reg &= ~((uintptr_t)0xFF << shift);
    reg |= (uintptr_t)prio << shift;
    aia_write_sireg(reg);
}

/* ===================================================================
 * IMSIC interrupt-file indirect register access (IMSIC.adoc)
 * Plain accesses; a case expecting an exception arms the trap itself.
 * =================================================================== */
static inline uintptr_t aia_imsic_m_read(unsigned int reg)
{
    aia_write_miselect(reg);
    return aia_read_mireg();
}
static inline void aia_imsic_m_write(unsigned int reg, uintptr_t v)
{
    aia_write_miselect(reg);
    aia_write_mireg(v);
}
static inline uintptr_t aia_imsic_s_read(unsigned int reg)
{
    aia_write_siselect(reg);
    return aia_read_sireg();
}
static inline void aia_imsic_s_write(unsigned int reg, uintptr_t v)
{
    aia_write_siselect(reg);
    aia_write_sireg(v);
}

/* eip/eie register number and bit position for an interrupt identity. */
static inline unsigned int imsic_eip_reg_for_id(unsigned int id)
{
#if __riscv_xlen == 64
    return IMSIC_EIP0 + 2 * (id / 64);
#else
    return IMSIC_EIP0 + (id / 32);
#endif
}
static inline unsigned int imsic_eie_reg_for_id(unsigned int id)
{
#if __riscv_xlen == 64
    return IMSIC_EIE0 + 2 * (id / 64);
#else
    return IMSIC_EIE0 + (id / 32);
#endif
}
static inline unsigned int imsic_bit_for_id(unsigned int id)
{
#if __riscv_xlen == 64
    return id % 64;
#else
    return id % 32;
#endif
}

/* Set/clear an M-level interrupt-file pending bit (identity >= 1). */
static inline void aia_imsic_m_set_eip(unsigned int id, int pending)
{
    unsigned int reg = imsic_eip_reg_for_id(id);
    uintptr_t v = aia_imsic_m_read(reg);
    if (pending)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_m_write(reg, v);
}
/* Set/clear an M-level interrupt-file enable bit (identity >= 1). */
static inline void aia_imsic_m_set_eie(unsigned int id, int enable)
{
    unsigned int reg = imsic_eie_reg_for_id(id);
    uintptr_t v = aia_imsic_m_read(reg);
    if (enable)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_m_write(reg, v);
}
/* Set/clear an S-level interrupt-file pending bit (identity >= 1). */
static inline void aia_imsic_s_set_eip(unsigned int id, int pending)
{
    unsigned int reg = imsic_eip_reg_for_id(id);
    uintptr_t v = aia_imsic_s_read(reg);
    if (pending)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_s_write(reg, v);
}
/* Set/clear an S-level interrupt-file enable bit (identity >= 1). */
static inline void aia_imsic_s_set_eie(unsigned int id, int enable)
{
    unsigned int reg = imsic_eie_reg_for_id(id);
    uintptr_t v = aia_imsic_s_read(reg);
    if (enable)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_s_write(reg, v);
}

/* -------------------------------------------------------------------
 * Guest interrupt-file indirect access (H extension). The caller must
 * select the file first with aia_set_vgein(g), 1 <= g <= GEILEN; with an
 * invalid VGEIN these accesses trap (armed by the case itself).
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_imsic_g_read(unsigned int reg)
{
    aia_write_vsiselect(reg);
    return aia_read_vsireg();
}
static inline void aia_imsic_g_write(unsigned int reg, uintptr_t v)
{
    aia_write_vsiselect(reg);
    aia_write_vsireg(v);
}
static inline void aia_imsic_g_set_eip(unsigned int id, int pending)
{
    unsigned int reg = imsic_eip_reg_for_id(id);
    uintptr_t v = aia_imsic_g_read(reg);
    if (pending)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_g_write(reg, v);
}
static inline void aia_imsic_g_set_eie(unsigned int id, int enable)
{
    unsigned int reg = imsic_eie_reg_for_id(id);
    uintptr_t v = aia_imsic_g_read(reg);
    if (enable)
        v |= (1UL << imsic_bit_for_id(id));
    else
        v &= ~(1UL << imsic_bit_for_id(id));
    aia_imsic_g_write(reg, v);
}

/* -------------------------------------------------------------------
 * eidelivery / eithreshold convenience wrappers (IMSIC.adoc).
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_imsic_m_eidelivery(void)
{ return aia_imsic_m_read(IMSIC_EIDELIVERY); }
static inline void aia_imsic_m_set_eidelivery(uintptr_t v)
{ aia_imsic_m_write(IMSIC_EIDELIVERY, v); }
static inline uintptr_t aia_imsic_s_eidelivery(void)
{ return aia_imsic_s_read(IMSIC_EIDELIVERY); }
static inline void aia_imsic_s_set_eidelivery(uintptr_t v)
{ aia_imsic_s_write(IMSIC_EIDELIVERY, v); }
static inline uintptr_t aia_imsic_g_eidelivery(void)
{ return aia_imsic_g_read(IMSIC_EIDELIVERY); }
static inline void aia_imsic_g_set_eidelivery(uintptr_t v)
{ aia_imsic_g_write(IMSIC_EIDELIVERY, v); }
static inline uintptr_t aia_imsic_m_eithreshold(void)
{ return aia_imsic_m_read(IMSIC_EITHRESHOLD); }
static inline void aia_imsic_m_set_eithreshold(uintptr_t v)
{ aia_imsic_m_write(IMSIC_EITHRESHOLD, v); }
static inline uintptr_t aia_imsic_s_eithreshold(void)
{ return aia_imsic_s_read(IMSIC_EITHRESHOLD); }
static inline void aia_imsic_s_set_eithreshold(uintptr_t v)
{ aia_imsic_s_write(IMSIC_EITHRESHOLD, v); }
static inline void aia_imsic_g_set_eithreshold(uintptr_t v)
{ aia_imsic_g_write(IMSIC_EITHRESHOLD, v); }

/* -------------------------------------------------------------------
 * Whole-file clear: every eip/eie register to 0, eithreshold to 0 and
 * eidelivery to 0. IMSIC state is not reset by a hart reset, so suites
 * establish their own baseline between cases (M, S and guest files).
 * RV64 walks the even registers only; RV32 walks all 64.
 * The walk is bounded by the config-declared maximum identity: an
 * implementation may treat registers whose whole identity range lies
 * above N as nonexistent (access traps), so never walk past N.
 * ------------------------------------------------------------------- */
#if __riscv_xlen == 64
#define IMSIC_EI_REG_STEP 2
#else
#define IMSIC_EI_REG_STEP 1
#endif
static inline unsigned int imsic_eip_last_reg(void)
{
#ifdef IMSIC_MAX_IDENTITY
    return imsic_eip_reg_for_id(IMSIC_MAX_IDENTITY);
#else
    return IMSIC_EIP63;
#endif
}
static inline void aia_imsic_m_clear(void)
{
    for (unsigned int r = IMSIC_EIP0; r <= imsic_eip_last_reg(); r += IMSIC_EI_REG_STEP)
    {
        aia_imsic_m_write(r, 0);
        aia_imsic_m_write(r + (IMSIC_EIE0 - IMSIC_EIP0), 0);
    }
    aia_imsic_m_set_eithreshold(0);
    aia_imsic_m_set_eidelivery(0);
}
static inline void aia_imsic_s_clear(void)
{
    for (unsigned int r = IMSIC_EIP0; r <= imsic_eip_last_reg(); r += IMSIC_EI_REG_STEP)
    {
        aia_imsic_s_write(r, 0);
        aia_imsic_s_write(r + (IMSIC_EIE0 - IMSIC_EIP0), 0);
    }
    aia_imsic_s_set_eithreshold(0);
    aia_imsic_s_set_eidelivery(0);
}
static inline void aia_imsic_g_clear(void)
{
    for (unsigned int r = IMSIC_EIP0; r <= imsic_eip_last_reg(); r += IMSIC_EI_REG_STEP)
    {
        aia_imsic_g_write(r, 0);
        aia_imsic_g_write(r + (IMSIC_EIE0 - IMSIC_EIP0), 0);
    }
    aia_imsic_g_set_eithreshold(0);
    aia_imsic_g_set_eidelivery(0);
}

/* -------------------------------------------------------------------
 * hstatus.VGEIN selection (guest interrupt file number, 0 = none).
 * ------------------------------------------------------------------- */
static inline unsigned int aia_get_vgein(void)
{
    return (unsigned int)((CSRR(CSR_HSTATUS) & HSTATUS_VGEIN_MASK)
                          >> HSTATUS_VGEIN_SHIFT);
}
static inline void aia_set_vgein(unsigned int g)
{
    uintptr_t h = CSRR(CSR_HSTATUS);
    h &= ~(uintptr_t)HSTATUS_VGEIN_MASK;
    h |= ((uintptr_t)g << HSTATUS_VGEIN_SHIFT) & HSTATUS_VGEIN_MASK;
    CSRW(CSR_HSTATUS, h);
}

/* -------------------------------------------------------------------
 * *topei CSR instruction variants (IMSIC.adoc claim semantics):
 *   nw     - CSRRS rs1=x0: pure read, no write, hence no claim;
 *   or     - CSRRS rs1!=x0: read + write (value ignored) -> claim;
 *   andnot - CSRRC rs1!=x0: read + write (value ignored) -> claim.
 * Callers of or/andnot pass a nonzero value so rs1 cannot alias x0.
 * ------------------------------------------------------------------- */
static inline uintptr_t aia_read_mtopei_nw(void)
{
    uintptr_t r;
    asm volatile("csrrs %0, " CSR_STR(CSR_MTOPEI) ", x0"
                 : "=r"(r) :: "memory");
    return r;
}
static inline uintptr_t aia_or_mtopei(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrs %0, " CSR_STR(CSR_MTOPEI) ", %1"
                 : "=r"(r) : "r"(v) : "memory");
    return r;
}
static inline uintptr_t aia_andnot_mtopei(uintptr_t v)
{
    uintptr_t r;
    asm volatile("csrrc %0, " CSR_STR(CSR_MTOPEI) ", %1"
                 : "=r"(r) : "r"(v) : "memory");
    return r;
}

#endif /* COMMON_AIA_HELPERS_H */
