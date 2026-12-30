/*
 * QEMU virt platform configuration (RV32)
 */

#ifndef PLATFORM_QEMU_RV32_MAX_H
#define PLATFORM_QEMU_RV32_MAX_H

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

/* QEMU test device address */
#define PLATFORM_TEST_DEVICE            0x100000UL

/* Platform name */
#define CONFIG_NAME           "QEMU RV32 MAX"

/* Some Case will crash qemu, mark those test as SKIP */
#define QEMU_SKIP_TESTS  1

/* ===== CLINT / Machine Timer =====
 * Addresses (CLINT_BASE_ADDRESS / RVMODEL_MSIP_ADDRESS /
 * RVMODEL_MTIMECMP_ADDRESS / RVMODEL_MTIME_ADDRESS) live in
 * rvmodel_macros.h, the single source for both C and assembly. */
/* Interrupt-controller / software-interrupt device capabilities (consumed by
 * common/capabilities.h to derive MSWI_AVAILABLE). */
#define CLINT_SUPPORTED            /* SiFive CLINT: MSIP@+0x0, MTIMECMP@+0x4000, MTIME@+0xBFF8 */
#define MSWI_SUPPORTED             /* machine software-interrupt device (msip MMIO) present */

/* Breakpoint exceptions (cause 3) can be delegated to S/HS/VS-mode:
 * medeleg[3] is writable (measured). Consumed by common/capabilities.h
 * to derive BREAKPOINT_DELEG_AVAILABLE. */
#define BREAKPOINT_DELEG_SUPPORTED

/* Sdtrig mcontrol (type=2, deprecated) triggers are implemented
 * (measured: Sdtrig MC2-01 detects type=2). No UDB parameter exists for
 * this type, so it is declared by hand. Consumed by common/capabilities.h
 * to derive SDTRIG_MCONTROL2_AVAILABLE. */
#define SDTRIG_MCONTROL2_SUPPORTED

#endif /* PLATFORM_QEMU_RV32_MAX_H */
