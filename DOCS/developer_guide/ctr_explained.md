# RISC-V CTR（Control Transfer Records）扩展详解：Smctr / Ssctr

> SPEC 依据：`SPEC/riscv-isa-manual/modules/priv/pages/smctr.adoc`
> （Control Transfer Records Extension, Version 1.0，已 Ratified）。
> 文中 `norm:xxx` 为该文件中的规范性条款标签。

## 1. 背景：CTR 要解决什么问题？

### 1.1 控制流历史的价值

程序的执行轨迹由一次次**控制流转移**（control flow transfer）构成：跳转指令
（含函数调用与返回）、taken 分支、陷阱（trap）与陷阱返回（trap return）。
记录这些转移的历史，对两类工作至关重要：

1. **性能剖析（profiling）**：Linux perf 等工具在采样时收集控制转移历史，
   AutoFDO 这类工具据此识别程序的热路径（hot path），反馈给编译器做优化。
2. **调试（debugging）**：崩溃或断点现场附近的控制流历史，能帮助还原
   "程序是怎么走到这里的"。

### 1.2 全量 trace 的开销问题

完整的控制流 trace（如 RISC-V E-trace）能提供非常深的转移历史，但数据量
巨大：内存带宽消耗、缓冲区管理、离线解码器都会带来显著的性能开销与复杂度。

### 1.3 CTR 的定位：寄存器里的有限历史

CTR 的思路是**只记录有限条数的最近转移历史，存放在芯片内部、可通过 CSR
访问的存储中**，从而大幅降低收集转移历史的开销与复杂度（SPEC 开篇原文）。
它不追求完整 trace，而是服务于"采样式"剖析与"现场式"调试。

类比业界成熟机制：CTR 相当于 Intel 的 **LBR**（Last Branch Record）或
ARM 的 **BRBE**（Branch Record Buffer Extension）——都是"最近 N 条控制
转移的硬件环形缓冲"。

---

## 2. 扩展组成与依赖

| 扩展 | 层级 | 内容 |
|------|------|------|
| **Smctr** | Machine | 全集：所有新增 CSR（含 `mctrctl`）、指令与跨特权级行为 |
| **Ssctr** | Supervisor | Smctr 的子集：去掉 M 级 CSR 与不打算暴露给 S 级的行为 |

- `norm:Smctr_scope` / `norm:Ssctr_transfer_steps`：Ssctr 与 Smctr 本质相同，
  仅排除 M 级部分。
- `norm:Smctr_Ssctr_depend`：**两者都依赖 S-mode 与 Sscsrind 扩展的实现**。
  依赖 S-mode 是因为大量 CTR 状态（`sctrdepth`/`sctrstatus`/entry 寄存器）
  只能通过 S 级 CSR 访问；依赖 Sscsrind 是因为 entry 寄存器走间接 CSR 通道
  （见 §3.3）。
- RV32 支持不完整：RV32 可以录制转移，但无法访问 `xctrctl` 的高 32 位
  （SPEC NOTE 认为 RV32 上 CTR 的投入产出比低）。

---

## 3. 核心机制

### 3.1 环形缓冲区与逻辑 entry

- CTR 是一个**环形（FIFO）缓冲区**，每条 entry 记录一次控制转移：
  源 PC、目标 PC，以及可选元数据（转移类型、耗费的周期数）。
- 深度由实现与软件配置共同决定（`norm:ctr_depth`）：`sctrdepth.DEPTH`
  是 **WARL** 字段，编码 000..100 分别对应 16/32/64/128/256 条，
  **支持哪些档位由实现决定**（`norm:sctrdepth_depth`）。
- **逻辑 entry 0 永远是最新（youngest）的记录**，entry 1 次新，依此类推
  （`norm:Smctr_CTR_CSR_interface`）。新记录写入逻辑 entry 0，旧记录依次
  下推；缓冲区满时最老的记录（entry depth-1）被丢弃（`norm:ctr_stack`）。
- 逻辑 entry X 对应的物理槽位 Y = (WRPTR - X - 1) % depth（SPEC NOTE）。
  深度之外的 entry（N..255）读作 0 且只读（`norm:sctrdepth_depth_op1`）。

### 3.2 录制的四个前提条件

只有 **qualified transfer** 才会被录制（`norm:ctr_behavior`）：

1. 当前特权级已使能录制（`norm:ctr_behavior_criteria0`）；
2. 转移类型未被抑制（`norm:ctr_behavior_criteri1`）；
3. `sctrstatus.FROZEN` 未置位（`norm:ctr_behavior_criteria2`）；
4. 转移完成/退休（retire）（`norm:ctr_behavior_criteria3`）。

被录制的转移会置 `ctrsource.V=1` 并更新所有已实现的记录字段
（`norm:ctr_validbit`）。SPEC 建议硬件录制不引入额外性能开销，
以保证剖析结果的代表性。

### 3.3 Entry 寄存器：间接 CSR 访问

CTR 缓冲区通过 **Sscsrind 定义的间接 CSR 机制**访问
（`norm:siselect_acc_op`）：`siselect` 取 **0x200..0x2FF** 时对应逻辑
entry 0..255，此时：

| 间接寄存器 | 内容 |
|-----------|------|
| `sireg` | `ctrsource`：源 PC（转移指令的 pc，或陷阱的 epc）+ V 位 |
| `sireg2` | `ctrtarget`：目标 PC + MISP 位（分支预测错误标记，可选） |
| `sireg3` | `ctrdata`：元数据（TYPE、CCV、CC） |
| `sireg4..6` | 只读 0 |

位域格式（MXLEN=64，SPEC wavedrom 图）：

- `ctrsource`：**bit0 = V（有效位）**，bits[63:1] = PC[63:1]。
  **PC 原位存储**，提取时掩掉 bit0 即可，不需要移位。
- `ctrtarget`：**bit0 = MISP**（未实现时只读 0），其余为 PC。
  not-taken 分支的 `ctrtarget` 记录分支后顺序下一条指令的 PC
  （`norm:ctrtarget_pc_next_br`）。
- `ctrdata`：bits[3:0] = TYPE，bit15 = CCV，bits[31:16] = CC，其余 WPRI。
- V=1 表示该 entry 的 `ctrsource`/`ctrtarget`/`ctrdata` 均有效
  （`norm:ctrsource_ctrtarget_ctrdata_Vbit`）。
- 虚拟化下 `vsiselect`/`vsireg*` 访问**同一套物理 entry 状态**，
  没有独立的 VS entry 寄存器（`norm:vsiselect_op`）。

### 3.4 控制与状态 CSR

| CSR | 地址 | 权限 | 作用 |
|-----|------|------|------|
| `mctrctl` | 0x34E | MRW | 全功能控制：模式使能 + 过滤 + 冻结策略 |
| `sctrctl` | 0x14E | SRW | `mctrctl` 的 S 级视图；**bit2(M)、bit9(MTE) 只读 0**（`norm:Ssctr_sctrctl_acc`） |
| `vsctrctl` | 0x24E | HRW | V=1 时代替 `sctrctl`（`norm:Ssctr_vsctrctl_sz_acc_op`） |
| `sctrstatus` | 0x14F | SRW | WRPTR[7:0] + FROZEN(bit31)，硬件随录制更新 |
| `sctrdepth` | 0x15F | SRW | DEPTH[2:0]，WARL；VS/VU 访问恒触发 virtual-instruction |

`xctrctl` 字段分组：

- **模式使能**：U(bit0)、S(bit1)、M(bit2，仅 `mctrctl`)——选择在哪些
  特权级录制（`norm:mctrctl_mode_op`）。
- **RASEMU**(bit7)：RAS 仿真模式（§8）。
- **外部陷阱选通**：STE(bit8)、MTE(bit9，仅 `mctrctl`)（§5.2）。
- **冻结策略**：BPFRZ(bit11)、LCOFIFRZ(bit12)（§6）。
- **转移类型过滤**：bits[47:33] 的 EXCINH/INTRINH/TRETINH/NTBREN/
  TKBRINH/INDCALLINH/DIRCALLINH/INDJMPINH/DIRJMPINH/CORSWAPINH/
  RETINH/INDLJMPINH/DIRLJMPINH（§4；SPEC 正文记作 [47:32]，
  按位域图 bit32 为 WPRI，EXCINH 实为 bit33）。
- **Custom[63:60]**：自定义扩展位，0 必须对应标准行为
  （`norm:mctrctl_custom_op`、`norm:ctr_custom_bits`）。

实现约束（`norm:mctrctl_impl`）：**除 M/S/U/BPFRZ 外所有字段均可选**；
未实现字段只读 0；**若实现 Sscofpmf，则 LCOFIFRZ 必须可写**。

`sctrstatus` 要点：

- WRPTR 是 WARL：指向下一个待写物理槽，录制后递增，按实际深度回绕；
  超出深度所需的高位只读 0（`norm:sctrstatus_wrptr`）。
- FROZEN=1 抑制录制（`norm:sctrstatus_frozen_op`），可由硬件或软件置位。
- CTR **active** 的定义：当前特权级使能录制且未冻结（`norm:sctrstatus`）。

### 3.5 SCTRCLR 指令

编码 `0x10400073`（SYSTEM opcode，func12=0x104），执行：

- 清零**所有 DEPTH 档位**下的全部 entry 寄存器（`norm:sctrclr_op1`）；
- 清零 CTR 周期计数器与 CCV（`norm:sctrclr_op2`）。

关键语义（`norm:sctrclr_acc`）：SCTRCLR 之后、**下一个 qualified
transfer 之前**读取 entry 寄存器返回 0；其后第一条记录的 CCV=0。
这意味着"清后读 0"的验证窗口内不能有任何被录制的转移——包括读取
代码自身的调用/返回（若录制使能）。

异常行为（`norm:sctrclr_exceptions`）：U-mode 执行触发
illegal-instruction，VU-mode 触发 virtual-instruction（stateen 限制
另有规则，见 §10.2）。

---

## 4. 转移类型与过滤

### 4.1 TYPE 编码

`ctrdata.TYPE` 复用 **RISC-V Efficient Trace（E-trace）v2.0** 的 itype
编码（SPEC NOTE 明确说明）：

| 编码 | 类型 | 编码 | 类型 |
|------|------|------|------|
| 1 | Exception（异常） | 9 | Direct call（直接调用） |
| 2 | Interrupt（中断） | 10 | Indirect jump（无链接间接跳转） |
| 3 | Trap return（陷阱返回） | 11 | Direct jump（无链接直接跳转） |
| 4 | Not-taken branch | 12 | Co-routine swap（协程交换） |
| 5 | Taken branch | 13 | Function return（函数返回） |
| 8 | Indirect call（间接调用） | 14/15 | 其他带链接间接/直接跳转 |

（0 不使用，6/7 保留；`norm:ctr_ttype1..15`。）

### 4.2 跳转指令的类型判定

类型 8..15 按 **rd/rs1 是否为链接寄存器（x1=ra、x5=t0）** 区分
（`norm:ctr_various_jump_enc`），例如：

- `jalr x1, rs`（rs≠x5）→ 间接调用；`jal x1`/`c.jal`/`cm.jalt` → 直接调用；
- `jalr rd, rs`（rs 为 x1/x5 且 rd 不是链接寄存器）→ 函数返回，
  `c.jr ra`、`cm.popret(z)` 同属此类；
- `jalr x1, x5` / `jalr x5, x1` / `c.jalr x5` → 协程交换；
- `jal x0`/`c.j`/`cm.jt` → 无链接直接跳转。

注意判定纯看寄存器编码：`jalr x1, t0(x5)` 这类"看起来像调用"的序列
实际是协程交换。压缩指令（Zca）与 Zcmp/Zcmt 的表跳转/弹出返回指令
都被纳入分类。

### 4.3 过滤位

默认（过滤位全 0 或未实现）录制使能模式内的**所有**控制转移
（`norm:ctr_ttf_default`）。各 INH 位按类型"选择退出"；唯一例外是
**NTBREN 极性相反**——not-taken 分支默认不录，需要"选择加入"
（SPEC NOTE）。所有过滤位均可选。

---

## 5. 特权级转移的录制规则

### 5.1 陷阱与陷阱返回矩阵

跨特权级转移按**源/目标模式是否使能**决定录制行为
（`norm:ctr_trap_enabled` 等，SPEC "Trap and Trap Return Recording" 表）：

| 转移 | 源使能→目标使能 | 源使能→目标禁用 | 源禁用→目标使能 | 源禁用→目标禁用 |
|------|----------------|----------------|----------------|----------------|
| Trap | 正常录制（`norm:ctr_trap_ee`） | **外部陷阱**，默认不录（`norm:ctr_trap_ed`） | 部分录制，`ctrsource.PC=0`（`norm:ctr_trap_de`） | 不录（`norm:ctr_trap_dd`） |
| Trap return | 正常录制（`norm:ctr_trapret_ee`） | 部分录制，`ctrtarget.PC=0`（`norm:ctr_trapret_ed`） | 不录（`norm:ctr_trapret_de`） | 不录（`norm:ctr_trapret_dd`） |

设计意图：不泄露未使能模式的 PC。SPEC NOTE 特别提醒：高特权级软件
替低特权级配置 CTR 时，**陷阱返回前应清掉自己的使能位**（如 `sctrctl.S`），
否则 trap return 会被录制，泄露高特权级源 PC。

**Debug Mode 永远不录制**，进出 Debug Mode 的转移也不录
（`norm:debug_recording_inhibited`）。

### 5.2 外部陷阱（External Traps）

外部陷阱 = 从使能模式陷入未使能模式（如 U→S 且 S=0）。默认不录，
目标模式可**主动选通**（`norm:exttrap_def`）：

- `mctrctl.MTE`：允许录制陷入 M-mode 的外部陷阱；
- `sctrctl.STE`：允许录制陷入 S-mode 的外部陷阱；
- `vsctrctl.STE`：允许录制陷入 VS-mode 的外部陷阱。

**中间模式也要选通**（`norm:exttrap_requirements`）：如 U→M 需要
`mctrctl.MTE` 与 `sctrctl.STE` 同时置位；VU→M 需要 MTE+STE+vsSTE 三者。
这简化了软件管理——S-mode 切换上下文时只需翻转自己的 STE。

外部陷阱记录的特征：**`ctrtarget.PC=0`**（`norm:exttrap_ctrtarget0`），
这是区分外部陷阱记录与普通转移的签名。外部陷阱录制**不受
EXCINH/INTRINH 影响**（SPEC NOTE）；不存在"外部陷阱返回"的录制机制。
若实现外部陷阱录制，MTE/STE 必须实现（有 H 时 vsSTE 也必须，
`norm:exttrap_implreq`）。

### 5.3 虚拟化模式转移

VS/VU ↔ M/HS 的转移会**切换生效的控制寄存器**，判定混合使用两套配置
（SPEC "Virtualization Mode Transitions"）：

- 源/目标使能：`mctrctl.M`、`sctrctl.S`、`vsctrctl.{S,U}`；
- 外部陷阱选通：MTE/STE/vsSTE；冻结策略：`sctrctl` 的 LCOFIFRZ/BPFRZ；
- **其余过滤字段一律取 `vsctrctl` 的值**。

例：VU→HS 异常，vsctrctl.U=1 且 sctrctl.S=1 时是否录制取决于
**vsctrctl** 的过滤位，而非 sctrctl。

---

## 6. 冻结（Freeze）

`sctrstatus.FROZEN=1` 抑制录制，可由软件置位，也可由硬件在两类事件时
自动置位：

1. **LCOFI 冻结**（`norm:sctrstatus_frozen_set`）：`LCOFIFRZ=1` 时，
   HPM 计数器溢出产生的本地计数溢出中断（LCOFI）陷入 M/S-mode 时硬件
   置 FROZEN，**LCOFI 陷阱本身不被录制**。目的：保住通往采样点
   （`xepc`）的执行路径，不让 ISR 冲掉历史。ISR 若想继续录制，须在
   `xRET` 前清 FROZEN。注意：仅"直接导致陷阱的溢出"才冻结；中断被屏蔽
   期间软件自行识别并清除 LCOFIP 的场景不冻结。
2. **断点冻结**（`norm:ctr_freeze_bp`）：`BPFRZ=1` 时，陷入 M/S-mode 的
   断点异常（cause=3，**无论来源是 ebreak/c.ebreak 还是 Sdtrig 触发器**）
   置 FROZEN，断点异常本身不录。进入 Debug Mode 不算断点异常。

有 H 扩展时，陷入 VS-mode 的 LCOFI/断点按 **vsctrctl** 的对应位决定冻结
（含 hypervisor 注入的虚拟 LCOFI，`norm:ctr_freeze_vs`）。guest 走 SBI SSE
时 LCOFI 先陷 HS，HS  handler 需在调用 VS 处理函数前**软件模拟冻结**
（SPEC NOTE）。

---

## 7. 周期计数（Cycle Counting）

`ctrdata` 可选携带**距上一条记录经过的 CPU 周期数**（CC 字段），
用于量化热路径上各段的耗时：

- 内部计数器 CtrCycleCounter 与 `mcycle` 同速率递增，**只计 CTR active
  的周期**（`norm:ctr_ccounter_inc`）。
- CC 采用浮点式压缩：12 位尾数 CCM（CC[11:0]）+ 4 位指数 CCE（CC[15:12]）。
  软件还原：`CCE==0 → CCM；否则 (2^12 + CCM) << (CCE-1)`。
  大数值粒度变粗（平均少计 `(2^(CCE-1)-1)/2`，软件可补偿），换取每 entry
  27 位→16 位的面积节省（SPEC NOTE）。
- **写 `xctrctl` 或执行 SCTRCLR 会复位计数器**（`norm:ctr_ccounter_reset`），
  防止跨上下文累计；复位后第一条记录 CCV=0。
- CCV=1 时 CC 才有效（`norm:ctr_ccounter_ccv`）；CC 全 1 时饱和
  （`norm:ctr_ccounter_sat`）。
- 实现 CC 必须实现 CCV 与全部 CCM 位，CCE 可实现 0..4 位
  （`norm:ctr_ccounter_impl`）；支持类型过滤的实现建议至少 3 位 CCE，
  以便只录 call/return 时也能覆盖大多数函数的完整时延。

---

## 8. RAS 仿真模式（RASEMU）

`xctrctl.RASEMU=1`（可选）把缓冲区改造成**返回地址栈的仿真**
（`norm:ctrctl_rasemu_op`）：

- 直接/间接调用照常录制；
- **函数返回弹出最近的调用**：WRPTR 减 1 并将该槽 `ctrsource.V=0`，
  逻辑 entry 整体反向移动；
- 协程交换同时涉及返回与调用：覆写逻辑 entry 0，WRPTR 不动；
- 其他转移类型一律抑制；**类型过滤位与 xTE 位被忽略**。

用途（SPEC NOTE）：剖析工具常需要每个采样点的调用栈，而软件栈回溯
复杂、慢、且常依赖 `-fno-omit-frame-pointer` 重编译。RASEMU 让硬件
直接为**未修改的代码**保存调用栈。WRPTR 暴露还便于模拟器合成 entry、
支持 Linux perf 的 stack stitching。

局限（SPEC NOTE）：调用深度超过 CTR 深度、使能点不在 main() 之前、
中途清过缓冲区 → 只能得到部分栈；setjmp/longjmp、C++ 异常、用户栈切换
等 call/return 不对称场景会留下陈旧调用项、污染 CTR 栈。
RASEMU 下 CC 语义也变复杂（被弹出 entry 的 CC 要累加回计数器），
实现可简单地对受影响调用记 CCV=0。

---

## 9. 什么时候会用到 CTR？

| 场景 | 用法 | 关键特性 |
|------|------|----------|
| **采样式性能剖析** | perf 在 PMI/LCOFI 采样时读取 CTR，得到采样点前的转移序列 | 低开销、LCOFIFRZ 保现场 |
| **AutoFDO / 热路径优化** | 用转移历史还原热路径，反馈编译器 | TYPE 区分调用/跳转/分支 |
| **调用栈采样** | RASEMU=1，无需帧指针即可拿到调用栈 | RAS 仿真、stack stitching |
| **断点调试现场还原** | BPFRZ=1，断点命中即冻结，读缓冲区看"怎么走到这里的" | 断点冻结 |
| **崩溃/异常分析** | EXCINH=0 保留异常记录，TYPE=1/2 + epc 定位 | 陷阱录制矩阵 |
| **虚拟机内剖析** | guest 直接管 vsctrctl，hypervisor 懒保存/恢复 | H 扩展交互、stateen |
| **固件/M-mode 调试** | Smctr 的 mctrctl.M 录制 M-mode 自身 | M 级全集 |

典型工作流（OS 视角）：boot 时写 `sctrdepth` 选最大支持深度（SPEC NOTE
建议只在 boot 访问，频繁访问在虚拟化下会因 VS 陷阱而掉性能）→ 上下文
切换时按进程配置 `sctrctl`（U=1 录用户态，S=0 避免内核噪声）→ 采样中断
里冻结并读 entry → 恢复前清 FROZEN。

---

## 10. 与其他扩展的紧密交互

### 10.1 交互总览

| 扩展 | 关系 | 交互点 |
|------|------|--------|
| **Sscsrind / Smcsrind** | **硬依赖** | entry 寄存器经 `siselect`/`sireg*` 间接访问（0x200..0x2FF） |
| **Smstateen / Ssstateen** | 访问控制 | `mstateen0.CTR`(bit54)/`hstateen0.CTR` 门控低特权级访问；懒保存/恢复 |
| **Sscofpmf** | 采样联动 | LCOFI → LCOFIFRZ 自动冻结；实现 Sscofpmf 则 LCOFIFRZ 必须可写 |
| **Sdtrig** | 调试联动 | 触发器产生的断点异常（cause=3）同样触发 BPFRZ 冻结 |
| **Sdext** | 调试隔离 | Debug Mode 内录制恒被抑制，进出 Debug Mode 不录 |
| **H（Hypervisor）** | 虚拟化 | `vsctrctl` 独立配置、entry 状态共享、VS 访问陷阱、VM 迁移深度约束 |
| **Zca / Zcmp / Zcmt** | 类型分类 | `c.jalr`/`c.jr`/`cm.jalt`/`cm.jt`/`cm.popret(z)` 纳入 TYPE 判定 |
| **E-trace（non-ISA）** | 编码复用 | TYPE 编码直接沿用 E-trace v2.0 itype 定义 |
| **AIA / SBI SSE** | 间接联动 | LCOFI 递送路径；guest SSE 场景 HS 需软件模拟冻结 |

### 10.2 Sscsrind：唯一的访问通道

CTR 没有为 256 条 entry 直接分配 CSR 地址，而是复用 Sscsrind 的
`xiselect`/`xireg*` 间接机制（`norm:Smctr_Ssctr_depend`、
`norm:siselect_acc_op`）。这带来两点连锁影响：

- 访问 CTR entry 的前提是 Sscsrind 可用；`mstateen0`/`hstateen0` 的
  **CSRIND 位（bit60）**也能限制 `sireg*`/`siselect` 访问（SPEC NOTE
  指向 indirect-csr 章节），与 CTR 位形成双重门控。
- Smcsrind（M 级间接访问）存在时，M-mode 可经 `miselect`/`mireg*`
  走同一套 entry 状态。

### 10.3 Smstateen/Ssstateen：访问控制与懒保存

`mstateen0.CTR`（bit54）控制 M 以下特权级对 CTR 状态的访问
（`norm:mstateen_ctr1` / `norm:mstateen_ctr0`）：

- CTR=0 时，低特权级访问 `sctrctl`/`vsctrctl`/`sctrdepth`/`sctrstatus`、
  `siselect` 落在 0x200..0x2FF 的 `sireg*`（及 vs 对应物）、执行 SCTRCLR，
  都触发 **illegal-instruction**；
- 但**隐式录制不受影响**：低特权级的 qualified transfer 仍会更新 entry
  与 `sctrstatus`（`norm:mstateen_ctr0_qualified_transfer`）——stateen
  管的是"软件可见访问"，不是录制本身。

有 H 时，`mstateen0.CTR=1` 且 `hstateen0.CTR=0` → V=1 的访问触发
**virtual-instruction**（`norm:hstateen_ctr` / `norm:hstateen_vs`）；
`mstateen0.CTR=0` 时 `hstateen0.CTR` 只读 0。同样，V=1 的隐式录制继续
（`norm:hstateen0_CTR0-V1_op`）。`sctrdepth` 特殊：VS/VU 访问**无论
hstateen 如何都触发 virtual-instruction**（`norm:sctrdepth_mode`）。

设计动机（SPEC NOTE）：CTR 状态量大，hypervisor 希望**懒保存/恢复**——
用 stateen 陷阱捕获 guest 首次访问 CTR，此后才委托 CTR 并在上下文切换
时保存恢复 guest CTR 状态；没有 Smstateen 就只能每次切换都无条件保存。

### 10.4 Sscofpmf：采样冻结的触发源

Sscofpmf 定义 HPM 计数器溢出 → `mip/sip.LCOFIP` → LCOFI 陷阱。
CTR 的 LCOFIFRZ 正是挂在这条链上：溢出陷阱发生时冻结缓冲区，
把"导致溢样的那段执行路径"原样留给 ISR 读取。这是 perf 类工具
"PMI 采样 + LBR"范式在 RISC-V 上的对应物。反向约束：实现 Sscofpmf
就必须让 LCOFIFRZ 可写（`norm:mctrctl_impl`）。

### 10.5 Sdtrig / Sdext：调试边界

- **Sdtrig**：触发器命中产生的断点异常与 ebreak 一样是 cause=3，
  BPFRZ 对其一视同仁（SPEC NOTE 明确"regardless of source"）。
  调试器用触发器断点时同样能冻结 CTR 现场。
- **Sdext**：Debug Mode 是录制的绝对禁区（`norm:debug_recording_inhibited`），
  保证调试行为本身不污染被调试程序的历史；进入 Debug Mode 即使实现为
  异常也不触发 BPFRZ 冻结。

### 10.6 H 扩展：guest 自管与迁移约束

- `vsctrctl` 是**唯一有 VS 版本的 CTR CSR**（status/depth/entry 都共享）：
  guest 可直接改配置而不陷入 HS，且 V=0 时 guest 配置不影响 CTR 行为
  （SPEC NOTE）。
- entry 与 `sctrstatus` 全局共享 → hypervisor 切换 guest 时必须
  保存/恢复（配合 stateen 懒处理）。
- `sctrdepth` 的 VS 访问恒陷阱，使 hypervisor 能**强制 guest 使用平台
  规范要求的深度档位**，保证 VM 可迁移到任何合规平台（SPEC NOTE）。
- 外部陷阱选通在虚拟化转移下需要逐级 STE/MTE 配合（§5.2 表）。

### 10.7 与 CFI、Zpm 的关系（正交对照）

CTR 与 Zicfilp/Zicfiss（CFI）、Zpm（指针掩码）都作用于控制流/地址，
但职责正交：**CFI 是"阻止非法转移"，CTR 是"记录已发生的转移"，
Zpm 是"变换地址高位"**。CTR 的 TYPE 分类依赖链接寄存器约定，与 CFI 的
landing pad/shadow stack 机制互不干扰，同一平台可并存。

---

## 11. 软件使用要点与常见陷阱

1. **`sctrstatus` 读-改-写危害**（SPEC NOTE）：CTR active 期间多指令
   RMW 可能丢失读与写之间硬件的更新（新录制或自动冻结）。建议先让 CTR
   inactive（FROZEN=1 或当前模式未使能）再 RMW。恢复 CTR 状态时
   **先写 `sctrstatus` 再恢复 entry**，否则逻辑→物理映射错位。
2. **置 FROZEN 用位设置而非整寄存器写**：`csrw sctrstatus, (1<<31)`
   会连带把 WRPTR 写 0，逻辑 entry 窗口整体平移到陈旧物理槽，读出
   "空缓冲区"假象。应使用 `csrs` 或读-改-写保留 WRPTR。
3. **DEPTH 是 WARL**：写入的档位不一定被支持，一切窗口/回绕计算必须
   用**写后读回的实际深度**。浅深度（如 16）下，重框架路径的激励转移
   很容易超过深度，被测记录在观测冻结前就被驱逐——观测冻结必须紧随
   被测转移。
4. **WRPTR delta 是模深度的净增量**：缓冲区全有效时 delta<depth
   **不能排除回绕**（总转移数 = depth×k + delta）。判断"是否录制"
   优先按 entry 签名（TYPE、ctrtarget.PC=0 等）而非全局 delta。
5. **SCTRCLR 后读 0 的前提**：读取必须先于下一个 qualified transfer；
   验证窗口内要关闭所有相关特权级的录制（M+S|U）或先置 FROZEN，
   否则扫描代码自身的调用/返回会被合法录制。
6. **PC 提取**：`ctrsource`/`ctrtarget` 的 PC 原位存储，掩 bit0 即可，
   不要右移。
7. **防泄露**：替低特权级配置 CTR 的高特权级软件，trap return 前清掉
   自己的使能位（§5.1）。

---

## 12. CSR / 编码速查表

| 项目 | 值 |
|------|-----|
| `mctrctl` / `sctrctl` / `vsctrctl` | 0x34E / 0x14E / 0x24E |
| `sctrstatus` / `sctrdepth` | 0x14F / 0x15F |
| SCTRCLR 指令编码 | 0x10400073 |
| entry 间接访问窗口 | `siselect` = 0x200 + 逻辑 entry 号（0..255） |
| `sireg`/`sireg2`/`sireg3` | ctrsource / ctrtarget / ctrdata（sireg4..6 只读 0） |
| V / MISP 位 | bit0（PC 原位存储，掩 bit0 提取） |
| TYPE | ctrdata[3:0]：1=异常 2=中断 3=陷阱返回 4=not-taken 5=taken 8=间接调用 9=直接调用 10=间接跳转 11=直接跳转 12=协程交换 13=返回 14/15=其他带链接跳转 |
| CCV / CC | ctrdata[15] / ctrdata[31:16]（CCE=CC[15:12]，CCM=CC[11:0]） |
| DEPTH 编码 | 0..4 → 16/32/64/128/256（WARL，支持档位实现自定） |
| `mstateen0.CTR` / `hstateen0.CTR` | bit54 |
| 模式使能 / RASEMU / STE / MTE | xctrctl bit0/1/2 / bit7 / bit8 / bit9 |
| BPFRZ / LCOFIFRZ | xctrctl bit11 / bit12 |
| 类型过滤位 | xctrctl[47:33]（NTBREN 为加入型，其余为抑制型） |

---

## 13. 本仓库相关测试套件索引

| 套件 | 覆盖 |
|------|------|
| `Ssctr/` | Ssctr 全集：entry/录制/过滤/冻结/RAS/陷阱转移/外部陷阱/stateen/depth/自定义位（方案 `DOCS/testplan/Ssctr_test_plan.md`） |
| `Smctr/` | Smctr M 级行为：mctrctl.M/MTE、Debug Mode 交互等（方案 `DOCS/testplan/Smctr_test_plan.md`） |
| `Hypervisor_Ssctr/`、`Hypervisor_Smctr/` | H × CTR 交叉：vsctrctl、hstateen0.CTR、虚拟化转移与外部陷阱（方案 `DOCS/testplan/Hypervisor_Sm_test_plan.md` 等） |
| `Sscsrind/`、`Smcsrind/` | 间接 CSR 通道本身（CTR entry 访问的承载机制） |

公共定义权威源：`common/sm_defs.h`（CSR 地址、CTRCTL_* 字段、
CTRDATA_TYPE_* 编码、CTRSOURCE_V_BIT）。
