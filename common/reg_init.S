#include "encoding.h"

/*
 * Boot-time register-file initialization
 *
 * Reset leaves the architectural register files undefined: hardware can
 * power up with arbitrary values, so a test that happens to read an
 * uninitialized register would observe platform-dependent data. This
 * file holds the clearing routines that entry.S calls during boot.
 *
 *   _fp_reg_init  - clear f0-f31 and fcsr; degenerates to a plain ret
 *                   when the platform config declares no FP extension,
 *                   so entry.S can call it unconditionally.
 *   _vec_reg_init - clear v0-v31 and the vector CSRs; degenerates to a
 *                   plain ret when the platform config declares no V
 *                   extension, so entry.S can call it unconditionally.
 *   _ssp_reg_init - clear the shadow stack pointer (ssp); degenerates
 *                   to a plain ret when the platform config declares
 *                   no Zicfiss extension, so entry.S can call it
 *                   unconditionally.
 *
 * The GPR clearing stays in entry.S (CLEAR_GPRS macro): the first clear
 * runs before sp exists and must not clobber a return address, so it has
 * to be inlined at the reset vector rather than called.
 */

/* ===================================================================
 * Constants
 *
 * Plain shift literals: the BIT()/BIT_MASK() helpers in types.h are
 * guarded by #ifndef __ASSEMBLER__ and are therefore invisible here.
 * =================================================================== */
#define MSTATUS_FS_MASK     (3 << 13)   /* mstatus.FS field, bits [14:13] */
#define MSTATUS_FS_INITIAL  (1 << 13)   /* FS = Initial */
#define MSTATUS_VS_MASK     (3 << 9)    /* mstatus.VS field, bits [10:9] */
#define MSTATUS_VS_INITIAL  (1 << 9)    /* VS = Initial */

/* misa extension bits (norm:misa_extensions_enc_tbl): bit = letter - 'A' */
#define MISA_D              (1 << 3)    /* double-precision FP -> FLEN 64 */
#define MISA_F              (1 << 5)    /* single-precision FP -> FLEN 32 */
#define MISA_Q              (1 << 16)   /* quad-precision FP   -> FLEN 128 */
#define MISA_V              (1 << 21)   /* vector extension */

/* f0-f31 register numbers, expanded by .irp in every FP zeroing path */
#define FP_REG_NUMS \
    0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,\
    16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31

/* FLW / FLD / FLQ frd, 0(a0) - I-type, LOAD-FP major opcode:
 *   [31:20] imm = 0 | [19:15] rs1 = a0 | [14:12] funct3 | [11:7] rd | [6:0]
 */
#define FP_LOAD_OP      0x07
#define FP_LOAD_RS1     10              /* a0 = _fp_zero_window */
#define FP_FUNCT3_W     2               /* FLW: FLEN = 32  */
#define FP_FUNCT3_D     3               /* FLD: FLEN = 64  */
#define FP_FUNCT3_Q     4               /* FLQ: FLEN = 128 */

/* Emit one FP load as a raw encoding.
 *
 * The FLW/FLD/FLQ mnemonics would have to be enabled with ".option
 * arch, +f/+d/+q", which binutils rejects as soon as the suite MARCH
 * carries an extension that is architecturally exclusive with D: the
 * Zcmp suite builds with rv64imach_zicsr_zifencei_zcmp and dies with
 * "zcmp is incompatible with `d' and `c', or `zcd' extension". Giving
 * this object its own -march is no alternative either - ld then refuses
 * to merge the RISC-V target attributes ("failed to merge target
 * specific data"). Raw encodings add no ISA attribute, so the boot path
 * assembles and links unchanged for every suite and every MARCH.
 *
 * This is a GAS macro, not a function-like cpp macro: cpp cannot pass
 * the .irp argument \n through, the backslash is not a valid token.
 */
.macro FP_LOAD funct3, rd
    .word   FP_LOAD_OP | ((\rd) << 7) | ((\funct3) << 12) | (FP_LOAD_RS1 << 15)
.endm

/* ===================================================================
 * _fp_reg_init - clear the floating-point register file at boot
 *
 * Reset leaves f0-f31 and fcsr undefined, so zero them once here to
 * give every test a deterministic FP state.
 *
 * FP state is only accessible while mstatus.FS != Off
 * (norm:mstatus_fs_vs_xs_off_op), so FS is temporarily set to Initial
 * and the boot-time mstatus value is written back afterwards. Changing
 * FS never disturbs the FP register contents (norm:mstatus_fs_wr:
 * "setting fs=Off does not destroy the state"), so the zeroed values
 * survive while no test observes a boot-modified FS/SD field.
 *
 * misa is checked at run time even though the platform config already
 * declares the FP extensions: a simulator may be invoked with an ISA
 * string narrower than the config (spike defaults to
 * rv64imac_zicsr_zifencei, i.e. no F/D at all), and executing an FP
 * instruction there would trap before main() is even reached.
 *
 * A load narrower than FLEN NaN-boxes its result (upper bits all ones)
 * instead of zeroing the register, so the widest FP load the hart
 * advertises is used against a 16-byte zero window: FLQ for misa.Q,
 * FLD for misa.D, FLW for the single-precision case. All three are
 * emitted as raw encodings - see FP_LOAD above for why.
 *
 * Clobbers: a0, t0-t3. Caller: entry.S, after mtvec is installed and
 * BSS is cleared (so an unexpected FP trap is reported by
 * m_trap_handler) and before the final GPR clear and the call to main.
 * =================================================================== */
    .section .text
    .global _fp_reg_init

#if defined(F_SUPPORTED) || defined(D_SUPPORTED) || defined(Q_SUPPORTED)

_fp_reg_init:
    csrr    t0, misa
    li      t1, MISA_F
    and     t1, t0, t1
    beqz    t1, _fp_reg_init_done   /* no FP state: leave mstatus alone */

    /* Save mstatus, then set FS = Initial so FP state is accessible */
    csrr    t1, mstatus
    li      t2, ~MSTATUS_FS_MASK
    and     t3, t1, t2
    li      t2, MSTATUS_FS_INITIAL
    or      t3, t3, t2
    csrw    mstatus, t3

    la      a0, _fp_zero_window

#ifdef Q_SUPPORTED
    li      t2, MISA_Q              /* FLEN = 128 */
    and     t2, t0, t2
    beqz    t2, _fp_check_d
    .irp    n, FP_REG_NUMS
    FP_LOAD FP_FUNCT3_Q, \n         /* flq fN, 0(a0) - N = 0..31 */
    .endr
    j       _fp_restore
_fp_check_d:
#endif

#ifdef D_SUPPORTED
    li      t2, MISA_D              /* FLEN = 64 */
    and     t2, t0, t2
    beqz    t2, _fp_zero_single
    .irp    n, FP_REG_NUMS
    FP_LOAD FP_FUNCT3_D, \n         /* fld fN, 0(a0) - N = 0..31 */
    .endr
    j       _fp_restore
_fp_zero_single:
#endif

    .irp    n, FP_REG_NUMS          /* FLEN = 32 */
    FP_LOAD FP_FUNCT3_W, \n         /* flw fN, 0(a0) - N = 0..31 */
    .endr

_fp_restore:
    csrw    fcsr, zero              /* frm = RNE (0), fflags = 0 */
    csrw    mstatus, t1             /* restore the boot mstatus value */
_fp_reg_init_done:
    ret

    /* 16-byte aligned zero source for the clearing above; wide enough
     * for FLEN = 32, 64 and 128. FLQ additionally requires the source
     * to be naturally aligned, hence the .balign. */
    .section .rodata
    .balign 16
_fp_zero_window:
    .zero   16

#else  /* no FP extension declared by the platform config */

_fp_reg_init:
    ret

#endif

/* ===================================================================
 * Vector instruction encodings (raw .word, same rationale as FP_LOAD)
 *
 * The vsetvli/vmv.v.i mnemonics would need ".option arch, +v", which
 * adds an ISA attribute to this object; ld then refuses to merge it
 * with suites whose MARCH carries no V ("failed to merge target
 * specific data"). Raw encodings add no attribute, so the boot path
 * assembles and links unchanged for every suite and every MARCH.
 * =================================================================== */

/* vsetvli rd, rs1, vtypei - opcode 0x57, funct3 = 7:
 *   [31:20] vtypei | [19:15] rs1 | [14:12] 7 | [11:7] rd | [6:0] 0x57
 * vtypei: [2:0] vsew | [5:3] vlmul | [6] vta | [7] vma
 */
#define VSETVLI_OP          0x57
#define VSETVLI_FUNCT3      7
#define VTYPE_E8_M8_TA_MA   0xD8    /* vsew=0(e8) vlmul=3(m8) vta=1 vma=1 */
#define VTYPE_E8_M1_TU_MU   0x00    /* vsew=0(e8) vlmul=0(m1) vta=0 vma=0 */

.macro VSETVLI rd, rs1, vtypei
    .word   VSETVLI_OP | ((\rd) << 7) | (VSETVLI_FUNCT3 << 12) | \
            ((\rs1) << 15) | ((\vtypei) << 20)
.endm

/* vmv.v.i vd, 0 - OPIVI, funct6 = 010111, vm = 1, vs2 = 0, simm5 = 0:
 *   [31:26] 010111 | [25] 1 | [24:20] 0 | [19:15] 0 | [14:12] 3 |
 *   [11:7] vd | [6:0] 0x57
 */
#define VMV_V_I_ZERO_BASE   0x5E003057

.macro VMV_V_I_ZERO vd
    .word   VMV_V_I_ZERO_BASE | ((\vd) << 7)
.endm

/* ===================================================================
 * _vec_reg_init - clear the vector register file at boot
 *
 * Reset leaves v0-v31 and the vector CSRs undefined, so zero them once
 * here to give every test a deterministic vector state.
 *
 * Vector state is only accessible while mstatus.VS != Off
 * (norm:mstatus_fs_vs_xs_off_op), so VS is temporarily set to Initial
 * and the boot-time mstatus value is written back afterwards. Changing
 * VS never disturbs the vector register contents (norm:mstatus_fs_wr:
 * "setting fs=Off does not destroy the state" applies to VS as well),
 * so the zeroed values survive while no test observes a boot-modified
 * VS/SD field.
 *
 * misa is checked at run time even though the platform config already
 * declares V: a simulator may be invoked with an ISA string narrower
 * than the config, and executing a vector instruction there would trap
 * before main() is even reached.
 *
 * Clearing strategy: vsetvli with e8/m8 makes vl = VLMAX = VLEN, i.e.
 * one whole LMUL=8 register group (8 registers, VLEN bytes each) per
 * vmv.v.i. Four group writes at v0/v8/v16/v24 therefore cover all 32
 * registers for any VLEN, with no tail elements left undisturbed.
 * e8/m8 is a legal vtype on every V implementation (ELEN >= 8 and
 * LMUL = 8 are mandatory), so vill can never be set here.
 *
 * Final CSR state: vstart = 0, vcsr = 0 (vxrm = RNU, vxsat = 0), and
 * vl = 0 / vtype = e8,m1,tu,mu via vsetvli zero, t0 with t0 = 0 (vl and
 * vtype are read-only CSRs, writable only through vsetvl*; the x0/x0
 * form keeps the current vl and is reserved when the SEW/LMUL ratio
 * changes - norm:vsetvl_op_rs1_x0_rd_x0, norm:vtype_vset_rsv - so an
 * explicit zero AVL register is used instead). All instructions are
 * emitted as raw encodings - see above for why.
 *
 * Clobbers: t0-t3. Caller: entry.S, after _fp_reg_init (mtvec installed
 * and BSS cleared, so an unexpected vector trap is reported by
 * m_trap_handler) and before the final GPR clear and the call to main.
 * =================================================================== */
    .section .text
    .global _vec_reg_init

#ifdef V_SUPPORTED

_vec_reg_init:
    csrr    t0, misa
    li      t1, MISA_V
    and     t1, t0, t1
    beqz    t1, _vec_reg_init_done  /* no vector state: leave mstatus alone */

    /* Save mstatus, then set VS = Initial so vector state is accessible */
    csrr    t1, mstatus
    li      t2, ~MSTATUS_VS_MASK
    and     t3, t1, t2
    li      t2, MSTATUS_VS_INITIAL
    or      t3, t3, t2
    csrw    mstatus, t3

    /* vl = VLMAX = VLEN bytes: one vmv.v.i covers a whole m8 group */
    VSETVLI 5, 0, VTYPE_E8_M8_TA_MA     /* vsetvli t0, zero, e8, m8, ta, ma */
    VMV_V_I_ZERO 0                      /* vmv.v.i v0,  0 -> v0-v7   */
    VMV_V_I_ZERO 8                      /* vmv.v.i v8,  0 -> v8-v15  */
    VMV_V_I_ZERO 16                     /* vmv.v.i v16, 0 -> v16-v23 */
    VMV_V_I_ZERO 24                     /* vmv.v.i v24, 0 -> v24-v31 */

    csrw    vstart, zero
    csrw    vcsr, zero                  /* vxrm = RNU (0), vxsat = 0 */
    /* vl = 0, vtype = e8,m1,tu,mu (vtypei = 0). AVL comes from t0 = 0:
     * the rs1 = x0 / rd = x0 form would keep the old vl and is reserved
     * across a SEW/LMUL change (norm:vsetvl_op_rs1_x0_rd_x0). */
    li      t0, 0
    VSETVLI 0, 5, VTYPE_E8_M1_TU_MU     /* vsetvli zero, t0, e8, m1, tu, mu */

    csrw    mstatus, t1                 /* restore the boot mstatus value */
_vec_reg_init_done:
    ret

#else  /* no V extension declared by the platform config */

_vec_reg_init:
    ret

#endif

/* ===================================================================
 * _ssp_reg_init - clear the shadow stack pointer at boot
 *
 * Reset leaves the ssp CSR (0x011, URW) undefined - the CFI chapter
 * specifies no reset value - so zero it once here to give every test a
 * deterministic shadow stack pointer.
 *
 * Unlike the FP/vector clears, no state field needs to be enabled
 * first: the envcfg.SSE access gating only applies to privilege modes
 * below M (norm:zicfiss_m_menvcfg_sse), and boot runs in M-mode, so the
 * write is unconditional and mstatus is left untouched. Writing zero
 * also trivially satisfies the read-only-zero low bits of ssp
 * (norm:ssp-field_1_0).
 *
 * Zicfiss has no misa bit, so - like the Smrnmi mnstatus access in
 * entry.S - the routine is gated purely by the platform config
 * declaration. A DUT that declares Zicfiss but traps on ssp is
 * non-conforming; with mtvec already installed the trap is reported by
 * m_trap_handler (UNEXPECTED TRAP + halt fail) instead of hanging.
 *
 * The CSR is addressed numerically: the ssp mnemonic is not recognized
 * by older binutils, and a plain CSR access needs no extension in MARCH.
 *
 * Clobbers: none. Caller: entry.S, after _vec_reg_init and before the
 * final GPR clear and the call to main.
 * =================================================================== */
    .section .text
    .global _ssp_reg_init

#ifdef ZICFISS_SUPPORTED

_ssp_reg_init:
    csrw    0x011, zero                 /* ssp = 0 */
    ret

#else  /* no Zicfiss extension declared by the platform config */

_ssp_reg_init:
    ret

#endif
