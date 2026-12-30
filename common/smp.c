/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

/* ===================================================================
 * smp.c - secondary-hart release / remote-call module (ENABLE_SMP).
 * See common/smp.h for the model. Hart 0 is the only caller of
 * smp_call_on_hart(); the mailbox carries one outstanding call targeted
 * at one secondary hart.
 * =================================================================== */

#include "test_framework.h"
#include "csr_ops.h"
#include "smp.h"

/* -------------------------------------------------------------------
 * Published state (entry.S release path consumes stacks / scratch)
 * ------------------------------------------------------------------- */
volatile uintptr_t smp_release_flag;
uintptr_t smp_stack_tops[SMP_MAX_HARTS];
uint64_t smp_scratch[SMP_MAX_HARTS][8];

volatile uintptr_t g_smp_trap_cause[SMP_MAX_HARTS];
volatile uintptr_t g_smp_trap_count[SMP_MAX_HARTS];
volatile uintptr_t g_smp_unexpected[SMP_MAX_HARTS];

static uint8_t smp_stacks[SMP_MAX_HARTS][SMP_STACK_SIZE]
    __attribute__((aligned(16)));

/* -------------------------------------------------------------------
 * Mailbox (single outstanding call, hart 0 -> one secondary)
 * ------------------------------------------------------------------- */
static volatile uintptr_t smp_cmd_seq;
static volatile uintptr_t smp_cmd_target;
static volatile uintptr_t smp_cmd_fn;
static volatile uintptr_t smp_cmd_arg;
static volatile uintptr_t smp_ack_seq[SMP_MAX_HARTS];
static volatile uintptr_t smp_result[SMP_MAX_HARTS];

void smp_init(void)
{
    for (unsigned int h = 0; h < SMP_MAX_HARTS; h++)
    {
        smp_stack_tops[h] = (uintptr_t)&smp_stacks[h][SMP_STACK_SIZE];
        smp_ack_seq[h] = 0;
        smp_result[h] = 0;
        g_smp_trap_cause[h] = 0;
        g_smp_trap_count[h] = 0;
        g_smp_unexpected[h] = 0;
    }
    smp_cmd_seq = 0;
    smp_cmd_target = 0;
    smp_cmd_fn = 0;
    smp_cmd_arg = 0;
}

void smp_release(void)
{
    asm volatile("fence w, w" ::: "memory");
    smp_release_flag = 1;
}

bool smp_call_on_hart(unsigned int hart, smp_remote_fn_t fn,
                      uintptr_t arg, uintptr_t *result)
{
    uintptr_t seq = smp_post(hart, fn, arg);
    if (seq == 0)
        return false;
    return smp_wait(hart, seq, result);
}

uintptr_t smp_post(unsigned int hart, smp_remote_fn_t fn, uintptr_t arg)
{
    if (hart == 0 || hart >= SMP_MAX_HARTS)
        return 0;

    smp_cmd_fn = (uintptr_t)fn;
    smp_cmd_arg = arg;
    smp_cmd_target = hart;
    asm volatile("fence w, w" ::: "memory");
    uintptr_t seq = smp_cmd_seq + 1;
    smp_cmd_seq = seq;
    return seq;
}

bool smp_wait(unsigned int hart, uintptr_t seq, uintptr_t *result)
{
    if (hart == 0 || hart >= SMP_MAX_HARTS || seq == 0)
        return false;

    for (unsigned long i = 0; i < SMP_CALL_TIMEOUT; i++)
    {
        if (smp_ack_seq[hart] == seq)
        {
            asm volatile("fence r, r" ::: "memory");
            *result = smp_result[hart];
            return true;
        }
    }
    return false;
}

/* -------------------------------------------------------------------
 * Secondary service loop. PMP is per-hart: open the full space here so
 * this hart's own S-mode excursions can fetch and access memory (the
 * hart-0 boot PMP write does not apply to secondaries).
 * ------------------------------------------------------------------- */
void smp_secondary_entry(void)
{
    unsigned int hart = (unsigned int)CSRR(CSR_MHARTID);

#ifdef SMDBLTRP_SUPPORTED
    /* Mirror the hart-0 boot: models such as Spike reset mstatus.MDT=1,
     * which forces MIE=0 on every mstatus write and turns the next
     * M-mode trap into a critical error. Clear it before any trap. */
    CSRC(CSR_MSTATUS, MSTATUS_MDT_BIT);
#endif
#ifdef SMRNMI_SUPPORTED
    /* Mirror the hart-0 boot: mnstatus.NMIE resets to 0 and masks ALL
     * interrupts on this hart until set (norm:mnstatus_nmie_disable). */
    CSRS(CSR_MNSTATUS, MNSTATUS_NMIE_BIT);
#endif

    CSRW(CSR_PMPADDR0, (uintptr_t)-1);
    CSRW(CSR_PMPCFG0, 0x1F);

    uintptr_t last = 0;
    for (;;)
    {
        uintptr_t seq = smp_cmd_seq;
        if (seq == last)
            continue;
        last = seq;
        if (smp_cmd_target != hart)
            continue;

        smp_remote_fn_t fn = (smp_remote_fn_t)smp_cmd_fn;
        uintptr_t r = fn(smp_cmd_arg);
        smp_result[hart] = r;
        asm volatile("fence w, w" ::: "memory");
        smp_ack_seq[hart] = seq;
    }
}

/* -------------------------------------------------------------------
 * Secondary M-mode trap vector. Per-hart records only; never touches
 * the hart-0 framework trap globals.
 *   ecall from S (cause 9): advance mepc past the ecall, raise MPP to M
 *     and mret, so the remote C function resumes in M-mode right after
 *     its ecall and can return normally to the service loop.
 *   machine external interrupt: record, claim through mtopei (the only
 *     M-level external source this module serves is the IMSIC) and mask
 *     mstatus.MIE so the source cannot re-fire on return.
 *   anything else: record in g_smp_unexpected[hart] and park; hart 0
 *     observes the failure through the remote-call timeout.
 * Scratch (mscratch) layout: [0]=t1 [1]=a0 [2]=a1 [3]=hartid [4]=cause.
 * ------------------------------------------------------------------- */
#if __riscv_xlen == 64
#define SMP_MEI_CAUSE "0x800000000000000b"
#define SMP_PTR_SHIFT_STR "3"
#else
#define SMP_MEI_CAUSE "0x8000000b"
#define SMP_PTR_SHIFT_STR "2"
#endif

__attribute__((naked, aligned(4)))
void smp_m_trap_entry(void)
{
    __asm__ volatile(
        ".option push\n"
        ".option norvc\n"
        "csrrw t0, mscratch, t0\n"
        STORE " t1, 0(t0)\n"
        STORE " a0, 8(t0)\n"
        STORE " a1, 16(t0)\n"
        "csrr  a0, mhartid\n"
        STORE " a0, 24(t0)\n"
        "csrr  a1, mcause\n"
        STORE " a1, 32(t0)\n"
        /* g_smp_trap_cause[hart] = cause; g_smp_trap_count[hart]++ */
        "la    t1, g_smp_trap_cause\n"
        "slli  a0, a0, " SMP_PTR_SHIFT_STR "\n"
        "add   t1, t1, a0\n"
        STORE " a1, 0(t1)\n"
        "la    t1, g_smp_trap_count\n"
        "add   t1, t1, a0\n"
        LOAD  " a0, 0(t1)\n"
        "addi  a0, a0, 1\n"
        STORE " a0, 0(t1)\n"
        /* dispatch on cause (a1) */
        "li    t1, 9\n"
        "beq   a1, t1, .Lsmp_ecall_s\n"
        "li    t1, " SMP_MEI_CAUSE "\n"
        "beq   a1, t1, .Lsmp_mei\n"
        /* unexpected: record and park */
        "la    t1, g_smp_unexpected\n"
        LOAD  " a0, 24(t0)\n"
        "slli  a0, a0, " SMP_PTR_SHIFT_STR "\n"
        "add   t1, t1, a0\n"
        STORE " a1, 0(t1)\n"
        ".Lsmp_park:\n"
        "wfi\n"
        "j     .Lsmp_park\n"
        ".Lsmp_ecall_s:\n"
        "csrr  t1, mepc\n"
        "addi  t1, t1, 4\n"
        "csrw  mepc, t1\n"
        "li    t1, (3 << 11)\n"      /* mstatus.MPP = M */
        "csrs  mstatus, t1\n"
        "j     .Lsmp_restore\n"
        ".Lsmp_mei:\n"
        "csrw  0x35C, zero\n"               /* claim IMSIC top (mtopei) */
        "li    t1, 8\n"                           /* mstatus.MIE */
        "csrc  mstatus, t1\n"
        ".Lsmp_restore:\n"
        LOAD  " t1, 0(t0)\n"
        LOAD  " a0, 8(t0)\n"
        LOAD  " a1, 16(t0)\n"
        "csrrw t0, mscratch, t0\n"
        "mret\n"
        ".option pop\n"
    );
}
