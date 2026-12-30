/*
 * Copyright (c) 2026 Alibaba Group.
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COMMON_SMP_H
#define COMMON_SMP_H

/* ===================================================================
 * Minimal secondary-hart release / remote-call module (opt-in).
 *
 * The framework boots hart 0 only; every other hart spins in entry.S.
 * A suite that needs cross-hart stimulus (e.g. aia.imsic IPI cases)
 * builds with ENABLE_SMP=1, which switches the entry.S spin loop to a
 * release-flag poll. Hart 0 publishes per-hart stack tops and releases
 * the secondaries; each secondary opens its own PMP view and serves a
 * single-outstanding remote-call mailbox.
 *
 * The secondary M-mode trap vector (smp_m_trap_entry) is deliberately
 * minimal and per-hart (it never touches the hart-0 framework trap
 * globals): ecall-from-S returns the caller to M-mode, a machine
 * external interrupt is recorded and claimed through mtopei, anything
 * else is recorded in g_smp_unexpected[] and parked.
 * =================================================================== */

#include "types.h"
#include <stdbool.h>

#define SMP_MAX_HARTS   4
#define SMP_STACK_SIZE  (8 * 1024)

/* Bounded poll for a remote call to complete (iterations, not time).
 * Must outlast a remote body's own bounded polls: the waiting hart's
 * tight loop burns fewer instructions per iteration than the remote
 * body's CSR-heavy poll, so the budget is generous. */
#define SMP_CALL_TIMEOUT 8000000UL

typedef uintptr_t (*smp_remote_fn_t)(uintptr_t arg);

/* Published by hart 0 before release; consumed by the entry.S path. */
extern volatile uintptr_t smp_release_flag;
extern uintptr_t smp_stack_tops[SMP_MAX_HARTS];
/* 8-byte slots so the trap handler can use fixed offsets on RV32/RV64. */
extern uint64_t smp_scratch[SMP_MAX_HARTS][8];

/* Per-hart trap records written by smp_m_trap_entry. */
extern volatile uintptr_t g_smp_trap_cause[SMP_MAX_HARTS];
extern volatile uintptr_t g_smp_trap_count[SMP_MAX_HARTS];
extern volatile uintptr_t g_smp_unexpected[SMP_MAX_HARTS];

/* Hart 0: prepare stacks / mailbox, then release the secondaries. */
void smp_init(void);
void smp_release(void);

/* Hart 0: run fn(arg) on the given hart and wait (bounded) for its
 * return value. Returns false on timeout or invalid hart. */
bool smp_call_on_hart(unsigned int hart, smp_remote_fn_t fn,
                      uintptr_t arg, uintptr_t *result);

/* Split form for concurrent stimulus: post the call (returns a sequence
 * number, 0 on invalid hart), do local work while the remote runs, then
 * wait for that sequence. */
uintptr_t smp_post(unsigned int hart, smp_remote_fn_t fn, uintptr_t arg);
bool smp_wait(unsigned int hart, uintptr_t seq, uintptr_t *result);

/* Secondary entry (called from entry.S with per-hart sp / mtvec /
 * mscratch already set). Never returns. */
void smp_secondary_entry(void);

#endif /* COMMON_SMP_H */
