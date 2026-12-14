**中文 | [English](../testplan_en/Hypervisor_Exceptions_test_plan_en.md)**

# Hypervisor 异常与 Trap 测试计划（Hypervisor_Exceptions 子集）

> 本文档拆分自已删除的原 Hypervisor 综合测试计划（Hypervisor_test_plan.md），测试用例编号保持不变，Group 序号为本子集内重新排列。
> 兄弟子集：[Hypervisor_CSR_test_plan.md](Hypervisor_CSR_test_plan.md) | [Hypervisor_Interrupts_test_plan.md](Hypervisor_Interrupts_test_plan.md)

## 概述

本测试计划覆盖 RISC-V Hypervisor (H) 扩展的异常与 trap 相关功能点，包括 virtual-instruction exception 全场景、trap entry/return 行为、htinst/mtinst 转换指令、mstatus Hypervisor 增强（MPV/GVA/TVM/MPRV）、mtval2/mtinst 寄存器、异常优先级以及 hedeleg 异常委托链路。CSR 寄存器字段行为、中断递送机制分别由兄弟子集覆盖。

本测试计划依据 RISC-V 官方 SPEC 中的规范点（norm 标记）编写：

- 本地路径：`SPEC/riscv-isa-manual/src/priv/hypervisor.adoc`（virtual-instruction、trap entry/return、htinst/htval、hedeleg 等）、`SPEC/riscv-isa-manual/src/priv/machine.adoc`（mstatus MPV/GVA/TVM/MPRV、mtval2/mtinst、MRET 增强）
- 官方仓库：https://github.com/riscv/riscv-isa-manual （对应仓库内上述路径文件）
- 任一平台违反 SPEC 时用例保持 FAIL 并记录至 `bugs/` 目录

### 本文档覆盖的 SPEC 章节
- Hypervisor and Virtual Supervisor CSRs（hedeleg 异常委托行为）
- Machine-Level CSR 增强（mstatus MPV/GVA/TVM/MPRV, mtval2, mtinst）
- Hypervisor Instructions（HLV/HLVX/HSV 异常场景, HFENCE.VVMA/HFENCE.GVMA 异常场景）
- Traps（virtual-instruction exception 全场景, trap entry/return, 异常优先级, htinst/mtinst 转换指令）

### 由其他测试计划覆盖
- Hypervisor CSR（CSR 替代机制, hstatus, henvcfg, htimedelta, VS CSR, hedeleg/hideleg 位域属性） → `Hypervisor_CSR_test_plan.md`
- Hypervisor 中断（hvip/hip/hie, hgeip/hgeie, mideleg/mip/mie 增强, hideleg 中断委托） → `Hypervisor_Interrupts_test_plan.md`
- G-stage 地址翻译 → `hyp_gstage_translation_test_plan.md`
- 两阶段地址翻译 → `hyp_2_stage_translation_test_plan.md`
- Sha 组合扩展 → `sha_test_plan.md`
- Shcounterenw → `shcounterenw_test_plan.md`
- Shgatpa → `shgatpa_test_plan.md`
- Shvsatpa → `shvsatpa_test_plan.md`
- Shtvala → `shtvala_test_plan.md`
- Shvstvala → `shvstvala_test_plan.md`
- Shvstvecd → `shvstvecd_test_plan.md`

---

## 覆盖的规范点

本章节列出本文档 Groups 1-8 所有测试组中引用的规范点（norm ID），已去重并按字母顺序排列。

| Norm ID | 原文 | 中文说明 |
|---------|------|----------|
| `norm:H_cause` | The hypervisor extension augments the trap cause encoding. Codes are added for VS-level interrupts (2, 6, 10), for supervisor-level guest external interrupts (12), for virtual-instruction exceptions (22), and for guest-page faults (20, 21, 23). Environment calls from VS-mode are assigned cause 10. | hypervisor 扩展增加 trap cause 编码：VS 级中断（2/6/10）、HS 级客户外部中断（12）、虚拟指令异常（22）、客户页错误（20/21/23）；VS 模式 ecall 使用 cause 10。 |
| `norm:H_cause_ecall` | HS-mode and VS-mode ECALLs use different cause values so they can be delegated separately. | HS 模式和 VS 模式的 ECALL 使用不同原因值以便分别委托。 |
| `norm:H_cause_virtual_instruction` | When V=1, a virtual-instruction exception (code 22) is normally raised instead of an illegal-instruction exception if the attempted instruction is HS-qualified but is prevented from executing when V=1. An instruction is HS-qualified if it would be valid to execute in HS-mode, assuming TSR and TVM of `mstatus` are both zero. | V=1 时，若尝试的 HS 限定指令被阻止执行，通常引发虚拟指令异常（代码 22）而非非法指令异常。指令在假设 `mstatus`.TSR 和 TVM 均为零时能在 HS 模式有效执行则为 HS 限定。 |
| `norm:H_cause_virtual_instruction_high` | When V=1 and XLEN=32, an invalid attempt to access a high-half CSR raises a virtual-instruction exception instead of an illegal-instruction exception if the same CSR instruction for the corresponding low-half CSR is HS-qualified. | V=1 且 XLEN=32 时，无效的高半 CSR 访问若对应低半 CSR 指令为 HS 限定，则引发虚拟指令异常而非非法指令异常。 |
| `norm:H_csrs_hs_not_vs` | Additional CSRs are provided to HS-mode, but not to VS-mode, to manage two-stage address translation and to control the behavior of a VS-mode guest: `hstatus`, `hedeleg`, `hideleg`, `hvip`, `hip`, `hie`, `hgeip`, `hgeie`, `henvcfg`, `henvcfgh`, `hcounteren`, `htimedelta`, `htimedeltah`, `htval`, `htinst`, and `hgatp`. | 额外的 CSR 仅提供给 HS 模式，不提供给 VS 模式：hstatus、hedeleg、hideleg、hvip、hip、hie、hgeip、hgeie、henvcfg、henvcfgh、hcounteren、htimedelta、htimedeltah、htval、htinst、hgatp。 |
| `norm:H_exception_priority` | If an instruction may raise multiple synchronous exceptions, the decreasing priority order indicates which exception is taken and reported in `mcause` or `scause`. | 若指令可能引发多个同步异常，按优先级递减顺序决定哪个异常被接收并报告在 `mcause` 或 `scause` 中。 |
| `norm:H_illegal_high_half` | When XLEN>32, an attempt to access a high-half CSR always raises an illegal-instruction exception. | XLEN>32 时，访问高半 CSR 总是引发非法指令异常。 |
| `norm:H_illegalinst_xstatus_fs_vs` | Fields FS and VS in registers `sstatus` and `vsstatus` deviate from the usual HS-qualified rule. If an instruction is prevented from executing because FS or VS is zero in either `sstatus` or `vsstatus`, the exception raised is always an illegal-instruction exception, never a virtual-instruction exception. | `sstatus` 和 `vsstatus` 中的 FS 和 VS 字段偏离通常的 HS 限定规则。若指令因 FS 或 VS 为零而被阻止，始终引发非法指令异常，不引发虚拟指令异常。 |
| `norm:H_trap_deleg` | When a trap occurs in HS-mode or U-mode, it goes to M-mode, unless delegated by `medeleg` or `mideleg`, in which case it goes to HS-mode. When a trap occurs in VS-mode or VU-mode, it goes to M-mode, unless delegated by `medeleg`/`mideleg` to HS-mode, unless further delegated by `hedeleg`/`hideleg` to VS-mode. | HS/U 模式陷阱进入 M 模式，除非通过 `medeleg`/`mideleg` 委托给 HS 模式。VS/VU 模式陷阱进入 M 模式，除非委托给 HS 模式，除非进一步委托给 VS 模式。 |
| `norm:H_trap_hs_csrwrites` | When a trap is taken into HS-mode, V is set to 0, and `hstatus`.SPV and `sstatus`.SPP are set accordingly. If V was 1 before the trap, SPVP is set the same as `sstatus`.SPP; otherwise, SPVP is left unchanged. A trap into HS-mode also writes GVA in `hstatus`, SPIE and SIE in `sstatus`, and CSRs `sepc`, `scause`, `stval`, `htval`, and `htinst`. | 陷阱进入 HS 模式时，V 设为 0，`hstatus`.SPV 和 `sstatus`.SPP 相应设置。陷阱前 V=1 时 SPVP 与 SPP 相同；否则不变。同时写入相关字段和 CSR。 |
| `norm:H_trap_m_csrwrites` | When a trap is taken into M-mode, V gets set to 0, and fields MPV and MPP in `mstatus` are set accordingly. A trap into M-mode also writes fields GVA, MPIE, and MIE in `mstatus` and writes CSRs `mepc`, `mcause`, `mtval`, `mtval2`, and `mtinst`. | 陷阱进入 M 模式时，V 设为 0，`mstatus` 的 MPV 和 MPP 相应设置。同时写入 GVA、MPIE、MIE 及 CSR `mepc`、`mcause`、`mtval`、`mtval2`、`mtinst`。 |
| `norm:H_trap_vs_csrwrites` | When a trap is taken into VS-mode, `vsstatus`.SPP is set accordingly. Register `hstatus` and the HS-level `sstatus` are not modified, and V remains 1. A trap into VS-mode also writes SPIE and SIE in `vsstatus` and writes CSRs `vsepc`, `vscause`, and `vstval`. | 陷阱进入 VS 模式时，`vsstatus`.SPP 相应设置。`hstatus` 和 HS 级 `sstatus` 不修改，V 保持 1。同时写入 `vsstatus` 的 SPIE/SIE 及 CSR `vsepc`、`vscause`、`vstval`。 |
| `norm:H_trap_xtinst` | On any trap into M-mode or HS-mode, one of these values is written to `mtinst` or `htinst`: zero; a transformation of the trapping instruction; a custom value (only if the trapping instruction is non-standard); or a special pseudoinstruction. | 任何陷阱进入 M/HS 模式时，`mtinst`/`htinst` 写入以下之一：零；陷阱指令的转换；自定义值（仅限非标准指令）；或特殊伪指令。 |
| `norm:H_trap_xtinst_exception_lead-in` | On a synchronous exception, if a nonzero value is written to the trap instruction register, one of the following shall be true about the value. | 同步异常时，若陷阱指令寄存器写入非零值，该值必须满足下列条件之一。 |
| `norm:H_trap_xtinst_exception_list` | One of the following shall be true about the value: bit 0 is 1, and replacing bit 1 with 1 makes the value into a valid encoding of a standard instruction (a standard transformed instruction); bit 0 is 1, and replacing bit 1 with 1 makes the value into an instruction encoding explicitly designated for a custom instruction (a custom value); or the value is one of the special pseudoinstructions, all of which have bits 1:0 equal to 00. These three cases exclude all other values, such as those having bits 1:0 equal to binary 10. | 该值必须是以下之一：标准转换指令（bit0=1，将 bit1 置 1 后为标准指令的有效编码）；custom 值（bit0=1，将 bit1 置 1 后为明确指定的 custom 指令编码）；或特殊伪指令（bits1:0=00）。这三类排除其他所有值（如 bits1:0=10）。 |
| `norm:H_trap_xtinst_guestpage` | For guest-page faults, the trap instruction register is written with a special pseudoinstruction value if: (a) the fault is caused by an implicit memory access for VS-stage address translation, and (b) a nonzero value is written to `mtval2` or `htval`. If both conditions are met, zero is not allowed. | 对于客户页错误，若 (a) 故障由 VS 阶段地址翻译的隐式内存访问引起，且 (b) `mtval2`/`htval` 写入非零值，则陷阱指令寄存器必须写入特殊伪指令值，不允许零。 |
| `norm:H_trap_xtinst_guestpage_rw` | A write pseudoinstruction (0x00002020 or 0x00003020) is used for the case that the machine is attempting automatically to update bits A and/or D in VS-level page tables. All other implicit memory accesses for VS-stage address translation will be reads. | 写伪指令（0x00002020 或 0x00003020）用于机器自动更新 VS 级页表 A/D 位的情况。所有其他 VS 阶段翻译的隐式内存访问为读取。 |
| `norm:H_trap_xtinst_interrupt` | On an interrupt, the value written to the trap instruction register is always zero. | 中断时，陷阱指令寄存器写入值始终为零。 |
| `norm:H_trap_xtinst_val` | The values that may be automatically written to the trap instruction register for each standard exception cause are enumerated in the specification table. | 每种标准异常原因可自动写入陷阱指令寄存器的值在规范表中列举。 |
| `norm:H_virtinst_vs_sfence_sinval_satp_vtvm1` | In VS-mode, attempts to execute an SFENCE.VMA or SINVAL.VMA instruction or to access `satp`, when `hstatus`.VTVM=1. | VS 模式下，`hstatus`.VTVM=1 时尝试执行 SFENCE.VMA、SINVAL.VMA 或访问 `satp`。 |
| `norm:H_virtinst_vs_sret_vtsr1` | In VS-mode, attempts to execute SRET when `hstatus`.VTSR=1. | VS 模式下，`hstatus`.VTSR=1 时尝试执行 SRET。 |
| `norm:H_virtinst_vu_nonhigh_supervisor_allowedhs_tvm0` | In VU-mode, attempts to access an implemented non-high-half supervisor CSR when the same access would be allowed in HS-mode, assuming `mstatus`.TVM=0. | VU 模式下，访问已实现的非高半 supervisor CSR，且假设 TVM=0 时该访问在 HS 模式下允许。 |
| `norm:H_virtinst_vu_sret_sfence` | In VU-mode, attempts to execute a supervisor instruction (SRET or SFENCE). | VU 模式下，尝试执行 supervisor 指令（SRET 或 SFENCE）。 |
| `norm:H_virtinst_vu_vs_hinst` | In VS-mode or VU-mode, attempts to execute a hypervisor instruction (HLV, HLVX, HSV, or HFENCE). | VS 或 VU 模式下，尝试执行 hypervisor 指令（HLV、HLVX、HSV 或 HFENCE）。 |
| `norm:H_virtinst_vu_vs_nonhigh_allowedhs_tvm0` | In VS-mode or VU-mode, attempts to access an implemented non-high-half hypervisor CSR or VS CSR when the same access would be allowed in HS-mode, assuming `mstatus`.TVM=0. | VS 或 VU 模式下，访问已实现的非高半 hypervisor/VS CSR，且假设 `mstatus`.TVM=0 时该访问在 HS 模式下允许。 |
| `norm:H_virtinst_vu_wfi_tw0` | In VU-mode, attempts to execute WFI when `mstatus`.TW=0. | VU 模式下，`mstatus`.TW=0 时尝试执行 WFI。 |
| `norm:H_virtinst_wfi_vtw1_tw0` | In VS-mode, attempts to execute WFI when `hstatus`.VTW=1 and `mstatus`.TW=0, unless the instruction completes within an implementation-specific, bounded time. | VS 模式下，`hstatus`.VTW=1 且 `mstatus`.TW=0 时尝试执行 WFI，除非指令在实现特定的有限时间内完成。 |
| `norm:H_virtinst_xtval` | On a virtual-instruction trap, `mtval` or `stval` is written the same as for an illegal-instruction trap. | 虚拟指令陷阱时，`mtval` 或 `stval` 的写入方式与非法指令陷阱相同。 |
| `norm:hedeleg_acc` | Each bit of `hedeleg` shall be either writable or read-only zero. Many bits of `hedeleg` are required specifically to be writable or zero, as enumerated in the table. Bit 0, corresponding to instruction address-misaligned exceptions, must be writable if IALIGN=32. | `hedeleg` 的每一位要么可写要么为只读零。第 0 位（指令地址未对齐异常）在 IALIGN=32 时必须可写。 |
| `norm:hedeleg_op` | A synchronous trap that has been delegated to HS-mode (using `medeleg`) is further delegated to VS-mode if V=1 before the trap and the corresponding `hedeleg` bit is set. | 已通过 `medeleg` 委托给 HS 模式的同步陷阱，若陷阱前 V=1 且对应的 `hedeleg` 位已设置，则进一步委托给 VS 模式。 |
| `norm:htval_trapval` | When a guest-page-fault trap is taken into HS-mode, `htval` is written with either zero or the guest physical address that faulted, shifted right by 2 bits. For other traps, `htval` is set to zero. | 客户页错误陷阱进入 HS 模式时，`htval` 写入零或故障客户物理地址右移 2 位。其他陷阱时 `htval` 设为零。 |
| `norm:mret_h` | MRET first determines the new privilege mode according to MPP and MPV in `mstatus`. MRET then sets MPV=0, MPP=0, MIE=MPIE, and MPIE=1. Lastly, MRET sets the privilege mode as previously determined, and sets pc=mepc. | MRET 先根据 `mstatus` 中 MPP 和 MPV 确定新特权模式，然后设 MPV=0、MPP=0、MIE=MPIE、MPIE=1，最后设置特权模式并 pc=mepc。 |
| `norm:mstatus_gva_op` | Field GVA is written by the implementation whenever a trap is taken into M-mode. For any trap that writes a guest virtual address to `mtval`, GVA is set to 1. For any other trap into M-mode, GVA is set to 0. | GVA 字段在陷阱进入 M 模式时由实现写入。写入客户虚拟地址到 `mtval` 的陷阱设 GVA=1，其他设 GVA=0。 |
| `norm:mstatus_modes` | The TSR and TVM fields of `mstatus` affect execution only in HS-mode, not in VS-mode. The TW field affects execution in all modes except M-mode. | `mstatus` 的 TSR 和 TVM 字段仅影响 HS 模式执行，不影响 VS 模式。TW 字段影响除 M 模式外的所有模式。 |
| `norm:mstatus_mprv_hlsv` | MPRV does not affect the virtual-machine load/store instructions, HLV, HLVX, and HSV. The explicit loads and stores of these instructions always act as though V=1 and the nominal privilege mode were `hstatus`.SPVP, overriding MPRV. | MPRV 不影响虚拟机 load/store 指令。这些指令的显式访问始终如同 V=1 且名义特权模式为 `hstatus`.SPVP，覆盖 MPRV。 |
| `norm:mstatus_mprv_hypervisor` | The hypervisor extension changes the behavior of MPRV. When MPRV=0, normal translation. When MPRV=1, explicit memory accesses are translated and protected as though the current virtualization mode were set to MPV and the current nominal privilege mode were set to MPP. | hypervisor 扩展改变了 MPRV 的行为。MPRV=0 时正常翻译。MPRV=1 时显式内存访问如同当前虚拟化模式为 MPV、名义特权模式为 MPP 般翻译和保护。 |
| `norm:mstatus_mpv_op` | The MPV bit is written by the implementation whenever a trap is taken into M-mode, set to the value of V at the time of the trap. When an MRET instruction is executed, V is set to MPV, unless MPP=3, in which case V remains 0. | MPV 位在陷阱进入 M 模式时由实现写入，设为陷阱时 V 的值。执行 MRET 时 V 设为 MPV，除非 MPP=3 时 V 保持 0。 |
| `norm:mstatus_tvm_hs` | Setting TVM=1 prevents HS-mode from accessing `hgatp` or executing HFENCE.GVMA or HINVAL.GVMA, but has no effect on accesses to `vsatp` or instructions HFENCE.VVMA or HINVAL.VVMA. | TVM=1 阻止 HS 模式访问 `hgatp` 或执行 HFENCE.GVMA/HINVAL.GVMA，但不影响 `vsatp` 访问或 HFENCE.VVMA/HINVAL.VVMA 指令。 |
| `norm:mtinst_sz_acc_op` | The `mtinst` register is an MXLEN-bit read/write register. When a trap is taken into M-mode, `mtinst` is written with a value that, if nonzero, provides information about the instruction that trapped. | `mtinst` 是一个 MXLEN 位读写寄存器。陷阱进入 M 模式时写入关于陷阱指令的信息。 |
| `norm:mtinst_val` | `mtinst` is a WARL register that need only be able to hold the values that the implementation may automatically write to it on a trap. | `mtinst` 是 WARL 寄存器，仅需能保持实现在陷阱时可能自动写入的值。 |
| `norm:htinst_val` | `htinst` is a WARL register that need only be able to hold the values that the implementation may automatically write to it on a trap. | `htinst` 是 WARL 寄存器，仅需能保持实现在陷阱时可能自动写入的值。 |
| `norm:mtval2_sz_acc_op` | The `mtval2` register is an MXLEN-bit read/write register. When a trap is taken into M-mode, `mtval2` is written with additional exception-specific information, alongside `mtval`. | `mtval2` 是一个 MXLEN 位读写寄存器。陷阱进入 M 模式时写入额外异常特定信息。 |
| `norm:mtval2_trapval` | When a guest-page-fault trap is taken into M-mode, `mtval2` is written with either zero or the guest physical address that faulted, shifted right by 2 bits. For other traps, `mtval2` is set to zero. | 客户页错误陷阱进入 M 模式时，`mtval2` 写入零或故障客户物理地址右移 2 位。其他陷阱设为零。 |
| `norm:mtval2_trapval_vstrans` | If a guest-page fault is due to an implicit memory access during first-stage (VS-stage) address translation, a guest physical address written to `mtval2` is that of the implicit memory access that faulted. | 若客户页错误由 VS 阶段地址翻译的隐式内存访问引起，写入 `mtval2` 的地址是故障的隐式内存访问地址。 |
| `norm:mtval2_val` | `mtval2` is a WARL register that must be able to hold zero and may be capable of holding only an arbitrary subset of other 2-bit-shifted guest physical addresses, if any. | `mtval2` 是 WARL 寄存器，必须能保持零，且可能只能保持 2 位右移客户物理地址的任意子集。写入任意值后不要求回显原值，但读回值必须稳定。 |
| `norm:sret_dt` | If the Ssdbltrp extension is implemented, when SRET is executed in HS-mode, if the new privilege mode is VU, the SRET instruction sets `vsstatus`.SDT to 0. When executed in VS-mode, `vsstatus`.SDT is set to 0. | 若实现了 Ssdbltrp 扩展，HS 模式执行 SRET 且新特权模式为 VU 时，设 `vsstatus`.SDT=0。VS 模式执行时也设 `vsstatus`.SDT=0。 |
| `norm:sret_h` | The SRET instruction is used to return from a trap taken into HS-mode or VS-mode. Its behavior depends on the current virtualization mode. | SRET 指令用于从进入 HS-mode 或 VS-mode 的 trap 返回，其行为取决于当前虚拟化模式 V：V=0 时按 `norm:sret_v0` 路径执行（依据 `hstatus`.SPV/`sstatus`.SPP，使用 `sepc`），V=1 时按 `norm:sret_v1` 路径执行（依据 `vsstatus`.SPP，使用 `vsepc`），且每条路径不得改动另一路径的 CSR 状态。 |
| `norm:sret_v0` | When executed in M-mode or HS-mode (V=0), SRET first determines the new privilege mode according to `hstatus`.SPV and `sstatus`.SPP. SRET then sets `hstatus`.SPV=0, and in `sstatus` sets SPP=0, SIE=SPIE, and SPIE=1. Lastly, SRET sets the privilege mode and sets pc=sepc. | 在 M/HS 模式（V=0）执行时，SRET 根据 `hstatus`.SPV 和 `sstatus`.SPP 确定新特权模式，然后设 SPV=0、SPP=0、SIE=SPIE、SPIE=1，最后设置特权模式并 pc=sepc。 |
| `norm:sret_v1` | When executed in VS-mode (V=1), SRET sets the privilege mode accordingly, in `vsstatus` sets SPP=0, SIE=SPIE, and SPIE=1, and lastly sets pc=vsepc. | 在 VS 模式（V=1）执行时，SRET 相应设置特权模式，在 `vsstatus` 中设 SPP=0、SIE=SPIE、SPIE=1，最后 pc=vsepc。 |

---

## Group 1. Virtual-Instruction Exception

**规范依据**：
- `norm:H_cause_virtual_instruction`：HS-qualified 指令在 V=1 时因权限不足或被禁用 → virtual-instruction exception (cause=22)
- `norm:H_cause_virtual_instruction_high`：V=1 且 XLEN=32 时高半 CSR 的特殊规则
- `norm:H_illegal_high_half`：XLEN>32 时对偶规则——高半 CSR 访问恒为 illegal-instruction，绝不产生 virtual-instruction
- `norm:H_virtinst_vu_vs_hinst`：VS/VU-mode 执行 HLV/HLVX/HSV/HFENCE
- `norm:H_virtinst_vu_vs_nonhigh_allowedhs_tvm0`：VS/VU-mode 访问 H CSR / VS CSR
- `norm:H_csrs_hs_not_vs`：H CSR 仅提供给 HS-mode，VS-mode 访问触发 virtual-instruction（VINST-07~10/25~31/49~52）
- `norm:H_cause`：cause 22（virtual-instruction）与 cause 10（ecall-from-VS，TENT-01）编码
- `norm:H_virtinst_vu_wfi_tw0` / `norm:H_virtinst_vu_sret_sfence`：VU-mode 执行 WFI/SRET/SFENCE
- `norm:H_virtinst_vu_nonhigh_supervisor_allowedhs_tvm0`：VU-mode 访问 S CSR
- `norm:H_virtinst_wfi_vtw1_tw0`：VS-mode WFI + VTW=1 + TW=0
- `norm:H_virtinst_vs_sret_vtsr1`：VS-mode SRET + VTSR=1
- `norm:H_virtinst_vs_sfence_sinval_satp_vtvm1`：VS-mode SFENCE/SINVAL.VMA/satp + VTVM=1
- `norm:H_virtinst_xtval`：virtual-instruction trap 时 stval/mtval 与 illegal-instruction 相同
- `norm:H_illegalinst_xstatus_fs_vs`：FS/VS=0 时始终 illegal-instruction（非 virtual-instruction）

**测试职责**：系统覆盖所有触发 virtual-instruction exception 的场景，并验证与 illegal-instruction 的区分。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| VINST-01 | VS-mode 执行 HLV | VS-mode 执行 HLV.W | virtual-instruction exception (cause=22) |
| VINST-02 | VS-mode 执行 HSV | VS-mode 执行 HSV.W | virtual-instruction exception (cause=22) |
| VINST-03 | VS-mode 执行 HLVX | VS-mode 执行 HLVX.WU | virtual-instruction exception (cause=22) |
| VINST-04 | VS-mode 执行 HFENCE.VVMA | VS-mode 执行 HFENCE.VVMA | virtual-instruction exception (cause=22) |
| VINST-05 | VS-mode 执行 HFENCE.GVMA | VS-mode 执行 HFENCE.GVMA | virtual-instruction exception (cause=22) |
| VINST-06 | VU-mode 执行 HLV | VU-mode 执行 HLV.W | virtual-instruction exception (cause=22) |
| VINST-07 | VS-mode 访问 hstatus | VS-mode csrr hstatus | virtual-instruction exception (cause=22) |
| VINST-08 | VS-mode 访问 hedeleg | VS-mode csrr hedeleg | virtual-instruction exception (cause=22) |
| VINST-09 | VS-mode 访问 hgatp | VS-mode csrr hgatp | virtual-instruction exception (cause=22) |
| VINST-10 | VS-mode 访问 vsstatus（直接地址） | VS-mode 用 vsstatus 的 CSR 地址（0x200）直接访问 | virtual-instruction exception (cause=22) |
| VINST-11 | VU-mode 执行 WFI（TW=0） | mstatus.TW=0，VU-mode 执行 WFI | virtual-instruction exception (cause=22) |
| VINST-12 | VU-mode 执行 SRET | VU-mode 执行 SRET | virtual-instruction exception (cause=22) |
| VINST-13 | VU-mode 执行 SFENCE.VMA | VU-mode 执行 SFENCE.VMA | virtual-instruction exception (cause=22) |
| VINST-14 | VU-mode 访问 sstatus | VU-mode csrr sstatus | virtual-instruction exception (cause=22) |
| VINST-15 | VU-mode 访问 scause | VU-mode csrr scause | virtual-instruction exception (cause=22) |
| VINST-16 | VS-mode WFI + VTW=1 + TW=0 | hstatus.VTW=1, mstatus.TW=0, VS-mode WFI | virtual-instruction exception (cause=22) |
| VINST-17 | VS-mode SRET + VTSR=1 | hstatus.VTSR=1, VS-mode SRET | virtual-instruction exception (cause=22) |
| VINST-18 | VS-mode SFENCE.VMA + VTVM=1 | hstatus.VTVM=1, VS-mode SFENCE.VMA | virtual-instruction exception (cause=22) |
| VINST-19 | VS-mode 访问 satp + VTVM=1 | hstatus.VTVM=1, VS-mode csrr satp | virtual-instruction exception (cause=22) |
| VINST-20 | VS-mode SINVAL.VMA + VTVM=1 | hstatus.VTVM=1, VS-mode SINVAL.VMA | virtual-instruction exception (cause=22) |
| VINST-21 | FS=0 时是 illegal 而非 virtual | V=1 时 sstatus.FS=0 或 vsstatus.FS=0，VS-mode 执行 FP | illegal-instruction exception (cause=2)，非 cause=22 |
| VINST-22 | VS=0 时是 illegal 而非 virtual | V=1 时 sstatus.VS=0 或 vsstatus.VS=0，VS-mode 执行 Vector | illegal-instruction exception (cause=2)，非 cause=22 |
| VINST-23 | virtual-instruction trap 时 stval 正确 | VS-mode 触发 virtual-instruction exception | stval 与 illegal-instruction trap 写法相同 |
| VINST-24 | mstatus.TW=1 覆盖 VTW（illegal 而非 virtual） | mstatus.TW=1, VS-mode WFI | illegal-instruction exception (cause=2) |
| VINST-25 | VS-mode 访问 hideleg | VS-mode csrr hideleg | virtual-instruction exception (cause=22) |
| VINST-26 | VS-mode 访问 hcounteren | VS-mode csrr hcounteren | virtual-instruction exception (cause=22) |
| VINST-27 | VS-mode 访问 htimedelta | VS-mode csrr htimedelta | virtual-instruction exception (cause=22) |
| VINST-28 | VS-mode 访问 hip | VS-mode csrr hip | virtual-instruction exception (cause=22) |
| VINST-29 | VS-mode 访问 hie | VS-mode csrr hie | virtual-instruction exception (cause=22) |
| VINST-30 | VS-mode 访问 hvip | VS-mode csrr hvip | virtual-instruction exception (cause=22) |
| VINST-31 | VS-mode 访问 henvcfg | VS-mode csrr henvcfg | virtual-instruction exception (cause=22) |
| VINST-32 | VS-mode 写 hstatus | VS-mode csrw hstatus | virtual-instruction exception (cause=22) |
| VINST-33 | VU-mode 访问 sie | VU-mode csrr sie | virtual-instruction exception (cause=22) |
| VINST-34 | VU-mode 访问 sip | VU-mode csrr sip | virtual-instruction exception (cause=22) |
| VINST-35 | VU-mode 访问 stvec | VU-mode csrr stvec | virtual-instruction exception (cause=22) |
| VINST-36 | VU-mode 访问 sepc | VU-mode csrr sepc | virtual-instruction exception (cause=22) |
| VINST-37 | VS-mode 写 satp + VTVM=1 | hstatus.VTVM=1, VS-mode csrw satp | virtual-instruction exception (cause=22) |
| VINST-38 | VS-mode 执行 HLV.B | VS-mode 执行 HLV.B | virtual-instruction exception (cause=22) |
| VINST-39 | VS-mode 执行 HLV.H | VS-mode 执行 HLV.H | virtual-instruction exception (cause=22) |
| VINST-40 | VS-mode 执行 HLV.D | VS-mode 执行 HLV.D | virtual-instruction exception (cause=22) |
| VINST-41 | VS-mode 执行 HSV.B | VS-mode 执行 HSV.B | virtual-instruction exception (cause=22) |
| VINST-42 | VS-mode 执行 HSV.H | VS-mode 执行 HSV.H | virtual-instruction exception (cause=22) |
| VINST-43 | VS-mode 执行 HSV.D | VS-mode 执行 HSV.D | virtual-instruction exception (cause=22) |
| VINST-44 | mstatus.TSR=1 不影响 VS-mode SRET | mstatus.TSR=1, hstatus.VTSR=1, VS-mode SRET。TSR 仅影响 HS-mode（norm:mstatus_modes），VS-mode SRET 仅受 VTSR 控制 | virtual-instruction exception (cause=22) |
| VINST-45 | RV64 HS-mode 访问高半 CSR cycleh | RV64 下 HS-mode csrr cycleh（CSR 0xC80） | illegal-instruction exception (cause=2) |
| VINST-46 | RV64 VS-mode 访问高半 CSR cycleh 恒为 illegal | RV64 下 VS-mode csrr cycleh，且 hcounteren[0]=0、mcounteren[0]=1（构造易误报 cause=22 的门控条件） | illegal-instruction exception (cause=2)，非 cause=22 |
| VINST-47 | RV64 VU-mode 访问高半 CSR instreth 恒为 illegal | RV64 下 VU-mode csrr instreth（CSR 0xC82），且 mcounteren[2]=hcounteren[2]=scounteren[2]=1（证明即使全层使能高半仍非法） | illegal-instruction exception (cause=2) |
| VINST-48 | RV64 M-mode 访问高半 CSR cycleh 恒为 illegal | RV64 下 M-mode csrr cycleh（SPEC "always" 语义覆盖 M-mode） | illegal-instruction exception (cause=2) |
| VINST-49 | VS-mode 访问 hgeip | VS-mode csrr hgeip（`norm:H_csrs_hs_not_vs`） | virtual-instruction exception (cause=22) |
| VINST-50 | VS-mode 访问 hgeie | VS-mode csrr hgeie（`norm:H_csrs_hs_not_vs`） | virtual-instruction exception (cause=22) |
| VINST-51 | VS-mode 访问 htval | VS-mode csrr htval（`norm:H_csrs_hs_not_vs`） | virtual-instruction exception (cause=22) |
| VINST-52 | VS-mode 访问 htinst | VS-mode csrr htinst（`norm:H_csrs_hs_not_vs`） | virtual-instruction exception (cause=22) |

---

## Group 2. Trap Entry 行为

**规范依据**：
- `norm:H_trap_deleg`：委托链 M→HS→VS
- `norm:H_trap_m_csrwrites`：trap 到 M-mode 时：V→0, MPV/MPP←当前模式, GVA/MPIE/MIE 更新, mepc/mcause/mtval/mtval2/mtinst 写入
- `norm:H_trap_hs_csrwrites`：trap 到 HS-mode 时：V→0, SPV/SPP←当前模式, SPVP(仅 V=1 时更新), GVA/SPIE/SIE 更新, sepc/scause/stval/htval/htinst 写入
- `norm:H_trap_vs_csrwrites`：trap 到 VS-mode 时：V 保持 1, vsstatus.SPP 更新, SPIE/SIE 更新, vsepc/vscause/vstval 写入

**测试职责**：验证 trap entry 时各 CSR 的自动写入行为。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| TENT-01 | VS-mode trap 到 HS-mode 的 CSR 写入 | VS-mode ecall，trap 到 HS-mode | V=0, SPV=1, SPP=1, sepc=fault PC, scause=10 |
| TENT-02 | VU-mode trap 到 HS-mode 的 CSR 写入 | VU-mode ecall，trap 到 HS-mode | V=0, SPV=1, SPP=0, sepc=fault PC, scause=8 |
| TENT-03 | VS-mode trap 到 HS-mode SPVP 更新 | VS-mode trap 到 HS-mode | hstatus.SPVP=1（VS-mode 是 S 级） |
| TENT-04 | VU-mode trap 到 HS-mode SPVP 更新 | VU-mode trap 到 HS-mode | hstatus.SPVP=0（VU-mode 是 U 级） |
| TENT-05 | U-mode trap 到 HS-mode SPVP 不变 | 先设 SPVP=1，U-mode trap 到 HS-mode | hstatus.SPVP 保持 1（V=0 时不更新） |
| TENT-06 | HS-mode trap 到 HS-mode | HS-mode ecall 未被委托 | SPV=0, SPP=1 |
| TENT-07 | trap 到 HS-mode GVA 正确 | VS-mode guest-page-fault trap 到 HS-mode | hstatus.GVA=1 |
| TENT-08 | trap 到 HS-mode GVA=0 | VS-mode ecall trap 到 HS-mode | hstatus.GVA=0 |
| TENT-09 | trap 到 HS-mode SIE/SPIE 正确 | 记录 sstatus.SIE 旧值，触发 trap | SPIE=旧 SIE, SIE=0 |
| TENT-10 | trap 到 VS-mode 的 CSR 写入 | 委托到 VS-mode 的异常 | vsstatus.SPP 正确, vsepc/vscause/vstval 写入 |
| TENT-11 | trap 到 VS-mode 不修改 hstatus | 委托到 VS-mode 的异常 | hstatus 不变, V 保持 1 |
| TENT-12 | VS-mode trap 到 M-mode 的 CSR 写入 | VS-mode 异常未被 medeleg 委托 | MPV=1, MPP=1, mtval2/mtinst 写入 |
| TENT-13 | VU-mode trap 到 M-mode | VU-mode 异常未被 medeleg 委托 | MPV=1, MPP=0 |
| TENT-14 | HS-mode trap 到 M-mode | HS-mode 异常 | MPV=0, MPP=1 |
| TENT-15 | htval/htinst 在非 guest-page-fault 时为零 | VS-mode ecall trap 到 HS-mode | htval=0, htinst=0 |
| TENT-16 | 委托到 HS-mode 的 guest-page-fault 的 htval/htinst | medeleg 委托 GPF 到 HS-mode（hedeleg GPF 位只读零），VS-mode 确定性 load 触发 GPF | cause=21 且来自 V=1；htval=0 或 GPA>>2（`norm:htval_trapval` 合法全集，严格二选一）；htinst=0 或精确 golden 转换指令 |

---

## Group 3. Trap Return 行为

**规范依据**：
- `norm:sret_h`：总纲——SRET 用于从进入 HS/VS-mode 的 trap 返回，行为取决于当前虚拟化模式 V（V=0 走 `sret_v0` 路径，V=1 走 `sret_v1` 路径）
- `norm:mret_h`：MRET 根据 MPP/MPV 确定新特权级，然后 MPV=0, MPP=0, MIE=MPIE, MPIE=1
- `norm:sret_v0`：V=0 时 SRET 根据 SPV/SPP 确定新模式，SPV=0, SPP=0, SIE=SPIE, SPIE=1，pc=sepc
- `norm:sret_v1`：V=1 时 SRET 根据 vsstatus.SPP 确定模式，SPP=0, SIE=SPIE, SPIE=1，pc=vsepc
- `norm:sret_dt`：Ssdbltrp 时 SRET 在 HS-mode 且新模式为 VU 时清 vsstatus.SDT；VS-mode 时清 vsstatus.SDT

**测试职责**：验证 MRET/SRET 在 H 扩展下的模式切换和 CSR 恢复行为。

**严格验证原则**（norm:sret_h 总纲语义）：SRET 相关用例必须**实际执行 SRET 指令**并验证落地上下文与 CSR 前后变化，禁止用 CSR 读写检查替代行为验证。落地特权级通过两类证伪探针判别：
1. **哨兵值探针**：sscratch/vsscratch 预置不同哨兵值，落地后 `csrr sscratch` 的读回值区分 VS（读 vsscratch）与 HS（读 sscratch）落地；VU/U 落地则由该访问触发的异常类型区分（virtual-instruction cause=22 / illegal-instruction cause=2）。
2. **毒化 sepc 探针**：V=1 路径执行前把 HS `sepc` 设为无效地址；若实现错误地用 HS `sepc` 返回（而非 `vsepc`），将跳到无效地址触发 fault，可直接证伪。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| TRET-01 | MRET 返回到 VS-mode | 设 MPV=1, MPP=1, 执行 MRET | 进入 VS-mode (V=1), MPV=0, MPP=0 |
| TRET-02 | MRET 返回到 VU-mode | 设 MPV=1, MPP=0, 执行 MRET | 进入 VU-mode (V=1), MPV=0, MPP=0 |
| TRET-03 | MRET 返回到 HS-mode | 设 MPV=0, MPP=1, 执行 MRET | 进入 HS-mode (V=0) |
| TRET-04 | MRET 返回到 M-mode | 设 MPP=3, 执行 MRET | 进入 M-mode, V 保持 0 |
| TRET-05 | MRET MIE/MPIE 恢复 | 设 MPIE=1，执行 MRET | MIE=1, MPIE=1 |
| TRET-06 | SRET(V=0) 返回到 VS-mode | HS-mode 设 hstatus.SPV=1, sstatus.SPP=1, sepc=落地标签，实际执行 SRET | 真实落在 VS-mode 落地标签（读回 vsscratch 哨兵值证明）；返回后 SPV=0, SPP=0 |
| TRET-07 | SRET(V=0) 返回到 VU-mode | HS-mode 设 SPV=1, SPP=0, sepc=落地标签，实际执行 SRET | 真实落在 VU-mode（落地后访问 sscratch 触发 virtual-instruction cause=22 证明）；SPV=0, SPP=0 |
| TRET-08 | SRET(V=0) 返回到 HS-mode | HS-mode 设 SPV=0, SPP=1, sepc=落地标签，实际执行 SRET | 真实落在 HS-mode（读回 HS sscratch 哨兵值证明） |
| TRET-09 | SRET(V=0) 返回到 U-mode | HS-mode 设 SPV=0, SPP=0, sepc=落地标签，实际执行 SRET | 真实落在 U-mode（落地后访问 sscratch 触发 illegal-instruction cause=2 证明） |
| TRET-10 | SRET(V=0) SIE/SPIE 恢复 | HS-mode 分别以 ①SPIE=1,SIE=0 ②SPIE=0,SIE=1 两种模式实际执行 SRET | 每次 SRET 后 sstatus.SIE=旧 SPIE、SPIE=1（两种 pattern 均可证伪） |
| TRET-11 | SRET(V=1) 返回到 VS-mode | 预置 vsstatus.SPP=1 并把 HS sepc 毒化为无效地址，VS-mode 实际执行 SRET | 真实落在 vsepc 指向的落地标签（误用 HS sepc 会跳无效地址 fault）；vsstatus.SPP=0；HS sepc 保持不变 |
| TRET-12 | SRET(V=1) 返回到 VU-mode | 预置 vsstatus.SPP=0 并毒化 HS sepc，VS-mode 实际执行 SRET | 真实落在 VU-mode（落地后访问 sscratch 触发 cause=22 证明）；vsstatus.SPP=0；HS sepc 不变 |
| TRET-13 | SRET(V=1) SIE/SPIE 恢复 | VS-mode 分别以 ①SPIE=1,SIE=0 ②SPIE=0,SIE=1 两种模式实际执行 SRET | 每次 SRET 后 vsstatus.SIE=旧 SPIE、SPIE=1 |
| TRET-14 | SRET sepc 恢复 PC 且 SRET 不改 sepc | HS-mode 设 sepc=非相邻落地标签并实际执行 SRET | pc=sepc（真实跳到该标签）；返回后 sepc 仍等于该标签值（SRET 不修改 sepc） |
| TRET-15 | MRET mepc 恢复 PC | 设 mepc=目标地址, 执行 MRET | PC=mepc |
| TRET-16 | SRET(V=1) 不修改 V=0 状态 | 预置 hstatus.SPV=1、sstatus.SPP=1、毒化 HS sepc，VS-mode 实际执行 SRET（vsstatus.SPP=1） | 返回后 hstatus.SPV、sstatus.SPP、HS sepc 均保持不变（sret_v1 只操作 vsstatus/vsepc） |
| TRET-17 | SRET(V=0) 不修改 VS 状态 | 预置 vsstatus.SPP=1、毒化 vsepc，HS-mode 实际执行 SRET（SPV=1, SPP=1）返回 VS-mode | 返回后 vsstatus.SPP、vsepc 保持不变（sret_v0 只操作 hstatus/sstatus/sepc） |
| TRET-18 | VU trap→HS 处理后 SRET 返回的完整闭环 | medeleg[3] 委托 ebreak 到 HS-mode，stvec 指向 HS handler，VU-mode 执行 ebreak | trap 进入 HS-mode（SPV=1）；HS handler 经 SRET 返回 VU-mode 恢复执行（标志写入成功）；返回后 hstatus.SPV=0（SRET 清除） |
| TRET-19 | VS 嵌套 trap→VS handler SRET 返回的完整闭环 | medeleg[3]+hedeleg[3] 委托 ebreak 到 VS-mode，vstvec 指向自定义 VS handler，VS-mode 执行 ebreak | trap 进入 VS handler（vscause=3）；handler 的 SRET 返回 ebreak 之后的 VS 上下文恢复执行；HS 级 sstatus.SPP 不受影响 |

> [!IMPORTANT]
> 断点委托前提：TRET-18/19 要求断点异常（cause=3）可委托到 HS/VS-mode，即 medeleg[3] 必须可写。当 Sdtrig 采用重入选项 2（实现 tcontrol.mte/mpte）时，Sdtrig 规范将 medeleg[3] 硬连线为 0，断点委托场景不可构造；用例须按平台 config 的断点委托能力声明门控，未声明时 `TEST_SKIP`。


---

## Group 4. htinst / mtinst 转换指令

**规范依据**：
- `norm:H_trap_xtinst`：trap 时写入 mtinst/htinst 的值类型（零/转换指令/custom/pseudoinstruction）；除强制伪指令场景外，实现始终允许写零
- `norm:H_trap_xtinst_interrupt`：中断时写零
- `norm:H_trap_xtinst_exception_lead-in` / `norm:H_trap_xtinst_exception_list`：同步异常写入非零值时必须满足三类合法形式之一（标准转换指令/custom/伪指令）
- `norm:H_trap_xtinst_val`：各异常类型可写入的值类型（tinst-values 表）；custom 值仅限非标准指令，标准指令（如 ecall/illegal-instruction）只允许写零
- `norm:H_trap_xtinst_guestpage`：隐式 VS-stage 访问引发 guest-page-fault 且 htval/mtval2 非零时必须写 pseudoinstruction，不允许零
- `norm:H_trap_xtinst_guestpage_rw`：read 用 0x00003000，write（A/D 更新）用 0x00003020（RV64）

**测试职责**：验证 htinst/mtinst 在各种 trap 场景下的写入值。

**严格验证原则**（针对评审 Gap：原用例对 trap 写入值的检查过于宽松，存在恒真断言）：
1. SPEC 允许实现在非强制场景写零，因此“零”必须被接受；但当实现写入非零值时，必须与 SPEC 推导的期望值精确匹配（golden 值从 mepc 处的实际陷阱指令按转换规则计算），不接受“任意非零值”。
2. 隐式 VS-stage 访问 fault 且 htval/mtval2 非零时，htinst/mtinst 必须精确等于伪指令值，零不合法（norm:H_trap_xtinst_guestpage）。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| TINST-01 | 中断 trap 时 mtinst/htinst=0 | hvip.VSSIP 注入 VS 软件中断（hideleg.VSSIP=0；mideleg VS 位只读 1，必然 trap 到 HS-mode） | cause 为中断且来自 V=1，htinst=0（严格） |
| TINST-02 | ecall trap 时 htinst=0 | VS-mode ecall（标准指令，custom 不允许） | htinst=0（严格） |
| TINST-03 | load guest-page-fault htinst 值 | VS-mode 确定性 `ld` 触发 guest-page-fault | htinst=0 或精确等于该 `ld` 的 SPEC 转换指令（golden，从 mepc 指令计算） |
| TINST-04 | store guest-page-fault htinst 值 | VS-mode 确定性 `sd` 触发 guest-page-fault | htinst=0 或精确等于该 `sd` 的 SPEC 转换指令（golden） |
| TINST-05 | 隐式 VS-stage 读 fault 的 pseudoinstruction | VS-stage 叶页表页在 G-stage 不可读，触发隐式读 guest-page-fault | htval≠0 时 htinst=0x00003000（零不允许）；htval=0 时接受 |
| TINST-06 | 隐式写（A/D 更新）的 pseudoinstruction | VS-stage 叶页表页在 G-stage D=0，触发隐式写 fault；平台支持 Svadu 时 SKIP | htval≠0 时 htinst=0x00003020（零不允许） |
| TINST-07 | 转换指令字段结构验证 | 32-bit load 触发 fault，htinst 非零时逐字段校验 | opcode/funct3/rd 保留、imm 清零、Addr Offset 正确、bits1:0=11 |
| TINST-08 | 压缩指令转换编码 | 16-bit `c.lw`（0x4108）触发 load guest-page-fault | htinst == 0 或 == 压缩转换值（展开为 32 位等效指令后转换，bit1 置 0，bits1:0=01，`norm:H_trap_xtinst_exception_lead-in`/`norm:H_trap_xtinst_exception_list`） |
| TINST-09 | page-fault 不产生 pseudoinstruction | VS-stage 叶 PTE R=0 触发 load page-fault（cause=13，非 guest-page-fault） | htinst=0 或转换指令（golden 精确匹配）；不允许伪指令值 |
| TINST-10 | illegal-instruction 只允许写零 | VS-mode 执行非法指令（标准异常，tinst-values 表仅允许 Zero） | htinst=0（严格） |

---

## Group 5. mstatus 增强（Hypervisor 相关）

**规范依据**：
- `norm:mstatus_mpv_op`：MPV 字段在 trap 到 M-mode 时写入 V 的旧值；MRET 时 V←MPV（除 MPP=3 时 V 保持 0）
- `norm:mstatus_gva_op`：M-mode GVA 字段
- `norm:mstatus_modes`：TSR/TVM 仅影响 HS-mode，TW 影响所有非 M-mode
- `norm:mstatus_tvm_hs`：TVM=1 阻止 HS-mode 访问 hgatp 和执行 HFENCE.GVMA，不影响 vsatp/HFENCE.VVMA
- `norm:mstatus_mprv_hypervisor`：MPRV=1 + MPV 控制两阶段翻译触发
- `norm:mstatus_mprv_hlsv`：MPRV 不影响 HLV/HLVX/HSV

**测试职责**：验证 mstatus 中 Hypervisor 相关字段的行为。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| MSTAT-01 | MPV 在 VS trap 到 M-mode 时写入 1 | VS-mode 异常 trap 到 M-mode | mstatus.MPV=1 |
| MSTAT-02 | MPV 在 HS trap 到 M-mode 时写入 0 | HS-mode 异常 trap 到 M-mode | mstatus.MPV=0 |
| MSTAT-03 | MRET 时 V←MPV | 设 MPV=1, MPP=1, MRET | V=1（进入 VS-mode） |
| MSTAT-04 | MRET MPP=3 时 V 保持 0 | 设 MPV=1, MPP=3, MRET | V=0（进入 M-mode，忽略 MPV） |
| MSTAT-05 | M-mode GVA 正确 | VS-mode guest-page-fault trap 到 M-mode | mstatus.GVA=1 |
| MSTAT-06 | TSR 仅影响 HS-mode | mstatus.TSR=1, VS-mode SRET | 不触发 illegal-instruction（TSR 不影响 VS-mode） |
| MSTAT-07 | TVM=1 阻止 HS-mode 访问 hgatp | mstatus.TVM=1, HS-mode csrr hgatp | illegal-instruction exception |
| MSTAT-08 | TVM=1 阻止 HS-mode HFENCE.GVMA | mstatus.TVM=1, HS-mode HFENCE.GVMA | illegal-instruction exception |
| MSTAT-09 | TVM=1 不影响 vsatp 访问 | mstatus.TVM=1, HS-mode csrr vsatp | 正常访问 |
| MSTAT-10 | TVM=1 不影响 HFENCE.VVMA | mstatus.TVM=1, HS-mode HFENCE.VVMA | 正常执行 |
| MSTAT-11 | MPRV=1 MPV=1 MPP=1 触发两阶段翻译 | 设 MPRV=1, MPV=1, MPP=1, M-mode load | VS-level 两阶段翻译生效 |
| MSTAT-12 | MPRV=1 MPV=0 不触发两阶段翻译 | 设 MPRV=1, MPV=0, MPP=1, M-mode load | 仅 HS-level 翻译 |
| MSTAT-13 | MPRV 不影响 HLV/HSV | 设 MPRV=1 (任意 MPV), HS-mode HLV | HLV 始终按 V=1 + SPVP 执行 |
| MSTAT-14 | TW=1 影响 VS-mode | mstatus.TW=1, VS-mode WFI | illegal-instruction exception（TW 影响所有非 M-mode） |

---

## Group 6. mtval2 / mtinst 寄存器（M-mode Trap）

**规范依据**：
- `norm:mtval2_sz_acc_op`：MXLEN-bit 读写寄存器
- `norm:mtval2_trapval`：guest-page-fault trap 到 M-mode 时 mtval2 写入 GPA >> 2 或零；其他 trap 必须写零
- `norm:mtval2_trapval_vstrans`：隐式 VS-stage 访问导致 guest-page-fault 时 mtval2 写入隐式访问的 GPA
- `norm:mtval2_val`：WARL，必须能保持零；写入任意值不要求回显，但读回必须稳定
- `norm:mtinst_sz_acc_op` / `norm:mtinst_val`：mtinst 格式与 WARL（仅需能保持 trap 时可能自动写入的值）
- `norm:htinst_val`：htinst WARL（仅需能保持 trap 时可能自动写入的值，零恒在其内），读写语义与 mtinst 相同

**测试职责**：验证 M-mode trap 时 mtval2/mtinst 的写入行为。本套件中 VS/HS trap 默认不委托，统一进入 M-mode，在 M-mode trap 入口捕获 mtval2/mtinst。

**严格验证原则**（针对评审 Gap）：trap 写入值按 SPEC 允许集精确断言 —— GPF 时 mtval2 必须是 `0` 或 `GPA>>2` 二者之一（不允许其他值）；WARL 读写不要求原值回显但必须稳定且零必须可保持；隐式访问 fault 时 mtval2 非零则必须精确等于隐式访问 GPA>>2。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| MTVAL-01 | mtval2 WARL 读写 | M-mode 写 0、任意 pattern 并重复写入读回 | 写 0 后读回必为 0；任意值读回稳定（重复写同一值读回一致）；不要求原值回显 |
| MTVAL-02 | guest-page-fault trap 到 M-mode 时 mtval2 | VS-mode 确定性 load 触发 guest-page-fault | mtval2 = GPA >> 2 或 0（严格二选一），且与 trap 记录一致 |
| MTVAL-03 | 非 guest-page-fault 时 mtval2=0 | VS-mode ecall trap 到 M-mode | mtval2=0（严格），htval=0 |
| MTVAL-04 | mtinst WARL 读写 | M-mode 写 0、任意 pattern 并重复写入读回 | 同 MTVAL-01 的 WARL 语义 |
| MTVAL-05 | mtinst 在 M-mode guest-page-fault trap 值 | VS-mode 确定性 load 触发 guest-page-fault | mtinst = 0 或精确等于转换指令（golden） |
| MTVAL-06 | 隐式 VS-stage 访问 fault 时 mtval2 | VS-stage 叶页表页在 G-stage 不可读，触发隐式读 fault | mtval2 = 0 或精确等于隐式访问 PTE GPA>>2；非零时 mtinst 必须为 0x00003000 |
| MTVAL-07 | htinst WARL 读写 | M-mode 写 0、任意 pattern 并重复写入读回 | 同 MTVAL-04 的 WARL 语义（零必须可保持，读回稳定，不要求原值回显） |

---

## Group 7. 异常优先级

**规范依据**：
- `norm:H_exception_priority`：同步异常优先级表（HSyncExcPrio）
- `norm:H_cause_ecall`：HS-mode 和 VS-mode ECALL 使用不同 cause 值

**测试职责**：验证 H 扩展引入的异常类型在优先级排序中的正确位置。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| PRIO-01 | virtual-instruction 优先级低于 illegal-instruction | 同时可触发两者的场景 | 由优先级规则决定最终 cause |
| PRIO-02 | guest-page-fault 与 page-fault 优先级 | 两阶段翻译中同时可触发 page-fault 和 guest-page-fault | first encountered fault 先报告 |
| PRIO-03 | VS-mode ECALL cause=10 | VS-mode 执行 ECALL | scause/mcause=10（非 9） |
| PRIO-04 | HS-mode ECALL cause=9 | HS-mode 执行 ECALL | scause/mcause=9 |
| PRIO-05 | VU-mode ECALL cause=8 | VU-mode 执行 ECALL | scause/mcause=8 |

---

## Group 8. hedeleg 异常委托链路

> 本组拆分自原 `Hypervisor_test_plan.md` 的 Group 3，仅保留异常委托用例（DELEG-04~07、DELEG-15、DELEG-16）；CSR 位域属性用例见 `Hypervisor_CSR_test_plan.md`，中断委托与中断号翻译用例见 `Hypervisor_Interrupts_test_plan.md`。

**规范依据**：
- `norm:hedeleg_op`：V=1 时被 medeleg 委托的异常，若 hedeleg 对应 bit 置位则进一步委托到 VS-mode
- `norm:hedeleg_acc`：hedeleg 各 bit 的可写/只读约束（guest-page-fault/virtual-instruction 等 bit 只读零，不可委托）

**测试职责**：验证 hedeleg 异常委托链路（M→HS→VS）的正确性与不可委托异常的约束。

| 测试 ID | 测试名称 | 测试描述 | 预期结果 |
|---------|----------|----------|----------|
| DELEG-04 | hedeleg 委托 illegal-instruction 到 VS | 设 medeleg[2]=1, hedeleg[2]=1，VS-mode 触发 illegal instruction | trap 进入 VS-mode（vscause=2） |
| DELEG-05 | hedeleg 未委托时 trap 到 HS | 设 medeleg[2]=1, hedeleg[2]=0，VS-mode 触发 illegal instruction | trap 进入 HS-mode（scause=2） |
| DELEG-06 | hedeleg 委托 breakpoint 到 VS | 设 medeleg[3]=1, hedeleg[3]=1，VS-mode 执行 EBREAK | trap 进入 VS-mode（vscause=3） |
| DELEG-07 | hedeleg 委托 ecall-from-VU 到 VS | 设 medeleg[8]=1, hedeleg[8]=1，VU-mode 执行 ECALL | trap 进入 VS-mode（vscause=8） |
| DELEG-15 | guest-page-fault 不可委托到 VS | 验证 hedeleg bits 20/21/23 只读零 | guest-page-fault 始终 trap 到 HS-mode |
| DELEG-16 | virtual-instruction 不可委托到 VS | 验证 hedeleg bit 22 只读零 | virtual-instruction exception 始终 trap 到 HS-mode |

> [!IMPORTANT]
> 断点委托前提：DELEG-06 要求断点异常（cause=3）可委托到 VS-mode，即 medeleg[3] 必须可写。当 Sdtrig 采用重入选项 2（实现 tcontrol.mte/mpte）时，Sdtrig 规范将 medeleg[3] 硬连线为 0，断点委托场景不可构造；用例须按平台 config 的断点委托能力声明门控，未声明时 `TEST_SKIP`。

---

## 附录 A：规范点覆盖矩阵

下表标明"覆盖的规范点"章节中每条规范点被哪些测试用例覆盖。

| Norm ID | 覆盖的测试 ID |
|---------|---------------|
| `norm:H_cause` | VINST-01~20、VINST-25~44、VINST-49~52（cause=22 编码）、TENT-01、TENT-02（cause=10/8 编码） |
| `norm:H_cause_ecall` | TENT-01、TENT-02、PRIO-03~05 |
| `norm:H_cause_virtual_instruction` | VINST-01~20、VINST-25~44、VINST-49~52 |
| `norm:H_cause_virtual_instruction_high` | 条件规范点（XLEN=32 场景），RV64 平台不触发该分支；XLEN>32 一侧的对偶规则由 VINST-45~48 验证 |
| `norm:H_csrs_hs_not_vs` | VINST-07~10、VINST-25~32、VINST-49~52 |
| `norm:H_exception_priority` | PRIO-01、PRIO-02 |
| `norm:H_illegal_high_half` | VINST-45~48 |
| `norm:H_illegalinst_xstatus_fs_vs` | VINST-21、VINST-22 |
| `norm:H_trap_deleg` | TENT-01~14、DELEG-04~07 |
| `norm:H_trap_hs_csrwrites` | TENT-01~09、TENT-15、TENT-16 |
| `norm:H_trap_m_csrwrites` | TENT-12~14 |
| `norm:H_trap_vs_csrwrites` | TENT-10、TENT-11 |
| `norm:H_trap_xtinst` | TINST-01~10 |
| `norm:H_trap_xtinst_exception_lead-in` | TINST-02~04、TINST-07~10 |
| `norm:H_trap_xtinst_exception_list` | TINST-07、TINST-08 |
| `norm:H_trap_xtinst_guestpage` | TINST-05、TINST-06 |
| `norm:H_trap_xtinst_guestpage_rw` | TINST-06 |
| `norm:H_trap_xtinst_interrupt` | TINST-01 |
| `norm:H_trap_xtinst_val` | TINST-02、TINST-10 |
| `norm:H_virtinst_vs_sfence_sinval_satp_vtvm1` | VINST-18~20、VINST-37 |
| `norm:H_virtinst_vs_sret_vtsr1` | VINST-17 |
| `norm:H_virtinst_vu_nonhigh_supervisor_allowedhs_tvm0` | VINST-14、VINST-15 |
| `norm:H_virtinst_vu_sret_sfence` | VINST-12、VINST-13 |
| `norm:H_virtinst_vu_vs_hinst` | VINST-01~06、VINST-38~43 |
| `norm:H_virtinst_vu_vs_nonhigh_allowedhs_tvm0` | VINST-07~10、VINST-25~34、VINST-49~52 |
| `norm:H_virtinst_vu_wfi_tw0` | VINST-11 |
| `norm:H_virtinst_wfi_vtw1_tw0` | VINST-16 |
| `norm:H_virtinst_xtval` | VINST-23 |
| `norm:hedeleg_acc` | DELEG-15、DELEG-16 |
| `norm:hedeleg_op` | DELEG-04~07 |
| `norm:htval_trapval` | TENT-16 |
| `norm:mret_h` | TRET-01~05、TRET-15 |
| `norm:mstatus_gva_op` | MSTAT-05 |
| `norm:mstatus_modes` | MSTAT-06、MSTAT-14、VINST-24、VINST-44 |
| `norm:mstatus_mprv_hlsv` | MSTAT-13 |
| `norm:mstatus_mprv_hypervisor` | MSTAT-11、MSTAT-12 |
| `norm:mstatus_mpv_op` | MSTAT-01~04 |
| `norm:mstatus_tvm_hs` | MSTAT-07~10 |
| `norm:mtinst_sz_acc_op` | MTVAL-04 |
| `norm:mtinst_val` | MTVAL-04、MTVAL-05 |
| `norm:htinst_val` | MTVAL-07 |
| `norm:mtval2_sz_acc_op` | MTVAL-01 |
| `norm:mtval2_trapval` | MTVAL-02、MTVAL-03 |
| `norm:mtval2_trapval_vstrans` | MTVAL-06 |
| `norm:mtval2_val` | MTVAL-01 |
| `norm:sret_dt` | 未覆盖：条件规范点（仅实现 Ssdbltrp 时），本文档无 SRET 清除 vsstatus.SDT 的专项用例；SDT 字段读写行为由 CSR 子集 HENV-16/17 覆盖 |
| `norm:sret_h` | TRET-06~14、TRET-16~19 |
| `norm:sret_v0` | TRET-06~10、TRET-14、TRET-17 |
| `norm:sret_v1` | TRET-11~13、TRET-16 |

未被覆盖/不可测规范点说明：除上述标注外，本文档声明的规范点均有对应用例。`norm:H_cause_virtual_instruction_high` 为条件规范点（XLEN=32 场景），RV64 平台不触发该分支，由 XLEN>32 对偶规则用例（VINST-45~48）从反向验证；`norm:sret_dt` 为条件规范点（依赖 Ssdbltrp），本文档未设专项用例，SDT 相关字段行为见 CSR 子集；TINST-06 为条件用例（平台支持 Svadu 时跳过）。
