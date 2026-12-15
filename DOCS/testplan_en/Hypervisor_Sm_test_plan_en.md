**[中文](../testplan/Hypervisor_Sm_test_plan.md) | English**

# Hypervisor × Sm* Extensions Cross Test Plan

> This document describes the test plan for cross-scenarios between the Hypervisor (H) extension and other Sm* (Machine-level) extension families.

---

## SPEC Sections Covered by This Document

This plan is based on the following official RISC-V specifications (local paths):

- `SPEC/riscv-isa-manual/src/priv/hypervisor.adoc` — Hypervisor (H) extension: hstateen/hcounteren control over VS/VU-mode, virtual-instruction mechanism
- `SPEC/riscv-isa-manual/src/priv/smstateen.adoc` — Smstateen: mstateen access control over hstateen and Hypervisor CSRs
- `SPEC/riscv-isa-manual/src/priv/smcsrind.adoc` — Smcsrind: mstateen0.CSRIND access control over vsiselect/vsireg*
- `SPEC/riscv-isa-manual/src/priv/smctr.adoc` — Smctr: mstateen0.CTR/hstateen0.CTR, MTE external trap recording
- `SPEC/riscv-isa-manual/src/priv/smcntrpmf.adoc` — Smcntrpmf: VSINH/VUINH counting inhibition of mcyclecfg/minstretcfg
- `SPEC/riscv-isa-manual/src/priv/smcdeleg.adoc` — Smcdeleg: when Smstateen and Smcdeleg/Ssccfg are both implemented, access control of `vsiselect`/`vsireg*` by `mstateen0` bit 60
- `SPEC/riscv-isa-manual/src/priv/machine.adoc` — PMP (Physical Memory Protection): interaction of PMP with paging (pmp-vmem), PMP constraints on implicit page-table accesses, synchronization requirements after PMP modifications
- `SPEC/riscv-smmtt/chapter3.adoc` — Smsd (Supervisor Domains): Extension to Behavior of Memory-Management Fences, the SDID augmentation semantics for ASID/VMID
- `SPEC/riscv-smmtt/chapter4.adoc` — Smmpt (Machine-mode Memory Protection Table): MPT checking isomorphic to VS-stage/G-stage translation, permission determination for the implicit accesses that support two-stage translation, and MXR/HLVX not overriding MPTE permissions

Official repositories:

- https://github.com/riscv/riscv-isa-manual (files at the above paths within the repository)
- https://github.com/riscv/riscv-smmtt (Supervisor Domain Access Protection; local `SPEC/riscv-smmtt`, v0.9.0)

---

## Scope

### Covered Extension Intersections

- **Hypervisor × Smcsrind**: `mstateen0[60]` (CSRIND) control over S-mode (HS-mode) access to `vsiselect`/`vsireg*`; verification that M-mode access is not controlled by state-enable; including the same-source norm from the Smcdeleg perspective (official label `norm:sscsrind_csrs_access_control`, migrated in from `Smcdeleg_test_plan.md`)
- **Hypervisor × Smctr**: `hstateen0.CTR` control over VS-mode CTR state access; `mstateen0.CTR=0` blocking of `vsctrctl`/`vsireg*` and VS-mode CTR access (including the V=1 branch and continued implicit updates); MTE external trap recording behavior from VS/VU-mode to M-mode
- **Hypervisor × Smcntrpmf**: inhibition of VS/VU-mode cycle/instret counting by the VSINH/VUINH bits of `mcyclecfg`/`minstretcfg`; VSINH/VUINH read-only zero when the H extension is not implemented; orthogonality between `hcounteren` and counting inhibition
- **Hypervisor × Smstateen**: `mstateen0` control over hstateen CSR access; mstateen0 zero bit propagation to hstateen; blocking of Hypervisor CSRs by the function bits (SE0/ENVCFG/CSRIND/IMSIC/CONTEXT/P1P13); VS/VU-mode virtual-instruction
- **Hypervisor × PMP**: the final SPA after two-stage translation is still constrained by machine-level PMP (`norm:H_pmp`); PMP constraints on implicit page-table walks (`norm:pmp_with_paging`); synchronization of PMP modifications with G-stage/VS-stage translation caches (HFENCE.GVMA); PMP being the only protection mechanism when hgatp=Bare; HLVX cannot bypass PMP; htval/GVA/SPV reporting semantics on PMP violation traps
- **Hypervisor × Smsd**: `mmpt.SDID` augmentation of the ASID/VMID operands of `HFENCE.VVMA`/`HFENCE.GVMA` (and the Svinval variants `HINVAL.VVMA`/`HINVAL.GVMA`) — effective VS-level ASID = SDID + VS ASID and effective VMID = SDID + VMID, so translation caches of different supervisor domains sharing the same ASID/VMID values do not invalidate each other; including the paired "switching SDID needs no fence to stop reusing the old domain's cache" and "a fence under the same SDID must invalidate" directions
- **Hypervisor × Smmpt**: MPT permission checking isomorphic to VS-stage/G-stage translation (`norm:mpt_same_as_stage_trans`); the implicit accesses supporting two-stage translation are checked as an implicit load/store while the exception is reported for the **original access type** (`norm:mpt_implicit_stage_walk`); neither `vsstatus.MXR` nor `HLVX` may override MPTE permissions (`norm:mpt_mxr_hlvx_no_override`); an MPT violation yields an access fault, not a guest page fault

### Out of Scope for This Document

- Hypervisor basic functionality already covered by `Hypervisor_CSR_test_plan.md`, `Hypervisor_Interrupts_test_plan.md`, `Hypervisor_Exceptions_test_plan.md`, `Hypervisor_2_stage_test_plan.md`, `Hypervisor_gstage_test_plan.md`
- Behavior of each extension in non-Hypervisor scenarios (covered by their respective standalone test plans)
- Cross tests between the Hypervisor and Ss\*/Sv\*/Z\* extensions (covered by `Hypervisor_Ss_test_plan.md`, `Hypervisor_Sv_test_plan.md`, `Hypervisor_Zi_test_plan.md` respectively)
- Basic functionality and WARL behavior of Smcsrind M-mode CSRs (miselect/mireg\*) — covered by `Smcsrind_test_plan.md`
- `mstateen0[60]` control over S-mode access to siselect/sireg\* (non-H-extension CSRs) — covered by `Smcsrind_test_plan.md` Group 4
- Basic functionality of PMP/Smepmp/Spmp in non-Hypervisor scenarios — covered by `pmp_test_plan.md`, `Smepmp_test_plan.md`, `spmp_test_plan.md` respectively
- The basic scenario of PMP fallback under dual Bare (GBARE-04) and the basic scenario of the SPA after two-stage translation being rejected by PMP (TS-PMP-01) — already covered by `Hypervisor_gstage_test_plan.md` and `Hypervisor_2_stage_test_plan.md`; Group 5 of this plan only supplements the incremental intersection points not covered by them
- The `mmpt`/`msdcfg` CSR fields and their WARL behavior, SDID/SDIDLEN, MODE encodings, the `MFENCE.PA`/`MINVAL.PA` instructions themselves, and the non-H `SFENCE.VMA` SDID augmentation — covered by `smmtt_smsd_test_plan.md`
- MPT walk flow, MPTE format and validity, XWR permission encodings, page sizes and NAPOT large pages, and the interaction with PMP — covered by `smmtt_smmpt_test_plan.md`
- Smsdia (supervisor domain interrupt assignment) and Smsdqosid/CBQRI in H scenarios — covered by `smmtt_smsdia_test_plan.md` and `cbqri_test_plan.md` respectively; no case is created here
- **Migration note**: FENCE-03/04/07/08 of `smmtt_smsd_test_plan.md` and XACT-02/05/06 of `smmtt_smmpt_test_plan.md` are skipped there as "requiring two-stage translation, owned by the Hypervisor suite"; their normative content is formally taken over by Group 6/Group 7 of this document. Until the `Hypervisor_Smsd`/`Hypervisor_Smmpt` suites exist, those specification points are in a "plan established, implementation pending" state and must not be reported as covered

---

## Covered Specification Points

The following table lists the specification points covered by this plan. Entries with the `norm:` prefix are official SPEC labels; entries without the prefix are specification points decomposed from the SPEC text. Other norm points directly cited in the Spec Reference of each Group (mstateen/hstateen function bits, CTR, external trap recording, etc.) are also within the coverage of this plan and are uniformly listed in the coverage matrix of Appendix A at the end of this document.

| Norm ID | Source | Description |
|---------|--------|-------------|
| `norm:hstateen_sstateen_zero_initialization` | `smstateen.adoc` | After M-mode software modifies any mstateen CSR, it is responsible for initializing the corresponding hstateen and sstateen CSRs to zero. |
| `norm:unimplemented_mode_bits` | `smcntrpmf.adoc` | For each bit in 61:58, if the associated privilege mode is not implemented, the bit is read-only zero. |
| `norm:counter_inhibited_behavior` | `smcntrpmf.adoc` | The fundamental behavior of cycle and instret is modified in that counting does not occur while executing in an inhibited privilege mode. |
| `hcounteren_vs_vu_control` | `hypervisor.adoc` | The `hcounteren` CSR controls availability of performance monitoring counters to VS-mode and VU-mode. |
| `norm:sscsrind_csrs_access_control` | `smcsrind.adoc` | If extension Smstateen is implemented, setting bit 60 of CSR `mstateen0` to zero prevents access to registers `siselect`, `sireg*`, `vsiselect`, and `vsireg*` from privileged modes less privileged than M-mode. |
| `norm:H_pmp` | `hypervisor.adoc` | Machine-level physical memory protection applies to supervisor physical addresses and is in effect regardless of virtualization mode. |
| `norm:pmp_with_paging` | `machine.adoc` | When paging is enabled, instructions that access virtual memory may result in multiple physical-memory accesses, including implicit references to the page tables. The PMP checks apply to all of these accesses. The effective privilege mode for implicit page-table accesses is S. |
| `norm:pmp_sfence_required` | `machine.adoc` | When the PMP settings are modified, M-mode software must synchronize the PMP settings with the virtual memory system and any PMP or address-translation caches (SFENCE.VMA with rs1=x0 and rs2=x0 after writing PMP CSRs). |
| `hyp_hfence_gvma_pmp_sync` | `hypervisor.adoc` | Executing an HFENCE.GVMA instruction with rs1=x0 and rs2=x0 suffices to flush all G-stage or VS-stage address-translation cache entries that have cached PMP settings corresponding to the final translated supervisor physical address. An HFENCE.VVMA instruction is not required. |
| `norm:hgatp_mode_bare` | `hypervisor.adoc` | When MODE=Bare, guest physical addresses are equal to supervisor physical addresses, and there is no further memory protection for a guest virtual machine beyond the physical memory protection scheme described in PMP. |
| `hlvx_pmp_override` | `hypervisor.adoc` | HLVX cannot override machine-level physical memory protection (PMP), so attempting to read memory that PMP designates as execute-only still results in an access-fault exception. |
| `norm:hlsv_priv` | `hypervisor.adoc` | Each HLV/HLVX/HSV instruction performs an explicit memory access with an effective privilege mode of VS or VU: VU when hstatus.SPVP=0, VS when hstatus.SPVP=1. |
| `norm:hstatus_spv_op` | `hypervisor.adoc` | The SPV bit is written by the implementation whenever a trap is taken into HS-mode, set to the value of virtualization mode V at the time of the trap. |
| `norm:smsd_fence_scope` | `riscv-smmtt/chapter3.adoc` | The behavior of the `SFENCE.VMA`, `HFENCE.GVMA`, `HFENCE.VVMA`, `SINVAL.VMA`, `HINVAL.GVMA`, and `HINVAL.VVMA` instructions are affected when the `Smsd` extension is implemented. |
| `norm:smsd_asid_vmid_augment` | `riscv-smmtt/chapter3.adoc` | The `ASID` and `VMID` arguments of these instructions correspond to the `ASID`s and `VMID`s that are active within the current supervisor domain, which is identified by the `SDID` field of the CSR `mmpt`. The `SDID` augments the `ASID` and `VMID` values to form the effective identifiers used by these instructions. |
| `norm:smsd_eff_vs_asid` | `riscv-smmtt/chapter3.adoc` | An effective VS-level `ASID` can be considered to be the combination of the `SDID` with the VS-level `ASID`. |
| `norm:smsd_eff_vmid` | `riscv-smmtt/chapter3.adoc` | An effective `VMID` can be considered to be the combination of the `SDID` with the `VMID`. |
| `norm:mpt_same_as_stage_trans` | `riscv-smmtt/chapter4.adoc` | Access type permissions -- readable, writable, or executable -- are checked by MPT the same as for VS-stage and G-stage translation. |
| `norm:mpt_implicit_stage_walk` | `riscv-smmtt/chapter4.adoc` | For a memory access made to support VS-stage or G-stage address translation (such as a read/write to a VS-stage page table or a G-stage page table), permissions are checked as though for an implicit load or store, not for the original access type. However, any exception is always reported for the original access type (instruction, load, or store/AMO). |
| `norm:mpt_mxr_hlvx_no_override` | `riscv-smmtt/chapter4.adoc` | The MXR mechanisms or the use of HLVX instruction cannot be used to affect or override the interpretation of permissions encoded in memory-protection-table entries. |

---

## Group 1. Hypervisor × Smcsrind Cross Tests

**Spec Reference**:
- `norm:sscsrind_csrs_access_control`: If both Smstateen and Smcsrind are implemented, `mstateen0[60]` (CSRIND) controls access to `siselect`, `sireg*`, `vsiselect`, and `vsireg*`. When `mstateen0[60]=0`, accesses to these CSRs from privilege levels lower than M-mode raise an illegal-instruction exception.
- `norm:hypervisor_impl_csrs_access_control`: If the Hypervisor extension is implemented, `hstateen0[60]` is also defined, but controls only VS/VU-mode access to `siselect`/`sireg*` (actually `vsiselect`/`vsireg*`). When `hstateen0[60]=0` and `mstateen0[60]=1`, VS/VU-mode access to `siselect`/`sireg*` raises a virtual-instruction exception (not illegal-instruction).
- The same control rule (`norm:sscsrind_csrs_access_control`) is also stated in `smcdeleg.adoc` (Smcdeleg perspective, migrated in from `Smcdeleg_test_plan.md`); this plan covers its `vsiselect`/`vsireg*` (Hypervisor CSR) portion. Verification of the `siselect`/`sireg*` portion is in `Smcdeleg_test_plan.md` Group 4 and `Smcsrind_test_plan.md` Group 4.

**Test Scope**: Verify CSRIND access control of the Smcsrind extension under Hypervisor scenarios:
- Group 1.1 (01-08): `mstateen0[60]` control over S-mode (HS-mode) access to `vsiselect`/`vsireg*`. M-mode access is not affected by state-enable.
- Group 1.2 (09-11): `hstateen0[60]` control over VS-mode access to `siselect`/`sireg*` (actually `vsiselect`/`vsireg*`). When `hstateen0[60]=0` and `mstateen0[60]=1`, a virtual-instruction exception is raised.

Note: vsiselect/vsireg* are CSRs introduced by the H extension and are only available when the H extension is present.

> **Note**: The tests in this group are extracted from `Smcsrind_test_plan.md` Group 4 and specifically target cases that depend on the H extension. The H extension, the Smcsrind extension, and the Smstateen extension must all be available at the same time.
>
> **Prerequisite configuration**:
> - Group 1.1: M-mode must pre-set `mstateen0[60]` to the desired value to control HS-mode access to vsiselect/vsireg*.
> - Group 1.2: M-mode must pre-set `mstateen0[60]` and `mstateen0[63]` (SE0) to 1 to allow HS-mode access to hstateen0 and the state controlled by CSRIND.

### Test ID Mapping Table

#### Group 1.1: mstateen0[60] Control over S-mode (HS-mode) Access

| Original ID | New ID | Test Name |
|-------------|--------|-----------|
| MCSRIND-STA (new) | HCROSS-SMCSRIND-01 | mstateen0[60]=0 blocks S-mode read of vsiselect |
| MCSRIND-STA (new) | HCROSS-SMCSRIND-02 | mstateen0[60]=0 blocks S-mode write of vsiselect |
| MCSRIND-STA (new) | HCROSS-SMCSRIND-03 | mstateen0[60]=0 blocks S-mode read of vsireg |
| MCSRIND-STA (new) | HCROSS-SMCSRIND-04 | mstateen0[60]=0 blocks S-mode read/write of vsireg2~vsireg6 |
| MCSRIND-STA (new) | HCROSS-SMCSRIND-05 | mstateen0[60]=1 allows S-mode access to vsiselect |
| MCSRIND-STA (new) | HCROSS-SMCSRIND-06 | mstateen0[60]=1 allows S-mode access to vsireg* |
| MCSRIND-STA-07 (supplementary) | HCROSS-SMCSRIND-07 | mstateen0[60]=0 does not affect M-mode access to vsiselect |
| MCSRIND-STA-08 (supplementary) | HCROSS-SMCSRIND-08 | mstateen0[60]=0 does not affect M-mode access to vsireg* |

#### Group 1.2: hstateen0[60] Control over VS-mode Access

| Original ID | New ID | Test Name |
|-------------|--------|-----------|
| HCROSS-SMCSRIND-09 (supplementary) | HCROSS-SMCSRIND-09 | hstateen0[60]=0 blocks VS-mode read of siselect |
| HCROSS-SMCSRIND-10 (supplementary) | HCROSS-SMCSRIND-10 | hstateen0[60]=0 blocks VS-mode read of sireg |
| HCROSS-SMCSRIND-11 (supplementary) | HCROSS-SMCSRIND-11 | hstateen0[60]=1 allows VS-mode access to siselect/sireg |

### Test Case List

#### Group 1.1: mstateen0[60] Control over S-mode (HS-mode) Access

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCSRIND-01 | mstateen0[60]=0 blocks S-mode read of vsiselect | mstateen0[60]=0, S-mode (HS-mode) reads vsiselect (0x250) | illegal-instruction exception raised (cause=2) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-02 | mstateen0[60]=0 blocks S-mode write of vsiselect | mstateen0[60]=0, S-mode writes vsiselect | illegal-instruction exception raised (cause=2) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-03 | mstateen0[60]=0 blocks S-mode read of vsireg | mstateen0[60]=0, S-mode reads vsireg (0x251) | illegal-instruction exception raised (cause=2) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-04 | mstateen0[60]=0 blocks S-mode read/write of vsireg2~vsireg6 | mstateen0[60]=0, S-mode reads/writes vsireg2~vsireg6 one by one | each access raises an illegal-instruction exception (cause=2) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-05 | mstateen0[60]=1 allows S-mode access to vsiselect | mstateen0[60]=1, S-mode reads/writes vsiselect | access succeeds, no exception | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-06 | mstateen0[60]=1 allows S-mode access to vsireg* | mstateen0[60]=1, S-mode reads/writes vsireg~vsireg6 | access is not blocked by mstateen0 (vsireg2-6 may raise illegal-instruction due to implementation optionality) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-07 | mstateen0[60]=0 does not affect M-mode access to vsiselect | mstateen0[60]=0, M-mode reads/writes vsiselect | access succeeds, no exception (state-enable does not control M-mode) | `norm:sscsrind_csrs_access_control` |
| HCROSS-SMCSRIND-08 | mstateen0[60]=0 does not affect M-mode access to vsireg* | mstateen0[60]=0, M-mode reads/writes vsireg~vsireg6 | access succeeds, no exception | `norm:sscsrind_csrs_access_control` |

#### Group 1.2: hstateen0[60] Control over VS-mode Access

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCSRIND-09 | hstateen0[60]=0 blocks VS-mode read of siselect | mstateen0[60]=1, hstateen0[60]=0, VS-mode reads siselect (0x150, actually vsiselect) | virtual-instruction exception raised (cause=22) | `norm:hypervisor_impl_csrs_access_control` |
| HCROSS-SMCSRIND-10 | hstateen0[60]=0 blocks VS-mode read of sireg | mstateen0[60]=1, hstateen0[60]=0, VS-mode reads sireg (0x151, actually vsireg) | virtual-instruction exception raised (cause=22) | `norm:hypervisor_impl_csrs_access_control` |
| HCROSS-SMCSRIND-11 | hstateen0[60]=1 allows VS-mode access to siselect/sireg | mstateen0[60]=1, hstateen0[60]=1, VS-mode writes siselect and reads sireg | siselect access succeeds; sireg is not blocked by hstateen0 | `norm:hypervisor_impl_csrs_access_control` |

> [!NOTE]
> - **Group 1.1** verifies the `mstateen0[60]` access control of the Smcsrind extension under Hypervisor scenarios. vsiselect/vsireg* are CSRs introduced by the H extension (vsiselect=0x250, vsireg=0x251, vsireg2=0x252, vsireg3=0x253, vsireg4=0x255, vsireg5=0x256, vsireg6=0x257) and are only available when the H extension is present.
> - HCROSS-SMCSRIND-01~04 verify that with `mstateen0[60]=0`, S-mode (HS-mode, V=0) access to vsiselect/vsireg* raises an illegal-instruction exception (cause=2). 04 covers both read and write operations. This is symmetric with the behavior of S-mode access to siselect/sireg* (covered in `Smcsrind_test_plan.md` Group 4).
> - HCROSS-SMCSRIND-05~06 verify that with `mstateen0[60]=1`, S-mode can access vsiselect/vsireg* normally. Note: vsireg2-6 are optionally implemented CSRs; when the implementation does not support them, an illegal-instruction may be raised (allowed by the SPEC), and the test outputs the trap cause in a diagnostic manner.
> - HCROSS-SMCSRIND-07~08 verify that state-enable CSRs do **not** affect M-mode's own accesses. This is explicitly stated by the SPEC: state-enable CSRs only affect privilege levels lower than M-mode.
> - **Group 1.2** verifies the `hstateen0[60]` control over VS-mode access to siselect/sireg* (actually vsiselect/vsireg*). Difference from Group 1.1: in Group 1.1, `mstateen0[60]` controls HS-mode (V=0) access and raises illegal-instruction (cause=2); in Group 1.2, `hstateen0[60]` controls VS-mode (V=1) access and raises virtual-instruction (cause=22). The two are control mechanisms at different levels, with spec references `norm:sscsrind_csrs_access_control` and `norm:hypervisor_impl_csrs_access_control` respectively.
> - HCROSS-SMCSRIND-09~10 verify that with `hstateen0[60]=0` and `mstateen0[60]=1`, VS-mode access to siselect/sireg raises a virtual-instruction exception. Note: the exception type is virtual-instruction rather than illegal-instruction, because M-mode has already granted access (mstateen0=1), but the hypervisor in HS-mode chooses not to grant it (hstateen0=0).
> - HCROSS-SMCSRIND-11 verifies that with `hstateen0[60]=1`, VS-mode can access siselect/sireg. sireg access may raise other exceptions depending on the vsiselect value, but must not raise a virtual-instruction.
> - Group 1.2 prerequisite configuration: M-mode must set `mstateen0[63]` (SE0) to 1 to allow HS-mode access to hstateen0, and set `mstateen0[60]` (CSRIND) to 1 to allow the state controlled by CSRIND.
> - Relationship with Ssstateen Group 4.4 (HCROSS-SSSTA-27~29) in `Hypervisor_Ss_test_plan.md`: both verify the same `hstateen0[60]` control behavior, but the Ssstateen group verifies it from the Ssstateen perspective, while Group 1.2 of this group verifies it from the Smcsrind perspective. Cross-references can be used during implementation.
> - All tests must detect the availability of the H extension, the Smcsrind extension, and the Smstateen extension at runtime; if any is unavailable, TEST_SKIP. Group 1.2 must also detect the writability of `hstateen0.CSRIND`.

---

## Group 2. Hypervisor × Smctr Cross Tests

**Spec Reference**:
- `norm:hstateen_ctr`: If the H extension is implemented and `mstateen0.CTR=1`, the `hstateen0.CTR` bit controls access to supervisor CTR state when V=1; when `mstateen0.CTR=0`, `hstateen0.CTR` is read-only zero
- `norm:hstateen_vs`: When `hstateen0.CTR=0`, VS-mode access to CTR state and SCTRCLR raises a virtual-instruction exception
- `norm:hstateen0_CTR0-V1_op`: When `hstateen0.CTR=0`, qualified control transfers during V=1 still implicitly update the entry registers and `sctrstatus`
- `norm:mstateen_ctr0_except1`: `mstateen0.CTR=0` blocks access to `vsctrctl` (including VS-mode access, which raises illegal-instruction rather than virtual-instruction)
- `norm:mstateen_ctr0_except2`: `mstateen0.CTR=0` blocks access to `sireg*` (siselect 0x200..0x2FF) and `vsireg*` (vsiselect 0x200..0x2FF)
- `norm:mstateen_ctr0_except3`: `mstateen0.CTR=0` blocks execution of SCTRCLR (including VS-mode)
- `norm:mstateen_ctr0_qualified_transfer`: when `mstateen0.CTR=0`, qualified control transfers executed in privilege modes less privileged than M-mode (including V=1) still implicitly update the entry registers and `sctrstatus`
- `norm:exttrap_vsm`: External traps from VS-mode to M-mode require MTE + STE
- `norm:exttrap_vum`: External traps from VU-mode to M-mode require MTE + STE + vsctrctl.STE
- `norm:exttrap_implreq`: If the H extension is implemented, `vsctrctl.STE` must be implemented
- `norm:exttrap_ctrtarget0`: In records for external traps, `ctrtarget.PC` is 0

**Test Scope**: Verify the behavior of the Smctr extension under Hypervisor scenarios, including `hstateen0.CTR` control over VS-mode CTR state access, `mstateen0.CTR=0` blocking of `vsctrctl`/`vsireg*` and VS-mode CTR access/SCTRCLR (the V=1 branch) with continued implicit updates, and MTE external trap recording behavior from VS/VU-mode to M-mode.

> **Note**: The tests in this group are extracted from `Smctr_test_plan.md` Groups 2/3 and specifically target cases that depend on the H extension. The H extension and the Smctr extension must both be available.

### Test ID Mapping Table

| Original ID | New ID | Test Name |
|-------------|--------|-----------|
| SMCTR-STA-05 | HCROSS-SMCTR-01 | mstateen0.CTR=0 blocks S-mode access to vsctrctl |
| SMCTR-STA-11 | HCROSS-SMCTR-02 | hstateen0.CTR read/write verification |
| SMCTR-STA-12 | HCROSS-SMCTR-03 | hstateen0.CTR read-only zero (mstateen0.CTR=0) |
| SMCTR-STA-13 | HCROSS-SMCTR-04 | hstateen0.CTR=0 blocks VS-mode access to sctrctl |
| SMCTR-STA-14 | HCROSS-SMCTR-05 | hstateen0.CTR=0 blocks VS-mode access to sctrstatus |
| SMCTR-STA-15 | HCROSS-SMCTR-06 | hstateen0.CTR=0 blocks VS-mode access to sireg* |
| SMCTR-STA-16 | HCROSS-SMCTR-07 | hstateen0.CTR=0 blocks VS-mode execution of SCTRCLR |
| SMCTR-STA-17 | HCROSS-SMCTR-08 | hstateen0.CTR=1 allows full VS-mode access |
| SMCTR-STA-18 | HCROSS-SMCTR-09 | Implicit updates continue with hstateen0.CTR=0 |
| SMCTR-MODE-07 | HCROSS-SMCTR-10 | MTE external trap recording (VS→M) |
| SMCTR-MODE-08 | HCROSS-SMCTR-11 | MTE external trap recording (VU→M, requires MTE+STE+vsSTE) |
| SMCTR-MODE-09 | HCROSS-SMCTR-12 | External trap VU→M not recorded without vsSTE |
| — (new) | HCROSS-SMCTR-13 | mstateen0.CTR=0 blocks VS-mode access to sctrctl |
| — (new) | HCROSS-SMCTR-14 | mstateen0.CTR=0 blocks HS-mode access to vsireg* |
| — (new) | HCROSS-SMCTR-15 | mstateen0.CTR=0 blocks VS-mode access to sireg* |
| — (new) | HCROSS-SMCTR-16 | mstateen0.CTR=0 blocks VS-mode execution of SCTRCLR |
| — (new) | HCROSS-SMCTR-17 | Implicit updates continue with mstateen0.CTR=0 and V=1 |

### Test Case List

#### 2.1 mstateen0.CTR Control over Hypervisor CSRs

**Spec Reference**: `norm:mstateen_ctr0_except1`, `norm:mstateen_ctr0_except2`, `norm:mstateen_ctr0_except3`

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCTR-01 | mstateen0.CTR=0 blocks S-mode access to vsctrctl | mstateen0.CTR=0, HS-mode attempts to read vsctrctl | illegal-instruction exception raised (cause=2) | `norm:mstateen_ctr0_except1` |
| HCROSS-SMCTR-13 | mstateen0.CTR=0 blocks VS-mode access to sctrctl | mstateen0.CTR=0, VS-mode attempts to read sctrctl (actually vsctrctl) | illegal-instruction exception raised (cause=2): mstateen gating takes precedence over the V=1 virtual-instruction rule | `norm:mstateen_ctr0_except1` |
| HCROSS-SMCTR-14 | mstateen0.CTR=0 blocks HS-mode access to vsireg* | mstateen0.CTR=0, HS-mode sets vsiselect=0x200 then reads vsireg | illegal-instruction exception raised (cause=2) | `norm:mstateen_ctr0_except2` |
| HCROSS-SMCTR-15 | mstateen0.CTR=0 blocks VS-mode access to sireg* | mstateen0.CTR=0, VS-mode sets siselect=0x200 then reads sireg (actually vsireg) | illegal-instruction exception raised (cause=2) | `norm:mstateen_ctr0_except2` |
| HCROSS-SMCTR-16 | mstateen0.CTR=0 blocks VS-mode execution of SCTRCLR | mstateen0.CTR=0, VS-mode executes SCTRCLR | illegal-instruction exception raised (cause=2) | `norm:mstateen_ctr0_except3` |

#### 2.2 hstateen0.CTR Access Control

**Spec Reference**: `norm:hstateen_ctr`, `norm:hstateen_vs`, `norm:hstateen0_CTR0-V1_op`

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCTR-02 | hstateen0.CTR read/write verification | mstateen0.CTR=1, M-mode writes hstateen0.CTR=1 then reads back | hstateen0.CTR is writable if the H extension is implemented and mstateen0.CTR=1 | `norm:hstateen_ctr` |
| HCROSS-SMCTR-03 | hstateen0.CTR read-only zero (mstateen0.CTR=0) | mstateen0.CTR=0, attempt to write hstateen0.CTR=1 | hstateen0.CTR is read-only zero | `norm:hstateen_ctr` |
| HCROSS-SMCTR-04 | hstateen0.CTR=0 blocks VS-mode access to sctrctl | mstateen0.CTR=1, hstateen0.CTR=0, VS-mode accesses sctrctl (actually vsctrctl) | virtual-instruction exception raised (cause=22) | `norm:hstateen_vs` |
| HCROSS-SMCTR-05 | hstateen0.CTR=0 blocks VS-mode access to sctrstatus | mstateen0.CTR=1, hstateen0.CTR=0, VS-mode accesses sctrstatus | virtual-instruction exception raised (cause=22) | `norm:hstateen_vs` |
| HCROSS-SMCTR-06 | hstateen0.CTR=0 blocks VS-mode access to sireg* | mstateen0.CTR=1, hstateen0.CTR=0, VS-mode sets siselect=0x200 then reads sireg | virtual-instruction exception raised (cause=22) | `norm:hstateen_vs` |
| HCROSS-SMCTR-07 | hstateen0.CTR=0 blocks VS-mode execution of SCTRCLR | mstateen0.CTR=1, hstateen0.CTR=0, VS-mode executes SCTRCLR | virtual-instruction exception raised (cause=22) | `norm:hstateen_vs` |
| HCROSS-SMCTR-08 | hstateen0.CTR=1 allows full VS-mode access | mstateen0.CTR=1, hstateen0.CTR=1, VS-mode accesses sctrctl/sctrstatus respectively | all accesses succeed | `norm:hstateen_vs` |
| HCROSS-SMCTR-09 | Implicit updates continue with hstateen0.CTR=0 | mstateen0.CTR=1, hstateen0.CTR=0, VS-mode enables recording and performs control transfers, M-mode checks the entry registers | the entry registers and sctrstatus are still implicitly updated | `norm:hstateen0_CTR0-V1_op` |

#### 2.3 MTE External Traps (VS/VU-mode → M-mode)

**Spec Reference**: `norm:exttrap_vsm`, `norm:exttrap_vum`, `norm:exttrap_implreq`

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCTR-10 | MTE external trap recording (VS→M) | mctrctl.M=0, MTE=1, sctrctl.STE=1, VS-mode raises a trap to M-mode | the external trap is recorded (requires MTE and STE), and ctrtarget.PC=0 in the record | `norm:exttrap_vsm`, `norm:exttrap_ctrtarget0` |
| HCROSS-SMCTR-11 | MTE external trap recording (VU→M, requires MTE+STE+vsSTE) | mctrctl.M=0, MTE=1, sctrctl.STE=1, vsctrctl.STE=1, VU-mode raises a trap to M-mode | the external trap is recorded (requires all three TE bits set), and ctrtarget.PC=0 in the record | `norm:exttrap_vum`, `norm:exttrap_ctrtarget0` |
| HCROSS-SMCTR-12 | External trap VU→M not recorded without vsSTE | mctrctl.M=0, MTE=1, STE=1, vsctrctl.STE=0, VU-mode raises a trap to M-mode | the external trap is not recorded (vsctrctl.STE not set) | `norm:exttrap_vum` |

#### 2.4 Implicit Updates with mstateen0.CTR=0 (V=1)

**Spec Reference**: `norm:mstateen_ctr0_qualified_transfer`

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMCTR-17 | Implicit updates continue with mstateen0.CTR=0 and V=1 | mstateen0.CTR=0, M-mode directly writes vsctrctl.S=1 (M-mode access is not subject to state-enable control), VS-mode performs control transfers, M-mode checks the entry registers | the entry registers and sctrstatus are still implicitly updated (access gating does not affect recording) | `norm:mstateen_ctr0_qualified_transfer` |

> [!NOTE]
> - The tests in this group verify the behavior of the Smctr extension under Hypervisor scenarios. Extension availability is determined by compile-time config capability macros: `H_AVAILABLE` for the H extension and `SMCTR_AVAILABLE` for Smctr (normalized from `H_SUPPORTED`/`SMCTR_SUPPORTED` in `config/<platform>/rvtest_config.h` via `common/capabilities.h`); TEST_SKIP when not declared, with no runtime probing.
> - HCROSS-SMCTR-01 is migrated from `Smctr_test_plan.md` Group 2 and verifies the blocking of `vsctrctl` (a CSR introduced by the H extension) by `mstateen0.CTR=0`. The exception raised is illegal-instruction (cause=2), because this is M-mode's control over S-mode.
> - HCROSS-SMCTR-13~16 verify the V=1 branch of `mstateen0.CTR=0` gating: `norm:mstateen_ctr0_except1/2/3` applies to all privilege modes less privileged than M-mode (including VS/VU), raising illegal-instruction (cause=2) rather than virtual-instruction (cause=22) — mstateen gating takes precedence over the V=1 rule. VU-mode follows the same rule as VS-mode; this group verifies VS-mode as the representative. Case 14 completes the `vsireg*` part of `norm:mstateen_ctr0_except2` (HS-mode perspective).
> - HCROSS-SMCTR-17 complements HCROSS-SMCTR-09: case 09 verifies continued implicit updates during V=1 with `hstateen0.CTR=0` (mstateen granted), while case 17 verifies that implicit updates likewise continue during V=1 with `mstateen0.CTR=0` (`norm:mstateen_ctr0_qualified_transfer`). Both gating levels only block explicit access and do not affect hardware recording. In case 17, vsctrctl.S is written directly by M-mode (M-mode is not subject to state-enable control).
> - HCROSS-SMCTR-02~09 are migrated from `Smctr_test_plan.md` Group 2 and verify the `hstateen0.CTR` control over VS-mode CTR state access. Core rule: with `hstateen0.CTR=0`, VS-mode access to CTR state raises virtual-instruction (cause=22), not illegal-instruction. This differs from the illegal-instruction raised with `mstateen0.CTR=0` — because M-mode has already granted access (mstateen0=1), but HS-mode chooses not to grant it (hstateen0=0).
> - HCROSS-SMCTR-09 verifies the key semantics: even when `hstateen0.CTR=0` blocks VS-mode's **explicit access** to CTR CSRs, qualified control transfers executed during V=1 still **implicitly update** the entry registers and `sctrstatus`. This prevents the hypervisor from interfering with the guest's transfer recording by disabling CTR.
> - HCROSS-SMCTR-10~12 are migrated from `Smctr_test_plan.md` Group 3 and verify MTE external trap recording under Hypervisor scenarios. VS→M requires MTE+STE; VU→M requires MTE+STE+vsctrctl.STE (all three TE bits). This reflects the dependency of external trap recording on the TE bits of intermediate modes. The recorded branches (10/11) additionally assert `ctrtarget.PC=0` in the record (`norm:exttrap_ctrtarget0`); "not recorded" assertions must be judged by the entry signature (whether a record with ctrtarget.PC==0 exists), not by the global WRPTR delta (ordinary control transfers legally advance WRPTR while source-mode recording is enabled).
> - Difference from Group 4 (HCROSS-SMSTA): Group 4 verifies the function bits of `hstateen0` such as SE0/ENVCFG/CSRIND, while this group verifies the `hstateen0.CTR` bit's control over CTR state.

---

## Group 3. Hypervisor × Smcntrpmf Cross Tests

The tests in this group verify the behavior of the Smcntrpmf (Cycle and Instret Privilege Mode Filtering) extension under Hypervisor scenarios, namely the inhibition effect of the VSINH/VUINH bits of `mcyclecfg`/`minstretcfg` on VS/VU-mode counting, and the interaction with `hcounteren`. These tests are migrated from `Smcntrpmf_test_plan.md` and specifically target cases that depend on the H extension.

**Spec Reference**:
- `norm:unimplemented_mode_bits`: For bits 61:58 of `mcyclecfg`/`minstretcfg`, if the associated privilege mode is not implemented, the bit is read-only zero
- `norm:counter_inhibited_behavior`: Counting does not occur while executing in an inhibited privilege mode
- `hcounteren_vs_vu_control`: `hcounteren` controls availability of performance monitoring counters in VS/VU-mode

**Test Scope**: Verify the inhibition effect of the VSINH/VUINH bits on cycle/instret counting in VS/VU-mode, the read-only zero behavior when the H extension is not implemented, and the orthogonality between `hcounteren` access control and counting inhibition.

| Test ID | Test Name | Test Description | Expected Result |
|---------|-----------|------------------|-----------------|
| PMF-CSR-05 | VSINH/VUINH read-only zero when H extension is not implemented | If the H extension is not implemented, write VSINH/VUINH=1 to `mcyclecfg`/`minstretcfg` and read back | VSINH/VUINH are read-only zero |
| PMF-CYC-08 | VSINH=1 inhibits VS-mode cycle counting | Set `mcyclecfg.VSINH=1`, VS-mode executes a fixed loop, read the cycle delta | cycle does not increment in VS-mode |
| PMF-CYC-09 | VUINH=1 inhibits VU-mode cycle counting | Set `mcyclecfg.VUINH=1`, VU-mode executes a fixed loop, read the cycle delta | cycle does not increment in VU-mode |
| PMF-INS-06 | VSINH=1 inhibits VS-mode instret counting | Set `minstretcfg.VSINH=1`, VS-mode executes N instructions, read the instret delta | instret does not increment in VS-mode |
| PMF-INS-07 | VUINH=1 inhibits VU-mode instret counting | Set `minstretcfg.VUINH=1`, VU-mode executes N instructions, read the instret delta | instret does not increment in VU-mode |
| PMF-CTR-04 | VS-mode cannot read cycle with hcounteren.CY=0 | `hcounteren.CY=0`, VS-mode reads cycle | virtual-instruction exception (cause=22) |
| HCROSS-PMF-01 | VSINH inhibition is orthogonal to hcounteren | `mcyclecfg.VSINH=1`, `hcounteren.CY=1`, VS-mode executes a loop then reads cycle | cycle is readable but the value does not increment (access allowed but counting inhibited) |

> [!NOTE]
> - PMF-CSR-05 verifies the read-only zero behavior of VSINH/VUINH when the H extension is **not implemented** (`norm:unimplemented_mode_bits`); on platforms with the H extension implemented, this case should TEST_SKIP, and the writability and functionality of VSINH/VUINH are verified by PMF-CYC-08/09 and PMF-INS-06/07.
> - PMF-CYC-08/09 and PMF-INS-06/07 need to execute counting loops in VS/VU-mode to verify the inhibition effect of VSINH/VUINH. The VSINH/VUINH bits share the same bit encoding (bit 59/58) with the `mhpmevent` fields of Sscofpmf.
> - PMF-CTR-04 verifies the `hcounteren` control over VS-mode counter access: with `hcounteren.CY=0`, VS-mode reading cycle raises a virtual-instruction exception (cause=22), not illegal-instruction.
> - HCROSS-PMF-01 verifies the orthogonality between counting inhibition (VSINH) and access control (`hcounteren`/`mcounteren`): the two take effect independently; when access is allowed but the mode is inhibited, the counter is readable but does not increment.

### Test ID Mapping Table

| Original ID | New Location | Test Name |
|-------------|--------------|-----------|
| PMF-CSR-05 | Group 3 | VSINH/VUINH read-only zero when H extension is not implemented |
| PMF-CYC-08 | Group 3 | VSINH=1 inhibits VS-mode cycle counting |
| PMF-CYC-09 | Group 3 | VUINH=1 inhibits VU-mode cycle counting |
| PMF-INS-06 | Group 3 | VSINH=1 inhibits VS-mode instret counting |
| PMF-INS-07 | Group 3 | VUINH=1 inhibits VU-mode instret counting |
| PMF-CTR-04 | Group 3 | VS-mode cannot read cycle with hcounteren.CY=0 |
| — (new) | Group 3 | HCROSS-PMF-01 VSINH inhibition is orthogonal to hcounteren |

### Implementation Notes

1. **H extension detection**: Before testing, the availability of the H extension must be detected at runtime via `HAS_H_EXT()` (misa.H). PMF-CYC-08/09, PMF-INS-06/07, PMF-CTR-04, and HCROSS-PMF-01 TEST_SKIP when the H extension is unavailable; PMF-CSR-05 runs only when the H extension is **not implemented** (verifying read-only zero), and TEST_SKIP when the H extension is implemented.

2. **Smcntrpmf detection**: It must first be probed whether `mcyclecfg` (CSR 0x321)/`minstretcfg` (CSR 0x322) are implemented (trap-protected write-read of the MINH bit); if not implemented, the entire group TEST_SKIP.

3. **VS/VU-mode switching**: The `ENABLE_HYP` macro must be enabled at compile time, `goto_priv(PRIV_VS)`/`goto_priv(PRIV_VU)` is used to switch virtual privilege levels, and two-stage translation (`hgatp`/`vsatp`) must be configured so that VS/VU-mode can execute the counting loops.

4. **Counter reading**: VS/VU-mode reading of `cycle`/`instret` (CSR 0xC00/0xC02) requires the corresponding bits in both `mcounteren` and `hcounteren` to be enabled; to verify the inhibition effect, it is recommended to read `mcycle`/`minstret` in M-mode before and after the mode switch and take the delta, avoiding C function calls in VS/VU-mode.

5. **Orthogonality of counting inhibition and access control**: VSINH/VUINH inhibit counter incrementing, while `hcounteren`/`mcounteren` control counter readability; the two are independent. HCROSS-PMF-01 must ensure `mcounteren.CY=1` and `hcounteren.CY=1`, then verify that counting does not increment with VSINH=1.

---

## Group 4. Hypervisor × Smstateen

The tests in this group verify the behavior of the Smstateen extension under Hypervisor scenarios, including hstateen CSR access control and HS-mode/VS-mode/VU-mode privilege level interactions. These tests are migrated from `Smstateen_test_plan.md` and specifically target cases that depend on the H extension.

### Test ID Mapping Table

| Original ID | New ID | Test Name |
|-------------|--------|-----------|
| MSTA-INIT-05 | HCROSS-SMSTA-01 | hstateen0 initialization after reset |
| MSTA-PROP-02 | HCROSS-SMSTA-02 | mstateen0 zero bit propagation to hstateen0 |
| MSTA-B63-03 | HCROSS-SMSTA-03 | SE0=0 blocks HS-mode hstateen0 |
| MSTA-B63-07 | HCROSS-SMSTA-04 | bit 63 writability conditions |
| MSTA-SE0-02 | HCROSS-SMSTA-05 | SE0=0 blocks hstateen0 |
| MSTA-SE0-03 | HCROSS-SMSTA-06 | SE0=0 blocks hstateen0h (RV32) |
| MSTA-ENVCFG-02 | HCROSS-SMSTA-07 | ENVCFG=0 blocks henvcfg |
| MSTA-CSRIND-03 | HCROSS-SMSTA-08 | CSRIND=0 blocks vsiselect |
| MSTA-IMSIC-02 | HCROSS-SMSTA-09 | IMSIC=0 blocks vstopei |
| MSTA-CTX-02 | HCROSS-SMSTA-10 | CONTEXT=0 blocks hcontext |
| MSTA-P1P13-01 | HCROSS-SMSTA-11 | P1P13=0 blocks hedelegh |
| MSTA-P1P13-02 | HCROSS-SMSTA-12 | P1P13=1 allows hedelegh |
| MSTA-EXC-04 | HCROSS-SMSTA-13 | VS-mode virtual-instruction |
| MSTA-EXC-05 | HCROSS-SMSTA-14 | VU-mode virtual-instruction |

### Test Case List

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMSTA-01 | hstateen0 initialization after reset | After M-mode sets some mstateen0 bits to 1, write zero to hstateen0 | hstateen0 reads back zero | `hstateen_sstateen_zero_initialization` |
| HCROSS-SMSTA-02 | mstateen0 zero bit propagation to hstateen0 | Set a function bit of mstateen0 to 0, then attempt to write that bit to hstateen0 in HS-mode | the corresponding bit of hstateen0 reads back 0 | `norm:mstateen_lower_priv_roz` |
| HCROSS-SMSTA-03 | SE0=0 blocks HS-mode hstateen0 | Set mstateen0 bit 63 to 0, then access hstateen0 in HS-mode | illegal-instruction exception raised | `norm:mstateen_bit_63_op` |
| HCROSS-SMSTA-04 | bit 63 writability conditions | Check whether mstateen0 bit 63 is writable (H extension present or sstateen not all read-only zero) | writable when the conditions are met, otherwise RO0 | `norm:mstateen_bit_63_roz` |
| HCROSS-SMSTA-05 | SE0=0 blocks hstateen0 | Set mstateen0.SE0=0, HS-mode reads hstateen0 | illegal-instruction exception raised | `norm:mstateen0_se0_op` |
| HCROSS-SMSTA-06 | SE0=0 blocks hstateen0h (RV32) | Set mstateen0.SE0=0, HS-mode reads hstateen0h | illegal-instruction exception raised | `norm:mstateen0_se0_op` |
| HCROSS-SMSTA-07 | ENVCFG=0 blocks henvcfg | Set ENVCFG=0, HS-mode reads henvcfg | illegal-instruction exception raised | `norm:mstateen0_envcfg_op` |
| HCROSS-SMSTA-08 | CSRIND=0 blocks vsiselect | Set CSRIND=0, HS-mode reads vsiselect | illegal-instruction exception raised | `norm:mstateen0_csrind_op` |
| HCROSS-SMSTA-09 | IMSIC=0 blocks vstopei | Set IMSIC=0, HS-mode reads vstopei | illegal-instruction exception raised | `norm:mstateen0_imsic_op` |
| HCROSS-SMSTA-10 | CONTEXT=0 blocks hcontext | Set CONTEXT=0, HS-mode reads hcontext | illegal-instruction exception raised | `norm:mstateen0_context_op` |
| HCROSS-SMSTA-11 | P1P13=0 blocks hedelegh | Set P1P13=0, HS-mode reads hedelegh | illegal-instruction exception raised | `norm:mstateen0_p1p13_op` |
| HCROSS-SMSTA-12 | P1P13=1 allows hedelegh | Set P1P13=1, HS-mode reads hedelegh | access succeeds | `norm:mstateen0_p1p13_op` |
| HCROSS-SMSTA-13 | VS-mode virtual-instruction | Some mstateen0 bit=0 and accessed from VS-mode, satisfying the virtual-instruction exception conditions | virtual-instruction exception raised (cause=22) | `norm:stateen_illegal_state_access` |
| HCROSS-SMSTA-14 | VU-mode virtual-instruction | Some mstateen0 bit=0 and accessed from VU-mode, satisfying the virtual-instruction exception conditions | virtual-instruction exception raised (cause=22) | `norm:stateen_illegal_state_access` |

### Key Considerations

1. **H extension detection**: All tests must detect the availability of the H extension at runtime via `HAS_H_EXT()`; if unavailable, TEST_SKIP.

2. **Relationship between HS-mode and S-mode**: When the H extension is present and V=0, S-mode is actually HS-mode. The tests use `goto_priv(PRIV_S)` to emulate HS-mode access.

3. **VS-mode/VU-mode tests**: The `ENABLE_HYP` macro must be enabled at compile time, and `goto_priv(PRIV_VS)` or `goto_priv(PRIV_VU)` is used to switch to virtual privilege levels.

4. **Distinguishing virtual-instruction from illegal-instruction**: When VS/VU-mode accesses a controlled CSR, if hstateen allows but mstateen blocks, a virtual-instruction (cause=22) should be raised; if hstateen also blocks, an illegal-instruction (cause=2) is raised.

5. **hstateen CSR addresses**: The CSR addresses of hstateen0-3 are 0x60C-0x60F, and hstateen0h-3h (RV32) are 0x61C-0x61F.

---

## Group 5. Hypervisor × PMP Cross Tests

**Spec Reference**:
- `norm:H_pmp`: machine-level physical memory protection applies to supervisor physical addresses, regardless of virtualization mode (still in effect when V=1). That is, after VS/VU-mode accesses obtain the final SPA via two-stage translation, they must still pass the machine-level PMP check.
- `norm:pmp_with_paging`: after paging is enabled, instructions that access virtual memory generate multiple physical accesses, including implicit references to page tables, and PMP checks apply to all of these accesses; the effective privilege mode of implicit page-table accesses is S. Therefore, under the H extension, both VS-stage and G-stage page-table walks are constrained by PMP.
- `norm:pmp_sfence_required`: after modifying PMP settings, M-mode software must synchronize the PMP settings with the virtual memory system and translation caches (execute SFENCE.VMA with rs1=x0, rs2=x0 after writing PMP CSRs).
- `hyp_hfence_gvma_pmp_sync`: when the H extension is implemented, synchronization with G-stage/VS-stage data structures is equally necessary; executing HFENCE.GVMA (rs1=x0, rs2=x0) suffices to flush all G-stage/VS-stage translation cache entries that have cached the PMP settings corresponding to the final SPA; HFENCE.VVMA is not required.
- `norm:hgatp_mode_bare`: when hgatp.MODE=Bare, GPA==SPA, and the guest virtual machine has no memory protection mechanism other than PMP.
- `hlvx_pmp_override`: HLVX cannot bypass machine-level PMP; reading memory that PMP designates as execute-only still raises an access-fault exception.

**Test Scope**: Verify the intersection behavior of machine-level PMP under Hypervisor scenarios:
- Group 5.1 (01~04): after two-stage translation succeeds, when the final SPA is rejected by PMP, explicit VS/VU-mode accesses (load/store/fetch) raise an access fault rather than a page fault/guest page fault.
- Group 5.2 (05~06): PMP constraints on implicit page-table walks (VS-stage, G-stage walks); a PMP violation always raises an access fault (`norm:pmp_access_fault_exception`); `norm:H_vm_gpatrans` only converts page faults to guest page faults and does not cover access faults.
- Group 5.3 (07): after modifying PMP settings, the necessity of HFENCE.GVMA synchronization for G-stage/VS-stage translation caches that have cached PMP attributes.
- Group 5.4 (08): HLVX cannot bypass PMP (execute-only regions still raise an access fault).

> **Note**: This group covers only the incremental intersection points not covered by existing plans. The basic scenario of PMP fallback under dual Bare (GBARE-04) is covered by `Hypervisor_gstage_test_plan.md`; the basic load/store scenario of the SPA being rejected by PMP after two-stage translation (TS-PMP-01) is covered by `Hypervisor_2_stage_test_plan.md` Group 19; this group supplements the incremental dimensions of fetch, VU-mode, implicit walks, fence synchronization, HLVX, etc. on top of it.
>
> **Prerequisite configuration**:
> - The H extension and PMP (at least one entry available) must both be implemented; probed at runtime, TEST_SKIP if either is unavailable.
> - By default, configure two-stage translation (both `vsatp` and `hgatp` non-Bare); the VS-stage and G-stage PTE permissions of the test page both grant access, and only PMP controls the target region.
> - The PMP check targets the final SPA; before testing, the target GPA→SPA mapping must be clarified, and the PMP entry must be configured with the SPA.

### Test Case List

#### Group 5.1: PMP Constraints on the SPA after Two-Stage Translation (Explicit Accesses)

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-PMP-01 | VS-mode load rejected by PMP | Both stages of translation grant access; the target final SPA is configured as inaccessible by PMP (no matching entry or R=0), VS-mode load | load access fault (cause=5), and not within {13, 21} (not a page fault/guest page fault) | `norm:H_pmp` |
| HCROSS-PMP-02 | VS-mode store rejected by PMP | Same configuration, VS-mode store | store access fault (cause=7), and not within {15, 23} | `norm:H_pmp` |
| HCROSS-PMP-03 | VS-mode fetch rejected by PMP | Both stages of translation grant access; the final SPA of the target code page is configured as X=0 by PMP, VS-mode jumps to that page for execution | instruction access fault (cause=1), and not within {12, 20}; when the trap is not delegated, it is delivered to M-mode reporting `mstatus.MPV==1` | `norm:H_pmp` |
| HCROSS-PMP-04 | VU-mode access rejected by PMP | Same configuration as 01, VU-mode load | load access fault (cause=5); if this cause is delegated to HS (`hedeleg` corresponding bit set), the trap is delivered to HS-mode with `hstatus.SPV==1` | `norm:H_pmp` |

#### Group 5.2: PMP Constraints on Implicit Page-Table Walks

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-PMP-05 | VS-stage page-table walk rejected by PMP | Both stages of translation page-table permissions grant access; configure the physical page hosting the VS-stage page table (after G-stage translation) as PMP-inaccessible, VS-mode access triggers a walk | the VS-mode access reports load access fault (cause=5): after the implicit read succeeds via G-stage translation, the PMP check failure is a physical protection violation (not a translation failure), and no guest page fault is raised; after restoring PMP, the access succeeds | `norm:pmp_with_paging`, `norm:H_pmp` |
| HCROSS-PMP-06 | G-stage page-table walk rejected by PMP | Configure the SPA hosting the G-stage page table (hgatp root/intermediate-level page tables) as PMP-inaccessible, with `hgatp` active in HS-mode execute HLV to trigger a G-stage walk | the access reports load access fault (cause=5) (the failure occurs at the physical protection check during translation); accept and diagnose cases where the implementation reports load guest page fault (cause=21) because the walk failure point is inside translation; after restoring PMP, the access succeeds | `norm:pmp_with_paging`, `norm:H_pmp` |

#### Group 5.3: PMP Modification and Translation Cache Synchronization (HFENCE.GVMA)

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-PMP-07 | HFENCE.GVMA synchronization after tightening PMP | Initially both two-stage translation and PMP grant access, VS-mode access succeeds (translation cache takes effect); M-mode tightens PMP to reject the target SPA, executes SFENCE.VMA (x0,x0) and HFENCE.GVMA (x0,x0) in sequence, then re-enters VS-mode to access | the second access reports an access fault (load cause=5), proving that the translation cache entries caching the old PMP attributes have been flushed | `norm:pmp_sfence_required`, `hyp_hfence_gvma_pmp_sync` |

#### Group 5.4: HLVX and PMP

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-PMP-08 | HLVX cannot bypass PMP execute-only | The target page is marked X=1, U=1 in both VS-stage and G-stage page tables, HLVX executes with VU effective privilege (`hstatus.SPVP`=0); PMP configures the final SPA of that page as X only (R=0, a non-locked entry with MML=0 effective for S/U levels); first verify HLVX succeeds with PMP fully granted (sanity), then verify HLVX fails under X-only, and after restoring PMP the same access succeeds again (attribution isolation) | under X-only PMP, HLVX reports load access fault (cause=5); the sanity and isolation steps both succeed | `hlvx_pmp_override` |

> [!NOTE]
> - The key assertion of HCROSS-PMP-01~04 is the exception **type**: a PMP violation raises an access fault (1/5/7) rather than a page fault (12/13/15) or guest page fault (20/21/23), because two-stage translation has already succeeded and the failure occurs at the post-translation physical address protection check stage.
> - The key difference between HCROSS-PMP-05/06 and explicit accesses lies in the failure **location** (implicit page-table reads during translation) rather than the exception type: a PMP violation always raises an access fault (`norm:pmp_access_fault_exception`); `norm:H_vm_gpatrans` only converts page faults to guest page faults and does not cover access faults. If the implementation reports a guest page fault, it violates the SPEC (in 06 the walk failure point is inside the G-stage translation machinery, and the specification does not explicitly constrain its reporting form; cause=21 is permitted but must be diagnosed).
> - The PMP rejection target of HCROSS-PMP-05 is the **final physical address** of the VS-stage page table after G-stage translation (the implicit access itself first goes through G-stage translation); configuration must use the SPA where the page table actually resides, not the GPA.
> - HCROSS-PMP-06 uses HS-mode HLV (hgatp active, V=0) to trigger a G-stage walk instead of an explicit VS-mode access: G-stage intermediate-level page tables and the kernel image usually reside in the same 1GB window; rejecting that page in VS-mode would make the trampoline fetch entering VS fault immediately and be unrecoverable; HLV triggers the same G-stage walk path, and the trap can recover normally in the HS/M context.
> - HCROSS-PMP-07 verifies the synchronization obligation under the premise that translation caches may cache PMP attributes (permitted by `norm:pmp_speculative_translations`): without HFENCE.GVMA (or any equivalent synchronization), the implementation is permitted to continue using the old cached translation (including the old PMP attributes), so this case must assert "must fail after synchronization is completed", and must not assert "fails when not synchronized".
> - HCROSS-PMP-08 adopts VU effective privilege (SPVP=0) + two-level U=1 page tables, so that all page-table permission checks pass and PMP becomes the only possible rejection source (`norm:hlsv_priv`); attribution isolation adopts the three-step comparison of "HLVX succeeds with PMP fully granted (sanity) → X-only rejection → succeeds again after restoration", rather than a VS-mode fetch comparison (U=1 page tables forbid S-level fetches and are unusable).
> - All PMP violation cases must assert the virtualization origin of the trap context: when not delegated, the trap is delivered to M-mode; `hstatus.SPV` is written by hardware only when trapping into HS-mode (`norm:hstatus_spv_op`), so under M-mode delivery the assertion must use `mstatus.MPV==1`; only when delegated to HS is the assertion `hstatus.SPV==1`. Assertions on htval/GVA are limited to the cases explicitly specified by the SPEC (reporting guest physical address information on guest page faults); no mandatory assertions are made on the implementation choice of GVA/htval under access faults.
> - After modifying any PMP CSR, the test itself must also execute SFENCE.VMA (x0,x0) (and HFENCE.GVMA when needed) to synchronize the translation caches of the test environment itself.
> - Runtime probe items: H extension (`HAS_H_EXT()`), PMP entry count and granularity (trap-protected probing of pmpcfg/pmpaddr), two-stage translation availability; TEST_SKIP if any is not satisfied. If the platform has Smepmp enabled (mseccfg.MML=1) and the default rules cannot be restored, the PMP permission semantics change, and the cases in this group should TEST_SKIP with diagnostics.
> - Intersection analysis of PMP with Smepmp/Spmp: Smepmp (mseccfg.MML/MMWP/RLB) redefines S/U-level access rules and applies transitively to VS/VU accesses and implicit page-table walks per `norm:H_pmp`, but the SPEC has no explicit H×Smepmp normative clause, so it is not covered in this group; Spmp is not a standard extension included in the SPEC of this repository, has no normative basis, and no case is created.
> - Implementation suggestion: place it in an independent `test_hyp_pmp.c` under `Sv39x4_Sv39` (or the corresponding two-stage translation test directory), reusing the PMP configuration API of the `pmp/` module and the framework trap assertion mechanism; cases must fail explicitly (ASSERT) and continue execution, and on failure report by comparing with the SPEC rather than adapting to the implementation.

---

## Group 6. Hypervisor × Smsd Cross Tests

**Spec basis**:
- `norm:smsd_fence_scope`: the behavior of `SFENCE.VMA`, `HFENCE.GVMA`, `HFENCE.VVMA`, `SINVAL.VMA`, `HINVAL.GVMA` and `HINVAL.VVMA` is affected when the `Smsd` extension is implemented.
- `norm:smsd_asid_vmid_augment`: the ASID and VMID arguments of these instructions correspond to the ASIDs and VMIDs active within the current supervisor domain, which is identified by the `SDID` field of `mmpt`; SDID augments the ASID and VMID values to form the effective identifiers used by these instructions.
- `norm:smsd_eff_vs_asid`: an effective VS-level ASID can be considered to be the combination of the SDID with the VS-level ASID.
- `norm:smsd_eff_vmid`: an effective VMID can be considered to be the combination of the SDID with the VMID.

**Test responsibility**: verify SDID augmentation on the **two-stage translation identifiers** (VS-level ASID, VMID). The non-H S/HS-level ASID augmentation is covered by FENCE-01/02/05/06 of Group 7 in `smmtt_smsd_test_plan.md`; this group takes over FENCE-03/04/07/08, which that plan skips as "requiring two-stage translation".

> **Assertability premise (design constraint for this group, must read)**
>
> After a PTE modification with no fence executed in the owning domain, an implementation may **either** keep using the old cached translation **or** use the new one (the same reasoning as the NOTE of HCROSS-PMP-07 in Group 5.3). Therefore:
> - **Assertable (must hold)**: after executing the corresponding fence in the SDID=n context, the PTE change must become visible in that domain; the fence instructions themselves must remain legal and their privilege requirements must be unchanged by Smsd.
> - **Not assertable (diagnostic only)**: after executing a fence under SDID=1 and returning to SDID=0, "still observing the old translation" is **not** a spec requirement — an implementation that flushes globally conforms equally. Cross-SDID "did not flush" may only be recorded as diagnostic information and explained in the report; it must **never** be written as an ASSERT, otherwise a conforming implementation would be reported as failing.
>
> This constraint directly determines the shape of the cases in this group: the assertions are carried by "the forward synchronization must take effect", while "cross-domain isolation" is a diagnostic observation. Should hard verification of tag isolation ever be required, it would need an implementation-specific observable interface into the translation cache (not defined by this SPEC) and is out of scope for this plan.

> **Prerequisites**:
> - Compile-time capability gating: `H_AVAILABLE && SMSD_AVAILABLE` (project rule 6, no runtime probing).
> - At least two usable SDID values (0 and 1) are needed, i.e. SDIDLEN >= 1. **SDIDLEN must come from the platform config declaration** (e.g. `SMSD_SDIDLEN` in `platform_config.h`) and be derived through `capabilities.h`; the WARL runtime probe `smsd_probe_sdidlen()` must not be used for gating.
> - The SDID context is established the same way as the existing FENCE-06: `MMPT_WRITE(MMPT_MAKE(MMPT_MODE_BARE, sdid, 0))` — with MODE=Bare no MPT is active, but the SDID still tags the current supervisor domain and takes part in the fence identifier augmentation; each case must restore the original `mmpt` on exit.
> - Two-stage translation is built through `common/vm` (both `vsatp` and `hgatp` non-Bare), reusing the mapping infrastructure of `Hypervisor_2_stage_test_plan.md`.
> - `.insn` encoding macros for `HINVAL.VVMA`/`HINVAL.GVMA` must be added (the existing `test_helpers.h` only provides `SINVAL_VMA`/`SFENCE_W_INVAL`/`SFENCE_INVAL_IR` and `HFENCE_VVMA`/`HFENCE_GVMA`).

### Test Case List

#### Group 6.1: HFENCE.VVMA and the Effective VS-level ASID

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMSD-01 | HFENCE.VVMA(VS ASID) synchronizes under a non-zero SDID | SDID=1 context, two-stage translation ready; the VS-stage PTE is first set R-only so a VS-mode store raises a guest page fault; it is then upgraded to RW and `HFENCE.VVMA x0, vs_asid` is executed, followed by another VS-mode store | The first store reports a guest page fault (cause=23); after the fence the store succeeds (returns 0) | `norm:smsd_asid_vmid_augment`, `norm:smsd_eff_vs_asid` |
| HCROSS-SMSD-02 | HFENCE.VVMA(x0,x0) flushes every VS ASID under a non-zero SDID | Same as 01 but using `HFENCE.VVMA x0, x0` (no VS ASID qualifier), with one pending upgrade established under each of two different VS ASIDs | Both VS ASID upgrades become visible after the fence | `norm:smsd_asid_vmid_augment` |
| HCROSS-SMSD-03 | Cross-SDID isolation observation (diagnostic, not asserted) | Establish and cache a VS-stage translation under SDID=0 (R-only, store faults), upgrade it to RW, switch to SDID=1 and execute `HFENCE.VVMA x0, vs_asid`, then switch back to SDID=0 (executing no fence) and issue a VS-mode store | Record whether the store succeeds or faults; **both outcomes conform**. The report must state that whether the implementation tags translation caches by SDID cannot be decided by this case | `norm:smsd_eff_vs_asid` (diagnostic) |

#### Group 6.2: HFENCE.GVMA and the Effective VMID

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMSD-04 | HFENCE.GVMA(VMID) synchronizes under a non-zero SDID | SDID=1 context with `hgatp` active; the G-stage PTE is first R-only so a VS-mode store raises a guest page fault (cause=23); it is then upgraded to RW and `HFENCE.GVMA x0, vmid` is executed, followed by another VS-mode store | The first attempt reports cause=23; after the fence the store succeeds | `norm:smsd_asid_vmid_augment`, `norm:smsd_eff_vmid` |
| HCROSS-SMSD-05 | HFENCE.GVMA(x0,x0) flushes every VMID under a non-zero SDID | Same as 04 but using `HFENCE.GVMA x0, x0`, with one pending upgrade established under each of two different VMIDs | Both VMID upgrades become visible after the fence | `norm:smsd_eff_vmid` |
| HCROSS-SMSD-06 | Cross-SDID same-VMID isolation observation (diagnostic, not asserted) | Under SDID=0 establish and cache a G-stage translation with VMID=m, modify the G-stage PTE, switch to SDID=1 (still VMID=m) and execute `HFENCE.GVMA x0, m`, then switch back to SDID=0 and access | Record the outcome; both conform. The report states that the tagging behavior of effective VMID = SDID + VMID cannot be decided here | `norm:smsd_eff_vmid` (diagnostic) |

#### Group 6.3: Svinval Variants and Instruction Legality

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMSD-07 | HINVAL.VVMA/HINVAL.GVMA batched sequence under a non-zero SDID | SDID=1 context, with one pending VS-stage upgrade and one pending G-stage upgrade; execute the batched sequence `SFENCE.W.INVAL` then `HINVAL.VVMA`/`HINVAL.GVMA` then `SFENCE.INVAL.IR`, and access afterwards | Both upgrades are visible once the sequence completes; no assertion is made on intermediate states (Svinval permits batched deferral) | `norm:smsd_fence_scope` |
| HCROSS-SMSD-08 | Smsd does not change the privilege requirements of HFENCE.*/HINVAL.* | Under an SDID=1 context, execute `HFENCE.VVMA`, `HFENCE.GVMA`, `HINVAL.VVMA` and `HINVAL.GVMA` from HS-mode, VS-mode and VU-mode respectively | HS-mode execution raises no exception; VS/VU-mode execution reports virtual-instruction (cause=22) or illegal-instruction (cause=2) per the H extension rules, identical to the SDID=0 verdict | `norm:smsd_fence_scope`, `norm:smsd_asid_vmid_augment` |

> [!NOTE]
> - The assertion direction of HCROSS-SMSD-01/02/04/05/07 is "after the fence the change **must** become visible", which the specification mandates; the converse ("without a fence the change must not become visible") must not be asserted.
> - HCROSS-SMSD-03/06 are the only isolation-direction cases in this group and are diagnostic-only per the assertability premise above. An implementation that flushes globally must not be reported as FAIL.
> - HCROSS-SMSD-08 rules out one class of implementation error: misreading SDID augmentation as a change to the instruction encoding or to its privilege requirements. Its cause assertions must be compared against an SDID=0 baseline taken within the same binary, so that differences in the H extension's own delegation setup are not mistaken for an Smsd problem.
> - The distinction between guest page faults and page faults follows the Group 5 convention: VS-stage/G-stage translation failures report 20/21/23, and the `hstatus.SPV`/`mstatus.MPV` assertion is chosen according to the delivery privilege level.
> - Each case must restore `mmpt` (including SDID), `vsatp`, `hgatp` and `hstatus` on exit, and execute `HFENCE.GVMA x0,x0` to clean the test environment's own translation caches so later cases are not polluted.
> - Suggested implementation: a standalone suite `Hypervisor_Smsd` with `ENABLE_HYP=1`, `ENABLE_VM=1` and `ENABLE_SMMTT=1` in its Makefile, reusing `common/vm` and `common/smmtt`; test file `tests/test_hyp_smsd_fence.c`.

---

## Group 7. Hypervisor × Smmpt Cross Tests

**Spec basis**:
- `norm:mpt_same_as_stage_trans`: access type permissions — readable, writable, executable — are checked by the MPT the same as for VS-stage and G-stage translation.
- `norm:mpt_implicit_stage_walk`: for a memory access made to support VS-stage or G-stage address translation (such as a read/write to a VS-stage or G-stage page table), permissions are checked as though for an implicit load or store, not for the original access type; however, any exception is always reported for the original access type (instruction, load, or store/AMO).
- `norm:mpt_mxr_hlvx_no_override`: the MXR mechanisms or the use of the HLVX instruction cannot be used to affect or override the interpretation of permissions encoded in memory-protection-table entries.
- Prerequisites: `norm:mpt_lkup_active` (from `smmtt_smmpt_test_plan.md`) — the lookup happens only when the effective privilege mode is not M-mode, so VS/VU-mode accesses are necessarily MPT-checked; `norm:mpt_lkup_step7` — when the requested access is not allowed, an access-fault is raised for the original access type.

**Test responsibility**: verify MPT behavior in two-stage translation scenarios. This group takes over XACT-02 (HLVX), XACT-05 (VS-stage walk is MPT-checked) and XACT-06 (G-stage walk is MPT-checked) from `smmtt_smmpt_test_plan.md`, which skips them as "requiring an ENABLE_HYP + ENABLE_VM build", and extends XACT-01 (MXR) from the S-mode to the `vsstatus.MXR` VS-mode context.

> **Prerequisites**:
> - Compile-time capability gating: `H_AVAILABLE && SMMPT_AVAILABLE` (project rule 6).
> - The MPT must map the 32 MiB block containing the firmware and stacks (a level-1 RWX leaf, see `smmpt_begin()` in `smmtt.Smmpt/tests/test_helpers.h`); otherwise VS/VU-mode cannot even fetch the stimulus code. This defect did occur in practice in the Smsd suite.
> - The MPT test-target region must live in a **different pn[1] slot** from the firmware baseline (32 MiB alignment, see `.mpt_test_region` in `smmtt.Smmpt/kernel.ld`); otherwise the baseline leaf would grant the target too and the permission-tightening cases could observe nothing.
> - The physical pages carrying the VS-stage/G-stage page tables must be tightenable by the MPT individually, i.e. the page-table pool must also lie outside the baseline slot.
> - PMP must be fully granted (`PMP_ENTRY_FULL(PMP_RWX)`) so that the MPT is the only possible rejection source; `pmp_encode_napot()` now rejects a base that is not aligned to its size, so any NAPOT region constructed here must have a naturally aligned base.
> - Every MPT modification must be followed by `MFENCE.PA` (or a `MINVAL.PA` sequence) before the checked access is triggered. The `MFENCE.PA`/`MINVAL.PA` funct7 values are DUT-measured (see `common/smmtt/smmtt_insn.h`), not official SPEC numbers, and the report must say so.

### Test Case List

#### Group 7.1: MPT Constraints on the Final SPA after Two-Stage Translation (Explicit Accesses)

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMMPT-01 | VS-mode load rejected by the MPT | Both translation stages grant access; the final SPA of the target has XWR=000 (or R=0) in the MPT; VS-mode load | Load access fault (cause=5), and not in {13, 21} (not a page fault / guest page fault) | `norm:mpt_same_as_stage_trans` |
| HCROSS-SMMPT-02 | VS-mode store rejected by the MPT | Same as above with the target MPTE R-only; VS-mode store | Store access fault (cause=7), and not in {15, 23} | `norm:mpt_same_as_stage_trans` |
| HCROSS-SMMPT-03 | VS-mode fetch rejected by the MPT | The final SPA of the target code page has X=0 in the MPT; VS-mode jumps there to execute | Instruction access fault (cause=1), and not in {12, 20}; when undelegated the trap is delivered to M-mode reporting `mstatus.MPV==1` | `norm:mpt_same_as_stage_trans` |
| HCROSS-SMMPT-04 | VU-mode access rejected by the MPT | Same configuration as 01, `hstatus.SPVP=0`, VU-mode load | Load access fault (cause=5); if that cause is delegated to HS (`hedeleg`), the trap is delivered to HS-mode with `hstatus.SPV==1` | `norm:mpt_same_as_stage_trans`, `norm:mpt_lkup_active` |

#### Group 7.2: MPT Constraints on Implicit Page-Table Walks

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMMPT-05 | VS-stage page-table walk is MPT-checked and the exception follows the original access type | All page-table permissions in both stages are granted; the final SPA carrying the VS-stage page table is set R=0 in the MPT; the same walk is then triggered once by a VS-mode **load** and once by a VS-mode **fetch** | The load-triggered attempt reports cause=5 and the fetch-triggered attempt reports cause=1, i.e. the exception follows the **original access type**, not the implicit load type; neither is a guest page fault | `norm:mpt_implicit_stage_walk` |
| HCROSS-SMMPT-06 | G-stage page-table walk is MPT-checked | The SPA carrying the G-stage page table (the `hgatp` root or a mid level) is set R=0 in the MPT, and a G-stage walk is triggered with an HLV load from HS-mode (`hgatp` active, V=0) | Load access fault (cause=5). HLV is used instead of an explicit VS-mode access for the same reason as HCROSS-PMP-06: it avoids the trampoline fetch faulting on entry to VS with no way to recover | `norm:mpt_implicit_stage_walk`, `norm:mpt_same_as_stage_trans` |
| HCROSS-SMMPT-07 | Implicit walks are permission-checked as an implicit load (an R-only page-table page still supports a fetch-type access) | The SPA carrying the VS-stage page table is set **R-only** (W=0, X=0) in the MPT, and a VS-mode fetch of a VA mapped through that page table is executed | The fetch succeeds (the page-table page needs only R for the implicit read), and does not fail because that page has X=0; as a control, setting the same page to X-only (R=0) must make the identical fetch report cause=1 | `norm:mpt_implicit_stage_walk` |

#### Group 7.3: MXR and HLVX Cannot Override the MPT

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMMPT-08 | vsstatus.MXR=1 cannot override the MPT | The target page has X=1, R=0 in both translation stages and likewise R=0/X=1 in the MPT; a VS-mode load is first attempted with `vsstatus.MXR=0` and then with `vsstatus.MXR=1` | With MXR=0 the load reports a translation-level load page fault (cause=13); with MXR=1 the translation permits reading an execute-only page, so the only remaining rejection is the MPTE and the load reports a load access fault (cause=5) | `norm:mpt_mxr_hlvx_no_override` |
| HCROSS-SMMPT-09 | HLVX cannot override the MPT | The target page has X=1, R=0, U=1 in both translation stages and R=0/X=1 in the MPT; with `hstatus.SPVP=0` (VU effective privilege) HS-mode executes HLVX on that page | Load access fault (cause=5). Verify first that HLVX succeeds while the MPT grants R (sanity), then that it fails with R withdrawn, then that it succeeds again after R is restored — the same three-step attribution isolation as HCROSS-PMP-08 | `norm:mpt_mxr_hlvx_no_override`, `norm:hlsv_priv` |

#### Group 7.4: Exception Reporting and the Virtualized Context

| Test ID | Test Name | Test Description | Expected Result | Spec Reference |
|---------|-----------|------------------|-----------------|----------------|
| HCROSS-SMMPT-10 | An MPT access fault is not converted into a guest page fault, and the virtualized origin is reported correctly | Reuse the rejection configuration of 01~04 and trigger it under both an "undelegated" and an "`hedeleg`/`medeleg` delegated to HS" configuration | Undelegated: delivered to M-mode with cause in {1,5,7} and `mstatus.MPV==1`. Delegated: delivered to HS-mode with the same cause and `hstatus.SPV==1`. In no case does the cause fall in {20,21,23}, since the page-fault to guest-page-fault conversion of `norm:H_vm_gpatrans` does not cover access faults | `norm:mpt_same_as_stage_trans`, `norm:hstatus_spv_op` |

> [!NOTE]
> - The key assertion of this group is structurally identical to Group 5 (PMP): an MPT violation yields an **access fault** (1/5/7), not a page fault (12/13/15) or a guest page fault (20/21/23), because two-stage translation already succeeded and the failure occurs in the physical-address permission check that follows it.
> - HCROSS-SMMPT-05 is the highest-resolution case in the group: `norm:mpt_implicit_stage_walk` explicitly requires the permission check to be an implicit load/store while the exception is reported for the original access type, so the very same denied walk must yield **different causes** (5 and 1) depending on whether a load or a fetch triggered it. An implementation reporting one cause for both does not conform to the SPEC; the case must stay FAIL and be reported, never relaxed.
> - The positive/negative pair of HCROSS-SMMPT-07 (R-only lets a fetch-type walk through, X-only rejects it) rules out the common implementation error of checking the implicit access against the original access type. Note that W-only cannot serve as the negative side because XWR=010 is a reserved encoding (`norm:mpte_xwr_enc`), so X-only (100) is used instead.
> - When tightening an MPT entry for a page-table page, confirm that the page does not carry any mapping the test environment itself needs (trampoline, stack, MPT tables); otherwise the failure mode seen in the Smsd suite reappears, where the stimulus faults on its own instruction fetch outside the assertion window and aborts the whole run. The construction order must be: build and verify all mappings first, then tighten the target page, then trigger the checked access.
> - `MFENCE.PA` is required after any MPT modification; if two-stage page tables were modified as well, `SFENCE.VMA`/`HFENCE.GVMA` are additionally required to synchronize translation caches. The two kinds of synchronization are not interchangeable.
> - No runtime probing of hardware capability (rule 6): the presence of H, Smmpt and Svinval is taken from compile-time macros, and the MPT mode (Smmpt43/52/64) from the config declaration; a WARL readback may serve only as a case's own verification assertion.
> - Suggested implementation: a standalone suite `Hypervisor_Smmpt` with `ENABLE_HYP=1`, `ENABLE_VM=1`, `ENABLE_SMMTT=1` and `ENABLE_PMP=1`; its `kernel.ld` must provide both a 32 MiB-aligned MPT test region and a separate page-table pool.

---

## Test Priorities

| Priority | Test Group | Covered Test IDs | Rationale |
|----------|------------|------------------|-----------|
| P1 (Important) | Group 4 (Smstateen) | HCROSS-SMSTA-01~14 | hstateen control and VS/VU-mode exception behavior are key guarantees of Hypervisor state isolation |
| P1 (Important) | Group 1 (Smcsrind) | HCROSS-SMCSRIND-01~08 | mstateen0[60] access control over virtualization CSRs (vsiselect/vsireg*) is a key guarantee of security isolation |
| P1 (Important) | Group 2.2 (hstateen0.CTR) | HCROSS-SMCTR-02~09 | hstateen0.CTR control over VS-mode CTR access is a guarantee of virtualization state isolation |
| P1 (Important) | Group 2.1/2.4 (mstateen0.CTR V=1) | HCROSS-SMCTR-13~17 | the V=1 gating branch of mstateen0.CTR=0 and continued implicit updates are key guarantees of M-level isolation |
| P2 (Recommended) | Group 2.1 (mstateen0.CTR Hyp) | HCROSS-SMCTR-01 | mstateen0.CTR blocking of vsctrctl |
| P2 (Recommended) | Group 2.3 (MTE Hyp) | HCROSS-SMCTR-10~12 | MTE external trap recording behavior in VS/VU-mode |
| P1 (Important) | Group 5.1/5.2 (PMP intersection) | HCROSS-PMP-01~06 | `norm:H_pmp` and `norm:pmp_with_paging` are the last line of defense of guest memory isolation; the exception type distinction between explicit accesses and implicit page-table walks is a frequent implementation error point |
| P2 (Recommended) | Group 5.3/5.4 (PMP synchronization and HLVX) | HCROSS-PMP-07~08 | translation cache PMP attribute synchronization and HLVX boundary behavior; dependent on implementation cache structures and relatively platform-specific |
| P1 (Important) | Group 7.1/7.2 (MPT intersection) | HCROSS-SMMPT-01~07 | `norm:mpt_same_as_stage_trans` and `norm:mpt_implicit_stage_walk` are the last layer of guest physical memory isolation; "an implicit walk reports the exception for the original access type" is a frequent implementation error point |
| P1 (Important) | Group 6.1/6.2 (SDID fence synchronization) | HCROSS-SMSD-01/02/04/05 | effective VS ASID / VMID = SDID + ASID/VMID is the base semantics of translation isolation across supervisor domains, and currently has no coverage anywhere in the tree |
| P2 (Recommended) | Group 7.3/7.4 (MXR/HLVX and exception reporting) | HCROSS-SMMPT-08~10 | boundary behavior and virtualized-context marking; depends on the two-stage translation infrastructure |
| P2 (Recommended) | Group 6.3 (Svinval variants and fence legality) | HCROSS-SMSD-07/08 | depends on Svinval; the legality case rules out "SDID augmentation misimplemented as a change to the encoding or privilege requirements" |
| P3 (Diagnostic only) | Group 6 isolation observations | HCROSS-SMSD-03/06 | the outcome is not a conformance verdict; it only documents the implementation's translation-cache tagging behavior in the report |

> Note: For the test cases of Smcntrpmf (Group 3) (PMF-CSR-05, PMF-CYC-08/09, PMF-INS-06/07, PMF-CTR-04, HCROSS-PMF-01), it is recommended to follow the priorities in `Smcntrpmf_test_plan.md`.

---

## Key Considerations

1. **Extension detection**: All tests must detect the availability of the required extensions (H, Smcsrind, Smctr, Smcntrpmf, Smstateen, etc.); if unavailable, TEST_SKIP. Group 2 (Smctr) in particular is gated by compile-time capability macros (`H_AVAILABLE`/`SMCTR_AVAILABLE`) with no runtime probing; see that group's NOTE.

2. **state-enable hierarchy control**: `mstateen` controls HS-mode and below's access to extension state (raising illegal-instruction), while `hstateen` controls VS/VU-mode access (raising virtual-instruction). The two operate independently; when M-mode grants access (mstateen=1) but HS-mode does not (hstateen=0), VS/VU-mode raises virtual-instruction (cause=22).

3. **M-mode is not controlled by state-enable**: state-enable CSRs only affect privilege levels lower than M-mode; M-mode's own accesses are not affected.

4. **Distinguishing virtual-instruction from illegal-instruction**: Test assertions must use accurate cause constants.

5. **Exception type distinction of the PMP intersection**: regardless of explicit accesses or implicit page-table walks, PMP violations report access faults (1/5/7); guest page faults (20/21/23) arise only from translation failures themselves (invalid page-table entries/insufficient permissions), and the page fault→guest page fault conversion of `norm:H_vm_gpatrans` does not cover access faults. After modifying PMP, synchronization fences (SFENCE.VMA and HFENCE.GVMA) must be executed per the specification.

6. **SDID fence cases may only assert the forward synchronization**: after a PTE modification with no fence executed in the owning domain, an implementation may use either the old cached translation or the new one, and both conform. Group 6 therefore always asserts "after the fence the change must become visible", while the cross-SDID "was not invalidated" direction is recorded as a diagnostic only (HCROSS-SMSD-03/06) and must never be written as an ASSERT. This constraint shares its origin with the NOTE of HCROSS-PMP-07 in Group 5.3.

7. **Attribution isolation between the MPT and PMP intersections**: violations of both yield access faults and cannot be told apart by cause. The Group 7 prerequisites require PMP to be fully granted (`PMP_ENTRY_FULL(PMP_RWX)`) so the MPT is the only possible rejection source; Group 5 requires the converse, i.e. the MPT fully granted. When constructing a NAPOT region the base must be naturally aligned to its size — `pmp_encode_napot()` now reports an error and refuses to program the entry when the base is misaligned, after an incident where a 32 KiB-aligned base requesting a 256 KiB NAPOT shifted the window downwards and swept the top of the M-mode stack into a locked deny entry.

8. **The MPT baseline must be established before any tightening**: once a non-Bare `mmpt` is active, every VS/VU/S/U-mode access (including the stimulus code's own instruction fetches and stack accesses) goes through an MPT walk. Any Group 6/Group 7 case that activates an MPT must therefore first install a level-1 RWX leaf covering the 32 MiB block holding the firmware and stacks, and place the test-target region in a different pn[1] slot; otherwise the stimulus faults on its own instruction fetch outside the assertion window and aborts the entire run, which is what actually happened in the Smsd suite.

---

## References

- `hypervisor.adoc` — RISC-V Hypervisor Extension, Version 1.0
- `smstateen.adoc` — Smstateen Extension Specification
- `smcsrind.adoc` — Smcsrind/Sscsrind Extension for Indirect CSR Access
- `smctr.adoc` — Smctr (Control Transfer Records - Machine-level) Extension
- `smcntrpmf.adoc` — Smcntrpmf (Cycle and Instret Privilege Mode Filtering) Extension
- `smcdeleg.adoc` — Smcdeleg and Ssccfg Counter Delegation Extensions
- `machine.adoc` — Machine-Level ISA (including the PMP chapter and pmp-vmem: interaction of PMP with paging)
- `SPEC/riscv-smmtt/chapter3.adoc` — Smsd: Supervisor Domains (including the "Extension to Behavior of Memory-Management Fences" section, SDID augmentation of ASID/VMID)
- `SPEC/riscv-smmtt/chapter4.adoc` — Smmpt: Machine-mode Memory Protection Table (including MPT checking isomorphic to VS/G-stage translation, permission determination for implicit accesses, and MXR/HLVX not overriding MPTE permissions)
- PMP chapter (within `machine.adoc`) — Physical Memory Protection
- `DOCS/testplan/Smcsrind_test_plan.md` — Smcsrind Machine Mode test plan
- `DOCS/testplan/Smctr_test_plan.md` — Smctr Machine Mode test plan
- `DOCS/testplan/Smcntrpmf_test_plan.md` — Smcntrpmf standalone test plan
- `DOCS/testplan/Smstateen_test_plan.md` — Smstateen standalone test plan
- `DOCS/testplan/Smcdeleg_test_plan.md` — Smcdeleg extension test plan (Machine Mode)
- `DOCS/testplan/pmp_test_plan.md` — PMP standalone test plan (non-Hypervisor scenarios)
- `DOCS/testplan/Smepmp_test_plan.md` — Smepmp standalone test plan (non-Hypervisor scenarios)
- `DOCS/testplan/Hypervisor_CSR_test_plan.md` — Hypervisor CSR subset test plan
- `DOCS/testplan/Hypervisor_Interrupts_test_plan.md` — Hypervisor interrupts subset test plan
- `DOCS/testplan/Hypervisor_Exceptions_test_plan.md` — Hypervisor exceptions and trap subset test plan
- `DOCS/testplan/Hypervisor_2_stage_test_plan.md` — Two-stage translation test plan
- `DOCS/testplan/Hypervisor_gstage_test_plan.md` — G-stage standalone test plan
- `DOCS/testplan/smmtt_smsd_test_plan.md` — Smsd standalone test plan (non-Hypervisor scenarios; its FENCE-03/04/07/08 are taken over by Group 6 of this plan)
- `DOCS/testplan/smmtt_smmpt_test_plan.md` — Smmpt standalone test plan (non-Hypervisor scenarios; its XACT-02/05/06 are taken over by Group 7 of this plan, and the VS-mode variant of XACT-01 is HCROSS-SMMPT-08)
- `ideas/hypervisor_gap.md` — Hypervisor test gap analysis

---

## Appendix A: Specification Point Coverage Matrix

The following table indicates which test cases cover each specification point in the "Covered Specification Points" section. Only the norm points directly cited by each Group of this plan are listed; some norm points listed in the main table (such as `hstateen_sstateen_zero_initialization` and `hcounteren_vs_vu_control`) are foundational norm points shared by multiple Groups.

| Norm ID | Covered Test IDs |
|---------|------------------|
| `norm:hstateen_sstateen_zero_initialization` | HCROSS-SMSTA-01 |
| `norm:mstateen_lower_priv_roz` | HCROSS-SMSTA-02 |
| `norm:mstateen_bit_63_op` | HCROSS-SMSTA-03 |
| `norm:mstateen_bit_63_roz` | HCROSS-SMSTA-04 |
| `norm:mstateen0_se0_op` | HCROSS-SMSTA-05, HCROSS-SMSTA-06 |
| `norm:mstateen0_envcfg_op` | HCROSS-SMSTA-07 |
| `norm:mstateen0_csrind_op` | HCROSS-SMSTA-08 |
| `norm:mstateen0_imsic_op` | HCROSS-SMSTA-09 |
| `norm:mstateen0_context_op` | HCROSS-SMSTA-10 |
| `norm:mstateen0_p1p13_op` | HCROSS-SMSTA-11, HCROSS-SMSTA-12 |
| `norm:stateen_illegal_state_access` | HCROSS-SMSTA-13, HCROSS-SMSTA-14 |
| `norm:sscsrind_csrs_access_control` | HCROSS-SMCSRIND-01~08 (see the Sscsrind Group of `Hypervisor_Ss_test_plan.md` for the same-source verification from the VS-mode perspective; the same rule is also stated in `smcdeleg.adoc`, migrated in from `Smcdeleg_test_plan.md`) |
| `norm:hypervisor_impl_csrs_access_control` | HCROSS-SMCSRIND-09~11 (see the Sscsrind Group of `Hypervisor_Ss_test_plan.md` for the same-source verification from the VS-mode perspective) |
| `norm:mstateen_ctr0_except1` | HCROSS-SMCTR-01, HCROSS-SMCTR-13 |
| `norm:mstateen_ctr0_except2` | HCROSS-SMCTR-14, HCROSS-SMCTR-15 |
| `norm:mstateen_ctr0_except3` | HCROSS-SMCTR-16 |
| `norm:mstateen_ctr0_qualified_transfer` | HCROSS-SMCTR-17 |
| `norm:hstateen_ctr` | HCROSS-SMCTR-02, HCROSS-SMCTR-03, HCROSS-SMCTR-04~09 |
| `norm:hstateen_vs` | HCROSS-SMCTR-04~08 (see the Ssctr Group of `Hypervisor_Ss_test_plan.md` for the same-source verification from the VS-mode perspective) |
| `norm:hstateen0_CTR0-V1_op` | HCROSS-SMCTR-09 |
| `norm:exttrap_vsm` | HCROSS-SMCTR-10 |
| `norm:exttrap_vum` | HCROSS-SMCTR-11, HCROSS-SMCTR-12 |
| `norm:exttrap_implreq` | HCROSS-SMCTR-10~12 (vsctrctl.STE implementation prerequisite) |
| `norm:exttrap_ctrtarget0` | HCROSS-SMCTR-10, HCROSS-SMCTR-11 (ctrtarget.PC=0 in external trap records) |
| `norm:unimplemented_mode_bits` | PMF-CSR-05 |
| `norm:counter_inhibited_behavior` | PMF-CYC-08, PMF-CYC-09, PMF-INS-06, PMF-INS-07, HCROSS-PMF-01 |
| `hcounteren_vs_vu_control` | PMF-CTR-04, HCROSS-PMF-01 |
| `norm:H_pmp` | HCROSS-PMP-01~06 (see GBARE-04 of `Hypervisor_gstage_test_plan.md` and TS-PMP-01 of `Hypervisor_2_stage_test_plan.md` for the basic scenarios) |
| `norm:pmp_with_paging` | HCROSS-PMP-05, HCROSS-PMP-06 |
| `norm:pmp_sfence_required` | HCROSS-PMP-07 |
| `hyp_hfence_gvma_pmp_sync` | HCROSS-PMP-07 |
| `norm:hgatp_mode_bare` | — (the basic scenarios are covered by GBARE-04/05 of `Hypervisor_gstage_test_plan.md`; this plan does not create duplicate cases) |
| `hlvx_pmp_override` | HCROSS-PMP-08 |
| `norm:hlsv_priv` | HCROSS-PMP-08 (VU effective privilege premise), HCROSS-SMMPT-09 |
| `norm:hstatus_spv_op` | the SPV/MPV assertion premise of all PMP violation cases in Group 5.1/5.2; HCROSS-SMMPT-10 |
| `norm:smsd_fence_scope` | HCROSS-SMSD-07, HCROSS-SMSD-08 |
| `norm:smsd_asid_vmid_augment` | HCROSS-SMSD-01, HCROSS-SMSD-02, HCROSS-SMSD-04, HCROSS-SMSD-08 |
| `norm:smsd_eff_vs_asid` | HCROSS-SMSD-01, HCROSS-SMSD-03 (diagnostic) |
| `norm:smsd_eff_vmid` | HCROSS-SMSD-04, HCROSS-SMSD-05, HCROSS-SMSD-06 (diagnostic) |
| `norm:mpt_same_as_stage_trans` | HCROSS-SMMPT-01~04, HCROSS-SMMPT-06, HCROSS-SMMPT-10 |
| `norm:mpt_implicit_stage_walk` | HCROSS-SMMPT-05, HCROSS-SMMPT-06, HCROSS-SMMPT-07 |
| `norm:mpt_mxr_hlvx_no_override` | HCROSS-SMMPT-08, HCROSS-SMMPT-09 |
