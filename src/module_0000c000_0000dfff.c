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
 * (bucket 0x0000c000-0x0000dfff). */

/* ============================================================================
 * address:  0x0000c024
 * name:     arm_irq_enable
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* arm_irq_enable: Zephyr Cortex-M arch layer -- exact 28B byte match, same report */
void arm_irq_enable(char param_1)

{
  uint uVar1;
  
  uVar1 = (uint)param_1;
  if (-1 < (int)uVar1) {
    *(int *)(DAT_0000c03c + (uVar1 >> 5) * 4) = 1 << (uVar1 & 0x1f);
  }
  return;
}

/* ============================================================================
 * address:  0x0000c040
 * name:     z_arm_prep_c
 * size:     92 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void z_arm_prep_c(void)

{
  uint uVar1;
  int iVar2;
  int extraout_r2;
  undefined4 in_r3;
  undefined4 extraout_r3;
  undefined4 unaff_lr;
  undefined4 in_cr14;
  undefined4 in_stack_00000000;
  
  _DAT_e000ed08 = 0;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  _DAT_e000ed88 = _DAT_e000ed88 & 0xff0fffff | 0x500000;
  _DAT_e000ef34 = 0xc0000000;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  zero_ram_region();
  z_data_copy();
  z_arm_interrupt_init();
  iVar2 = z_cstart();
  coprocessor_store(0,in_cr14,iVar2);
  *(undefined4 *)(extraout_r2 + -0x20) = extraout_r3;
  uVar1 = DAT_0000c0d8;
  *(undefined4 *)(extraout_r2 + -0x1c) = in_r3;
  *(undefined4 *)(extraout_r2 + -0x18) = unaff_lr;
  *(uint *)(extraout_r2 + -8) = uVar1 & 0xfffffffe;
  *(undefined4 *)(extraout_r2 + -0x14) = in_stack_00000000;
  *(undefined4 *)(extraout_r2 + -4) = 0x1000000;
  *(undefined4 *)(iVar2 + 0x88) = 0;
  *(int *)(iVar2 + 0x50) = extraout_r2 + -0x20;
  *(undefined4 *)(iVar2 + 0xd0) = 0xfd00;
  return;
}

/* ============================================================================
 * address:  0x0000c09c
 * name:     arch_new_thread
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void arch_new_thread(int param_1,undefined4 param_2,int param_3,undefined4 param_4,undefined4 param_5,
                 undefined4 param_6,undefined4 param_7)

{
  uint uVar1;
  
  *(undefined4 *)(param_3 + -0x20) = param_4;
  uVar1 = DAT_0000c0d8;
  *(undefined4 *)(param_3 + -0x1c) = param_5;
  *(undefined4 *)(param_3 + -0x18) = param_6;
  *(uint *)(param_3 + -8) = uVar1 & 0xfffffffe;
  *(undefined4 *)(param_3 + -0x14) = param_7;
  *(undefined4 *)(param_3 + -4) = 0x1000000;
  *(undefined4 *)(param_1 + 0x88) = 0;
  *(int *)(param_1 + 0x50) = param_3 + -0x20;
  *(undefined4 *)(param_1 + 0xd0) = 0xfd00;
  return;
}

/* ============================================================================
 * address:  0x0000c0dc
 * name:     clear_bit1_on_matching_thread_with_priv_guard
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

longlong clear_bit1_on_matching_thread_with_priv_guard(int param_1,undefined4 param_2)

{
  bool bVar1;
  char cVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  
  iVar5 = *(int *)(DAT_0000c124 + 8);
  if (iVar5 == param_1) {
    uVar4 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar4 = getCurrentExceptionNumber();
      uVar4 = uVar4 & 0x1ff;
    }
    if (uVar4 == 0) {
      uVar4 = 0;
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        uVar4 = getBasePriority();
      }
      bVar1 = (bool)isCurrentModePrivileged();
      if ((bVar1) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
        setBasePriority(0x20);
      }
      InstructionSynchronizationBarrier(0xf);
      *(byte *)(iVar5 + 0xc) = *(byte *)(iVar5 + 0xc) & 0xfd;
      cVar2 = isThreadModePrivileged();
      isUsingMainStack();
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setThreadModePrivileged(cVar2 == '\x01');
        bVar1 = (bool)isThreadMode();
        if (bVar1) {
          cVar2 = isUsingMainStack();
          setStackMode(cVar2 == '\x01');
        }
      }
      InstructionSynchronizationBarrier(0xf);
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar4);
      }
      InstructionSynchronizationBarrier(0xf);
      return (ulonglong)uVar4 << 0x20;
    }
  }
  return CONCAT44(param_2,0xffffffea);
}

/* ============================================================================
 * address:  0x0000c128
 * name:     arm_thread_context_switch_trampoline
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 arm_thread_context_switch_trampoline(int param_1,undefined4 param_2,undefined4 param_3)

{
  char cVar1;
  bool bVar2;
  int extraout_r1;
  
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
  InstructionSynchronizationBarrier(0xf);
  _DAT_20007588 = *(undefined4 *)(param_1 + 0x84);
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setProcessStackPointer(param_2);
  }
  enableFIQinterrupts();
  enableIRQinterrupts();
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(0);
  }
  InstructionSynchronizationBarrier(0xf);
  _DAT_20007d18 = param_1;
  z_thread_entry(param_3,0,0,0);
  *(undefined1 *)(extraout_r1 + 0x16) = 0;
  *DAT_0000c178 = 0x10;
  return 0;
}

/* ============================================================================
 * address:  0x0000c170
 * name:     write_u32_0x10_to_0xe000ed10
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_u32_0x10_to_0xe000ed10(void)

{
  *DAT_0000c178 = 0x10;
  return;
}

/* ============================================================================
 * address:  0x0000c17c
 * name:     arch_cpu_idle
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void arch_cpu_idle(void)

{
  disableIRQinterrupts();
  setBasePriority(0);
  InstructionSynchronizationBarrier(0xf);
  DataSynchronizationBarrier(0xf);
  WaitForInterrupt();
  enableIRQinterrupts();
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0000c198
 * name:     _isr_wrapper
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void _isr_wrapper(undefined4 param_1)

{
  bool bVar1;
  uint uVar2;
  undefined4 *puVar3;
  
  uVar2 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar2 = getCurrentExceptionNumber();
    uVar2 = uVar2 & 0x1ff;
  }
  puVar3 = (undefined4 *)(DAT_0000c1b8 + (uVar2 - 0x10) * 8);
  (*(code *)puVar3[1])(*puVar3,puVar3 + 2);
                    /* WARNING: Could not recover jumptable at 0x0000c1b4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*DAT_0000c1bc)(param_1);
  return;
}

/* ============================================================================
 * address:  0x0000c1c0
 * name:     configure_mpu_static_region_and_mark_dynamic_area
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_mpu_static_region_and_mark_dynamic_area(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int local_14;
  int local_10;
  undefined4 local_c;
  
  iVar1 = DAT_0000c1e8;
  local_14 = param_2;
  local_10 = param_3;
  local_c = param_4;
  mpu_configure_static_mpu_regions(DAT_0000c1f0,1,DAT_0000c1ec,DAT_0000c1e8,param_1);
  local_c = 0;
  local_10 = iVar1 - DAT_0000c1f4;
  local_14 = DAT_0000c1f4;
  mpu_mark_areas_for_dynamic_regions(&local_14,1);
  return;
}

/* ============================================================================
 * address:  0x0000c1f8
 * name:     region_init
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void region_init(undefined4 param_1,uint *param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  
  iVar2 = DAT_0000c228;
  uVar1 = param_2[2];
  uVar3 = *param_2;
  uVar4 = param_2[3];
  *(undefined4 *)(DAT_0000c228 + 0x98) = param_1;
  *(uint *)(iVar2 + 0x9c) = (byte)uVar1 & 0x1f | uVar3 & 0xffffffe0;
  *(uint *)(iVar2 + 0xa0) = uVar4 & 0xffffffe0 | (uint)(byte)((byte)uVar1 >> 5) << 1 | 1;
  return;
}

/* ============================================================================
 * address:  0x0000c22c
 * name:     mpu_configure_regions_and_partition
 * size:     328 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mpu_configure_regions_and_partition(uint *param_1,int param_2,uint param_3)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint local_38 [2];
  byte local_30;
  uint local_2c;
  
  iVar1 = DAT_0000c374;
  iVar4 = 0;
  do {
    if (param_2 <= iVar4) {
      return param_3;
    }
    uVar5 = param_1[1];
    if (uVar5 != 0) {
      if (uVar5 < 0x20) {
        return 0xffffffea;
      }
      if ((uVar5 & 0x1f) != 0) {
        return 0xffffffea;
      }
      uVar7 = *param_1;
      if ((uVar7 & 0x1f) != 0) {
        return 0xffffffea;
      }
      uVar2 = arm_cmse_mpu_region_get(uVar7);
      uVar5 = arm_cmse_mpu_region_get(uVar5 + uVar7 + -1);
      if (uVar2 != uVar5) {
        return 0xffffffea;
      }
      if (uVar2 == 0xffffffea) {
        return 0xffffffea;
      }
      if ((int)param_3 <= (int)uVar2) {
        return 0xffffffea;
      }
      *(uint *)(iVar1 + 0x98) = uVar2;
      *(uint *)(iVar1 + 0x98) = uVar2;
      uVar8 = *(uint *)(iVar1 + 0xa0) | 0x1f;
      uVar7 = *param_1;
      uVar5 = param_1[1];
      uVar6 = (uVar5 + uVar7) - 1;
      if ((*(uint *)(iVar1 + 0x9c) & 0xffffffe0) == uVar7) {
        if (uVar8 == uVar6) {
          mpu_configure_region(uVar2 & 0xff,param_1);
          goto LAB_0000c2bc;
        }
        *(uint *)(iVar1 + 0x98) = uVar2;
        *(uint *)(iVar1 + 0x9c) = *(uint *)(iVar1 + 0x9c) & 0x1f | uVar5 + uVar7 & 0xffffffe0;
LAB_0000c2de:
        iVar3 = mpu_configure_region(param_3 & 0xff,param_1);
        if (iVar3 == -0x16) {
          return 0xffffffea;
        }
      }
      else {
        *(uint *)(iVar1 + 0x98) = uVar2;
        *(uint *)(iVar1 + 0xa0) = uVar7 - 1 & 0xffffffe0 | *(uint *)(iVar1 + 0xa0) & 0x1f;
        if (uVar8 == uVar6) goto LAB_0000c2de;
        iVar3 = mpu_configure_region(param_3 & 0xff,param_1);
        if (iVar3 == -0x16) {
          return 0xffffffea;
        }
        *(uint *)(iVar1 + 0x98) = uVar2;
        local_30 = (byte)*(undefined4 *)(iVar1 + 0x9c) & 0x1f |
                   (byte)((*(uint *)(iVar1 + 0xa0) >> 1 & 7) << 5);
        local_38[0] = *param_1 + param_1[1];
        uVar5 = iVar3 + 1U & 0xff;
        local_2c = ((local_38[0] & 0xffffffe0) + (uVar8 - 1)) - uVar6 & 0xffffffe0;
        if (7 < uVar5) {
          return 0xffffffea;
        }
        iVar3 = region_init(uVar5,local_38);
      }
      param_3 = iVar3 + 1;
    }
LAB_0000c2bc:
    iVar4 = iVar4 + 1;
    param_1 = param_1 + 3;
  } while( true );
}

/* ============================================================================
 * address:  0x0000c378
 * name:     arm_core_mpu_enable
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* arm_core_mpu_enable: Zephyr ARM MPU driver -- exact 24B byte match, same report */
void arm_core_mpu_enable(void)

{
  *(undefined4 *)(DAT_0000c38c + 0x94) = 5;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0000c390
 * name:     arm_core_mpu_disable
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void arm_core_mpu_disable(void)

{
  DataMemoryBarrier(0x1f);
  *(undefined4 *)(DAT_0000c3a0 + 0x94) = 0;
  return;
}

/* ============================================================================
 * address:  0x0000c3a4
 * name:     mpu_configure_static_mpu_regions
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mpu_configure_static_mpu_regions(undefined4 param_1,undefined4 param_2)

{
  undefined1 *puVar1;
  undefined1 uVar2;
  
  puVar1 = DAT_0000c3b4;
  uVar2 = mpu_configure_regions_and_partition(param_1,param_2,*DAT_0000c3b4);
  *puVar1 = uVar2;
  return;
}

/* ============================================================================
 * address:  0x0000c3b8
 * name:     mpu_mark_areas_for_dynamic_regions
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mpu_mark_areas_for_dynamic_regions(int *param_1,int param_2)

{
  int *piVar1;
  int iVar2;
  byte *pbVar3;
  int iVar4;
  int iVar5;
  int *piVar6;
  int iVar7;
  int iVar8;
  
  iVar2 = DAT_0000c468;
  piVar1 = DAT_0000c464;
  iVar7 = 0;
  piVar6 = DAT_0000c464;
  do {
    if (param_2 <= iVar7) {
      return;
    }
    iVar8 = param_1[1];
    if (iVar8 != 0) {
      iVar5 = *param_1;
      iVar4 = arm_cmse_mpu_region_get(iVar5);
      iVar8 = arm_cmse_mpu_region_get(iVar8 + iVar5 + -1);
      pbVar3 = DAT_0000c46c;
      if (iVar4 != iVar8) {
        piVar1[iVar7 * 5] = -0x16;
        return;
      }
      *piVar6 = iVar4;
      if (iVar4 == -0x16) {
        return;
      }
      if ((int)(uint)*pbVar3 <= iVar4) {
        return;
      }
      *(int *)(iVar2 + 0x98) = iVar4;
      *(int *)(iVar2 + 0x98) = iVar4;
      *(byte *)(piVar1 + iVar7 * 5 + 3) =
           *(byte *)(piVar1 + iVar7 * 5 + 3) & 0xe0 | (byte)*(undefined4 *)(iVar2 + 0x9c) & 0x1f;
      *(byte *)(piVar1 + iVar7 * 5 + 3) =
           *(byte *)(piVar1 + iVar7 * 5 + 3) & 0x1f |
           (byte)((*(uint *)(iVar2 + 0xa0) >> 1 & 7) << 5);
      piVar6[1] = *(uint *)(iVar2 + 0x9c) & 0xffffffe0;
      piVar6[4] = *(uint *)(iVar2 + 0xa0) & 0xffffffe0;
    }
    iVar7 = iVar7 + 1;
    piVar6 = piVar6 + 5;
    param_1 = param_1 + 3;
  } while( true );
}

/* ============================================================================
 * address:  0x0000c470
 * name:     arm_core_mpu_configure_dynamic_mpu_regions
 * size:     226 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 arm_core_mpu_configure_dynamic_mpu_regions(void)

{
  uint *puVar1;
  byte *pbVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  int iVar9;
  char cVar10;
  int local_2c;
  uint local_28;
  undefined4 uStack_24;
  byte local_20;
  uint local_1c;
  
  puVar1 = DAT_0000c554;
  uVar8 = *DAT_0000c554;
  if (uVar8 < 9) {
    uVar3 = arm_core_mpu_disable(0);
    *(undefined4 *)(DAT_0000c558 + 0xc0) = DAT_0000c55c;
    while (pbVar2 = DAT_0000c560, uVar8 != uVar3) {
      iVar4 = region_init(uVar3,puVar1[1] + uVar3 * 0x10);
      uVar3 = iVar4 + 1;
    }
    *DAT_0000c560 = (byte)uVar8;
    iVar4 = store_u32_0x00022210_to_output_return_1(&local_2c);
    uVar8 = DAT_0000c564;
    for (iVar9 = 0; iVar4 != iVar9; iVar9 = iVar9 + 1) {
      iVar6 = iVar9 * 0x10;
      iVar7 = local_2c + iVar9 * 0x10;
      uVar3 = *(uint *)(iVar7 + 0xc) & uVar8;
      if (uVar3 == 0x200000) {
        local_28 = *(uint *)(iVar7 + 4);
        uStack_24 = *(undefined4 *)(local_2c + iVar6);
        cVar10 = '\x02';
        local_20 = 1;
        local_1c = *(int *)(iVar7 + 8) + -1 + (local_28 & 0xffffffe0) & 0xffffffe0;
      }
      else if (uVar3 == 0x400000) {
        local_28 = *(uint *)(iVar7 + 4);
        uStack_24 = *(undefined4 *)(local_2c + iVar6);
        cVar10 = '\0';
        local_20 = 2;
        local_1c = *(int *)(iVar7 + 8) + -1 + (local_28 & 0xffffffe0) & 0xffffffe0;
      }
      else {
        if (uVar3 != 0x100000) {
          return 0xffffffea;
        }
        local_28 = *(uint *)(iVar7 + 4);
        uStack_24 = *(undefined4 *)(local_2c + iVar6);
        local_20 = 1;
        cVar10 = '\x01';
        local_1c = *(int *)(iVar7 + 8) + -1 + (local_28 & 0xffffffe0) & 0xffffffe0;
      }
      local_20 = local_20 | cVar10 << 5;
      if (7 < *pbVar2) {
        return 0xffffffea;
      }
      region_init(*pbVar2,&local_28);
      *pbVar2 = *pbVar2 + 1;
    }
    arm_core_mpu_enable();
    uVar5 = 0;
  }
  else {
    uVar5 = 0xffffffff;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x0000c578
 * name:     write_record_field8_and_set_flag_bit0
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 179: newly catalogued tail-call target of
 * tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value
 * (0x640c, module_00006000_00007fff.c); no external bl callers of its
 * own. */

void write_record_field8_and_set_flag_bit0(undefined4 param_1)

{
  byte *pbVar1;
  int iVar2;

  iVar2 = DAT_0000c588;
  pbVar1 = (byte *)(DAT_0000c588 + 2);
  *(undefined4 *)(DAT_0000c588 + 8) = param_1;
  *(byte *)(iVar2 + 2) = *pbVar1 | 1;
  return;
}

/* ============================================================================
 * address:  0x0000c5b0
 * name:     fs_lock
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_lock(void)

{
  return z_impl_k_mutex_lock(DAT_0000c5c0,-1LL);
}

/* ============================================================================
 * address:  0x0000c5c4
 * name:     fs_unlock
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void fs_unlock(void)

{
  z_impl_k_mutex_unlock(DAT_0000c5cc);
  return;
}

/* ============================================================================
 * address:  0x0000c5d0
 * name:     allocate_aligned_8_under_lock
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int allocate_aligned_8_under_lock(int param_1)

{
  int iVar1;
  int iVar2;
  
  fs_lock();
  iVar1 = sys_heap_aligned_alloc(DAT_0000c5fc,8,param_1);
  if ((iVar1 == 0) && (param_1 != 0)) {
    iVar2 = read_u32_at_0x20007588();
    *(undefined4 *)(DAT_0000c600 + iVar2) = 0xc;
  }
  fs_unlock();
  return iVar1;
}

/* ============================================================================
 * address:  0x0000c604
 * name:     lfs_free
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_free(undefined4 param_1)

{
  fs_lock();
  sys_heap_free(DAT_0000c61c,param_1);
  fs_unlock();
  return;
}

/* ============================================================================
 * address:  0x0000c620
 * name:     configure_clocks_usbhs0_and_sctimer
 * size:     248 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 configure_clocks_usbhs0_and_sctimer(void)

{
  int iVar1;
  undefined4 *puVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar1 = DAT_0000c718;
  *(undefined4 *)(DAT_0000c718 + 0x28) = 0xffffffff;
  *(undefined4 *)(iVar1 + 0x2c) = 0xffffffff;
  iVar1 = DAT_0000c71c;
  *(undefined4 *)(DAT_0000c71c + 200) = 0x20;
  CLOCK_SetupFROClocking(DAT_0000c720);
  CLOCK_AttachClk(DAT_0000c724);
  _DAT_40000a18 = _DAT_40000a18 | 0x20;
  *(uint *)(DAT_0000c728 + 0x20) = *(uint *)(DAT_0000c728 + 0x20) | 0x1000000;
  puVar2 = DAT_0000c72c;
  *DAT_0000c72c = DAT_0000c730;
  select_measured_clock_channel_and_relay_to_trim_selector();
  CLOCK_SetFLASHAccessCyclesForFreq(*puVar2);
  CLOCK_SetupFROClocking(*puVar2);
  CLOCK_AttachClk(DAT_0000c734);
  CLOCK_SetClkDiv(0x20,1,0);
  _DAT_40000220 = 0x2000;
  CLOCK_AttachClk(0x417);
  CLOCK_AttachClk(0x41b);
  CLOCK_AttachClk(0x41c);
  RESET_PeripheralReset(DAT_0000c738);
  iVar3 = DAT_0000c73c;
  _DAT_40000228 = 0x10;
  *(undefined4 *)(DAT_0000c73c + 0x50) = 0x80000;
  *(uint *)(iVar3 + 0x50) = *(uint *)(iVar3 + 0x50) | 0x10000;
  uVar4 = DAT_0000c740;
  _DAT_40000248 = 0x10;
  CLOCK_EnableUsbhs0PhyPllClock(0,DAT_0000c740);
  CLOCK_EnableUsbhs0DeviceClock(0xffffffff,0);
  configure_peripheral_control_bits_and_pack_nibbles(6,uVar4,0);
  fill_bytes_with_value(DAT_0000c744,0,0x4000);
  CLOCK_AttachClk(0x405);
  CLOCK_SetClkDiv(0x25,6,1);
  CLOCK_AttachClk(0x111);
  *(undefined4 *)(iVar1 + 200) = 0x80000;
  reset_gpio_port_and_configure_priority_mask(0x40004000);
  return 0;
}

/* ============================================================================
 * address:  0x0000c748
 * name:     fs_type_get
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * fs_type_get(int param_1)

{
  int *piVar1;
  
  if (((DAT_0000c76c[1] == 0) || (piVar1 = DAT_0000c76c, param_1 != *DAT_0000c76c)) &&
     (piVar1 = (int *)0x0, DAT_0000c76c[3] != 0)) {
    piVar1 = DAT_0000c770;
    if (param_1 != DAT_0000c76c[2]) {
      piVar1 = (int *)0x0;
    }
    return piVar1;
  }
  return piVar1;
}

/* ============================================================================
 * address:  0x0000c790
 * name:     tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(long long timeout)

{
  return z_impl_k_mutex_lock(DAT_0000c79c,timeout);
}

/* ============================================================================
 * address:  0x0000c7a0
 * name:     tailcall_to_0x1401c_with_0x200075d0
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_to_0x1401c_with_0x200075d0(void)

{
  z_impl_k_mutex_unlock(DAT_0000c7a8);
  return;
}

/* ============================================================================
 * address:  0x0000c7ac
 * name:     vfs_path_mount_resolve
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 vfs_path_mount_resolve(int *param_1,int param_2,undefined4 *param_3)

{
  uint uVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  int *piVar5;
  uint uVar6;
  int *piVar7;
  uint uVar8;
  int *piVar9;
  undefined4 *puVar10;
  
  uVar8 = 0;
  piVar9 = param_1;
  puVar10 = param_3;
  uVar1 = string_length(param_2);
  piVar7 = (int *)0x0;
  tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(-1LL);
  piVar5 = (int *)*DAT_0000c838;
  if (piVar5 == DAT_0000c838) {
    piVar5 = (int *)0x0;
  }
  iVar4 = DAT_0000c838[1];
  for (; piVar5 != (int *)0x0; piVar5 = (int *)*piVar5) {
    uVar6 = piVar5[6];
    if ((((uVar8 <= uVar6) && (uVar6 <= uVar1)) &&
        ((uVar6 < 2 || ((*(char *)(param_2 + uVar6) == '/' || (*(char *)(param_2 + uVar6) == '\0')))
         ))) && (iVar3 = compare_strings_with_limit(param_2,piVar5[3],uVar6,iVar4,piVar9,iVar4,puVar10),
                iVar3 == 0)) {
      piVar7 = piVar5;
      uVar8 = uVar6;
    }
    if (piVar5 == (int *)iVar4) break;
  }
  tailcall_to_0x1401c_with_0x200075d0();
  if (piVar7 == (int *)0x0) {
    uVar2 = 0xfffffffe;
  }
  else {
    *param_1 = (int)piVar7;
    if (param_3 != (undefined4 *)0x0) {
      *param_3 = *(undefined4 *)((int)piVar7 + 0x18);
    }
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000c9ac
 * name:     fs_mount
 * size:     188 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_mount(int *param_1)

{
  int *piVar1;
  uint uVar2;
  undefined4 *puVar3;
  int *piVar4;
  char *pcVar5;
  int iVar6;
  int iVar7;
  
  if ((param_1 != (int *)0x0) && (pcVar5 = (char *)param_1[3], pcVar5 != (char *)0x0)) {
    if (*param_1 != 0) {
      return -0x10;
    }
    uVar2 = string_length(pcVar5);
    piVar1 = DAT_0000ca68;
    if ((1 < uVar2) && (*pcVar5 == '/')) {
      tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(-1LL);
      iVar6 = piVar1[1];
      piVar4 = (int *)0;
      if ((int *)*piVar1 != piVar1) {
        piVar4 = (int *)*piVar1;
      }
      for (; piVar4 != (int *)0x0; piVar4 = (int *)*piVar4) {
        if ((piVar4[6] == uVar2) &&
           ((param_1[4] == piVar4[4] ||
            (iVar7 = compare_strings_with_limit(param_1[3],piVar4[3],uVar2), iVar7 == 0)))) {
          iVar6 = -0x10;
          goto LAB_0000ca1e;
        }
        if (piVar4 == (int *)iVar6) break;
      }
      iVar6 = fs_type_get(param_1[2]);
      if ((iVar6 == 0) || (iVar7 = *(int *)(iVar6 + 4), iVar7 == 0)) {
        iVar6 = -2;
      }
      else if (*(code **)(iVar7 + 0x2c) == (code *)0x0) {
        iVar6 = -0x86;
      }
      else {
        iVar6 = (**(code **)(iVar7 + 0x2c))(param_1);
        if (-1 < iVar6) {
          puVar3 = (undefined4 *)piVar1[1];
          param_1[6] = uVar2;
          param_1[7] = iVar7;
          *param_1 = (int)piVar1;
          param_1[1] = (int)puVar3;
          *puVar3 = param_1;
          piVar1[1] = (int)param_1;
        }
      }
LAB_0000ca1e:
      tailcall_to_0x1401c_with_0x200075d0();
      return iVar6;
    }
  }
  return -0x16;
}

/* ============================================================================
 * address:  0x0000ca6c
 * name:     register_filesystem_type_in_two_slot_registry
 * size:     74 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static reconstruction from the pinned Thumb span. */
int register_filesystem_type_in_two_slot_registry(int type_id, int *ops_table)

{
  int *existing;
  int *registry;
  int status;
  int slot;

  tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(-1LL);
  existing = fs_type_get(type_id);
  if ((existing != (int *)0) && (existing[1] != 0)) {
    status = -120;
    goto LAB_0000caa2;
  }
  registry = DAT_0000cab8;
  if (registry[1] == 0) {
    slot = 0;
  }
  else if (registry[3] == 0) {
    slot = 1;
  }
  else {
    status = -28;
    goto LAB_0000caa2;
  }
  registry[slot * 2] = type_id;
  registry[slot * 2 + 1] = (int)ops_table;
  status = 0;
LAB_0000caa2:
  tailcall_to_0x1401c_with_0x200075d0();
  return status;
}

/* ============================================================================
 * address:  0x0000cabc
 * name:     fs_impl_strip_prefix
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char * fs_impl_strip_prefix(char *param_1,int param_2)

{
  if ((param_1 != (char *)0x0) && (param_2 != 0)) {
    param_1 = param_1 + *(int *)(param_2 + 0x18);
    if (*param_1 == '\0') {
      param_1 = DAT_0000cad0;
    }
  }
  return param_1;
}

/* ============================================================================
 * address:  0x0000cad4
 * name:     register_filesystem_type_1_with_ops_table_0x222ec
 * size:     8 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static wrapper; the static row does not prove runtime invocation. */
int register_filesystem_type_1_with_ops_table_0x222ec(void)

{
  return register_filesystem_type_in_two_slot_registry(1, (int *)0x222ec);
}

/* ============================================================================
 * address:  0x0000cae0
 * name:     release_file_data
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void release_file_data(int *param_1)

{
  if (*(int *)(*param_1 + 0x54) != 0) {
    k_heap_free(DAT_0000cb00,*(undefined4 *)(*param_1 + 0x60));
  }
  k_mem_slab_free(DAT_0000cb04,*param_1);
  *param_1 = 0;
  return;
}

/* ============================================================================
 * address:  0x0000cb08
 * name:     lfs_to_errno
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_to_errno(int param_1)

{
  if (param_1 < 0) {
    if (param_1 + 0x54U < 0x53) {
      return (int)*(char *)(DAT_0000cb20 + param_1 + 0x54U);
    }
    param_1 = -5;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x0000cb24
 * name:     map_storage_status_through_error_table_or_minus5
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int map_storage_status_through_error_table_or_minus5(int param_1)
{
  uint uVar1;

  if (param_1 < 0) {
    uVar1 = param_1 + 0x5a;
    if (0x58 < uVar1) {
      return -5;
    }
    return (int)*(char *)(*(int *)0xcb40 + uVar1);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000cb44
 * name:     littlefs_open
 * size:     164 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void littlefs_open(int *param_1,undefined4 param_2,uint param_3)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  
  iVar3 = *(int *)(param_1[1] + 0x10);
  iVar1 = k_mem_slab_alloc(DAT_0000cbe8,param_1,0,0,param_1,param_2,param_3);
  if (iVar1 != 0) {
    return;
  }
  iVar4 = *param_1;
  fill_bytes_with_value(iVar4,0,100);
  iVar1 = k_heap_alloc(DAT_0000cbec,*(undefined4 *)(*(int *)(iVar3 + 0xdc) + 0x28),0,0);
  *(int *)(iVar4 + 0x60) = iVar1;
  if (iVar1 == 0) {
    iVar1 = -0xc;
  }
  else {
    *(int *)(iVar4 + 0x54) = iVar1;
    uVar2 = fs_impl_strip_prefix(param_2,param_1[1]);
    tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar3);
    iVar1 = thunk_lfs_file_opencfg_(iVar3 + 0x74,iVar4,uVar2,
                               param_3 & 3 | (param_3 & 0x10) << 4 | (param_3 & 0x20) << 6,
                               (int *)(iVar4 + 0x54));
    thunk_z_impl_k_mutex_unlock(iVar3 + 0xf0);
    if (-1 < iVar1) goto LAB_0000cbd0;
  }
  release_file_data(param_1);
LAB_0000cbd0:
  lfs_to_errno(iVar1);
  return;
}

/* ============================================================================
 * address:  0x0000cbf0
 * name:     littlefs_opendir
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 littlefs_opendir(undefined4 *param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  
  iVar3 = *(int *)(param_1[1] + 0x10);
  iVar1 = k_mem_slab_alloc(DAT_0000cc54,param_1,0,0);
  if (iVar1 == 0) {
    fill_bytes_with_value(*param_1,0,0x34);
    uVar2 = fs_impl_strip_prefix(param_2,param_1[1]);
    tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar3);
    iVar1 = lfs_dir_open(iVar3 + 0x74,*param_1,uVar2);
    thunk_z_impl_k_mutex_unlock(iVar3 + 0xf0);
    if (iVar1 < 0) {
      k_mem_slab_free(DAT_0000cc54,*param_1);
    }
    uVar2 = lfs_to_errno(iVar1);
    return uVar2;
  }
  return 0xfffffff4;
}

/* ============================================================================
 * address:  0x0000cc58
 * name:     littlefs_closedir
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void littlefs_closedir(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_dir_close(iVar2 + 0x74,*param_1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  k_mem_slab_free(DAT_0000cc8c,*param_1);
  lfs_to_errno(uVar1);
  return;
}

/* ============================================================================
 * address:  0x0000cc90
 * name:     lfs_storage_mount_or_format
 * size:     350 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_storage_mount_or_format(int param_1)

{
  undefined *puVar1;
  undefined *puVar2;
  int iVar3;
  undefined4 uVar4;
  uint uVar5;
  undefined4 *puVar6;
  uint uVar7;
  undefined4 *puVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  int iVar12;
  undefined4 local_30;
  uint local_2c;
  
  puVar6 = *(undefined4 **)(param_1 + 0x10);
  z_impl_k_mutex_init(puVar6 + 0x3c);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(puVar6);
  if (puVar6[0x3b] == 0) {
    if ((int)((uint)*(byte *)(param_1 + 0x20) << 0x1c) < 0) {
      iVar3 = -0x86;
    }
    else {
      iVar3 = settings_registry_lookup_by_id(*(uint *)(param_1 + 0x14) & 0xff,puVar6 + 0x3b);
      if (((iVar3 < 0) || (puVar6[0x3b] == 0)) || (iVar3 = read_u32_at_param_offset_0x0c(puVar6[0x3b]), iVar3 == 0)) {
        iVar3 = -0x13;
      }
      else {
        iVar3 = puVar6[5];
        iVar12 = puVar6[6];
        uVar7 = puVar6[7];
        if (iVar3 == 0) {
          iVar3 = 0x10;
        }
        if (iVar12 == 0) {
          iVar12 = 0x200;
        }
        if (uVar7 == 0) {
          local_30 = puVar6[0x3b];
          local_2c = uVar7;
          uVar4 = read_u32_at_param_offset_0x0c(puVar6[0x3b]);
          iterate_table_entries_and_invoke_callback_with_offset(uVar4,PTR_check_span_fits_and_update_high_water_mark_1_0000cdf0,&local_30);
          uVar7 = local_2c;
          if (local_2c == 0) {
            iVar3 = -0x16;
            goto LAB_0000ccd4;
          }
        }
        iVar9 = puVar6[9];
        if (iVar9 == 0) {
          iVar9 = 0x200;
        }
        else if (iVar9 < 1) {
          iVar9 = -1;
        }
        iVar11 = puVar6[10];
        uVar5 = *(uint *)(puVar6[0x3b] + 8);
        iVar10 = puVar6[0xb];
        if (iVar11 == 0) {
          iVar11 = 0x200;
        }
        if (iVar10 == 0) {
          iVar10 = 0x20;
        }
        read_u32_at_param_offset_0x0c(puVar6[0x3b]);
        puVar1 = PTR_LAB_000183ae_1_0000cdf4;
        *puVar6 = puVar6[0x3b];
        puVar6[1] = PTR_FUN_0001840e_1_0000cdf8;
        puVar2 = PTR_FUN_000183f2_1_0000cdfc;
        puVar6[7] = uVar7;
        puVar6[2] = puVar2;
        puVar8 = puVar6 + 0x1d;
        puVar6[3] = PTR_FUN_000183de_1_0000ce00;
        puVar6[5] = iVar3;
        puVar6[6] = iVar12;
        puVar6[10] = iVar11;
        puVar6[0xb] = iVar10;
        puVar6[8] = uVar5 / uVar7;
        puVar6[9] = iVar9;
        puVar6[4] = puVar1;
        iVar3 = lfs_mount(puVar8,puVar6);
        if ((iVar3 < 0) && (-1 < (int)((uint)*(byte *)(param_1 + 0x20) << 0x1f))) {
          if ((int)((uint)*(byte *)(param_1 + 0x20) << 0x1e) < 0) {
            iVar3 = -0x1e;
            goto LAB_0000ccd4;
          }
          iVar3 = lfs_format(puVar8,puVar6);
          if ((-1 < iVar3) && (iVar3 = lfs_mount(puVar8,puVar6), -1 < iVar3)) goto LAB_0000cdc8;
        }
        iVar3 = lfs_to_errno();
        if (-1 < iVar3) goto LAB_0000cdc8;
      }
    }
  }
  else {
    iVar3 = -0x10;
  }
LAB_0000ccd4:
  puVar6[0x3b] = 0;
LAB_0000cdc8:
  thunk_z_impl_k_mutex_unlock(puVar6 + 0x3c);
  return iVar3;
}

/* ============================================================================
 * address:  0x0000ce04
 * name:     dispatch_usb_ep_event_type_1
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_usb_ep_event_type_1(undefined4 param_1,int param_2)

{
  undefined4 *puVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  puVar1 = (undefined4 *)usb_get_dev_data_by_ep(DAT_0000ce2c,param_1);
  if ((((puVar1 != (undefined4 *)0x0) && (param_2 == 1)) && (puVar1[-4] != 0)) &&
     (UNRECOVERED_JUMPTABLE = *(code **)(puVar1[-4] + 0x14), UNRECOVERED_JUMPTABLE != (code *)0x0))
  {
                    /* WARNING: Could not recover jumptable at 0x0000ce26. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*UNRECOVERED_JUMPTABLE)(*puVar1);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000ce30
 * name:     dispatch_usb_ep_event_type_2
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_usb_ep_event_type_2(undefined4 param_1,int param_2)

{
  undefined4 *puVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  puVar1 = (undefined4 *)usb_get_dev_data_by_ep(DAT_0000ce58,param_1);
  if ((((puVar1 != (undefined4 *)0x0) && (param_2 == 2)) && (puVar1[-4] != 0)) &&
     (UNRECOVERED_JUMPTABLE = *(code **)(puVar1[-4] + 0x10), UNRECOVERED_JUMPTABLE != (code *)0x0))
  {
                    /* WARNING: Could not recover jumptable at 0x0000ce52. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*UNRECOVERED_JUMPTABLE)(*puVar1);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000d044
 * name:     enqueue_request_record
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void enqueue_request_record(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  
  puVar2 = *(undefined4 **)(param_1 + 0x10);
  puVar2[2] = param_4;
  *puVar2 = param_2;
  puVar2[1] = param_3;
  puVar2[7] = 0;
  puVar1 = DAT_0000d06c;
  puVar2[6] = param_1;
  puVar2 = puVar2 + 7;
  if ((undefined4 *)puVar1[1] == (undefined4 *)0x0) {
    *puVar1 = puVar2;
    puVar1[1] = puVar2;
  }
  else {
    *(undefined4 *)puVar1[1] = puVar2;
    puVar1[1] = puVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x0000d10c
 * name:     configure_pin_and_invoke_handler_if_armed
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_pin_and_invoke_handler_if_armed(byte *param_1)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  
  write_1u_shifted_by_r1_to_offset_0x24_when_base_bit_clear_and_offset_bit_set_return_base((uint *)0x40004000,*param_1);
  iVar2 = DAT_0000d13c + (uint)*param_1 * 0xc;
  uVar1 = (uint)*(byte *)(iVar2 + 8);
  if (((int)(uVar1 << 0x19) < 0) &&
     (UNRECOVERED_JUMPTABLE = *(code **)(DAT_0000d13c + (uint)*param_1 * 0xc),
     UNRECOVERED_JUMPTABLE != (code *)0x0)) {
                    /* WARNING: Could not recover jumptable at 0x0000d138. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*UNRECOVERED_JUMPTABLE)(uVar1 & 0x3f,*(undefined4 *)(iVar2 + 4));
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000d140
 * name:     configure_sctimer_output_channel
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 configure_sctimer_output_channel(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  
  iVar2 = DAT_0000d1c0;
  if (param_1 < 0x41) {
    uVar3 = (uint)*(byte *)(DAT_0000d1bc + param_1);
    if (uVar3 == 0xff) {
      uVar4 = 0;
      do {
        if (-1 < (int)((uint)*(byte *)(uVar4 * 0xc + DAT_0000d1c0 + 8) << 0x19)) {
          uVar3 = uVar4 & 0xff;
          *(char *)(DAT_0000d1bc + param_1) = (char)uVar4;
          goto LAB_0000d172;
        }
        uVar4 = uVar4 + 1;
      } while (uVar4 != 8);
      uVar1 = 0xfffffff0;
    }
    else {
LAB_0000d172:
      iVar2 = uVar3 * 0xc + iVar2;
      *(byte *)(iVar2 + 8) = (byte)param_1 & 0x3f | 0x40 | *(byte *)(iVar2 + 8) & 0x80;
      write_word_0x800_to_0x40000220(DAT_0000d1c4);
      store_masked_low20_value_with_high12_byte_offset_at_indexed_word(DAT_0000d1c4,uVar3,param_1 + 0xc000000);
      write_word_0x800_to_0x40000240();
      configure_gpio_pin_interrupt_trigger_and_callback(0x40004000,uVar3,param_2,0,param_4);
      uVar1 = 0;
    }
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000d1c8
 * name:     disable_sctimer_output_channel
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void disable_sctimer_output_channel(uint param_1)

{
  uint uVar1;
  int iVar2;
  
  if ((param_1 < 0x41) && (uVar1 = (uint)*(byte *)(DAT_0000d1f4 + param_1), uVar1 != 0xff)) {
    iVar2 = uVar1 * 0xc + DAT_0000d1f8;
    *(byte *)(iVar2 + 8) = *(byte *)(iVar2 + 8) & 0xbf;
    configure_gpio_pin_interrupt_trigger_and_callback(0x40004000,uVar1,0);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000da4c
 * name:     configure_dma_or_software_channel_transfer
 * size:     142 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
configure_dma_or_software_channel_transfer(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  undefined1 uVar1;
  undefined1 uVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  undefined4 local_40;
  undefined4 uStack_3c;
  undefined1 auStack_38 [12];
  undefined4 local_2c;
  undefined1 local_24;
  
  iVar5 = *(char *)((*(int **)(param_1 + 0x10))[2] + param_2) * 0x130 + **(int **)(param_1 + 0x10);
  uVar4 = (uint)*(byte *)(iVar5 + 0x11c);
  if (uVar4 < 3) {
    uVar1 = *(undefined1 *)(DAT_0000dadc + uVar4);
    uVar2 = *(undefined1 *)(DAT_0000dae0 + uVar4);
    if (*(char *)(iVar5 + 0x125) == '\0') {
      uVar3 = DMA_SetChannelXferConfig(0,1,*(undefined1 *)(iVar5 + 0x128),uVar1,uVar2,param_5);
      DMA_SubmitChannelTransferParameter(iVar5 + 0x100,uVar3,param_3,param_4,0);
    }
    else {
      fill_bytes_with_value(auStack_38,0,0x18);
      local_24 = 0x40;
      local_2c = param_5;
      local_40 = param_3;
      uStack_3c = param_4;
      configure_chunked_dma_transfer_across_descriptors(iVar5,&local_40,uVar1,uVar2);
    }
    uVar3 = 0;
  }
  else {
    uVar3 = 0xffffffea;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x0000dae4
 * name:     dma_mcux_lpc_configure
 * size:     952 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dma_mcux_lpc_configure(int param_1,uint param_2,int param_3)

{
  byte bVar1;
  char cVar2;
  bool bVar3;
  uint uVar4;
  uint uVar5;
  undefined4 uVar6;
  int iVar7;
  char cVar8;
  uint uVar9;
  int iVar10;
  uint uVar11;
  int iVar12;
  int *piVar13;
  int *piVar14;
  uint uVar15;
  char cVar16;
  int local_6c;
  int local_48;
  int local_44;
  int local_34;
  int local_30;
  byte local_2c;
  
  if ((param_1 != 0) && (param_3 != 0)) {
    uVar4 = (uint)*(byte *)(param_3 + 6);
    piVar13 = *(int **)(param_3 + 0x10);
    uVar5 = uVar4 * 0x400;
    piVar14 = *(int **)(param_1 + 0x10);
    iVar12 = *(int *)(param_1 + 4);
    bVar1 = *(byte *)(piVar13 + 7);
    if ((((((uint)*(byte *)(piVar14 + 3) <= (uint)*(byte *)(iVar12 + 0xc)) &&
          (param_2 < *(byte *)(iVar12 + 0xc))) &&
         ((*(ushort *)(param_3 + 4) == 4 || (*(ushort *)(param_3 + 4) - 1 < 2)))) &&
        ((*(ushort *)(param_3 + 6) == 4 || (*(ushort *)(param_3 + 6) - 1 < 2)))) &&
       (uVar9 = *(byte *)(param_3 + 1) & 7, uVar9 < 3)) {
      cVar8 = PTR_DAT_0000dcd4[uVar9];
      cVar16 = PTR_DAT_0000dcd8[uVar9];
      cVar2 = PTR_DAT_0000dcdc[uVar9];
      if ((bVar1 & 0xc) == 8) {
        cVar8 = '\0';
      }
      iVar10 = (int)*(char *)(piVar14[2] + param_2);
      if ((bVar1 & 0x30) == 0x20) {
        cVar16 = '\0';
      }
      if (iVar10 == -1) {
        *(byte *)(piVar14[2] + param_2) = *(byte *)(piVar14 + 3);
        *(char *)(piVar14 + 3) = (char)piVar14[3] + '\x01';
        iVar10 = *(char *)(piVar14[2] + param_2) * 0x130 + **(int **)(param_1 + 0x10);
        local_6c = iVar10 + 0x100;
        DMA_CreateHandle(local_6c,**(undefined4 **)(param_1 + 4),param_2);
        DMA_SetCallback(local_6c,PTR_handle_dma_event_extract_bit_and_notify_1_0000dce0,iVar10);
      }
      else {
        iVar10 = iVar10 * 0x130 + *piVar14;
        local_6c = iVar10 + 0x100;
      }
      *(byte *)(iVar10 + 0x11c) = (byte)(((uint)*(byte *)(param_3 + 1) << 0x1d) >> 0x1d);
      if (*(char *)(iVar10 + 300) != '\0') {
        DMA_AbortTransfer(local_6c);
      }
      uVar6 = 0;
      bVar3 = (bool)isCurrentModePrivileged();
      if (bVar3) {
        uVar6 = getBasePriority();
      }
      bVar3 = (bool)isCurrentModePrivileged();
      if ((bVar3) && (uVar9 = getBasePriority(), uVar9 == 0 || 0x20 < uVar9)) {
        setBasePriority(0x20);
      }
      InstructionSynchronizationBarrier(0xf);
      *(undefined4 *)(iVar10 + 0x120) = 0;
      *(uint *)(iVar10 + 0x128) = uVar4;
      *(undefined2 *)(iVar10 + 0x124) = 0;
      uVar9 = *(byte *)(param_3 + 2) & 0x18;
      if ((*(byte *)(param_3 + 2) & 0x18) == 0) {
        for (; (uVar9 & 0xff) < (uint)*(byte *)(iVar12 + 0xd); uVar9 = uVar9 + 1) {
          iVar7 = (int)*(char *)(piVar14[1] + uVar9 * 2 + 1);
          if ((iVar7 != -1) && ((int)*(char *)(piVar14[1] + uVar9 * 2) == param_2)) {
            set_bit_in_context_bitmap(**(undefined4 **)(param_1 + 4));
            iVar12 = **(int **)(param_1 + 4) + iVar7 * 0x10;
            *(uint *)(iVar12 + 0x400) = *(uint *)(iVar12 + 0x400) & 0xfffffffd;
            *(undefined1 *)(piVar14[1] + uVar9 * 2 + 1) = 0xff;
            *(undefined1 *)(piVar14[1] + uVar9 * 2) = 0xff;
            break;
          }
        }
      }
      else {
        if ((*(int *)(iVar12 + 4) == 0) || (*(int *)(iVar12 + 8) == 0)) {
          bVar3 = (bool)isCurrentModePrivileged();
          if (bVar3) {
            setBasePriority(uVar6);
          }
          InstructionSynchronizationBarrier(0xf);
          return 0xfffffffa;
        }
        uVar9 = 0;
        do {
          uVar15 = uVar9;
          if ((uint)*(byte *)(iVar12 + 0xd) <= (uVar15 & 0xff)) {
            bVar3 = (bool)isCurrentModePrivileged();
            if (bVar3) {
              setBasePriority(uVar6);
            }
            InstructionSynchronizationBarrier(0xf);
            return 0xffffffea;
          }
          iVar7 = (int)*(char *)(piVar14[1] + uVar15 * 2 + 1);
          uVar11 = (uint)*(char *)(piVar14[1] + uVar15 * 2);
          if (iVar7 == -1) {
            if (param_2 != uVar11) goto LAB_0000dd0c;
            break;
          }
          uVar9 = uVar15 + 1;
        } while (param_2 != uVar11);
        set_bit_in_context_bitmap(**(undefined4 **)(param_1 + 4));
        iVar7 = **(int **)(param_1 + 4) + iVar7 * 0x10;
        *(uint *)(iVar7 + 0x400) = *(uint *)(iVar7 + 0x400) & 0xfffffffd;
LAB_0000dd0c:
        iVar7 = **(int **)(param_1 + 4) + ((*(ushort *)(param_3 + 2) & 0xfff) >> 5) * 0x10;
        *(uint *)(iVar7 + 0x400) = *(uint *)(iVar7 + 0x400) | 2;
        uVar9 = (*(ushort *)(param_3 + 2) & 0xfff) >> 10;
        iVar7 = **(int **)(param_1 + 4) + 0x20;
        *(uint *)(iVar7 + uVar9 * 4) =
             1 << ((*(ushort *)(param_3 + 2) & 0x3ff) >> 5) | *(uint *)(iVar7 + uVar9 * 4);
        store_masked_low20_value_with_high12_byte_offset_at_indexed_word(DAT_0000deb0,uVar15,*(int *)(iVar12 + 4) + param_2);
        store_masked_low20_value_with_high12_byte_offset_at_indexed_word(DAT_0000deb0,(*(ushort *)(param_3 + 2) & 0xfff) >> 5,
                     *(int *)(iVar12 + 8) + uVar15);
        *(char *)(piVar14[1] + uVar15 * 2) = (char)param_2;
        *(byte *)(piVar14[1] + uVar15 * 2 + 1) =
             (byte)(((uint)*(ushort *)(param_3 + 2) << 0x14) >> 0x19);
      }
      bVar3 = (bool)isCurrentModePrivileged();
      if (bVar3) {
        setBasePriority(uVar6);
      }
      InstructionSynchronizationBarrier(0xf);
      uVar9 = piVar13[5];
      if ((uVar5 < uVar9) || (piVar13[6] != 0)) {
        *(int *)(iVar10 + 0x120) = iVar10;
        uVar9 = piVar13[5];
        bVar3 = uVar9 <= uVar5;
        if (!bVar3) {
          uVar9 = uVar5;
        }
        uVar6 = 1;
      }
      else {
        bVar3 = true;
        uVar6 = 0;
      }
      uVar6 = DMA_SetChannelXferConfig(uVar6,bVar3,uVar4,cVar8,cVar16,uVar9);
      DMA_SubmitChannelTransferParameter(local_6c,uVar6,*piVar13,piVar13[1],*(undefined4 *)(iVar10 + 0x120));
      if (*(int *)(iVar10 + 0x120) != 0) {
        if ((uint)piVar13[5] <= uVar5) goto LAB_0000de30;
        fill_bytes_with_value(&local_48,0,0x20);
        local_48 = *piVar13;
        if (cVar8 != '\0') {
          local_48 = local_48 + uVar5;
        }
        local_44 = piVar13[1];
        if (cVar16 != '\0') {
          local_44 = local_44 + uVar5;
        }
        piVar14 = &local_48;
        local_34 = piVar13[5] + uVar4 * -0x400;
        local_30 = piVar13[6];
        local_2c = local_2c & 0xbf | (0x3f < bVar1) << 6;
        while( true ) {
          iVar12 = configure_chunked_dma_transfer_across_descriptors(iVar10,piVar14,cVar8,cVar16);
          if (iVar12 != 0) {
            return 0xfffffff4;
          }
LAB_0000de30:
          piVar14 = (int *)piVar13[6];
          if (piVar14 == (int *)0x0) break;
          *(byte *)(piVar14 + 7) = *(byte *)(piVar14 + 7) & 0xbf | (0x3f < bVar1) << 6;
          piVar13 = piVar14;
        }
        *(undefined1 *)(iVar10 + 0x125) = 1;
      }
      iVar12 = *(int *)(local_6c + 8) + (uint)*(byte *)(local_6c + 0xc) * 0x10;
      uVar4 = *(uint *)(iVar12 + 0x400);
      if (cVar2 == '\0') {
        uVar4 = uVar4 & 0xfffffffe;
      }
      else {
        uVar4 = uVar4 | 1;
      }
      *(uint *)(iVar12 + 0x400) = uVar4;
      *(undefined1 *)(iVar10 + 300) = 0;
      if (*(int *)(param_3 + 0x18) != 0) {
        *(undefined4 *)(iVar10 + 0x114) = *(undefined4 *)(param_3 + 0x14);
        uVar6 = *(undefined4 *)(param_3 + 0x18);
        *(int *)(iVar10 + 0x110) = param_1;
        *(undefined4 *)(iVar10 + 0x118) = uVar6;
      }
      return 0;
    }
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x0000deb4
 * name:     write_region_descriptor_and_wait_for_completion
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_region_descriptor_and_wait_for_completion(undefined4 param_1,uint param_2,int param_3)

{
  undefined4 *puVar1;
  
  puVar1 = DAT_0000deec;
  DAT_0000deec[0x3fa] = 0xf;
  puVar1[4] = (param_2 & 0x3fffff) >> 4;
  puVar1[5] = (param_3 + -1 + param_2 & 0x3fffff) >> 4;
  *puVar1 = param_1;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  do {
  } while (-1 < (int)(puVar1[0x3f8] << 0x1d));
  puVar1[0x3fa] = 0xf;
  return puVar1[0x3f8];
}

/* ============================================================================
 * address:  0x0000df08
 * name:     take_semaphore_then_dispatch_vtable_slot_0x08
 * size:     96 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 take_semaphore_then_dispatch_vtable_slot_0x08(int param_1,int param_2,undefined4 param_3)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  
  iVar4 = *(int *)(param_1 + 0x10);
  iVar3 = z_impl_k_sem_take(iVar4 + 0x3c,param_2,0xffffffff,0xffffffff);
  if (iVar3 == 0) {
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
    iVar3 = dispatch_fixed_handler_or_vtable_slot_0x08_by_flag3(iVar4,param_2 + *(int *)(iVar4 + 0x54),param_3,DAT_0000df68);
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    z_impl_k_sem_give(iVar4 + 0x3c);
    uVar5 = 0;
    if (iVar3 != 0) {
      uVar5 = 0xffffffea;
    }
  }
  else {
    uVar5 = 0xfffffff3;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x0000df6c
 * name:     validate_and_configure_sctimer_channel_mode
 * size:     196 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int validate_and_configure_sctimer_channel_mode(int param_1,uint param_2,int param_3,int param_4)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  uint uVar4;
  
  iVar2 = *(int *)(param_1 + 4);
  iVar1 = *(int *)(iVar2 + 0x10);
  if (param_3 << 9 < 0) {
    if ((int)((*(uint *)(*(int *)(iVar2 + 4) + (iVar1 + 0x800) * 4) >> (param_2 & 0xff)) << 0x1f) <
        0) {
      return -0x86;
    }
    if (*(char *)(iVar2 + 8) != '\0') {
      return -0x86;
    }
    if (param_3 == 0x400000) {
LAB_0000dfc6:
      if (param_4 == 0x4000000) {
        uVar3 = 0x12;
      }
      else {
        if (param_4 != 0x2000000) {
          return -0x86;
        }
        uVar3 = 0x10;
      }
      goto LAB_0000dfe6;
    }
    if (param_3 != 0x1400000) {
      return -0x86;
    }
  }
  else {
    if (*(char *)(iVar2 + 8) != '\0') {
      return -0x86;
    }
    if (param_3 == 0x400000) goto LAB_0000dfc6;
    if (param_3 != 0x1400000) {
      if (param_3 != 0x200000) {
        return -0x86;
      }
      disable_sctimer_output_channel(param_2 + iVar1 * 0x20 & 0xff);
      return 0;
    }
  }
  if (param_4 == 0x4000000) {
    uVar3 = 1;
  }
  else if (param_4 == 0x2000000) {
    uVar3 = 2;
  }
  else {
    uVar3 = 3;
  }
LAB_0000dfe6:
  uVar4 = param_2 + iVar1 * 0x20 & 0xff;
  iVar1 = configure_sctimer_output_channel(uVar4,uVar3,param_3,param_4,param_4);
  if (-1 < iVar1) {
    if ((uVar4 < 0x41) && (*(byte *)(DAT_0000d220 + uVar4) != 0xff)) {
      iVar1 = (uint)*(byte *)(DAT_0000d220 + uVar4) * 0xc;
      iVar2 = DAT_0000d224 + iVar1;
      *(undefined4 *)(DAT_0000d224 + iVar1) = DAT_0000e00c;
      iVar1 = 0;
      *(int *)(iVar2 + 4) = param_1;
    }
    else {
      iVar1 = -0x16;
    }
    return iVar1;
  }
  return iVar1;
}

