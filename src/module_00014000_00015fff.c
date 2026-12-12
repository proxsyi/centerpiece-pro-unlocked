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

/* Address-proximity grouping only: no established semantic name for
 * this address range exists in the research corpus yet. Functions below
 * are grouped solely by location within the 153,296-byte firmware image
 * (bucket 0x00014000-0x00015fff). */

/* ============================================================================
 * address:  0x0001401c
 * name:     z_impl_k_mutex_unlock
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_mutex_unlock(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int iVar4;
  
  if (*(int *)(param_1 + 8) == 0) {
    uVar3 = 0xffffffea;
  }
  else if (*(int *)(param_1 + 8) == *(int *)(DAT_00014090 + 8)) {
    if (*(uint *)(param_1 + 0xc) < 2) {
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
      set_thread_priority_and_requeue_in_ready_list(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0x10),
                   *(int *)(DAT_00014090 + 8),0x20,param_4);
      iVar4 = z_unpend_first_thread(param_1);
      *(int *)(param_1 + 8) = iVar4;
      if (iVar4 == 0) {
        *(undefined4 *)(param_1 + 0xc) = 0;
        bVar1 = (bool)isCurrentModePrivileged();
        if (bVar1) {
          setBasePriority(uVar3);
        }
        InstructionSynchronizationBarrier(0xf);
      }
      else {
        *(int *)(param_1 + 0x10) = (int)*(char *)(iVar4 + 0xe);
        *(undefined4 *)(iVar4 + 0x8c) = 0;
        z_ready_thread();
        reschedule(DAT_00014094,uVar3);
      }
    }
    else {
      *(uint *)(param_1 + 0xc) = *(uint *)(param_1 + 0xc) - 1;
    }
    uVar3 = 0;
  }
  else {
    uVar3 = 0xffffffff;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00014098
 * name:     z_impl_k_sem_give
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_sem_give(int param_1)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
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
  iVar3 = z_unpend_first_thread();
  if (iVar3 == 0) {
    iVar3 = *(int *)(param_1 + 8);
    if (*(int *)(param_1 + 0xc) != iVar3) {
      iVar3 = iVar3 + 1;
    }
    *(int *)(param_1 + 8) = iVar3;
    remove_head_node_from_dlist_and_signal_poll_event(param_1 + 0x10,2);
  }
  else {
    *(undefined4 *)(iVar3 + 0x8c) = 0;
    z_ready_thread();
  }
  reschedule(DAT_000140e0,uVar4);
  return;
}

/* ============================================================================
 * address:  0x000140e4
 * name:     z_impl_k_sem_take
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw register mapping: r0 is the semaphore, while r2/r3 carry the timeout
 * words consumed by this body; the incoming r1 word is not used as timeout. */
undefined4 z_impl_k_sem_take(int param_1,undefined4 param_2,int param_3,int param_4)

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
  if (*(int *)(param_1 + 8) == 0) {
    if (param_3 == 0 && param_4 == 0) {
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar3);
      }
      InstructionSynchronizationBarrier(0xf);
      uVar3 = 0xfffffff0;
    }
    else {
      uVar3 = z_pend_curr(DAT_00014130,uVar3,param_1,param_4,param_3,param_4);
    }
  }
  else {
    *(int *)(param_1 + 8) = *(int *)(param_1 + 8) + -1;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar3);
    }
    InstructionSynchronizationBarrier(0xf);
    uVar3 = 0;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00014134
 * name:     submit_to_queue_locked
 * size:     174 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint submit_to_queue_locked(undefined4 *param_1,int *param_2)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  bool bVar6;
  
  uVar2 = param_1[3];
  uVar5 = (uVar2 & 3) >> 1;
  if ((int)(uVar2 << 0x1e) < 0) {
LAB_0001419e:
    uVar5 = 0xfffffff0;
  }
  else {
    if ((int)(uVar2 << 0x1d) < 0) goto LAB_0001417e;
    if (*param_2 == 0) {
      *param_2 = param_1[2];
    }
    bVar6 = (int)(param_1[3] << 0x1f) < 0;
    if (bVar6) {
      uVar5 = 2;
      *param_2 = param_1[2];
    }
    iVar4 = *param_2;
    if (!bVar6) {
      uVar5 = 1;
    }
    if (iVar4 == 0) {
      uVar5 = 0xffffffea;
      goto LAB_0001417e;
    }
    if (*(int *)(DAT_000141e4 + 8) == iVar4) {
      iVar1 = arch_is_in_isr();
      iVar3 = *(int *)(iVar4 + 0xf0);
      if (iVar1 != 0) goto LAB_00014172;
      if (iVar3 << 0x1f < 0) {
        if ((-1 < iVar3 << 0x1c) || (iVar3 << 0x1d < 0)) goto LAB_000141b0;
        goto LAB_0001419e;
      }
    }
    else {
      iVar3 = *(int *)(iVar4 + 0xf0);
LAB_00014172:
      if (iVar3 << 0x1f < 0) {
        if ((-1 < iVar3 << 0x1d) && (-1 < iVar3 << 0x1c)) {
LAB_000141b0:
          *param_1 = 0;
          if (*(undefined4 **)(iVar4 + 0xdc) == (undefined4 *)0x0) {
            *(undefined4 **)(iVar4 + 0xd8) = param_1;
            *(undefined4 **)(iVar4 + 0xdc) = param_1;
          }
          else {
            **(undefined4 **)(iVar4 + 0xdc) = param_1;
            *(undefined4 **)(iVar4 + 0xdc) = param_1;
          }
          notify_queue_locked(iVar4);
          param_1[3] = param_1[3] | 4;
          param_1[2] = *param_2;
          return uVar5;
        }
        goto LAB_0001419e;
      }
    }
    uVar5 = 0xffffffed;
  }
LAB_0001417e:
  *param_2 = 0;
  return uVar5;
}

/* ============================================================================
 * address:  0x000141e8
 * name:     k_work_submit
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int k_work_submit(undefined4 param_1)

{
  return k_work_submit_to_queue(DAT_000141f0,param_1);
}

/* ============================================================================
 * address:  0x000141f4
 * name:     k_work_queue_start
 * size:     112 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_work_queue_start(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int *param_5)

{
  undefined4 uVar1;
  
  *(undefined4 *)(param_1 + 0xd8) = 0;
  *(undefined4 *)(param_1 + 0xdc) = 0;
  *(int *)(param_1 + 0xe0) = param_1 + 0xe0;
  *(int *)(param_1 + 0xe4) = param_1 + 0xe0;
  *(int *)(param_1 + 0xe8) = param_1 + 0xe8;
  *(int *)(param_1 + 0xec) = param_1 + 0xe8;
  if (param_5 == (int *)0x0) {
    uVar1 = 1;
  }
  else {
    uVar1 = 0x101;
    if ((char)param_5[1] == '\0') {
      uVar1 = 1;
    }
  }
  *(undefined4 *)(param_1 + 0xf0) = uVar1;
  z_impl_k_thread_create(param_1,param_2,param_3,DAT_00014260,param_1,0,0,param_4,0);
  if ((param_5 != (int *)0x0) && (*param_5 != 0)) {
    return_minus88(param_1);
  }
  z_impl_k_thread_resume(param_1);
  return;
}

/* ============================================================================
 * address:  0x00014264
 * name:     k_work_schedule_for_queue
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 k_work_schedule_for_queue(undefined4 param_1,int param_2,int param_3,int param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 local_14;
  int iStack_10;
  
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
  if ((*(uint *)(param_2 + 0xc) & 0xe) == 0) {
    local_14 = param_1;
    iStack_10 = param_3;
    if (param_4 == 0 && param_3 == 0) {
      uVar3 = submit_to_queue_locked(param_2,&local_14);
    }
    else {
      *(uint *)(param_2 + 0xc) = *(uint *)(param_2 + 0xc) | 8;
      *(undefined4 *)(param_2 + 0x28) = param_1;
      z_add_timeout(param_2 + 0x10,DAT_000142b4,param_3,param_4,param_1);
      uVar3 = 1;
    }
  }
  else {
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
 * address:  0x000142b8
 * name:     k_work_schedule
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_work_schedule(undefined4 param_1)

{
  k_work_schedule_for_queue(DAT_000142c0,param_1);
  return;
}

/* ============================================================================
 * address:  0x0001432c
 * name:     sliceable
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 sliceable(int param_1)

{
  if (*(ushort *)(param_1 + 0xe) < 0x80) {
    if (*DAT_0001435c == 0) {
      return 0;
    }
    if ((*DAT_00014360 <= (int)*(char *)(param_1 + 0xe)) && ((*(byte *)(param_1 + 0xd) & 0x1f) == 0)
       ) {
      if (param_1 == DAT_00014364) {
        return 0;
      }
      return 1;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00014388
 * name:     abort_indexed_timeout_and_reschedule_if_accepted
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void abort_indexed_timeout_and_reschedule_if_accepted(undefined4 param_1)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  
  bVar1 = *(byte *)(DAT_000143c4 + 0x10);
  iVar3 = DAT_000143c8 + (uint)bVar1 * 0x18;
  z_abort_timeout(iVar3);
  *(undefined1 *)(DAT_000143cc + (uint)bVar1) = 0;
  iVar2 = sliceable(param_1);
  if (iVar2 != 0) {
    z_add_timeout(iVar3,DAT_000143d4,*DAT_000143d0 + -1,*DAT_000143d0 + -1 >> 0x1f);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x000143d8
 * name:     update_cache
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void update_cache(int param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  iVar1 = DAT_00014410;
  piVar4 = *(int **)(DAT_00014410 + 0x1c);
  if ((piVar4 == (int *)(DAT_00014410 + 0x1c)) || (piVar4 == (int *)0x0)) {
    piVar4 = *(int **)(DAT_00014410 + 0xc);
  }
  iVar2 = *(int *)(DAT_00014410 + 8);
  if (((((param_1 != 0) || ((*(byte *)(iVar2 + 0xd) & 0x1f) != 0)) ||
       (*(int *)((int)piVar4 + 0x18) != 0)) || (iVar3 = iVar2, *(ushort *)(iVar2 + 0xe) < 0x80)) &&
     (iVar3 = (int)piVar4, piVar4 != (int *)iVar2)) {
    abort_indexed_timeout_and_reschedule_if_accepted(piVar4);
  }
  *(int *)(iVar1 + 0x18) = iVar3;
  return;
}

/* ============================================================================
 * address:  0x0001473c
 * name:     z_sched_lock
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_sched_lock(void)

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
  *(char *)(*(int *)(DAT_00014760 + 8) + 0xf) = *(char *)(*(int *)(DAT_00014760 + 8) + 0xf) + -1;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001479c
 * name:     z_sched_init
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_sched_init(void)

{
  int iVar1;
  int iVar2;
  
  iVar1 = DAT_000147a8;
  iVar2 = DAT_000147a8 + 0x1c;
  *(int *)(DAT_000147a8 + 0x1c) = iVar2;
  *(int *)(iVar1 + 0x20) = iVar2;
  return;
}

/* ============================================================================
 * address:  0x000147ac
 * name:     z_impl_k_yield
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_yield(void)

{
  bool bVar1;
  uint uVar2;
  int extraout_r1;
  undefined4 *puVar3;
  undefined4 *puVar4;
  int *piVar5;
  undefined4 *puVar6;
  undefined4 uVar7;
  
  uVar7 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar7 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  *(byte *)(*(int *)(DAT_00014824 + 8) + 0xd) = *(byte *)(*(int *)(DAT_00014824 + 8) + 0xd) & 0x7f;
  sys_dlist_remove();
  piVar5 = *(int **)(extraout_r1 + 8);
  *(byte *)((int)piVar5 + 0xd) = *(byte *)((int)piVar5 + 0xd) | 0x80;
  puVar3 = (undefined4 *)(extraout_r1 + 0x1c);
  puVar4 = (undefined4 *)*puVar3;
  puVar6 = *(undefined4 **)(extraout_r1 + 0x20);
  if (puVar4 == puVar3) {
    puVar4 = (undefined4 *)0x0;
  }
  for (; puVar4 != (undefined4 *)0x0; puVar4 = (undefined4 *)*puVar4) {
    if ((*(char *)((int)piVar5 + 0xe) != *(char *)((int)puVar4 + 0xe)) &&
       (*(char *)((int)piVar5 + 0xe) < *(char *)((int)puVar4 + 0xe))) {
      puVar3 = (undefined4 *)puVar4[1];
      *piVar5 = (int)puVar4;
      piVar5[1] = (int)puVar3;
      *puVar3 = piVar5;
      puVar4[1] = piVar5;
      goto LAB_0001480c;
    }
    if (puVar4 == puVar6) break;
  }
  *piVar5 = (int)puVar3;
  piVar5[1] = (int)puVar6;
  *puVar6 = piVar5;
  *(int **)(extraout_r1 + 0x20) = piVar5;
LAB_0001480c:
  update_cache(1);
  arch_swap(uVar7);
  return;
}

/* ============================================================================
 * address:  0x00014828
 * name:     z_tick_sleep
 * size:     124 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_tick_sleep(uint param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  undefined4 uVar5;
  
  if (param_1 == 0 && param_2 == 0) {
    z_impl_k_yield();
  }
  else {
    if ((int)((param_2 + 1) - (uint)(param_1 < 0xfffffffe)) < 0 ==
        (SBORROW4(param_2,-1) != SBORROW4(param_2 + 1,(uint)(param_1 < 0xfffffffe)))) {
      iVar2 = z_impl_k_uptime_ticks();
      uVar4 = param_1 + iVar2;
    }
    else {
      uVar4 = -param_1 - 2;
    }
    iVar2 = DAT_000148a4;
    uVar5 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar5 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    *DAT_000148a8 = *(undefined4 *)(DAT_000148a4 + 8);
    clear_negative_priority_flag_dequeue_and_update_cache();
    z_add_timeout(*(int *)(iVar2 + 8) + 0x18,DAT_000148ac,param_1,param_2);
    iVar2 = *(int *)(iVar2 + 8);
    *(byte *)(iVar2 + 0xd) = *(byte *)(iVar2 + 0xd) | 0x10;
    arch_swap(uVar5);
    uVar3 = z_impl_k_uptime_ticks();
    if ((int)(uint)(uVar4 - uVar3 == 0) <= (int)-(uint)(uVar4 < uVar3)) {
      return uVar4 - uVar3;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x000148b0
 * name:     z_impl_k_sleep
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_sleep(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  
  if (param_2 == -1 && param_1 == -1) {
    z_impl_k_thread_suspend(*(undefined4 *)(DAT_000148dc + 8));
    uVar1 = 0xffffffff;
  }
  else {
    iVar2 = z_tick_sleep();
    uVar1 = __aeabi_uldivmod(iVar2,iVar2 >> 0x1f,10,0);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000148e0
 * name:     z_impl_z_current_get
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_z_current_get(void)

{
  return *(undefined4 *)(DAT_000148e8 + 8);
}

/* ============================================================================
 * address:  0x000149b4
 * name:     call_145b0_then_copy_optional_field_14
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void call_145b0_then_copy_optional_field_14(void)

{
  undefined4 *in_stack_00000008;
  
  z_pend_curr();
  if (in_stack_00000008 != (undefined4 *)0x0) {
    *in_stack_00000008 = *(undefined4 *)(*(int *)(DAT_000149d4 + 8) + 0x14);
  }
  return;
}

/* ============================================================================
 * address:  0x000149d8
 * name:     z_data_copy
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_data_copy(void)

{
  undefined4 in_r3;
  
  thunk_copy_bytes(DAT_000149f4,DAT_000149fc,DAT_000149f8 - DAT_000149f4);
  thunk_copy_bytes(DAT_00014a08,DAT_00014a04,DAT_00014a00,in_r3);
  return;
}

/* ============================================================================
 * address:  0x00014a0c
 * name:     elapsed
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint elapsed(void)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  
  if (*DAT_00014a1c != 0) {
    return 0;
  }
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
  iVar5 = *DAT_0000ee88;
  iVar4 = *DAT_0000ee8c;
  iVar3 = elapsed();
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar6);
  }
  InstructionSynchronizationBarrier(0xf);
  return (uint)(iVar3 + (iVar5 - iVar4)) / 15000;
}

/* ============================================================================
 * address:  0x00014a20
 * name:     next_timeout
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint next_timeout(void)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int *piVar4;
  
  piVar4 = (int *)*DAT_00014a5c;
  if (piVar4 == DAT_00014a5c) {
    elapsed();
  }
  else {
    uVar1 = elapsed();
    if (piVar4 != (int *)0x0) {
      uVar3 = piVar4[4] - uVar1;
      iVar2 = (piVar4[5] - ((int)uVar1 >> 0x1f)) - (uint)((uint)piVar4[4] < uVar1);
      if (iVar2 < (int)(uint)(uVar3 < 0x80000000)) {
        if (-1 < iVar2) {
          return uVar3;
        }
        return 0;
      }
    }
  }
  return 0x7fffffff;
}

/* ============================================================================
 * address:  0x00014a60
 * name:     remove_timeout
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void remove_timeout(int *param_1)

{
  uint uVar1;
  int *piVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  
  if (((param_1 != (int *)0x0) && (param_1 != *(int **)(DAT_00014a94 + 4))) &&
     (iVar3 = *param_1, iVar3 != 0)) {
    uVar1 = *(uint *)(iVar3 + 0x10);
    uVar4 = param_1[4];
    iVar5 = param_1[5];
    *(uint *)(iVar3 + 0x10) = uVar1 + uVar4;
    *(uint *)(iVar3 + 0x14) = *(int *)(iVar3 + 0x14) + iVar5 + (uint)CARRY4(uVar1,uVar4);
  }
  iVar3 = *param_1;
  piVar2 = (int *)param_1[1];
  *piVar2 = iVar3;
  *(int **)(iVar3 + 4) = piVar2;
  *param_1 = 0;
  param_1[1] = 0;
  return;
}

/* ============================================================================
 * address:  0x00014a98
 * name:     z_add_timeout
 * size:     228 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_add_timeout(int *param_1,int param_2,uint param_3,int param_4)

{
  bool bVar1;
  int *piVar2;
  undefined4 uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  undefined4 *puVar7;
  int iVar8;
  undefined4 uVar9;
  undefined4 *puVar10;
  
  if (param_4 != -1 || param_3 != 0xffffffff) {
    param_1[2] = param_2;
    uVar9 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar9 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar5 = getBasePriority(), uVar5 == 0 || 0x20 < uVar5)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    iVar4 = (param_4 + 1) - (uint)(param_3 != 0xffffffff);
    if (iVar4 < 0 == (SBORROW4(param_4,-1) != SBORROW4(param_4 + 1,(uint)(param_3 != 0xffffffff))))
    {
      uVar5 = elapsed(param_1,param_2,param_3 + 1,iVar4,param_4);
      iVar8 = param_3 + 1 + uVar5;
      iVar4 = param_4 + (uint)(0xfffffffe < param_3) +
              ((int)uVar5 >> 0x1f) + (uint)CARRY4(param_3 + 1,uVar5);
    }
    else {
      uVar5 = -*DAT_00014b7c - 2;
      iVar8 = uVar5 - param_3;
      iVar4 = (((-1 - DAT_00014b7c[1]) - (uint)(0xfffffffe < *DAT_00014b7c)) - param_4) -
              (uint)(uVar5 < param_3);
      if (iVar4 < (int)(uint)(iVar8 == 0)) {
        iVar8 = 1;
        iVar4 = 0;
      }
    }
    param_1[4] = iVar8;
    param_1[5] = iVar4;
    piVar2 = DAT_00014b80;
    puVar10 = (undefined4 *)*DAT_00014b80;
    puVar7 = (undefined4 *)DAT_00014b80[1];
    if (puVar10 == DAT_00014b80) {
      puVar10 = (undefined4 *)0x0;
    }
    for (; puVar10 != (undefined4 *)0x0; puVar10 = (undefined4 *)*puVar10) {
      uVar5 = puVar10[4];
      iVar4 = puVar10[5];
      uVar6 = param_1[4];
      iVar8 = param_1[5];
      if ((int)((iVar8 - iVar4) - (uint)(uVar6 < uVar5)) < 0 !=
          (SBORROW4(iVar8,iVar4) != SBORROW4(iVar8 - iVar4,(uint)(uVar6 < uVar5)))) {
        puVar7 = (undefined4 *)puVar10[1];
        puVar10[4] = uVar5 - uVar6;
        puVar10[5] = (iVar4 - iVar8) - (uint)(uVar5 < uVar6);
        *param_1 = (int)puVar10;
        param_1[1] = (int)puVar7;
        *puVar7 = param_1;
        puVar10[1] = param_1;
        goto LAB_00014b4a;
      }
      param_1[4] = uVar6 - uVar5;
      param_1[5] = (iVar8 - iVar4) - (uint)(uVar6 < uVar5);
      if (puVar10 == puVar7) break;
    }
    *param_1 = (int)piVar2;
    param_1[1] = (int)puVar7;
    *puVar7 = param_1;
    piVar2[1] = (int)param_1;
LAB_00014b4a:
    if (((int *)*piVar2 != piVar2) && (param_1 == (int *)*piVar2)) {
      uVar3 = next_timeout();
      sys_clock_set_timeout(uVar3,0);
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar9);
    }
    InstructionSynchronizationBarrier(0xf);
  }
  return;
}

/* ============================================================================
 * address:  0x00014b84
 * name:     sys_clock_announce
 * size:     282 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void sys_clock_announce(uint param_1)

{
  byte bVar1;
  bool bVar2;
  uint *puVar3;
  uint *puVar4;
  int *piVar5;
  int iVar6;
  int *piVar7;
  undefined4 uVar8;
  uint uVar9;
  uint uVar10;
  undefined4 uVar11;
  int iVar12;
  uint uVar13;
  uint uVar14;
  
  piVar5 = DAT_00014c54;
  puVar3 = DAT_00014c4c;
  uVar11 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar11 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar9 = getBasePriority(), uVar9 == 0 || 0x20 < uVar9)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  *DAT_00014c4c = param_1;
  puVar4 = DAT_00014c50;
  piVar7 = (int *)*piVar5;
  if (piVar7 == piVar5) {
    piVar7 = (int *)0x0;
  }
  do {
    uVar9 = *puVar4;
    uVar14 = puVar4[1];
    uVar10 = *puVar3;
    if (piVar7 == (int *)0x0) goto LAB_00014c22;
    uVar13 = piVar7[4];
    iVar12 = piVar7[5];
    iVar6 = (int)uVar10 >> 0x1f;
    if ((int)((iVar6 - iVar12) - (uint)(uVar10 < uVar13)) < 0 !=
        (SBORROW4(iVar6,iVar12) != SBORROW4(iVar6 - iVar12,(uint)(uVar10 < uVar13)))) {
      piVar7[4] = uVar13 - uVar10;
      piVar7[5] = (iVar12 - iVar6) - (uint)(uVar13 < uVar10);
      goto LAB_00014c22;
    }
    piVar7[4] = 0;
    piVar7[5] = 0;
    *puVar4 = uVar13 + uVar9;
    puVar4[1] = uVar14 + ((int)uVar13 >> 0x1f) + (uint)CARRY4(uVar13,uVar9);
    iVar6 = remove_timeout();
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(uVar11);
    }
    InstructionSynchronizationBarrier(0xf);
    (**(code **)(iVar6 + 8))();
    uVar11 = 0;
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      uVar11 = getBasePriority();
    }
    bVar2 = (bool)isCurrentModePrivileged();
    if ((bVar2) && (uVar9 = getBasePriority(), uVar9 == 0 || 0x20 < uVar9)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    piVar7 = (int *)*piVar5;
    uVar10 = *puVar3 - uVar13;
    *puVar3 = uVar10;
  } while (piVar7 != piVar5);
  uVar9 = *puVar4;
  uVar14 = puVar4[1];
LAB_00014c22:
  *puVar4 = uVar10 + uVar9;
  puVar4[1] = uVar14 + ((int)uVar10 >> 0x1f) + (uint)CARRY4(uVar10,uVar9);
  *puVar3 = 0;
  uVar8 = next_timeout();
  sys_clock_set_timeout(uVar8,0);
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(uVar11);
  }
  InstructionSynchronizationBarrier(0xf);
  uVar11 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar11 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar9 = getBasePriority(), uVar9 == 0 || 0x20 < uVar9)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  iVar12 = *(int *)(DAT_000145a4 + 8);
  iVar6 = *DAT_000145a8;
  if (*DAT_000145a8 != iVar12) {
    bVar1 = *(byte *)(DAT_000145a4 + 0x10);
    *DAT_000145a8 = 0;
    if ((*(char *)(DAT_000145ac + (uint)bVar1) == '\0') ||
       (iVar6 = sliceable(iVar12), iVar6 == 0)) goto LAB_00014572;
    iVar6 = iVar12;
    if ((*(byte *)(iVar12 + 0xd) & 0x1f) == 0) {
      move_thread_to_end_of_prio_q(iVar12);
    }
  }
  abort_indexed_timeout_and_reschedule_if_accepted(iVar6);
LAB_00014572:
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(uVar11);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x00014c58
 * name:     sys_clock_tick_get
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 sys_clock_tick_get(void)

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
  uVar2 = elapsed();
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return CONCAT44(DAT_00014c88[1] + ((int)uVar2 >> 0x1f) + (uint)CARRY4(uVar2,*DAT_00014c88),
                  uVar2 + *DAT_00014c88);
}

/* ============================================================================
 * address:  0x00014d70
 * name:     z_impl_k_timer_start
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_timer_start(int param_1,undefined4 param_2,int param_3,int param_4,undefined4 param_5,
                 undefined4 param_6)

{
  bool bVar1;
  
  if (param_4 == -1 && param_3 == -1) {
    return;
  }
  if ((int)((param_4 + 1) - (uint)(param_3 != -1)) < 0 ==
      (SBORROW4(param_4,-1) != SBORROW4(param_4 + 1,(uint)(param_3 != -1)))) {
    if (param_4 < (int)(uint)(param_3 == 0)) {
      param_3 = 1;
      param_4 = 0;
    }
    bVar1 = param_3 != 0;
    param_3 = param_3 + -1;
    param_4 = param_4 + -1 + (uint)bVar1;
  }
  z_abort_timeout(param_1);
  *(undefined4 *)(param_1 + 0x28) = param_5;
  *(undefined4 *)(param_1 + 0x2c) = param_6;
  *(undefined4 *)(param_1 + 0x30) = 0;
  z_add_timeout(param_1,DAT_00014dc8,param_3,param_4);
  return;
}

/* ============================================================================
 * address:  0x00014dcc
 * name:     z_impl_k_poll
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_poll(undefined4 param_1,undefined4 param_2,uint param_3,uint param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 uVar6;
  
  iVar5 = *(int *)(DAT_00014e78 + 8);
  *(undefined1 *)(iVar5 + 0x60) = 1;
  *(undefined1 *)(iVar5 + 0x61) = 1;
  uVar3 = register_events(param_1,param_2,iVar5 + 0x60,param_3 == 0 && param_4 == 0,param_1,param_2);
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
  if (*(char *)(iVar5 + 0x60) == '\0') {
    clear_event_registrations(param_1,uVar3,uVar6);
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    uVar6 = 0;
  }
  else {
    *(undefined1 *)(iVar5 + 0x60) = 0;
    if ((param_3 | param_4) == 0) {
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar6);
      }
      InstructionSynchronizationBarrier(0xf);
      uVar6 = 0xfffffff5;
    }
    else {
      uVar6 = z_pend_curr(DAT_00014e80,uVar6,DAT_00014e7c,param_3 | param_4,param_3,param_4);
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
      clear_event_registrations(param_1,uVar3,uVar4);
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar4);
      }
      InstructionSynchronizationBarrier(0xf);
    }
  }
  return uVar6;
}

/* ============================================================================
 * address:  0x00014ee4
 * name:     store_0x200014e8_at_param_offset_0x80
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_0x200014e8_at_param_offset_0x80(int param_1)

{
  *(undefined4 *)(param_1 + 0x80) = DAT_00014eec;
  return;
}

/* ============================================================================
 * address:  0x00014f24
 * name:     format_variadic_args_via_format_string
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void format_variadic_args_via_format_string(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uStack_c;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_c = param_2;
  uStack_8 = param_3;
  uStack_4 = param_4;
  format_output_from_format_string(*DAT_00014f44,param_1,&uStack_c,DAT_00014f44,param_1,&uStack_c,param_3);
  return;
}

/* ============================================================================
 * address:  0x00014f54
 * name:     write_c_string_and_lf_via_callback
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_c_string_and_lf_via_callback(char *param_1)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  char *pcVar4;
  
  iVar3 = *DAT_00014f90;
  if ((int)((uint)*(byte *)(iVar3 + 2) << 0x1e) < 0) {
    uVar2 = 0;
    while( true ) {
      pcVar4 = param_1 + 1;
      if (*param_1 == '\0') break;
      iVar1 = (**(code **)(iVar3 + 4))(*param_1,iVar3);
      param_1 = pcVar4;
      if (iVar1 < 0) {
        uVar2 = 0xffffffff;
      }
    }
    iVar3 = (**(code **)(iVar3 + 4))(10,iVar3);
    if (-1 < iVar3) {
      return uVar2;
    }
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x00014f94
 * name:     format_into_sized_buffer_and_terminate_current_pointer
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void format_into_sized_buffer_and_terminate_current_pointer(undefined1 *param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  int iVar2;
  undefined1 auStack_34 [2];
  undefined1 local_32;
  undefined4 local_30;
  undefined1 *local_24;
  undefined1 *local_20;
  undefined4 uStack_4;
  
  uStack_4 = param_4;
  fill_bytes_with_value(auStack_34,0,0x1c);
  local_32 = 2;
  local_30 = DAT_00014fe8;
  iVar2 = 0;
  if (param_2 != 0) {
    uVar1 = param_2;
    if (0x7fffffff < param_2) {
      uVar1 = 0x80000000;
    }
    iVar2 = uVar1 - 1;
  }
  local_20 = param_1 + iVar2;
  local_24 = param_1;
  format_output_from_format_string(auStack_34,param_3,&uStack_4,iVar2,&uStack_4);
  if (param_2 != 0) {
    local_24 = *(undefined1 **)((int)auStack_34 + 0x10);
    *local_24 = 0;
  }
  return;
}

/* ============================================================================
 * address:  0x00014fec
 * name:     format_into_buffer_and_terminate_at_count
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void format_into_buffer_and_terminate_at_count(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined1 extraout_r3;
  undefined1 uVar2;
  undefined1 auStack_3c [2];
  undefined1 local_3a;
  undefined4 local_38;
  int local_2c;
  int local_28;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_8 = param_3;
  uStack_4 = param_4;
  fill_bytes_with_value(auStack_3c,0,0x1c);
  local_3a = 2;
  local_38 = DAT_00015038;
  local_28 = param_1 + 0x7fffffff;
  local_2c = param_1;
  iVar1 = format_output_from_format_string(auStack_3c,param_2,&uStack_8,local_28,&uStack_8);
  uVar2 = extraout_r3;
  if (-1 < iVar1) {
    uVar2 = 0;
  }
  if (-1 < iVar1) {
    *(undefined1 *)(param_1 + iVar1) = uVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x0001503c
 * name:     scan_formatted_input_with_context
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void scan_formatted_input_with_context(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined1 auStack_3c [2];
  undefined1 local_3a;
  undefined4 local_34;
  undefined4 local_2c;
  undefined4 uStack_8;
  undefined4 uStack_4;
  
  uStack_8 = param_3;
  uStack_4 = param_4;
  fill_bytes_with_value(auStack_3c,0,0x1c);
  local_3a = 1;
  local_34 = DAT_00015078;
  local_2c = param_1;
  scan_input_from_format_string(auStack_3c,param_2,&uStack_8,DAT_00015078,&uStack_8);
  return;
}

/* ============================================================================
 * address:  0x0001507c
 * name:     parse_radix_integer_with_end_pointer
 * size:     194 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint parse_radix_integer_with_end_pointer(byte *param_1,undefined4 *param_2,uint param_3)

{
  ulonglong uVar1;
  byte *pbVar2;
  uint uVar3;
  int iVar4;
  uint uVar6;
  byte *pbVar7;
  uint uVar8;
  bool bVar9;
  uint uVar10;
  
  if ((0x24 < param_3) || (pbVar7 = param_1, param_3 == 1)) {
    uVar10 = read_u32_at_0x20007588();
    *(undefined4 *)(0x0cU + uVar10) = 0x16;
    if (param_2 != (undefined4 *)0x0) {
      *param_2 = param_1;
    }
    return 0;
  }
  do {
    do {
      pbVar2 = pbVar7;
      pbVar7 = pbVar2 + 1;
      uVar6 = (uint)*pbVar2;
    } while (uVar6 - 9 < 5);
  } while (uVar6 == 0x20);
  if (uVar6 == 0x2b) {
    uVar8 = 0;
  }
  else {
    if (uVar6 != 0x2d) {
      uVar8 = 0;
      goto LAB_000150b8;
    }
    uVar8 = 1;
  }
  pbVar7 = pbVar2 + 2;
  uVar6 = (uint)pbVar2[1];
LAB_000150b8:
  if (uVar6 == 0x30) {
    if (((*pbVar7 | 0x20) == 0x78) && ((param_3 & 0xffffffef) == 0)) {
      uVar6 = (uint)pbVar7[1];
      param_3 = 0x10;
      param_1 = pbVar7;
      pbVar7 = pbVar7 + 2;
    }
    else if (param_3 == 0) {
      param_3 = 8;
    }
  }
  else if (param_3 == 0) {
    param_3 = 10;
  }
  uVar3 = 0;
  while( true ) {
    if (0x39 < uVar6) {
      uVar6 = (uVar6 - 1 | 0x20) - 0x26;
    }
    uVar6 = uVar6 - 0x30;
    if (param_3 <= uVar6) break;
    uVar1 = (ulonglong)uVar3;
    uVar3 = (uint)(uVar1 * param_3);
    if (((int)(uVar1 * param_3 >> 0x20) != 0) ||
       (bVar9 = CARRY4(uVar3,uVar6), uVar3 = uVar3 + uVar6, bVar9)) {
      uVar8 = uVar8 | 2;
    }
    uVar6 = (uint)*pbVar7;
    param_1 = pbVar7;
    pbVar7 = pbVar7 + 1;
  }
  if (param_2 != (undefined4 *)0x0) {
    *param_2 = param_1;
  }
  if ((int)(uVar8 << 0x1f) < 0) {
    uVar3 = -uVar3;
  }
  if ((int)(uVar8 << 0x1e) < 0) {
    iVar4 = read_u32_at_0x20007588();
    *(undefined4 *)(0x0cU + (uint)iVar4) = 0x22;
    uVar3 = 0xffffffff;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00015144
 * name:     format_output_from_format_string
 * size:     1096 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Type propagation algorithm not settling */

undefined1 * format_output_from_format_string(int param_1,byte *param_2,uint *param_3)

{
  int iVar1;
  int iVar2;
  byte *pbVar3;
  uint uVar4;
  undefined4 uVar5;
  code *pcVar6;
  uint uVar7;
  uint *puVar8;
  uint *puVar9;
  undefined1 *puVar10;
  undefined1 *puVar11;
  uint uVar12;
  undefined1 *puVar13;
  uint uVar14;
  uint uVar15;
  uint uVar16;
  uint uVar17;
  byte *local_48;
  uint local_44;
  undefined1 auStack_35 [17];
  
  pcVar6 = *(code **)(param_1 + 4);
  if ((int)((uint)*(byte *)(param_1 + 2) << 0x1e) < 0) {
    puVar10 = (undefined1 *)0x0;
    do {
      while( true ) {
        uVar15 = (uint)*param_2;
        if (uVar15 == 0) {
          return puVar10;
        }
        if (uVar15 != 0x25) break;
        uVar15 = (uint)param_2[1];
        local_48 = param_2 + 2;
        if (uVar15 == 0x25) goto LAB_00015172;
        uVar16 = 0;
        uVar12 = 0;
        uVar4 = 0;
        puVar8 = param_3;
        do {
          uVar7 = uVar4;
          param_3 = puVar8;
          if (uVar12 < 0x20) {
            switch(uVar15) {
            default:
              if (9 < uVar15 - 0x30) goto LAB_000151c4;
LAB_0001522a:
              uVar12 = uVar12 | 0x20;
              uVar16 = uVar16 * 10 + (uVar15 - 0x30);
              break;
            case 0x23:
              uVar12 = uVar12 | 0x10;
              break;
            case 0x27:
              break;
            case 0x2b:
              uVar12 = uVar12 | 2;
            case 0x20:
              uVar12 = uVar12 | 4;
              break;
            case 0x2d:
              uVar12 = uVar12 | 8;
              break;
            case 0x30:
              uVar12 = uVar12 | 1;
            }
          }
          else if (uVar12 < 0x80) {
            if (uVar15 - 0x30 < 10) {
              if (-1 < (int)(uVar12 << 0x19)) goto LAB_0001522a;
              uVar7 = uVar4 * 10 + (uVar15 - 0x30);
            }
            else {
LAB_000151c4:
              if (uVar15 == 0x2a) {
                param_3 = puVar8 + 1;
                uVar15 = *puVar8;
                uVar7 = uVar15;
                if (-1 < (int)(uVar12 << 0x19)) {
                  if ((int)uVar15 < 0) {
                    uVar16 = -uVar15;
                    uVar12 = uVar12 | 0x28;
                    uVar7 = uVar4;
                  }
                  else {
                    uVar12 = uVar12 | 0x20;
                    uVar7 = uVar4;
                    uVar16 = uVar15;
                  }
                }
              }
              else {
                if (uVar15 != 0x2e) goto LAB_00015248;
                if ((int)(uVar12 << 0x19) < 0) {
                  return puVar10;
                }
                uVar12 = uVar12 | 0x40;
              }
            }
          }
          else {
LAB_00015248:
            if (uVar15 == 0x6c) {
              if ((int)(uVar12 << 0x18) < 0) {
                uVar12 = uVar12 | 0x200;
              }
              uVar12 = uVar12 | 0x80;
            }
            else if (uVar15 < 0x6d) {
              if (uVar15 != 0x68) {
                if ((uVar15 == 0x6a) || (uVar15 == 0x4c)) {
                  uVar12 = uVar12 | 0x280;
                  goto switchD_000151a6_caseD_27;
                }
                break;
              }
              if ((int)(uVar12 << 0x17) < 0) {
                uVar12 = uVar12 | 0x200;
              }
              uVar12 = uVar12 | 0x100;
            }
            else if ((uVar15 != 0x74) && (uVar15 != 0x7a)) break;
          }
switchD_000151a6_caseD_27:
          pbVar3 = local_48 + 1;
          uVar15 = (uint)*local_48;
          uVar4 = uVar7;
          puVar8 = param_3;
          local_48 = pbVar3;
        } while (uVar15 != 0);
        uVar4 = uVar15 | 0x20;
        if ((int)uVar7 < 0) {
          uVar12 = uVar12 & 0xffffffbf;
          uVar7 = 0;
        }
        if ((uVar4 - 0x65 < 3) || (uVar4 == 0x61)) {
          uVar15 = 7;
          puVar8 = (uint *)(((int)param_3 + 7U & 0xfffffff8) + 8);
          puVar11 = DAT_000154f0;
          goto LAB_0001528e;
        }
        uVar17 = uVar7;
        uVar14 = uVar7;
        switch(uVar15) {
        case 99:
          puVar8 = param_3 + 1;
          uVar15 = 1;
          puVar11 = auStack_35 + 1;
          auStack_35[1] = (char)*param_3;
          goto LAB_0001528e;
        case 100:
        case 0x69:
          if ((int)(uVar12 << 0x18) < 0) {
            if ((int)(uVar12 << 0x16) < 0) {
              puVar9 = (uint *)((int)param_3 + 7U & 0xfffffff8);
              puVar8 = puVar9 + 2;
              uVar4 = *puVar9;
            }
            else {
              puVar8 = param_3 + 1;
              uVar4 = *param_3;
            }
          }
          else {
            puVar8 = param_3 + 1;
            uVar4 = *param_3;
            if ((int)(uVar12 << 0x17) < 0) {
              if ((int)(uVar12 << 0x16) < 0) {
                uVar4 = (uint)(char)uVar4;
              }
              else {
                uVar4 = (uint)(short)uVar4;
              }
            }
          }
          local_44 = uVar12 & 0xffffffef;
          if ((int)uVar4 < 0) {
            uVar4 = -uVar4;
            local_44 = local_44 | 0x400;
LAB_0001539e:
            uVar5 = 10;
            goto LAB_000153a4;
          }
          if (((uVar4 != 0) || (-1 < (int)(uVar12 << 0x19))) || (uVar7 != 0)) goto LAB_0001539e;
          goto LAB_00015410;
        default:
          if (uVar4 == 0x78) {
            if (uVar15 == 0x58) {
              uVar5 = 0x210;
            }
            else {
              uVar5 = 0x10;
            }
            break;
          }
          iVar1 = (*pcVar6)(0x25,param_1);
          if (iVar1 < 0) {
            return (undefined1 *)0xffffffff;
          }
          puVar10 = puVar10 + 2;
          goto LAB_00015174;
        case 0x6f:
          uVar5 = 8;
          uVar15 = 0;
          break;
        case 0x70:
          uVar12 = uVar12 | 0x10;
          uVar5 = 0x10;
          uVar15 = 0x78;
          break;
        case 0x73:
          puVar8 = param_3 + 1;
          puVar11 = (undefined1 *)*param_3;
          if ((undefined1 *)*param_3 == (undefined1 *)0x0) {
            puVar11 = DAT_000154f4;
          }
          if ((uVar12 & 0x40) == 0) {
            uVar7 = 0xffffffff;
          }
          uVar15 = bounded_strlen(puVar11,uVar7);
LAB_0001528e:
          uVar4 = uVar16;
          if (-1 < (int)(uVar12 << 0x1c)) {
            for (; uVar15 < uVar4; uVar4 = uVar4 - 1) {
              iVar1 = (*pcVar6)(0x20,param_1);
              if (iVar1 < 0) {
                return (undefined1 *)0xffffffff;
              }
            }
            puVar10 = puVar10 + (uVar16 - uVar4);
          }
          puVar13 = puVar11;
          while (puVar13 != puVar11 + uVar15) {
            iVar1 = (*pcVar6)(*puVar13,param_1);
            puVar13 = puVar13 + 1;
            if (iVar1 < 0) {
              return (undefined1 *)0xffffffff;
            }
          }
          iVar1 = uVar4 - uVar15;
          puVar10 = puVar13 + ((int)puVar10 - (int)puVar11);
          puVar11 = puVar10;
          param_3 = puVar8;
          goto LAB_000155c4;
        case 0x75:
          uVar12 = uVar12 & 0xffffffef;
          uVar5 = 10;
        }
        if ((int)(uVar12 << 0x18) < 0) {
          if ((int)(uVar12 << 0x16) < 0) {
            puVar9 = (uint *)((int)param_3 + 7U & 0xfffffff8);
            puVar8 = puVar9 + 2;
            uVar4 = *puVar9;
          }
          else {
            puVar8 = param_3 + 1;
            uVar4 = *param_3;
          }
        }
        else {
          puVar8 = param_3 + 1;
          uVar4 = *param_3;
          if ((int)(uVar12 << 0x17) < 0) {
            if ((int)(uVar12 << 0x16) < 0) {
              uVar4 = uVar4 & 0xff;
            }
            else {
              uVar4 = uVar4 & 0xffff;
            }
          }
        }
        if (uVar4 == 0) {
          local_44 = uVar12 & 0xffffffe9;
          if ((-1 < (int)(uVar12 << 0x19)) || (uVar7 != 0)) goto LAB_000153a4;
          uVar4 = uVar12 & 0xffffffe8;
LAB_0001544c:
          local_44 = uVar4 & 0x10;
          uVar17 = uVar14;
          if (local_44 == 0) {
LAB_000153d6:
            local_44 = uVar4 & 0x406;
            if (local_44 != 0) {
              uVar17 = uVar17 + 1;
              local_44 = 0;
            }
          }
          else {
            if (uVar15 != 0) goto LAB_000154de;
            uVar17 = uVar14 + 1;
          }
        }
        else {
          local_44 = uVar12 & 0xfffffff9;
LAB_000153a4:
          iVar1 = convert_uint_to_digit_string_by_base(uVar4,auStack_35 + 1,uVar5);
          uVar14 = iVar1 - (int)(auStack_35 + 1);
          uVar4 = local_44;
          if ((-1 < (int)(local_44 << 0x19)) ||
             (uVar4 = local_44 & 0xfffffffe, (int)uVar7 <= (int)uVar14)) goto LAB_0001544c;
          uVar12 = local_44;
          if (uVar15 == 0) {
LAB_00015410:
            uVar4 = uVar12 & 0xffffffee;
            goto LAB_000153d6;
          }
          local_44 = local_44 & 0x10;
          if (local_44 == 0) goto LAB_000153d6;
LAB_000154de:
          uVar17 = uVar17 + 2;
        }
        if (-1 < (int)(uVar4 << 0x1c)) {
          uVar12 = uVar17;
          if (((int)(uVar4 << 0x1f) < 0) && (uVar7 = uVar14, (int)uVar17 < (int)uVar16)) {
            iVar1 = uVar16 - uVar17;
            uVar17 = uVar16;
            uVar12 = uVar16;
            uVar7 = iVar1 + uVar14;
          }
          for (; (int)uVar17 < (int)uVar16; uVar17 = uVar17 + 1) {
            iVar1 = (*pcVar6)(0x20,param_1);
            if (iVar1 < 0) {
              return (undefined1 *)0xffffffff;
            }
          }
          puVar10 = puVar10 + (uVar17 - uVar12);
        }
        if (local_44 == 0) {
          puVar11 = puVar10;
          if ((uVar4 & 0x406) != 0) {
            puVar10 = puVar10 + 1;
            if ((uVar4 & 2) == 0) {
              uVar15 = 0x20;
            }
            else {
              uVar15 = 0x2b;
            }
            if ((uVar4 & 0x400) != 0) {
              uVar15 = 0x2d;
            }
            goto LAB_00015562;
          }
        }
        else {
          iVar1 = (*pcVar6)(0x30,param_1);
          if (iVar1 < 0) {
            return (undefined1 *)0xffffffff;
          }
          if (uVar15 != 0) {
            puVar10 = puVar10 + 2;
LAB_00015562:
            iVar1 = (*pcVar6)(uVar15,param_1);
            puVar11 = puVar10;
            goto joined_r0x0001556a;
          }
          puVar10 = puVar10 + 1;
          puVar11 = puVar10;
        }
        while (uVar15 = uVar14, (int)uVar14 < (int)(puVar11 + (uVar7 - (int)puVar10))) {
          puVar10 = puVar10 + 1;
          iVar1 = (*pcVar6)(0x30,param_1);
joined_r0x0001556a:
          if (iVar1 < 0) {
            return (undefined1 *)0xffffffff;
          }
        }
        while (uVar15 != 0) {
          iVar1 = (*pcVar6)(auStack_35[uVar15],param_1);
          uVar15 = uVar15 - 1;
          if (iVar1 < 0) {
            return (undefined1 *)0xffffffff;
          }
        }
        puVar10 = puVar10 + uVar14;
        iVar1 = uVar16 - uVar17;
        puVar11 = puVar10;
        param_3 = puVar8;
LAB_000155c4:
        while (param_2 = local_48, 0 < (int)(puVar11 + (iVar1 - (int)puVar10))) {
          puVar10 = puVar10 + 1;
          iVar2 = (*pcVar6)(0x20,param_1);
          if (iVar2 < 0) {
            return (undefined1 *)0xffffffff;
          }
        }
      }
      local_48 = param_2 + 1;
LAB_00015172:
      puVar10 = puVar10 + 1;
LAB_00015174:
      iVar1 = (*pcVar6)(uVar15,param_1);
      param_2 = local_48;
    } while (-1 < iVar1);
  }
  return (undefined1 *)0xffffffff;
}

/* ============================================================================
 * address:  0x000155d0
 * name:     scan_input_from_format_string
 * size:     1004 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint scan_input_from_format_string(int param_1,byte *param_2,undefined4 *param_3)

{
  ulonglong uVar1;
  uint uVar2;
  uint uVar3;
  uint extraout_r1;
  byte bVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  byte *pbVar9;
  undefined1 *puVar10;
  undefined1 *puVar11;
  int iVar12;
  uint uVar13;
  uint uVar14;
  uint uVar15;
  bool bVar16;
  undefined8 uVar17;
  undefined4 *local_50;
  undefined4 local_4c;
  byte local_48 [36];
  
  uVar15 = 0;
  local_4c = 0;
  local_50 = param_3;
LAB_000155e2:
  do {
    while( true ) {
      while( true ) {
        pbVar9 = param_2 + 1;
        uVar7 = (uint)*param_2;
        if (uVar7 == 0) {
          return uVar15;
        }
        if ((4 < uVar7 - 9) && (uVar7 != 0x20)) break;
        retry_claim_until_non_retryable_then_release(param_1,&local_4c);
        param_2 = pbVar9;
      }
      if (uVar7 == 0x25) break;
LAB_000155fa:
      uVar2 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
      if ((int)uVar2 < 0) {
LAB_00015822:
        if (uVar15 != 0) {
          return uVar15;
        }
        return 0xffffffff;
      }
      param_2 = pbVar9;
      if ((uVar2 & 0xff) != uVar7) {
        release_slot_and_decrement_counter_if_claim_succeeded(uVar2,param_1,&local_4c);
        return uVar15;
      }
    }
    uVar7 = (uint)param_2[1];
    pbVar9 = param_2 + 2;
    if (uVar7 == 0x25) goto LAB_000155fa;
    if (uVar7 == 0x2a) {
      pbVar9 = param_2 + 3;
      uVar7 = (uint)param_2[2];
      uVar2 = 1;
    }
    else {
      uVar2 = 0;
    }
    while( true ) {
      iVar12 = 0;
      param_2 = pbVar9;
      while (uVar5 = uVar7 - 0x30 & 0xff, uVar5 < 10) {
        uVar2 = uVar2 | 2;
        iVar12 = iVar12 * 10 + uVar5;
        uVar7 = (uint)*param_2;
        param_2 = param_2 + 1;
      }
      if (-1 < (int)(uVar2 << 0x1e)) break;
      if (uVar7 != 0x24) goto LAB_0001569e;
      bVar16 = false;
      uVar2 = uVar2 & 0xfffd;
      for (iVar6 = 1; iVar6 < iVar12; iVar6 = iVar6 + 1) {
        bVar16 = true;
      }
      local_50 = param_3;
      if (bVar16) {
        iVar6 = (iVar12 + -1) * 4;
        if (iVar12 < 1) {
          iVar6 = 0;
        }
        local_50 = (undefined4 *)((int)param_3 + iVar6);
      }
      pbVar9 = param_2 + 1;
      uVar7 = (uint)*param_2;
    }
    iVar12 = -1;
LAB_0001569e:
    if (uVar7 == 0x6c) {
      uVar7 = (uint)*param_2;
      if (uVar7 == 0x6c) {
        uVar2 = uVar2 | 0xc;
LAB_00015700:
        uVar7 = (uint)param_2[1];
        pbVar9 = param_2 + 2;
      }
      else {
        uVar2 = uVar2 | 4;
LAB_000156f8:
        pbVar9 = param_2 + 1;
      }
LAB_000156b0:
      param_2 = pbVar9;
      if (uVar7 == 0) {
        return uVar15;
      }
    }
    else {
      if (uVar7 < 0x6d) {
        if (uVar7 == 0x68) {
          uVar7 = (uint)*param_2;
          if (uVar7 == 0x68) {
            uVar2 = uVar2 | 0x30;
            goto LAB_00015700;
          }
          uVar2 = uVar2 | 0x20;
          goto LAB_000156f8;
        }
        if ((uVar7 != 0x6a) && (pbVar9 = param_2, uVar7 != 0x4c)) goto LAB_000156b0;
        uVar2 = uVar2 | 8;
LAB_0001571c:
        pbVar9 = param_2 + 1;
        uVar7 = (uint)*param_2;
        goto LAB_000156b0;
      }
      if ((uVar7 == 0x74) || (uVar7 == 0x7a)) goto LAB_0001571c;
    }
    uVar17 = find_character_in_string(DAT_0001590c,uVar7);
    if ((int)uVar17 == 0) {
      return uVar15;
    }
    uVar5 = uVar2 & 1;
    if (uVar5 == 0) {
      puVar10 = (undefined1 *)*local_50;
      local_50 = local_50 + 1;
    }
    else {
      puVar10 = (undefined1 *)0x0;
    }
    if (uVar7 != 0x6e) {
      if (uVar7 != 99) {
        if (uVar7 == 0x5b) {
          fill_bytes_with_value(local_48,0);
          iVar6 = 0;
          uVar7 = 0;
          bVar16 = false;
          iVar8 = 0;
          pbVar9 = param_2;
          do {
            param_2 = pbVar9 + 1;
            uVar2 = (uint)*pbVar9;
            if (uVar2 == 0) goto LAB_00015816;
            if (uVar2 == 0x5e) {
              if (iVar6 != 0) goto LAB_000157c4;
              iVar8 = 1;
            }
            else {
              if (iVar8 < iVar6) {
                if (uVar2 == 0x5d) goto LAB_000157d4;
                if (uVar2 != 0x2d) goto LAB_000157c4;
                if (!bVar16) {
                  bVar16 = true;
                  goto LAB_00015788;
                }
              }
              else {
LAB_000157c4:
                if (!bVar16) {
                  uVar7 = uVar2;
                }
              }
              while( true ) {
                local_48[uVar2 >> 3] = (byte)(1 << (uVar2 & 7)) | local_48[uVar2 >> 3];
                if (uVar2 == uVar7) break;
                if (uVar2 < uVar7) {
                  bVar4 = (char)uVar2 + 1;
                }
                else {
                  bVar4 = (char)uVar2 - 1;
                }
                uVar2 = (uint)bVar4;
              }
              bVar16 = false;
            }
LAB_00015788:
            iVar6 = iVar6 + 1;
            pbVar9 = param_2;
          } while( true );
        }
        iVar6 = retry_claim_until_non_retryable_then_release(param_1,&local_4c);
        if (iVar6 < 0) goto LAB_00015822;
        if (uVar7 == 0x6f) {
          uVar7 = 8;
LAB_00015880:
          uVar17 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
          if ((int)uVar17 == 0x2b) {
LAB_00015894:
            iVar12 = iVar12 + -1;
            if ((iVar12 == 0) || (uVar17 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c), (int)uVar17 < 0)) {
LAB_00015816:
              if ((*(byte *)(param_1 + 2) & 0xc) == 0) {
                return uVar15;
              }
              goto LAB_00015822;
            }
          }
          else if ((int)uVar17 == 0x2d) {
            uVar2 = uVar2 | 0x40;
            goto LAB_00015894;
          }
          uVar3 = (uint)((ulonglong)uVar17 >> 0x20);
          uVar14 = (uint)uVar17;
          if (uVar14 != 0x30) {
            iVar6 = iVar12;
            if (uVar7 == 0) {
              uVar7 = 10;
            }
            goto LAB_0001593a;
          }
          iVar6 = iVar12 + -1;
          if (iVar6 == 0) {
LAB_000158c0:
            uVar13 = 0;
            iVar12 = 0;
          }
          else {
            uVar17 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
            uVar3 = (uint)((ulonglong)uVar17 >> 0x20);
            uVar14 = (uint)uVar17;
            if ((int)uVar14 < 0) goto LAB_000158c0;
            uVar2 = uVar2 | 0x80;
            if ((uVar14 | 0x20) == 0x78) {
              if ((uVar7 & 0xffffffef) == 0) {
                if (iVar12 + -2 != 0) {
                  uVar17 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
                  uVar3 = (uint)((ulonglong)uVar17 >> 0x20);
                  uVar14 = (uint)uVar17;
                  if (-1 < (int)uVar14) {
                    uVar7 = 0x10;
                    iVar6 = iVar12 + -2;
                    goto LAB_0001593a;
                  }
                }
                goto LAB_000158c0;
              }
            }
            else if (uVar7 == 0) {
              uVar7 = 8;
            }
LAB_0001593a:
            uVar13 = 0;
            iVar12 = 0;
            do {
              uVar3 = uVar14;
              if (0x39 < uVar14) {
                uVar3 = (uVar14 - 1 | 0x20) - 0x26;
              }
              uVar3 = uVar3 - 0x30;
              if (uVar7 <= uVar3) {
                release_slot_and_decrement_counter_if_claim_succeeded(uVar14,param_1,&local_4c);
                uVar3 = extraout_r1;
                if (-1 < (int)(uVar2 << 0x18)) goto LAB_00015816;
                break;
              }
              uVar1 = (ulonglong)uVar13;
              uVar14 = (uint)(uVar7 * uVar1);
              uVar2 = uVar2 | 0x80;
              uVar13 = uVar3 + uVar14;
              iVar12 = uVar7 * iVar12 + (int)(uVar7 * uVar1 >> 0x20) + (uint)CARRY4(uVar3,uVar14);
              iVar6 = iVar6 + -1;
              if (iVar6 == 0) break;
              uVar17 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
              uVar3 = (uint)((ulonglong)uVar17 >> 0x20);
              uVar14 = (uint)uVar17;
            } while (-1 < (int)uVar14);
          }
          if ((int)(uVar2 << 0x19) < 0) {
            bVar16 = uVar13 != 0;
            uVar13 = -uVar13;
            iVar12 = -iVar12 - (uint)bVar16;
          }
          store_value_by_width_flags(puVar10,uVar3,uVar13,iVar12,uVar2);
          goto LAB_00015748;
        }
        if (uVar7 < 0x70) {
          if (uVar7 == 100) {
            uVar7 = 10;
          }
          else {
            uVar7 = (uint)(uVar7 != 0x69) << 4;
          }
          goto LAB_00015880;
        }
        if (uVar7 != 0x73) {
          if (uVar7 == 0x75) {
            uVar7 = 10;
          }
          else {
            uVar7 = 0x10;
          }
          goto LAB_00015880;
        }
        do {
          iVar6 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
          if (iVar6 < 0) break;
          if ((iVar6 - 9U < 5) || (iVar6 == 0x20)) {
            release_slot_and_decrement_counter_if_claim_succeeded(iVar6,param_1,&local_4c);
            break;
          }
          if (puVar10 != (undefined1 *)0x0) {
            *puVar10 = (char)iVar6;
            puVar10 = puVar10 + 1;
          }
          iVar12 = iVar12 + -1;
        } while (iVar12 != 0);
        goto LAB_00015856;
      }
      if ((uVar2 & 2) == 0) {
        iVar12 = 1;
      }
      do {
        iVar6 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
        if (iVar6 < 0) goto LAB_00015822;
        puVar11 = puVar10;
        if (puVar10 != (undefined1 *)0x0) {
          puVar11 = puVar10 + 1;
          *puVar10 = (char)iVar6;
        }
        iVar12 = iVar12 + -1;
        puVar10 = puVar11;
      } while (iVar12 != 0);
      goto LAB_00015748;
    }
    store_value_by_width_flags(puVar10,(int)((ulonglong)uVar17 >> 0x20),local_4c,0,uVar2);
  } while( true );
LAB_000157d4:
  if (bVar16) {
    local_48[5] = local_48[5] | 0x20;
  }
  if (iVar8 != 0) {
    iVar6 = 0x20;
    pbVar9 = local_48;
    do {
      iVar6 = iVar6 + -1;
      *pbVar9 = ~*pbVar9;
      pbVar9 = pbVar9 + 1;
    } while (iVar6 != 0);
  }
  bVar16 = true;
  puVar11 = puVar10;
  do {
    uVar7 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,&local_4c);
    puVar10 = puVar11;
    if ((int)uVar7 < 0) {
LAB_00015814:
      if (bVar16) goto LAB_00015816;
      break;
    }
    if (-1 < ((int)(uint)local_48[(uVar7 & 0xff) >> 3] >> (uVar7 & 7)) << 0x1f) {
      release_slot_and_decrement_counter_if_claim_succeeded(uVar7,param_1,&local_4c);
      goto LAB_00015814;
    }
    if (puVar11 != (undefined1 *)0x0) {
      puVar10 = puVar11 + 1;
      *puVar11 = (char)uVar7;
    }
    iVar12 = iVar12 + -1;
    bVar16 = false;
    puVar11 = puVar10;
  } while (iVar12 != 0);
LAB_00015856:
  if (puVar10 != (undefined1 *)0x0) {
    *puVar10 = 0;
  }
LAB_00015748:
  if (uVar5 == 0) {
    uVar15 = uVar15 + 1 & 0xff;
  }
  goto LAB_000155e2;
}

/* ============================================================================
 * address:  0x000159bc
 * name:     compute_double_precision_square_root
 * size:     408 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint compute_double_precision_square_root(void)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  int iVar10;
  bool bVar11;
  ulonglong in_d0;
  
  uVar9 = (uint)(in_d0 >> 0x20);
  uVar2 = (uint)in_d0;
  if ((DAT_00015b48 & ~uVar9) == 0) {
    if ((-1 < (longlong)in_d0) || (iVar1 = classify_range_against_thresholds(), iVar1 == 0)) {
      uVar2 = __aeabi_dadd();
      return uVar2;
    }
LAB_00001a38:
    classify_range_against_thresholds();
    return (uint)DAT_00001a48;
  }
  if ((int)uVar9 < 1) {
    if ((in_d0 & 0x7fffffff00000000) == 0 && uVar2 == 0) {
      return uVar2;
    }
    if (uVar9 != 0) goto LAB_00001a38;
    iVar1 = 0;
    while (uVar9 == 0) {
      iVar1 = iVar1 + -0x15;
      uVar9 = uVar2 >> 0xb;
      uVar2 = uVar2 << 0x15;
    }
LAB_00015a14:
    uVar4 = 0;
    for (; -1 < (int)(uVar9 << 0xb); uVar9 = uVar9 << 1) {
      uVar4 = uVar4 + 1;
    }
    iVar6 = iVar1 - (uVar4 - 1);
    uVar8 = uVar2 >> (0x20 - uVar4 & 0xff);
    uVar2 = uVar2 << (uVar4 & 0xff);
    uVar9 = uVar9 | uVar8;
  }
  else {
    iVar6 = (int)uVar9 >> 0x14;
    iVar1 = 0;
    if (iVar6 == 0) goto LAB_00015a14;
  }
  bVar11 = -1 < iVar6 << 0x1f;
  iVar6 = 0;
  uVar9 = uVar9 & 0xfffff | 0x100000;
  iVar10 = 0x16;
  iVar1 = 0;
  if (bVar11) {
    uVar9 = uVar9 << 1;
  }
  uVar4 = 0x200000;
  if (bVar11) {
    uVar9 = uVar9 - ((int)uVar2 >> 0x1f);
    uVar2 = uVar2 << 1;
  }
  uVar8 = uVar2 << 1;
  iVar7 = uVar9 * 2 - ((int)uVar2 >> 0x1f);
  do {
    iVar5 = iVar1 + uVar4;
    if (iVar5 <= iVar7) {
      iVar7 = iVar7 - iVar5;
      iVar1 = uVar4 + iVar5;
      iVar6 = iVar6 + uVar4;
    }
    iVar10 = iVar10 + -1;
    uVar4 = uVar4 >> 1;
    iVar7 = iVar7 * 2 - ((int)uVar8 >> 0x1f);
    uVar8 = uVar8 << 1;
  } while (iVar10 != 0);
  iVar5 = 0x20;
  uVar9 = 0x80000000;
  uVar2 = 0;
  iVar10 = 0;
  do {
    uVar4 = uVar9 + iVar10;
    iVar3 = iVar1;
    if (iVar1 < iVar7) {
      if (((int)uVar4 < 0) && (-1 < (int)(uVar9 + uVar4))) {
LAB_00015b1a:
        iVar3 = iVar1 + 1;
      }
      iVar7 = iVar7 - iVar1;
      if (uVar8 < uVar4) {
        iVar7 = iVar7 + -1;
      }
LAB_00015abe:
      iVar10 = uVar9 + uVar4;
      uVar8 = uVar8 - uVar4;
      uVar2 = uVar2 + uVar9;
    }
    else if ((iVar7 == iVar1) && (uVar4 <= uVar8)) {
      if (((int)uVar4 < 0) && (-1 < (int)(uVar9 + uVar4))) goto LAB_00015b1a;
      iVar7 = 0;
      goto LAB_00015abe;
    }
    iVar5 = iVar5 + -1;
    uVar9 = uVar9 >> 1;
    iVar7 = iVar7 * 2 - ((int)uVar8 >> 0x1f);
    uVar8 = uVar8 << 1;
    iVar1 = iVar3;
  } while (iVar5 != 0);
  if (iVar7 == 0 && uVar8 == 0) goto LAB_00015aee;
  iVar1 = get_fpscr_rounding_mode_bits();
  if (iVar1 == 0) {
    if (uVar2 != 0xffffffff) {
      uVar2 = uVar2 + 1 & 0xfffffffe;
      goto LAB_00015aee;
    }
  }
  else {
    if (iVar1 != 0x400000) goto LAB_00015aee;
    if (uVar2 != 0xffffffff) {
      bVar11 = uVar2 == 0xfffffffe;
      uVar2 = uVar2 + 2;
      if (bVar11) {
        iVar6 = iVar6 + 1;
      }
      goto LAB_00015aee;
    }
  }
  iVar6 = iVar6 + 1;
  uVar2 = 0;
LAB_00015aee:
  uVar2 = uVar2 >> 1;
  if (iVar6 << 0x1f < 0) {
    uVar2 = uVar2 | 0x80000000;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00015b4c
 * name:     classify_range_against_thresholds
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 classify_range_against_thresholds(int param_1,uint param_2)

{
  undefined1 uVar1;
  uint uVar2;
  
  uVar2 = param_2 & 0x7fffffff;
  if (uVar2 == 0) {
    if (param_1 == 0) {
      return 2;
    }
    if ((DAT_00015b90 & param_2) == 0) {
      uVar1 = 3;
    }
    else {
      uVar1 = 4;
    }
    return uVar1;
  }
  if ((param_2 & DAT_00015b90) == 0) {
    return 3;
  }
  if (uVar2 <= DAT_00015b94) {
    return 4;
  }
  if (uVar2 != DAT_00015b90) {
    return false;
  }
  return param_1 == 0;
}

/* ============================================================================
 * address:  0x00015bce
 * name:     call_0xa6c_with_0x14c58_result_and_10_return_u64
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 call_0xa6c_with_0x14c58_result_and_10_return_u64(void)

{
  undefined8 uVar1;
  
  uVar1 = thunk_sys_clock_tick_get();
  return __aeabi_uldivmod((int)uVar1,(int)((ulonglong)uVar1 >> 0x20),10,0);
}

/* ============================================================================
 * address:  0x00015bde
 * name:     poll_until_helper_clears_or_101_ticks
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 poll_until_helper_clears_or_101_ticks(void)

{
  int iVar1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  bool bVar2;
  longlong lVar3;
  longlong lVar4;
  
  lVar3 = call_0xa6c_with_0x14c58_result_and_10_return_u64();
  while( true ) {
    iVar1 = is_pending_slot_transition_armed();
    if (iVar1 == 0) {
      return 1;
    }
    lVar4 = call_0xa6c_with_0x14c58_result_and_10_return_u64();
    iVar1 = (int)((ulonglong)(lVar4 - lVar3) >> 0x20);
    bVar2 = (uint)(lVar4 - lVar3) < 0x65;
    if ((int)(uint)bVar2 <= iVar1) break;
    z_impl_k_sleep(10,0,extraout_r2,iVar1 - (uint)bVar2,in_r3);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00015d0c
 * name:     forward_arguments_with_selector_3
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void forward_arguments_with_selector_3(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined1 param_5,undefined1 param_6)

{
  build_tagged_report_record_and_submit(3,param_1,param_2,param_3,param_4,param_5,param_6,param_4);
  return;
}

/* ============================================================================
 * address:  0x00015d2c
 * name:     build_0604_record_and_submit
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void build_0604_record_and_submit(undefined1 param_1,undefined2 param_2,undefined2 param_3)

{
  undefined2 local_48;
  undefined1 local_46;
  undefined1 local_45;
  undefined2 local_44;
  undefined2 local_42;
  
  local_48 = 0x604;
  local_46 = 4;
  local_45 = param_1;
  local_44 = param_2;
  local_42 = param_3;
  report_queue_submit(&local_48);
  return;
}

/* ============================================================================
 * address:  0x00015d8e
 * name:     write_complete_record_with_variable_length_field
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_complete_record_with_variable_length_field(undefined4 param_1)

{
  int iVar1;
  
  iVar1 = write_record_variable_length_field();
  if (((-1 < iVar1) && (iVar1 = format_key_and_write_72_byte_record_slice(param_1), -1 < iVar1)) &&
     (iVar1 = write_two_72_byte_record_fields(param_1), -1 < iVar1)) {
    write_record_metadata_bytes(param_1);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00015dba
 * name:     call_helper_at_0x505c_then_return_zero
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_helper_at_0x505c_then_return_zero(undefined4 param_1,undefined4 param_2,
                                                   undefined4 param_3,undefined4 param_4)

{
  mount_fs_if_needed_then_get_statvfs(param_1,param_2,param_3,param_4);
  return 0;
}

/* ============================================================================
 * address:  0x00015dca
 * name:     dispatch_by_indexed_flag
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_by_indexed_flag(int *param_1)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  iVar1 = *(int *)(*param_1 + 8);
  if ((1 << (sbyte)param_1[1] & **(uint **)(*param_1 + 0x10)) == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(iVar1 + 0x10);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(iVar1 + 0xc);
  }
                    /* WARNING: Could not recover jumptable at 0x00015de2. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}

/* ============================================================================
 * address:  0x00015de4
 * name:     update_indexed_flag_and_dispatch
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void update_indexed_flag_and_dispatch(int *param_1,ushort param_2)

{
  uint uVar1;
  uint *puVar2;
  undefined4 *puVar3;
  
  puVar2 = *(uint **)(*param_1 + 0x10);
  uVar1 = *puVar2;
  puVar3 = *(undefined4 **)(*param_1 + 8);
  if (((*(ushort *)((int)param_1 + 6) | param_2) & 1) == 0) {
    uVar1 = uVar1 & ~(1 << (uint)*(byte *)(param_1 + 1));
  }
  else {
    uVar1 = uVar1 | 1 << (uint)*(byte *)(param_1 + 1);
  }
  *puVar2 = uVar1;
                    /* WARNING: Could not recover jumptable at 0x00015e0c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*(code *)*puVar3)();
  return;
}

/* ============================================================================
 * address:  0x00015e0e
 * name:     dispatch_selector_7_or_12
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int dispatch_selector_7_or_12(int param_1,undefined4 param_2,undefined4 param_3,
                              undefined4 param_4)

{
  if (param_1 == 7) {
    /* Raw b.w to 0x7f5c; forward r0-r3 unchanged. */
    return ((int (*)(int,undefined4,undefined4,undefined4))0x7f5d)
        (param_1,param_2,param_3,param_4);
  }
  if (param_1 == 12) {
    /* Raw b.w to 0x7f84; forward r0-r3 unchanged. */
    return ((int (*)(int,undefined4,undefined4,undefined4))0x7f85)
        (param_1,param_2,param_3,param_4);
  }
  return -134;
}

/* ============================================================================
 * address:  0x00015e24
 * name:     zero_two_u32s_at_param
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void zero_two_u32s_at_param(undefined4 *param_1)

{
  *param_1 = 0;
  param_1[1] = 0;
  return;
}

/* ============================================================================
 * address:  0x00015e2c
 * name:     configure_indexed_trigger_from_mask
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_indexed_trigger_from_mask(int param_1,int param_2,uint param_3,int param_4)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  int local_20 [4];
  
  bVar2 = (byte)param_2;
  bVar3 = (byte)((uint)param_2 >> 8);
  bVar4 = (byte)((uint)param_2 >> 0x10);
  bVar1 = (byte)((uint)param_2 >> 0x18);
  local_20[0] = LZCOUNT((uint)(byte)((((((((bVar2 & 1) << 1 | bVar2 >> 1 & 1) << 1 | bVar2 >> 2 & 1)
                                         << 1 | bVar2 >> 3 & 1) << 1 | bVar2 >> 4 & 1) << 1 |
                                      bVar2 >> 5 & 1) << 1 | bVar2 >> 6 & 1) << 1 | bVar2 >> 7) <<
                        0x18 | (uint)(byte)((((((((bVar3 & 1) << 1 | bVar3 >> 1 & 1) << 1 |
                                                bVar3 >> 2 & 1) << 1 | bVar3 >> 3 & 1) << 1 |
                                              bVar3 >> 4 & 1) << 1 | bVar3 >> 5 & 1) << 1 |
                                            bVar3 >> 6 & 1) << 1 | bVar3 >> 7) << 0x10 |
                        (uint)(byte)((((((((bVar4 & 1) << 1 | bVar4 >> 1 & 1) << 1 | bVar4 >> 2 & 1)
                                         << 1 | bVar4 >> 3 & 1) << 1 | bVar4 >> 4 & 1) << 1 |
                                      bVar4 >> 5 & 1) << 1 | bVar4 >> 6 & 1) << 1 | bVar4 >> 7) << 8
                        | (uint)(byte)((((((((bVar1 & 1) << 1 | bVar1 >> 1 & 1) << 1 |
                                           bVar1 >> 2 & 1) << 1 | bVar1 >> 3 & 1) << 1 |
                                         bVar1 >> 4 & 1) << 1 | bVar1 >> 5 & 1) << 1 |
                                       bVar1 >> 6 & 1) << 1 | bVar1 >> 7));
  if (param_2 == 0) {
    local_20[0] = 0xff;
  }
  local_20[0] = local_20[0] + 1;
  local_20[1] = 0;
  local_20[2] = 0;
  local_20[3] = (param_3 & 0xff) << 0x10 ^ 0x10000;
  if (param_4 == 0) {
    if (param_3 == 0) {
      LPADC_SetConvTriggerConfig(param_1,6,local_20);
      return;
    }
    LPADC_SetConvTriggerConfig(param_1,0,local_20);
  }
  else {
    LPADC_SetConvTriggerConfig(param_1,4,local_20);
    if (param_3 == 0) {
      return;
    }
  }
  *(int *)(param_1 + 0x34) = 1 << local_20[0];
  return;
}

/* ============================================================================
 * address:  0x00015ea8
 * name:     dispatch_gpio_config_command_by_id
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_gpio_config_command_by_id(uint param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  if (param_1 < 0x15) {
    switch(param_1) {
    case 0:
      log_and_configure_gpio_direction_via_vtable(param_2 != 0);
      break;
    case 1:
      set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(param_2 != 0);
      break;
    case 2:
      set_gpio_pin_13_and_cache_state(param_2 != 0);
      break;
    case 3:
      set_gpio_pin_23_and_cache_state(param_2 != 0);
      break;
    case 4:
      clamp_3_to_100_store_byte_and_invoke_callback(param_2 & 0xff);
      break;
    case 5:
    case 6:
    case 7:
    case 8:
      set_gpio_output_bit_by_index_and_cache_state(param_1 - 5,param_2 != 0);
      break;
    case 9:
      set_gpio_dt_spec_0x20508_and_cache_state(param_2 != 0);
      break;
    case 10:
      shift_out_configuration_bit_via_gpio_toggle();
      break;
    default:
      return 0xffffff7a;
    case 0x13:
      set_gpio_dt_spec_0x20510_and_cache_state(param_2 != 0);
      break;
    case 0x14:
      store_input_if_less_than_7_then_call_0x162d4();
    }
  }
  else {
    if (param_1 != 0xa9) {
      return 0xffffff7a;
    }
    dispatch_command11_cal(param_2 & 0xff,0,0,0xa9,param_4);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00015f52
 * name:     tailcall_z_impl_k_sleep_preserving_r0_r1
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * note:     unconditional tail branch to z_impl_k_sleep at 0x148b0;
 *           preserves r0/r1 and propagates the target's r0 result.
 * ======================================================================== */

undefined4 tailcall_z_impl_k_sleep_preserving_r0_r1(int param_1,int param_2)

{
  return z_impl_k_sleep(param_1,param_2);
}

/* ============================================================================
 * address:  0x00015f56
 * name:     schedule_two_events_and_link_masks
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 schedule_two_events_and_link_masks(int param_1,int param_2,int param_3,int param_4,uint param_5,uint *param_6)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint local_28;
  uint local_24;
  
  iVar3 = (int)(((ulonglong)param_5 / (ulonglong)(((*(uint *)(param_1 + 4) & 0x1fff) >> 5) + 1)) /
               1000);
  local_28 = 0;
  local_24 = 0;
  iVar1 = SCTIMER_CreateAndScheduleEvent(param_1,0x1000,(uint)(param_3 * iVar3) / 1000 - 1,0,4,&local_28);
  if ((iVar1 == 0) &&
     (iVar1 = SCTIMER_CreateAndScheduleEvent(param_1,0x1000,(uint)(iVar3 * (param_3 + param_4)) / 1000 - 1,0,4,
                           &local_24), iVar1 == 0)) {
    iVar1 = param_1 + param_2 * 8;
    *param_6 = local_28;
    *(uint *)(iVar1 + 0x500) = 1 << (local_28 & 0xff) | *(uint *)(iVar1 + 0x500);
    uVar2 = 1 << (local_24 & 0xff);
    *(uint *)(iVar1 + 0x504) = *(uint *)(iVar1 + 0x504) | uVar2;
    uVar2 = uVar2 & 0xffff;
    *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | uVar2;
    *(uint *)(param_1 + 8) = uVar2 | *(uint *)(param_1 + 8);
    return 0;
  }
  return 1;
}

