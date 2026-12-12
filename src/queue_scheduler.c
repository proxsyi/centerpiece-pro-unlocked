/*
 * DECOMPILER OUTPUT -- NOT VENDOR SOURCE.
 *
 * Reverse-engineered pseudocode produced by Ghidra 12.1.4's decompiler from
 * the Finalmouse Centerpiece Pro keyboard MCU firmware image:
 *   cp-pro-mcu-0.6.2-362dfdd.bin
 *   SHA-256 9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43
 * See top-level README.md for full provenance, hash confirmation against the
 * live CDN, and limitations.
 *
 * Caveats (apply to every function in this file; see prior static analysis
 * reports under the sibling Cpro project's research/ directory for detail):
 *   - Literal pool values may be misdecoded as immediates or vice versa.
 *   - Call-graph closure is incomplete; indirect/computed calls, callback
 *     tables and interrupt-driven paths are not fully resolved.
 *   - Thumb-mode, zero-linked (image loaded at address 0) addressing is an
 *     assumption supported by vector analysis, not confirmed physical
 *     memory mapping.
 *   - Function boundaries, names and types are Ghidra's inference, not
 *     original symbols; FUN_xxxxxxxx names are Ghidra defaults.
 *   - No device interaction, flashing, reset, recovery, or firmware
 *     execution occurred in producing this file.
 */

/* Module semantics (established by prior static analysis research):
 *   - RTOS-like queue copy/scheduler helper 0x13dc4/0x13e74
 *   - conditional event producer 0x1b37c and driver-operation table entries 0x1b378/0x1b590
 *   - queue helper traces 0x14678/0x14488
 *   - queue helper traces 0x1d714/0x1d64a/0x1dbc6
 *   - untraced tail target 0xbf0c
 *
 * This file groups every Ghidra-recognized function (44 found) whose entry
 * point falls inside the address ranges above. If a documented dispatch
 * region looks sparse here, that means generic full auto-analysis did not
 * recognize the whole documented span as a discrete function -- e.g. a
 * jump-table-driven dispatcher whose case table was classified as data,
 * or code reachable only via an indirect/computed branch. This matches
 * caveats already on record in the cited research reports (some regions
 * required manual seeding with custom Ghidra scripts to disassemble at
 * all). The surrounding bytes still exist in firmware/*.bin and in the
 * neighboring module_*.c file for this address window; they were simply
 * not emitted as a separate decompiled function here.
 */

/* ============================================================================
 * address:  0x0000bf0c
 * name:     arch_swap
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 arch_swap(undefined4 param_1)

{
  bool bVar1;
  int iVar2;
  undefined4 uVar3;
  int iVar4;
  
  iVar2 = DAT_0000bf38;
  iVar4 = *(int *)(DAT_0000bf38 + 8);
  uVar3 = *DAT_0000bf3c;
  *(undefined4 *)(iVar4 + 0x88) = param_1;
  *(undefined4 *)(iVar4 + 0x8c) = uVar3;
  *(uint *)(DAT_0000bf40 + 4) = *(uint *)(DAT_0000bf40 + 4) | 0x10000000;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(0);
  }
  InstructionSynchronizationBarrier(0xf);
  return *(undefined4 *)(*(int *)(iVar2 + 8) + 0x8c);
}

/* ============================================================================
 * address:  0x0000bf44
 * name:     z_arm_pendsv
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_arm_pendsv(void)

{
  char cVar1;
  bool bVar2;
  uint uVar3;
  int iVar4;
  undefined4 *puVar5;
  int iVar6;
  undefined4 unaff_r4;
  undefined4 unaff_r5;
  undefined4 unaff_r6;
  undefined4 unaff_r7;
  undefined4 unaff_r8;
  undefined4 unaff_r9;
  undefined4 unaff_r10;
  undefined4 unaff_r11;
  undefined4 uVar7;
  byte unaff_lr;
  undefined4 unaff_s16;
  undefined4 unaff_s17;
  undefined4 unaff_s18;
  undefined4 unaff_s19;
  undefined4 unaff_s20;
  undefined4 unaff_s21;
  undefined4 unaff_s22;
  undefined4 unaff_s23;
  undefined4 unaff_s24;
  undefined4 unaff_s25;
  undefined4 unaff_s26;
  undefined4 unaff_s27;
  undefined4 unaff_s28;
  undefined4 unaff_s29;
  undefined4 unaff_s30;
  undefined4 unaff_s31;
  
  iVar4 = DAT_0000bfd0;
  iVar6 = *(int *)(DAT_0000bfd0 + 8);
  *(byte *)(iVar6 + 0xd1) = unaff_lr;
  uVar7 = getProcessStackPointer();
  *(undefined4 *)(iVar6 + 0x30) = unaff_r4;
  *(undefined4 *)(iVar6 + 0x34) = unaff_r5;
  *(undefined4 *)(iVar6 + 0x38) = unaff_r6;
  *(undefined4 *)(iVar6 + 0x3c) = unaff_r7;
  *(undefined4 *)(iVar6 + 0x40) = unaff_r8;
  *(undefined4 *)(iVar6 + 0x44) = unaff_r9;
  *(undefined4 *)(iVar6 + 0x48) = unaff_r10;
  *(undefined4 *)(iVar6 + 0x4c) = unaff_r11;
  *(undefined4 *)(iVar6 + 0x50) = uVar7;
  if ((unaff_lr & 0x10) == 0) {
    *(undefined4 *)(iVar6 + 0x90) = unaff_s16;
    *(undefined4 *)(iVar6 + 0x94) = unaff_s17;
    *(undefined4 *)(iVar6 + 0x98) = unaff_s18;
    *(undefined4 *)(iVar6 + 0x9c) = unaff_s19;
    *(undefined4 *)(iVar6 + 0xa0) = unaff_s20;
    *(undefined4 *)(iVar6 + 0xa4) = unaff_s21;
    *(undefined4 *)(iVar6 + 0xa8) = unaff_s22;
    *(undefined4 *)(iVar6 + 0xac) = unaff_s23;
    *(undefined4 *)(iVar6 + 0xb0) = unaff_s24;
    *(undefined4 *)(iVar6 + 0xb4) = unaff_s25;
    *(undefined4 *)(iVar6 + 0xb8) = unaff_s26;
    *(undefined4 *)(iVar6 + 0xbc) = unaff_s27;
    *(undefined4 *)(iVar6 + 0xc0) = unaff_s28;
    *(undefined4 *)(iVar6 + 0xc4) = unaff_s29;
    *(undefined4 *)(iVar6 + 200) = unaff_s30;
    *(undefined4 *)(iVar6 + 0xcc) = unaff_s31;
  }
  puVar5 = DAT_0000bfd4;
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  iVar6 = *(int *)(iVar4 + 0x18);
  *(int *)(iVar4 + 8) = iVar6;
  *puVar5 = 0x8000000;
  *DAT_0000bfd8 = *(undefined4 *)(iVar6 + 0x84);
  uVar7 = *(undefined4 *)(iVar6 + 0x88);
  *(undefined4 *)(iVar6 + 0x88) = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(uVar7);
  }
  cVar1 = isThreadModePrivileged();
  isUsingMainStack();
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setThreadModePrivileged(cVar1 == '\x01');
    bVar2 = (bool)isThreadMode();
    if (bVar2) {
      cVar1 = isUsingMainStack();
      setStackMode(cVar1 == '\x01');
    }
  }
  InstructionSynchronizationBarrier(0xf);
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setProcessStackPointer(*(undefined4 *)(iVar6 + 0x50));
  }
  return;
}

/* ============================================================================
 * address:  0x0000bfdc
 * name:     z_arm_svc
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_arm_svc(void)

{
  undefined4 uVar1;
  uint unaff_lr;
  
  if ((unaff_lr & 4) == 0) {
    uVar1 = getMainStackPointer();
  }
  else {
    uVar1 = getProcessStackPointer();
  }
  tailcall_helper_with_stack_word0_and_stack_pointer((undefined4 *)uVar1);
  return uVar1;
}

/* ============================================================================
 * address:  0x0000bffc
 * name:     write_irq_priority_byte_by_signed_index
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_irq_priority_byte_by_signed_index(int param_1,uint param_2)

{
  uint uVar1;
  int iVar2;
  
  uVar1 = param_2 << 5;
  if (param_1 >= 0) {
    iVar2 = 0xe000e400 + param_1;
  }
  else {
    iVar2 = DAT_0000c020 + (param_1 & 0xf);
  }
  *(undefined1 *)iVar2 = (undefined1)uVar1;
  return;
}

/* ============================================================================
 * address:  0x00013c48
 * name:     z_setup_new_thread
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_setup_new_thread(int param_1,int param_2,int param_3,undefined4 param_4,undefined4 param_5,
                undefined4 param_6,undefined4 param_7,undefined1 param_8,undefined1 param_9)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  
  *(int *)(param_1 + 0x58) = param_1 + 0x58;
  *(int *)(param_1 + 0x5c) = param_1 + 0x58;
  *(undefined1 *)(param_1 + 0xc) = param_9;
  uVar4 = param_3 + 7U & 0xfffffff8;
  *(undefined1 *)(param_1 + 0xd) = 4;
  iVar5 = param_2 + uVar4;
  *(undefined1 *)(param_1 + 0xe) = param_8;
  *(undefined4 *)(param_1 + 0x18) = 0;
  *(undefined4 *)(param_1 + 0x1c) = 0;
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined1 *)(param_1 + 0xf) = 0;
  iVar1 = copy_header_into_aligned_buffer_offset_and_zero_remainder(param_1,iVar5);
  uVar2 = iVar1 + 7U & 0xfffffff8;
  *(uint *)(param_1 + 0x7c) = uVar2;
  *(int *)(param_1 + 0x74) = param_2;
  *(uint *)(param_1 + 0x78) = uVar4;
  iVar5 = iVar5 - uVar2;
  arch_new_thread(param_1,param_2,iVar5,param_4,param_5,param_6,param_7);
  iVar1 = DAT_00013cc8;
  *(undefined4 *)(param_1 + 0x54) = 0;
  iVar1 = *(int *)(iVar1 + 8);
  *(undefined1 *)(param_1 + 0x70) = 0;
  uVar3 = 0;
  if (iVar1 != 0) {
    uVar3 = *(undefined4 *)(iVar1 + 0x80);
  }
  *(undefined4 *)(param_1 + 0x80) = uVar3;
  return iVar5;
}

/* ============================================================================
 * address:  0x00013ccc
 * name:     z_impl_k_thread_create
 * size:     84 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_impl_k_thread_create(int param_1)

{
  undefined4 in_stack_00000000;
  undefined4 in_stack_00000004;
  undefined4 in_stack_00000008;
  undefined4 in_stack_0000000c;
  undefined4 in_stack_00000010;
  int in_stack_00000018;
  int in_stack_0000001c;
  undefined4 uVar1;
  
  uVar1 = 0;
  z_setup_new_thread();
  if (in_stack_0000001c != -1 || in_stack_00000018 != -1) {
    if (in_stack_0000001c == 0 && in_stack_00000018 == 0) {
      z_impl_k_thread_resume(param_1);
    }
    else {
      z_add_timeout(param_1 + 0x18,DAT_00013d20,in_stack_00000018,in_stack_0000001c,in_stack_00000000
                   ,in_stack_00000004,in_stack_00000008,in_stack_0000000c,in_stack_00000010,uVar1);
    }
  }
  return param_1;
}

/* ============================================================================
 * address:  0x00013d24
 * name:     z_init_static_threads
 * size:     152 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_init_static_threads(void)

{
  bool bVar1;
  uint uVar2;
  int *piVar3;
  int *piVar4;
  undefined4 uVar5;
  
  piVar3 = DAT_00013db4;
  piVar4 = DAT_00013db0;
  while (piVar4 < piVar3) {
    z_setup_new_thread(*piVar4,piVar4[1],piVar4[2],piVar4[3],piVar4[4],piVar4[5],piVar4[6],piVar4[7],
                 piVar4[8],piVar4[9]);
    *(int **)(*piVar4 + 0x54) = piVar4;
    piVar4 = piVar4 + 0xc;
  }
  z_sched_lock();
  uVar5 = DAT_00013db8;
  for (piVar4 = DAT_00013db0; piVar4 < piVar3; piVar4 = piVar4 + 0xc) {
    if (piVar4[0xb] != -1 || piVar4[10] != -1) {
      if (piVar4[10] == 0 && piVar4[0xb] == 0) {
        z_impl_k_thread_resume();
      }
      else {
        z_add_timeout(*piVar4 + 0x18,uVar5);
      }
    }
  }
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  *(char *)(*(int *)(DAT_00014798 + 8) + 0xf) = *(char *)(*(int *)(DAT_00014798 + 8) + 0xf) + '\x01'
  ;
  update_cache(0);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  arch_irq_unlock(uVar5);
  return;
}

/* ============================================================================
 * address:  0x00013dbc
 * name:     return_constant_0x03050000
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_constant_0x03050000(void)

{
  return DAT_00013dc0;
}

/* ============================================================================
 * address:  0x00013dc4
 * name:     z_impl_k_msgq_put
 * size:     172 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_msgq_put(int param_1,undefined4 param_2,int param_3,int param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  int iVar6;
  
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(uint *)(param_1 + 0x20) < *(uint *)(param_1 + 0xc)) {
    iVar6 = param_1;
    uVar4 = param_2;
    iVar3 = z_unpend_first_thread();
    if (iVar3 != 0) {
      copy_bytes(*(undefined4 *)(iVar3 + 0x14),param_2,*(undefined4 *)(param_1 + 8));
      *(undefined4 *)(iVar3 + 0x8c) = 0;
      z_ready_thread(iVar3);
      reschedule(param_1 + 8,uVar5);
      return 0;
    }
    copy_bytes(*(undefined4 *)(param_1 + 0x1c),param_2,*(undefined4 *)(param_1 + 8));
    iVar3 = *(int *)(param_1 + 0x1c) + *(int *)(param_1 + 8);
    *(int *)(param_1 + 0x1c) = iVar3;
    if (iVar3 == *(int *)(param_1 + 0x14)) {
      *(undefined4 *)(param_1 + 0x1c) = *(undefined4 *)(param_1 + 0x10);
    }
    iVar3 = *(int *)(param_1 + 0x20) + 1;
    *(int *)(param_1 + 0x20) = iVar3;
    remove_head_node_from_dlist_and_signal_poll_event(param_1 + 0x24,0x10,*(int *)(param_1 + 0x14),iVar3,iVar6,uVar4);
    uVar4 = 0;
  }
  else {
    if (param_3 != 0 || param_4 != 0) {
      *(undefined4 *)(*(int *)(DAT_00013e70 + 8) + 0x14) = param_2;
      uVar5 = z_pend_curr(param_1 + 8,uVar5,param_1,param_4,param_3,param_4);
      return uVar5;
    }
    uVar4 = 0xffffffdd;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar4;
}

/* ============================================================================
 * address:  0x00013e74
 * name:     z_impl_k_msgq_get
 * size:     176 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_msgq_get(int param_1,undefined4 param_2,int param_3,int param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  
  uVar6 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar6 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(int *)(param_1 + 0x20) == 0) {
    if (param_3 != 0 || param_4 != 0) {
      *(undefined4 *)(*(int *)(DAT_00013f24 + 8) + 0x14) = param_2;
      uVar6 = z_pend_curr(param_1 + 8,uVar6,param_1,param_4,param_3,param_4,param_3);
      return uVar6;
    }
    uVar3 = 0xffffffdd;
  }
  else {
    copy_bytes(param_2,*(undefined4 *)(param_1 + 0x18),*(undefined4 *)(param_1 + 8),param_4,
                 param_1,param_2);
    iVar4 = *(int *)(param_1 + 0x18) + *(int *)(param_1 + 8);
    *(int *)(param_1 + 0x18) = iVar4;
    if (iVar4 == *(int *)(param_1 + 0x14)) {
      *(undefined4 *)(param_1 + 0x18) = *(undefined4 *)(param_1 + 0x10);
    }
    *(int *)(param_1 + 0x20) = *(int *)(param_1 + 0x20) + -1;
    iVar4 = z_unpend_first_thread(param_1);
    uVar3 = 0;
    if (iVar4 != 0) {
      copy_bytes(*(undefined4 *)(param_1 + 0x1c),*(undefined4 *)(iVar4 + 0x14),
                   *(undefined4 *)(param_1 + 8));
      iVar5 = *(int *)(param_1 + 0x1c) + *(int *)(param_1 + 8);
      *(int *)(param_1 + 0x1c) = iVar5;
      if (iVar5 == *(int *)(param_1 + 0x14)) {
        *(undefined4 *)(param_1 + 0x1c) = *(undefined4 *)(param_1 + 0x10);
      }
      *(int *)(param_1 + 0x20) = *(int *)(param_1 + 0x20) + 1;
      *(undefined4 *)(iVar4 + 0x8c) = 0;
      z_ready_thread(iVar4);
      reschedule(param_1 + 8,uVar6);
      return 0;
    }
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar6);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar3;
}

/* ============================================================================
 * address:  0x00014414
 * name:     move_thread_to_end_of_prio_q
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void move_thread_to_end_of_prio_q(int *param_1)

{
  int iVar1;
  undefined4 *puVar2;
  int *extraout_r1;
  undefined4 *puVar3;
  undefined4 *puVar4;
  
  if (*(char *)((int)param_1 + 0xd) < '\0') {
    *(byte *)((int)param_1 + 0xd) = *(byte *)((int)param_1 + 0xd) & 0x7f;
    sys_dlist_remove();
    param_1 = extraout_r1;
  }
  iVar1 = DAT_00014484;
  *(byte *)((int)param_1 + 0xd) = *(byte *)((int)param_1 + 0xd) | 0x80;
  puVar2 = (undefined4 *)(iVar1 + 0x1c);
  puVar3 = (undefined4 *)*puVar2;
  puVar4 = *(undefined4 **)(iVar1 + 0x20);
  if (puVar3 == puVar2) {
    puVar3 = (undefined4 *)0x0;
  }
  for (; puVar3 != (undefined4 *)0x0; puVar3 = (undefined4 *)*puVar3) {
    if ((*(char *)((int)param_1 + 0xe) != *(char *)((int)puVar3 + 0xe)) &&
       (*(char *)((int)param_1 + 0xe) < *(char *)((int)puVar3 + 0xe))) {
      puVar2 = (undefined4 *)puVar3[1];
      *param_1 = (int)puVar3;
      param_1[1] = (int)puVar2;
      *puVar2 = param_1;
      puVar3[1] = param_1;
      goto LAB_0001446a;
    }
    if (puVar4 == puVar3) break;
  }
  *param_1 = (int)puVar2;
  param_1[1] = (int)puVar4;
  *puVar4 = param_1;
  *(int **)(iVar1 + 0x20) = param_1;
LAB_0001446a:
  update_cache(*(int **)(iVar1 + 8) == param_1);
  return;
}

/* ============================================================================
 * address:  0x00014488
 * name:     ready_thread
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void ready_thread(int *param_1)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  
  iVar1 = DAT_000144ec;
  if (((*(char *)((int)param_1 + 0xd) < '\0') || ((*(byte *)((int)param_1 + 0xd) & 0x1f) != 0)) ||
     (param_1[6] != 0)) {
    return;
  }
  *(byte *)((int)param_1 + 0xd) = *(byte *)((int)param_1 + 0xd) | 0x80;
  puVar2 = (undefined4 *)(iVar1 + 0x1c);
  puVar3 = (undefined4 *)0x0;
  if ((undefined4 *)*puVar2 != puVar2) {
    puVar3 = (undefined4 *)*puVar2;
  }
  puVar4 = *(undefined4 **)(iVar1 + 0x20);
  for (; puVar3 != (undefined4 *)0x0; puVar3 = (undefined4 *)*puVar3) {
    if ((*(char *)((int)param_1 + 0xe) != *(char *)((int)puVar3 + 0xe)) &&
       (*(char *)((int)param_1 + 0xe) < *(char *)((int)puVar3 + 0xe))) {
      puVar2 = (undefined4 *)puVar3[1];
      *param_1 = (int)puVar3;
      param_1[1] = (int)puVar2;
      *puVar2 = param_1;
      puVar3[1] = param_1;
      goto LAB_000144d8;
    }
    if (puVar3 == puVar4) break;
  }
  *param_1 = (int)puVar2;
  param_1[1] = (int)puVar4;
  *puVar4 = param_1;
  *(int **)(iVar1 + 0x20) = param_1;
LAB_000144d8:
  update_cache(0);
  return;
}

/* ============================================================================
 * address:  0x000144f0
 * name:     clear_negative_priority_flag_dequeue_and_update_cache
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_negative_priority_flag_dequeue_and_update_cache(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int extraout_r1;
  int iVar1;
  int extraout_r2;
  
  iVar1 = (int)*(char *)(param_1 + 0xd);
  if (iVar1 < 0) {
    *(byte *)(param_1 + 0xd) = *(byte *)(param_1 + 0xd) & 0x7f;
    sys_dlist_remove();
    param_1 = extraout_r1;
    iVar1 = extraout_r2;
  }
  update_cache(*(int *)(DAT_0001451c + 8) == param_1,param_1,iVar1,param_4);
  return;
}

/* ============================================================================
 * address:  0x00014520
 * name:     pend_locked
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void pend_locked(int param_1,undefined4 param_2,int param_3,int param_4)

{
  add_to_waitq_locked();
  if (param_4 != -1 || param_3 != -1) {
    z_add_timeout(param_1 + 0x18,DAT_0001454c,param_3,param_4);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x000145b0
 * name:     z_pend_curr
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_pend_curr(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = DAT_000145e4;
  *DAT_000145e8 = *(undefined4 *)(DAT_000145e4 + 8);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  pend_locked(*(undefined4 *)(iVar3 + 8),param_3,param_5,param_6);
  arch_swap(param_2);
  return;
}

/* ============================================================================
 * address:  0x00014678
 * name:     reschedule
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void reschedule(undefined4 param_1,int param_2)

{
  bool bVar1;
  uint uVar2;
  
  if (param_2 == 0) {
    uVar2 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar2 = getCurrentExceptionNumber();
      uVar2 = uVar2 & 0x1ff;
    }
    if (uVar2 == 0) {
      if (*(int *)(DAT_00014698 + 0x18) != *(int *)(DAT_00014698 + 8)) {
        arch_swap();
        return;
      }
    }
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(param_2);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001469c
 * name:     z_impl_k_thread_resume
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_thread_resume(int param_1)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if ((int)((uint)*(byte *)(param_1 + 0xd) << 0x1d) < 0) {
    *(byte *)(param_1 + 0xd) = *(byte *)(param_1 + 0xd) & 0xfb;
    ready_thread();
    reschedule(DAT_000146d4,uVar3);
    return;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x000146d8
 * name:     z_impl_k_thread_suspend
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_thread_suspend(int param_1)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  
  z_abort_timeout(param_1 + 0x18);
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(char *)(param_1 + 0xd) < '\0') {
    *(byte *)(param_1 + 0xd) = *(byte *)(param_1 + 0xd) & 0x7f;
    sys_dlist_remove(param_1);
  }
  iVar3 = DAT_00014738;
  iVar4 = *(int *)(DAT_00014738 + 8);
  *(byte *)(param_1 + 0xd) = *(byte *)(param_1 + 0xd) | 0x10;
  update_cache(iVar4 == param_1);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(int *)(iVar3 + 8) != param_1) {
    return;
  }
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  arch_irq_unlock(uVar5);
  return;
}

/* ============================================================================
 * address:  0x0001b37c
 * name:     complete_usb_endpoint_transfer_and_notify
 * size:     422 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 complete_usb_endpoint_transfer_and_notify(int param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  code *pcVar2;
  bool bVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  undefined4 uVar10;
  uint uVar11;
  int iVar12;
  uint local_2c;
  undefined4 local_28;
  undefined4 local_24;
  
  uVar6 = (param_2 & 0xf) << 1;
  uVar1 = param_2 >> 7;
  uVar7 = uVar6 | uVar1;
  if (0xc < uVar7) {
    bVar3 = (bool)isCurrentModePrivileged();
    if (bVar3) {
      getBasePriority();
    }
    bVar3 = (bool)isCurrentModePrivileged();
    if ((bVar3) && (uVar1 = getBasePriority(), uVar1 == 0 || 0x20 < uVar1)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
                    /* WARNING: Does not return */
    pcVar2 = (code *)software_udf(0xff,0x1b520);
    local_2c = param_2;
    local_28 = param_3;
    local_24 = param_4;
    (*pcVar2)();
  }
  uVar10 = 0;
  bVar3 = (bool)isCurrentModePrivileged();
  if (bVar3) {
    uVar10 = getBasePriority();
  }
  bVar3 = (bool)isCurrentModePrivileged();
  if ((bVar3) && (uVar5 = getBasePriority(), uVar5 == 0 || 0x20 < uVar5)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if ((int)((uint)*(byte *)(uVar7 * 0x1c + param_1 + 0x21) << 0x1a) < 0) {
    iVar9 = *(int *)(param_1 + 0x164);
    iVar8 = (int)(short)uVar7;
    iVar12 = uVar7 * 8 + 4;
    if (((*(int *)(iVar9 + iVar8 * 8) < 0) && (*(int *)(iVar9 + iVar8 * 8) << 3 < 0)) ||
       ((*(int *)(iVar9 + iVar12) < 0 && (*(int *)(iVar9 + iVar12) << 3 < 0)))) {
      iVar4 = uVar7 * 0x1c + param_1;
      *(byte *)(iVar4 + 0x22) = *(byte *)(iVar4 + 0x22) | 8;
    }
    uVar5 = 1 << (uVar6 | uVar1 & 0xff);
    if (**(int **)(param_1 + 0x160) << 0xf < 0) {
      do {
        iVar9 = *(int *)(param_1 + 0x160);
        if (*(int *)(*(int *)(param_1 + 0x164) +
                    (((*(uint *)(iVar9 + 0x18) & uVar5) >> (uVar6 | uVar1 & 0xff)) + iVar8 * 2) * 4)
            < 0) {
          *(uint *)(iVar9 + 0x14) = *(uint *)(iVar9 + 0x14) | uVar5;
          iVar9 = *(int *)(param_1 + 0x160);
          do {
            if ((*(uint *)(iVar9 + 0x14) & uVar5) == 0) break;
          } while (*(int *)(*(int *)(param_1 + 0x164) +
                           (((*(uint *)(iVar9 + 0x18) & uVar5) >> (uVar6 | uVar1 & 0xff)) +
                           iVar8 * 2) * 4) < 0);
          if ((*(uint *)(iVar9 + 0x14) & uVar5) != 0) {
            *(uint *)(iVar9 + 0x14) = *(uint *)(iVar9 + 0x14) & ~uVar5;
          }
        }
        if ((-1 < *(int *)(*(int *)(param_1 + 0x164) + uVar7 * 8)) &&
           (-1 < *(int *)(*(int *)(param_1 + 0x164) + iVar12))) goto LAB_0001b492;
        iVar9 = *(int *)(param_1 + 0x160);
        if ((*(uint *)(iVar9 + 0x18) & uVar5) == 0) {
          uVar11 = *(uint *)(iVar9 + 0x18) | uVar5;
        }
        else {
          uVar11 = ~uVar5 & *(uint *)(iVar9 + 0x18);
        }
        *(uint *)(iVar9 + 0x18) = uVar11;
      } while( true );
    }
    *(undefined4 *)(iVar9 + iVar8 * 8) = 0x40000000;
    *(undefined4 *)(*(int *)(param_1 + 0x164) + iVar12) = 0x40000000;
LAB_0001b492:
    iVar8 = uVar7 * 0x1c + param_1;
    *(byte *)(iVar8 + 0x21) = *(byte *)(iVar8 + 0x21) & 0xdf;
    iVar9 = *(int *)(param_1 + 0x160);
    *(byte *)(iVar8 + 0x23) =
         *(byte *)(iVar8 + 0x23) & 0xfe |
         (byte)((*(uint *)(iVar9 + 0x18) & uVar5) >> (uVar6 | uVar1 & 0xff)) & 1;
    *(ushort *)(iVar8 + 0x22) =
         *(ushort *)(iVar8 + 0x22) & 0xfd3f |
         (ushort)(((*(uint *)(iVar9 + 0x18) & uVar5) >> (uVar6 | uVar1 & 0xff) & 1) << 9);
    *(uint *)(iVar9 + 0x20) = uVar5;
    bVar3 = (bool)isCurrentModePrivileged();
    if (bVar3) {
      setBasePriority(uVar10);
    }
    InstructionSynchronizationBarrier(0xf);
    local_28 = 0xffffffff;
    local_2c = *(uint *)(iVar8 + 0xc);
    local_24._2_2_ = (undefined2)((uint)param_4 >> 0x10);
    local_24._0_2_ = (ushort)(byte)param_2;
    USB_DeviceNotificationTrigger(*(undefined4 *)(param_1 + 0x15c),&local_2c,uVar5,0,param_1);
  }
  else {
    bVar3 = (bool)isCurrentModePrivileged();
    if (bVar3) {
      setBasePriority(uVar10);
    }
    InstructionSynchronizationBarrier(0xf);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001b522
 * name:     free_scheduler_slot_and_clear_bitmap
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void free_scheduler_slot_and_clear_bitmap(int param_1,uint param_2)

{
  code *pcVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = (param_2 & 0xf) << 1;
  uVar4 = uVar3 | param_2 >> 7;
  if (0xc < uVar4) {
    complete_usb_endpoint_transfer_and_notify();
                    /* WARNING: Does not return */
    pcVar1 = (code *)software_udf(0xff,0x1b53c);
    (*pcVar1)();
  }
  iVar2 = uVar4 * 0x1c + param_1;
  complete_usb_endpoint_transfer_and_notify();
  if (uVar4 >> 1 != 0) {
    clear_64_byte_bitmap_run_for_pointer_and_size(*(undefined4 *)(iVar2 + 0x1c),
                 ((*(ushort *)(iVar2 + 0x20) & 0xfff) + 0x3f & 0xffffffc0) << 1);
  }
  *(undefined4 *)(iVar2 + 0x1c) = 0;
  *(uint *)(*(int *)(param_1 + 0x160) + 0x18) =
       *(uint *)(*(int *)(param_1 + 0x160) + 0x18) & ~(1 << (uVar3 | param_2 >> 7 & 0xff));
  *(undefined4 *)(*(uint *)(param_1 + 0x164) | uVar4 << 3) = 0x40000000;
  *(ushort *)(iVar2 + 0x20) = *(ushort *)(iVar2 + 0x20) & 0xf000;
  return;
}

/* ============================================================================
 * address:  0x0001b590
 * name:     USB_DeviceLpc3511IpControl
 * size:     924 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 USB_DeviceLpc3511IpControl(undefined4 *param_1,undefined4 param_2,ushort *param_3,undefined4 param_4)

{
  code *pcVar1;
  byte bVar2;
  bool bVar3;
  undefined4 uVar4;
  int iVar5;
  uint *puVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  
  if (param_1 == (undefined4 *)0x0) {
    return 3;
  }
  switch(param_2) {
  case 0:
    *(uint *)param_1[0x58] = *(uint *)param_1[0x58] | 0x10000;
    puVar6 = (uint *)param_1[0x58];
    uVar8 = *puVar6 & 0xfffffdff;
    goto LAB_0001b5e6;
  case 1:
    *(uint *)param_1[0x58] = *(uint *)param_1[0x58] | 0x200;
    puVar6 = (uint *)param_1[0x58];
    uVar8 = *puVar6 & 0xfffeffff;
LAB_0001b5e6:
    *puVar6 = uVar8;
    break;
  case 2:
    if (param_3 == (ushort *)0x0) {
      return 1;
    }
    bVar2 = (byte)param_3[1];
    uVar8 = (bVar2 & 0xf) << 1 | (uint)(bVar2 >> 7);
    if (uVar8 < 0xd) {
      uVar9 = *param_3 & 0x7ff;
      uVar9 = ((*param_3 & 0x1fff) >> 0xb) * uVar9 + uVar9;
      param_1[uVar8 * 7 + 8] = 0;
      *(uint *)(param_1[0x58] + 0x18) = *(uint *)(param_1[0x58] + 0x18) & ~(1 << uVar8);
      uVar7 = *(ushort *)(param_1 + uVar8 * 7 + 8) & 0xfffff000 | uVar9 & 0xfff;
      *(short *)(param_1 + uVar8 * 7 + 8) = (short)uVar7;
      *(byte *)((int)param_1 + uVar8 * 0x1c + 0x21) =
           (byte)(uVar7 >> 8) & 0xbf | ((byte)param_3[2] & 1) << 6;
      *(byte *)((int)param_1 + uVar8 * 0x1c + 0x23) =
           *(byte *)((int)param_1 + uVar8 * 0x1c + 0x23) & 0xf3 |
           (*(byte *)((int)param_3 + 3) & 3) << 2;
      if (*(byte *)((int)param_3 + 3) == 1) {
        iVar5 = 1;
      }
      else {
        iVar5 = 0;
        if (*(char *)((int)param_1 + 0x16b) != '\0') {
          if (*(byte *)((int)param_3 + 3) == 3) {
            iVar5 = 3;
          }
          else {
            iVar5 = 0;
          }
        }
      }
      *(byte *)((int)param_1 + uVar8 * 0x1c + 0x22) =
           *(byte *)((int)param_1 + uVar8 * 0x1c + 0x22) & 0xc1 | (byte)(iVar5 << 1);
      *(int *)(param_1[0x59] | uVar8 << 3) = iVar5 << 0x1a;
      if (((byte)param_3[1] & 0xf) == 0) {
        if (-1 < (int)((uint)(byte)param_3[1] << 0x18)) {
          if (*(char *)((int)param_1 + 0x16b) == '\0') {
            uVar7 = (uint)param_1[1] >> 6 & 0xffff;
          }
          else {
            uVar7 = (uint)param_1[1] >> 6 & 0x7ff;
          }
          *(uint *)(param_1[0x59] | 4) = uVar7;
        }
      }
      else {
        *(uint *)(param_1[0x59] | uVar8 << 3 | 4) =
             ((*(byte *)((int)param_1 + uVar8 * 0x1c + 0x22) & 0x3f) >> 1) << 0x1a;
      }
      if ((bVar2 & 0xf) != 0) {
        *(byte *)((int)param_1 + uVar8 * 0x1c + 0x22) =
             *(byte *)((int)param_1 + uVar8 * 0x1c + 0x22) | 8;
        param_1[uVar8 * 7 + 7] = 0;
        iVar5 = claim_first_fit_run_of_64_byte_units_for_size((uVar9 + 0x3f & 0xffc0) << 1);
        if (iVar5 == 0) {
          return 0xc;
        }
        param_1[uVar8 * 7 + 7] = iVar5;
        return 0;
      }
      param_1[uVar8 * 7 + 7] = *param_1;
      return 0;
    }
    BusFault = (undefined *)0x0;
    goto LAB_0001b942;
  case 3:
    if (param_3 != (ushort *)0x0) {
      uVar4 = free_scheduler_slot_and_clear_bitmap(param_1,(byte)*param_3,param_3,param_4);
      return uVar4;
    }
    break;
  case 4:
    if (param_3 == (ushort *)0x0) {
      return 1;
    }
    bVar2 = (byte)*param_3;
    uVar8 = (uint)bVar2;
    if ((bVar2 & 0xf) == 0) {
      *(byte *)((int)param_1 + 0x21) = *(byte *)((int)param_1 + 0x21) | 0x10;
      *(byte *)((int)param_1 + 0x3d) = *(byte *)((int)param_1 + 0x3d) | 0x10;
      uVar4 = 0;
      bVar3 = (bool)isCurrentModePrivileged();
      if (bVar3) {
        uVar4 = getBasePriority();
      }
      bVar3 = (bool)isCurrentModePrivileged();
      if ((bVar3) && (uVar8 = getBasePriority(), uVar8 == 0 || 0x20 < uVar8)) {
        setBasePriority(0x20);
      }
      InstructionSynchronizationBarrier(0xf);
      *(undefined4 *)param_1[0x59] = 0x20000000;
      *(undefined4 *)(param_1[0x59] | 8) = 0x20000000;
      bVar3 = (bool)isCurrentModePrivileged();
      if (bVar3) {
        setBasePriority(uVar4);
      }
      InstructionSynchronizationBarrier(0xf);
      complete_usb_endpoint_transfer_and_notify(param_1);
      uVar8 = 0x80;
LAB_0001b788:
      complete_usb_endpoint_transfer_and_notify(param_1,uVar8);
      return 0;
    }
    uVar9 = (uVar8 & 0xf) << 1 | (uint)(bVar2 >> 7);
    if (uVar9 < 0xd) {
      *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) =
           *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) | 0x10;
      *(undefined4 *)(param_1[0x59] | uVar9 << 3) = 0x20000000;
      *(byte *)((int)param_1 + uVar9 * 0x1c + 0x22) =
           *(byte *)((int)param_1 + uVar9 * 0x1c + 0x22) | 8;
      *(undefined4 *)(param_1[0x59] | uVar9 << 3 | 4) = 0x20000000;
      goto LAB_0001b788;
    }
    goto LAB_0001b944;
  case 5:
    if (param_3 == (ushort *)0x0) {
      return 1;
    }
    bVar2 = (byte)*param_3;
    uVar8 = (uint)bVar2;
    uVar9 = (uVar8 & 0xf) << 1 | (uint)(bVar2 >> 7);
    if (uVar9 < 0xd) {
      *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) =
           *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) & 0xef;
      puVar6 = (uint *)(param_1[0x59] | uVar9 << 3);
      *puVar6 = *puVar6 & 0xdfffffff;
      if ((bVar2 & 0xf) != 0) {
        puVar6 = (uint *)(param_1[0x59] | uVar9 << 3 | 4);
        *puVar6 = *puVar6 & 0xdfffffff;
        *(byte *)((int)param_1 + uVar9 * 0x1c + 0x22) =
             *(byte *)((int)param_1 + uVar9 * 0x1c + 0x22) | 8;
      }
      if (*(char *)((int)param_1 + uVar9 * 0x1c + 0x21) < '\0') {
        *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) =
             *(byte *)((int)param_1 + uVar9 * 0x1c + 0x21) & 0x7f;
        USB_DeviceLpc3511IpTransaction(param_1,param_1 + uVar9 * 7 + 3);
      }
      goto LAB_0001b788;
    }
LAB_0001b944:
    BusFault = (undefined *)((uint)BusFault & 0xffffefff);
LAB_0001b942:
                    /* WARNING: Does not return */
    pcVar1 = (code *)software_udf(0xff,0x1b942);
    (*pcVar1)();
  case 6:
    if (param_3 != (ushort *)0x0) {
      *param_3 = (ushort)*(byte *)(param_1[0x57] + 0xa7) << 1 | 1;
      return 0;
    }
    break;
  case 7:
    if (param_3 != (ushort *)0x0) {
      bVar2 = (byte)*param_3;
      if ((bVar2 & 0xf) < 6) {
        uVar8 = (bVar2 & 0xf) << 1 | (uint)(bVar2 >> 7);
        if (uVar8 < 0xd) {
          param_3[1] = (ushort)(((uint)*(byte *)((int)param_1 + uVar8 * 0x1c + 0x21) << 0x1b) >>
                               0x1f);
          return 0;
        }
        goto LAB_0001b942;
      }
    }
    break;
  case 8:
    return 0;
  case 10:
    *(uint *)param_1[0x58] = *(uint *)param_1[0x58] | 0x200;
    *(uint *)param_1[0x58] = *(uint *)param_1[0x58] & 0xfffdffff;
    puVar6 = (uint *)param_1[0x58];
    do {
    } while ((int)(*puVar6 << 0xe) < 0);
    *puVar6 = *puVar6 & 0xf0fffdff;
    return 0;
  case 0xe:
    uVar8 = 0;
    do {
      uVar9 = uVar8 & 0xff;
      free_scheduler_slot_and_clear_bitmap(param_1,(uVar8 | 0xffffff80) & 0xff);
      uVar8 = uVar8 + 1;
      free_scheduler_slot_and_clear_bitmap(param_1,uVar9);
    } while (uVar8 != 6);
    USB_DeviceLpc3511IpSetDefaultState(param_1);
    return 0;
  case 0xf:
    if (param_3 != (ushort *)0x0) {
      *(byte *)param_3 = *(byte *)((int)param_1 + 0x16a);
      return 0;
    }
    break;
  case 0x13:
    *(byte *)param_3 = (byte)((uint)(*(int *)param_1[0x58] << 0xb) >> 0x1f);
    break;
  case 0x14:
    if (param_3 != (ushort *)0x0) {
      *(uint *)param_1[0x58] = (byte)*param_3 & 0x7f | *(uint *)param_1[0x58] & 0xffffff80;
      return 0;
    }
  }
  return 1;
}

/* ============================================================================
 * address:  0x0001d64a
 * name:     z_ready_thread
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_ready_thread(void)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  ready_thread();
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d66a
 * name:     z_unpend_thread_no_timeout
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_unpend_thread_no_timeout(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 extraout_r1;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(int *)(param_1 + 8) != 0) {
    unpend_thread_no_timeout(param_1,uVar3,0x20,*(int *)(param_1 + 8),param_4);
    uVar3 = extraout_r1;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d68e
 * name:     clear_timeout_flag_and_unpend_if_conditions_met
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_timeout_flag_and_unpend_if_conditions_met(int param_1,int param_2)

{
  char cVar1;
  bool bVar2;
  uint uVar3;
  byte bVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  
  uVar6 = CONCAT44(param_2,param_1);
  uVar5 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar5 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  cVar1 = *(char *)(param_1 + 0x70);
  *(undefined1 *)(param_1 + 0x70) = 0;
  if (((cVar1 == '\0') || (param_2 == 0)) && ((*(byte *)(param_1 + 0xd) & 0x28) == 0)) {
    if (*(int *)(param_1 + 8) != 0) {
      uVar6 = unpend_thread_no_timeout();
    }
    bVar4 = *(byte *)((int)uVar6 + 0xd);
    if ((int)((ulonglong)uVar6 >> 0x20) == 0) {
      bVar4 = bVar4 & 0xfb;
    }
    else {
      bVar4 = bVar4 & 0xeb;
    }
    *(byte *)((int)uVar6 + 0xd) = bVar4;
    ready_thread();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d6de
 * name:     z_thread_timeout
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_thread_timeout(int param_1)

{
  clear_timeout_flag_and_unpend_if_conditions_met(param_1 - 0x18,1);
  return;
}

/* ============================================================================
 * address:  0x0001d6e6
 * name:     z_unpend1_no_timeout
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_unpend1_no_timeout(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int *piVar3;
  uint uVar4;
  longlong lVar5;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  piVar3 = (int *)*param_1;
  if (param_1 == piVar3) {
    lVar5 = (ulonglong)uVar4 << 0x20;
  }
  else {
    lVar5 = (ulonglong)uVar4 << 0x20;
    if (piVar3 != (int *)0x0) {
      lVar5 = unpend_thread_no_timeout(piVar3,uVar4,0x20,param_1,param_4);
    }
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority((int)((ulonglong)lVar5 >> 0x20));
  }
  InstructionSynchronizationBarrier(0xf);
  return (int)lVar5;
}

/* ============================================================================
 * address:  0x0001d714
 * name:     z_unpend_first_thread
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_unpend_first_thread(int *param_1)

{
  bool bVar1;
  uint uVar2;
  int *piVar3;
  undefined4 uVar4;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  piVar3 = (int *)*param_1;
  if (param_1 == piVar3) {
    piVar3 = (int *)0x0;
  }
  else if (piVar3 != (int *)0x0) {
    unpend_thread_no_timeout(piVar3);
    z_abort_timeout(piVar3 + 6);
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  return (int)piVar3;
}

/* ============================================================================
 * address:  0x0001d74c
 * name:     unregister_event_and_abort_timeout
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void unregister_event_and_abort_timeout(int param_1)

{
  bool bVar1;
  uint uVar2;
  int extraout_r1;
  undefined4 uVar3;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*(int *)(param_1 + 8) != 0) {
    unpend_thread_no_timeout();
    param_1 = extraout_r1;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  z_abort_timeout(param_1 + 0x18);
  return;
}

/* ============================================================================
 * address:  0x0001d77c
 * name:     arch_irq_unlock
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void arch_irq_unlock(int param_1)

{
  bool bVar1;
  uint uVar2;
  
  if (param_1 == 0) {
    uVar2 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar2 = getCurrentExceptionNumber();
      uVar2 = uVar2 & 0x1ff;
    }
    if (uVar2 == 0) {
      arch_swap();
      return;
    }
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(param_1);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d7a8
 * name:     z_unpend_all
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_unpend_all(int *param_1)

{
  undefined4 uVar1;
  int *piVar2;
  
  uVar1 = 0;
  while ((piVar2 = (int *)*param_1, param_1 != piVar2 && (piVar2 != (int *)0x0))) {
    unregister_event_and_abort_timeout(piVar2);
    z_ready_thread(piVar2);
    uVar1 = 1;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001d7ea
 * name:     z_sched_wake
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool z_sched_wake(int *param_1,undefined4 param_2,undefined4 param_3)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int *piVar4;
  undefined4 uVar5;
  
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  piVar4 = (int *)*param_1;
  if (param_1 == piVar4) {
    uVar3 = 0;
  }
  else if (piVar4 == (int *)0x0) {
    uVar3 = 0;
  }
  else {
    piVar4[0x23] = param_2;
    piVar4[5] = param_3;
    unpend_thread_no_timeout(piVar4);
    z_abort_timeout(piVar4 + 6);
    ready_thread(piVar4);
    uVar3 = 1;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar3;
}

/* ============================================================================
 * address:  0x0001d832
 * name:     iterate_singly_linked_list_with_callback_under_lock
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int iterate_singly_linked_list_with_callback_under_lock(int *param_1,code *param_2,undefined4 param_3)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int *piVar4;
  undefined4 uVar5;
  
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  piVar4 = (int *)*param_1;
  if (param_1 != piVar4) {
    for (; piVar4 != (undefined4 *)0x0; piVar4 = (int *)*piVar4) {
      iVar3 = (*param_2)(piVar4,param_3);
      if (iVar3 != 0) goto LAB_0001d854;
      if ((undefined4 *)param_1[1] == piVar4) break;
    }
  }
  iVar3 = 0;
LAB_0001d854:
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return iVar3;
}

/* ============================================================================
 * address:  0x0001d878
 * name:     z_abort_timeout
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_abort_timeout(int *param_1)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (*param_1 == 0) {
    uVar3 = 0xffffffea;
  }
  else {
    remove_timeout();
    uVar3 = 0;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar3;
}

/* ============================================================================
 * address:  0x0001d8a4
 * name:     z_impl_k_uptime_ticks
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 z_impl_k_uptime_ticks(void)

{
  return sys_clock_tick_get();
}

/* ============================================================================
 * address:  0x0001d8ac
 * name:     thunk_sys_clock_tick_get
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined8 thunk_sys_clock_tick_get(void)

{
  return sys_clock_tick_get();
}

/* ============================================================================
 * address:  0x0001d8b0
 * name:     convert_relative_timeout_to_absolute_deadline
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

longlong * convert_relative_timeout_to_absolute_deadline(longlong *param_1,undefined4 param_2,uint param_3,int param_4)

{
  int iVar1;
  longlong lVar2;
  
  if (param_4 == -1 && param_3 == 0xffffffff) {
    lVar2 = -1;
  }
  else if (param_3 == 0 && param_4 == 0) {
    lVar2 = 0;
  }
  else {
    iVar1 = (-1 - param_4) - (uint)(0xfffffffe < param_3);
    lVar2 = CONCAT44(iVar1,-2 - param_3);
    if (iVar1 < 0) {
      lVar2 = sys_clock_tick_get();
      lVar2 = lVar2 + CONCAT44(param_4,param_3);
    }
  }
  *param_1 = lVar2;
  return param_1;
}

/* ============================================================================
 * address:  0x0001d8f8
 * name:     compute_remaining_ticks_until_deadline
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 compute_remaining_ticks_until_deadline(int *param_1,int param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined8 uVar5;
  
  if (param_4 == 0xffffffff && param_3 == 0xffffffff) {
    iVar3 = -1;
    iVar4 = iVar3;
  }
  else {
    if (param_4 != 0 || param_3 != 0) {
      uVar5 = sys_clock_tick_get();
      uVar2 = (uint)((ulonglong)uVar5 >> 0x20);
      uVar1 = (uint)uVar5;
      param_2 = (uVar2 - param_4) - (uint)(param_3 > uVar1);
      if (uVar2 <= param_4 && (uint)(param_3 <= uVar1) <= uVar2 - param_4) {
        iVar3 = param_3 - uVar1;
        iVar4 = (param_4 - uVar2) - (uint)(param_3 < uVar1);
        goto LAB_0001d926;
      }
    }
    iVar3 = 0;
    iVar4 = iVar3;
  }
LAB_0001d926:
  *param_1 = iVar3;
  param_1[1] = iVar4;
  return CONCAT44(param_2,param_1);
}

/* ============================================================================
 * address:  0x0001d93a
 * name:     k_timer_init
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_timer_init(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  param_1[8] = param_2;
  param_1[9] = param_3;
  param_1[6] = param_1 + 6;
  param_1[7] = param_1 + 6;
  *param_1 = 0;
  param_1[1] = 0;
  param_1[0xc] = 0;
  param_1[0xd] = 0;
  return;
}

/* ============================================================================
 * address:  0x0001d952
 * name:     z_impl_k_timer_stop
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_timer_stop(int param_1)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = z_abort_timeout();
  if (iVar3 == 0) {
    if (*(code **)(param_1 + 0x24) != (code *)0x0) {
      (**(code **)(param_1 + 0x24))(param_1);
    }
    iVar3 = z_unpend1_no_timeout(param_1 + 0x18);
    if (iVar3 != 0) {
      z_ready_thread();
      uVar4 = 0;
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        uVar4 = getBasePriority();
      }
      bVar1 = (bool)isCurrentModePrivileged();
      if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
        setBasePriority(0x20);
      }
      InstructionSynchronizationBarrier(0xf);
      arch_irq_unlock(uVar4);
      return;
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0001d98c
 * name:     clear_event_registrations
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_event_registrations(int param_1,int param_2,undefined4 param_3)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int *piVar5;
  
  iVar2 = param_2 * 0x14 + param_1;
  for (; param_2 != 0; param_2 = param_2 + -1) {
    uVar3 = *(byte *)(iVar2 + -7) & 0x3f;
    *(undefined4 *)(iVar2 + -0xc) = 0;
    if (((uVar3 < 9) && ((int)((0x116U >> uVar3) << 0x1f) < 0)) &&
       (iVar4 = *(int *)(iVar2 + -0x14), iVar4 != 0)) {
      piVar5 = *(int **)(iVar2 + -0x10);
      *piVar5 = iVar4;
      *(int **)(iVar4 + 4) = piVar5;
      *(undefined4 *)(iVar2 + -0x14) = 0;
      *(undefined4 *)(iVar2 + -0x10) = 0;
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(param_3);
    }
    InstructionSynchronizationBarrier(0xf);
    param_3 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      param_3 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    iVar2 = iVar2 + -0x14;
  }
  return;
}

/* ============================================================================
 * address:  0x0001d9ea
 * name:     find_priority_sorted_insert_position
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void find_priority_sorted_insert_position(int *param_1,int *param_2,int param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;
  int *piVar4;
  
  iVar2 = param_1[1];
  if ((param_1 != (int *)*param_1) && (iVar2 != 0)) {
    iVar1 = *(int *)(iVar2 + 8);
    if (iVar1 != 0) {
      iVar1 = iVar1 + -0x60;
    }
    iVar2 = z_sched_prio_cmp(iVar1,param_3 + -0x60,param_3,iVar2,param_4);
    if ((iVar2 < 1) && (piVar4 = (int *)*param_1, param_1 != piVar4)) {
      for (; piVar4 != (int *)0x0; piVar4 = (int *)*piVar4) {
        iVar2 = piVar4[2];
        if (iVar2 != 0) {
          iVar2 = iVar2 + -0x60;
        }
        iVar2 = z_sched_prio_cmp(param_3 + -0x60,iVar2);
        if (0 < iVar2) {
          puVar3 = (undefined4 *)piVar4[1];
          *param_2 = (int)piVar4;
          param_2[1] = (int)puVar3;
          *puVar3 = param_2;
          piVar4[1] = (int)param_2;
          return;
        }
        if (piVar4 == (int *)param_1[1]) break;
      }
    }
  }
  puVar3 = (undefined4 *)param_1[1];
  *param_2 = (int)param_1;
  param_2[1] = (int)puVar3;
  *puVar3 = param_2;
  param_1[1] = (int)param_2;
  return;
}

/* ============================================================================
 * address:  0x0001da4c
 * name:     register_events
 * size:     222 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int register_events(int param_1,int param_2,char *param_3,int param_4)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  int iVar7;
  
  iVar4 = 0;
  iVar5 = 0;
  iVar7 = param_4;
  do {
    if (param_2 <= iVar4) {
      return iVar5;
    }
    uVar6 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar6 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    switch(*(byte *)(param_1 + 0xd) & 0x3f) {
    case 1:
      if (*(int *)(*(int *)(param_1 + 0x10) + 8) == 0) break;
      uVar3 = 1;
LAB_0001dae0:
      *(undefined4 *)(param_1 + 8) = 0;
      *(uint *)(param_1 + 0xc) =
           *(uint *)(param_1 + 0xc) & 0xffe03fff |
           (uVar3 | (*(uint *)(param_1 + 0xc) & 0x1fffff) >> 0xe) << 0xe;
      *param_3 = '\0';
      goto LAB_0001dafa;
    case 2:
      if (*(int *)(*(int *)(param_1 + 0x10) + 8) != 0) {
        uVar3 = 2;
        goto LAB_0001dae0;
      }
      break;
    case 4:
      if (**(int **)(param_1 + 0x10) != 0) {
        uVar3 = 4;
        goto LAB_0001dae0;
      }
      break;
    case 8:
      if (*(int *)(*(int *)(param_1 + 0x10) + 0x20) != 0) {
        uVar3 = 0x10;
        goto LAB_0001dae0;
      }
    }
    if ((param_4 == 0) && (*param_3 != '\0')) {
      uVar3 = *(byte *)(param_1 + 0xd) & 0x3f;
      switch(uVar3) {
      case 1:
        iVar2 = *(int *)(param_1 + 0x10);
        break;
      case 2:
      case 4:
        iVar2 = *(int *)(param_1 + 0x10) + 0x10;
        break;
      default:
        goto switchD_0001daba_caseD_3;
      case 8:
        iVar2 = *(int *)(param_1 + 0x10) + 0x24;
      }
      find_priority_sorted_insert_position(iVar2,param_1,param_3,uVar3 - 1,iVar7);
switchD_0001daba_caseD_3:
      *(char **)(param_1 + 8) = param_3;
      iVar5 = iVar5 + 1;
    }
LAB_0001dafa:
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    iVar4 = iVar4 + 1;
    param_1 = param_1 + 0x14;
  } while( true );
}

/* ============================================================================
 * address:  0x0001db3a
 * name:     signal_poll_event
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void signal_poll_event(int param_1,uint param_2)

{
  undefined4 uVar1;
  char *pcVar2;
  int iVar3;
  
  pcVar2 = *(char **)(param_1 + 8);
  if (pcVar2 != (char *)0x0) {
    if (pcVar2[1] == '\x01') {
      if ((int)((uint)(byte)pcVar2[-0x53] << 0x1e) < 0) {
        unregister_event_and_abort_timeout(pcVar2 + -0x60);
        if (param_2 == 8) {
          uVar1 = 0xfffffffc;
        }
        else {
          uVar1 = 0;
        }
        *(undefined4 *)(pcVar2 + 0x2c) = uVar1;
        if (((pcVar2[-0x53] & 0x1fU) == 0) && (*(int *)(pcVar2 + -0x48) == 0)) {
          z_ready_thread(pcVar2 + -0x60);
        }
      }
    }
    else if (((pcVar2[1] == '\x02') && (*pcVar2 != '\0')) &&
            (iVar3 = *(int *)(pcVar2 + -4), iVar3 != 0)) {
      z_abort_timeout(pcVar2 + 0x14);
      pcVar2[0x2c] = '\0';
      pcVar2[0x2d] = '\0';
      pcVar2[0x2e] = '\0';
      pcVar2[0x2f] = '\0';
      z_work_submit_to_queue(iVar3,pcVar2 + -0x14);
    }
    *pcVar2 = '\0';
  }
  *(undefined4 *)(param_1 + 8) = 0;
  *(uint *)(param_1 + 0xc) =
       *(uint *)(param_1 + 0xc) & 0xffe03fff |
       (param_2 & 0x7f | (*(uint *)(param_1 + 0xc) & 0x1fffff) >> 0xe) << 0xe;
  return;
}

/* ============================================================================
 * address:  0x0001dbc6
 * name:     remove_head_node_from_dlist_and_signal_poll_event
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void remove_head_node_from_dlist_and_signal_poll_event(int *param_1)

{
  bool bVar1;
  uint uVar2;
  int *piVar3;
  int *piVar4;
  int iVar5;
  undefined4 uVar6;
  
  uVar6 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar6 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  piVar3 = (int *)*param_1;
  if (param_1 != piVar3) {
    iVar5 = *piVar3;
    piVar4 = (int *)piVar3[1];
    *piVar4 = iVar5;
    *(int **)(iVar5 + 4) = piVar4;
    *piVar3 = 0;
    piVar3[1] = 0;
    signal_poll_event();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar6);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001dbfc
 * name:     k_event_wait_internal
 * size:     132 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* k_event_wait_internal: matches Zephyr kernel/events.c's static
 * k_event_wait_internal(event, events, options, timeout), confirmed
 * against the pinned v3.2.0 checkout (4256cd41df6c60f1832fd2deb14edc30
 * ac7debab): early-return 0 when events==0; options&K_EVENT_WAIT_RESET
 * (bit 1, tested via <<0x1e sign-bit trick) clears event->events;
 * are_wait_conditions_met()'s ANY/ALL branching inlined via
 * options&K_EVENT_WAIT_MASK (bit 0); K_NO_WAIT timeout
 * (param_5|param_6==0, i.e. a 64-bit k_timeout_t split across register
 * pairs, consistent with CONFIG_TIMEOUT_64BIT) short-circuits without
 * pending; otherwise saves thread->events/event_options (matching
 * struct k_thread offsets +0x68/+0x6c) and calls z_pend_curr(&event->
 * lock, key, &event->wait_q, timeout). struct k_event field offsets
 * are byte-exact for the pinned layout (wait_q at +0, events at +8,
 * lock at +0xc -- _wait_q_t is an 8-byte sys_dlist_t, so events falls
 * at +8 and k_spinlock at +0xc exactly as in include/zephyr/kernel.h).
 * Return value is masked thread->events & events, matching upstream's
 * `return rv & events;`. */
uint k_event_wait_internal(int param_1,uint param_2,uint param_3,undefined4 param_4,uint param_5,uint param_6
                 )

{
  bool bVar1;
  int iVar2;
  int iVar3;
  undefined4 uVar4;
  uint uVar5;
  
  if (param_2 == 0) {
    return 0;
  }
  iVar2 = z_impl_z_current_get();
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar5 = getBasePriority(), uVar5 == 0 || 0x20 < uVar5)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if ((int)(param_3 << 0x1e) < 0) {
    *(undefined4 *)(param_1 + 8) = 0;
  }
  uVar5 = *(uint *)(param_1 + 8);
  if ((param_3 & 1) == 0) {
    if ((uVar5 & param_2) == 0) goto LAB_0001dc54;
  }
  else if (param_2 != (uVar5 & param_2)) {
LAB_0001dc54:
    if ((param_5 | param_6) == 0) {
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar4);
      }
      InstructionSynchronizationBarrier(0xf);
    }
    else {
      *(uint *)(iVar2 + 0x68) = param_2;
      *(uint *)(iVar2 + 0x6c) = param_3;
      iVar3 = z_pend_curr(param_1 + 0xc,uVar4,param_1,param_5 | param_6,param_5,param_6);
      if (iVar3 == 0) {
        uVar5 = *(uint *)(iVar2 + 0x68);
        goto LAB_0001dc46;
      }
    }
    uVar5 = 0;
    goto LAB_0001dc46;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
LAB_0001dc46:
  return param_2 & uVar5;
}

