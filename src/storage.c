extern unsigned int atomic_load_word_and_test_bit(unsigned int *, unsigned int);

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
 *   - checksum/integrity helper 0x12fdc used by storage record verify
 *   - device storage read/write/erase callback wrappers 0x17baa/0x17bd4/0x17bfe
 *   - registry-ID-2 storage record read/write/verify/erase (0x39b8/0x3a60/0x3c28)
 *   - storage device-pointer validity check 0x1d220
 *   - storage registry lookup-by-ID table walk (0xa1f4)
 *
 * This file groups every Ghidra-recognized function (16 found) whose entry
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
 * address:  0x000039b8
 * name:     settings_registry_id2_read_verify
 * size:     160 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 settings_registry_id2_read_verify(void)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  uint uVar4;
  uint uVar5;
  int local_220;
  int local_21c;
  int local_218 [128];
  
  iVar1 = settings_registry_lookup_by_id(2,&local_220);
  if (-1 < iVar1) {
    iVar1 = storage_device_read(local_220,0,local_218,4);
    if ((-1 < iVar1) && (local_218[0] == DAT_00003a58)) {
      iVar1 = 0;
      uVar4 = 0;
      do {
        uVar5 = 0x554 - uVar4;
        if (0x1ff < uVar5) {
          uVar5 = 0x200;
        }
        iVar2 = storage_device_read(local_220,uVar4,local_218,uVar5);
        if (iVar2 < 0) goto LAB_000039de;
        iVar1 = lfs_crc(iVar1,local_218,uVar5);
        uVar4 = uVar4 + uVar5;
      } while (uVar4 < 0x554);
      iVar2 = storage_device_read(local_220,0x554,&local_21c);
      if ((-1 < iVar2) && (local_21c == iVar1)) {
        uVar3 = *(undefined4 *)(local_220 + 4);
        *DAT_00003a5c = uVar3;
        return uVar3;
      }
    }
LAB_000039de:
    pass_through_r0_at_0x17ba8(local_220);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00003bcc
 * name:     settings_registry_id2_clear_on_erase_fail
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_registry_id2_clear_on_erase_fail(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int local_c;
  
  local_c = param_2;
  iVar1 = settings_registry_lookup_by_id(2,&local_c,param_3,param_4,param_1);
  if (-1 < iVar1) {
    BOARD_BootClockFROHF96M();
    iVar1 = storage_device_erase(local_c,0,*(undefined4 *)(local_c + 8));
    if (iVar1 < 0) {
      boot_clock_pll150m_then_update_core_clock();
    }
    else {
      iVar1 = 0;
      boot_clock_pll150m_then_update_core_clock();
      pass_through_r0_at_0x17ba8(local_c);
      *DAT_00003c08 = 0;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00003c0c
 * name:     return_global_word_after_call_0x14f54_if_zero
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int return_global_word_after_call_0x14f54_if_zero(void)

{
  int iVar1;
  
  iVar1 = *DAT_00003c20;
  if (iVar1 == 0) {
    write_c_string_and_lf_via_callback(DAT_00003c24);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00003c34
 * name:     write_u8_to_0x200094b4
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_u8_to_0x200094b4(undefined1 param_1)

{
  *DAT_00003c3c = param_1;
  return;
}

/* ============================================================================
 * address:  0x00003c40
 * name:     check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero(void)

{
  bool bVar1;
  
  bVar1 = false;
  if (*DAT_00003c54 != '\0') {
    bVar1 = *DAT_00003c58 == '\0';
  }
  return bVar1;
}

/* ============================================================================
 * address:  0x0000a1f4
 * name:     settings_registry_lookup_by_id
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 settings_registry_lookup_by_id(uint param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  int iVar2;
  byte *pbVar3;
  
  if ((byte *)*DAT_0000a23c == (byte *)0x0) {
    uVar1 = 0xfffffff3;
  }
  else {
    pbVar3 = (byte *)*DAT_0000a23c;
    for (iVar2 = 0; iVar2 < *DAT_0000a240; iVar2 = iVar2 + 1) {
      if (*pbVar3 == param_1) {
        if ((*(int *)(pbVar3 + 0xc) != 0) && (iVar2 = storage_device_pointer_valid(), iVar2 != 0)) {
          *param_2 = pbVar3;
          return 0;
        }
        return 0xffffffed;
      }
      pbVar3 = pbVar3 + 0x10;
    }
    uVar1 = 0xfffffffe;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00012f3c
 * name:     lfs_dir_read
 * size:     150 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_read(undefined4 param_1,int param_2,undefined1 *param_3)

{
  undefined1 uVar1;
  int iVar2;
  
  fill_bytes_with_value(param_3,0,0x108);
  if (*(int *)(param_2 + 0x28) == 0) {
    *param_3 = 2;
    *(undefined2 *)(param_3 + 8) = *DAT_00012fd4;
  }
  else if (*(int *)(param_2 + 0x28) == 1) {
    *param_3 = 2;
    uVar1 = *(undefined1 *)(DAT_00012fd8 + 1);
    *(undefined2 *)(param_3 + 8) = *DAT_00012fd8;
    param_3[10] = uVar1;
  }
  else {
    while( true ) {
      if (*(short *)(param_2 + 4) == *(short *)(param_2 + 0x1c)) {
        if (*(char *)(param_2 + 0x1f) == '\0') {
          return 0;
        }
        iVar2 = lfs_dir_fetch(param_1,param_2 + 8,param_2 + 0x20);
        if (iVar2 != 0) {
          return iVar2;
        }
        *(undefined2 *)(param_2 + 4) = 0;
      }
      iVar2 = lfs_dir_getinfo(param_1,param_2 + 8,*(undefined2 *)(param_2 + 4),param_3);
      if (iVar2 == 0) break;
      if (iVar2 != -2) {
        return iVar2;
      }
      *(short *)(param_2 + 4) = *(short *)(param_2 + 4) + 1;
    }
    *(short *)(param_2 + 4) = *(short *)(param_2 + 4) + 1;
  }
  *(int *)(param_2 + 0x28) = *(int *)(param_2 + 0x28) + 1;
  return 1;
}

/* ============================================================================
 * address:  0x00012fdc
 * name:     lfs_crc
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* NOTE: Ghidra inferred `void` and emitted an empty loop here, but raw Thumb
 * instructions return the register-only CRC state in r0. See docs/CHECKSUM.md
 * for the instruction-level reconstruction; do not use this pseudocode to
 * characterize the helper's semantics.
 */
void lfs_crc(undefined4 param_1,int param_2,int param_3)

{
  param_3 = param_3 + param_2;
  for (; param_2 != param_3; param_2 = param_2 + 1) {
  }
  return;
}

/* ============================================================================
 * address:  0x00017b2e
 * name:     take_semaphore_update_status_flag_and_release
 * size:     90 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void take_semaphore_update_status_flag_and_release(int param_1)

{
  bool bVar1;
  undefined8 uVar2;
  
  uVar2 = (**(code **)(param_1 + 0x3c))(*(undefined4 *)(param_1 + -0x30),0);
  thunk_z_impl_k_sem_take(param_1 + -0x2c,(int)((ulonglong)uVar2 >> 0x20),0xffffffff,0xffffffff);
  bVar1 = (int)uVar2 < 0;
  if (bVar1) {
    *(int *)(param_1 + -8) = *(int *)(param_1 + -8) + 1;
  }
  bVar1 = !bVar1;
  *(bool *)(param_1 + 0x38) = bVar1;
  swap_flag_and_notify_waiters_via_list_iteration(param_1 + -0x14,1 << (uint)bVar1);
  thunk_z_impl_k_sem_give(param_1 + -0x2c);
  if (*(int *)(param_1 + 0x30) != 0) {
    clear_flag_bit2_and_follow_chain_until_unset_or_check_fails(param_1);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00017b88
 * name:     run_pending_work_item_under_semaphore_guard
 * size:     160 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Control flow encountered bad instruction data */

int run_pending_work_item_under_semaphore_guard(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  char *pcVar1;
  undefined4 uVar2;
  int iVar3;
  int extraout_r3;
  int *piVar4;
  undefined8 uVar5;
  
  if ((*(int *)(param_1 + 0x14) == 0) ||
     (iVar3 = atomic_load_word_and_test_bit((uint *)(*(int *)(param_1 + 0x14) + 100),8), iVar3 == 0)) {
    return 0;
  }
  piVar4 = *(int **)(extraout_r3 + 0x14);
  if (piVar4 == (int *)0x0) {
    iVar3 = -0x86;
  }
  else {
    uVar5 = test_context_offset14_atomic_bit6(param_1,param_2);
    pcVar1 = DAT_0000a1ec;
    if ((int)uVar5 == 0) {
      if (*DAT_0000a1ec != '\0') {
        thunk_z_impl_k_sem_take(piVar4 + 1,(int)((ulonglong)uVar5 >> 0x20),0xffffffff,0xffffffff,param_4)
        ;
      }
      iVar3 = atomic_load_word_and_test_bit((uint *)(piVar4 + 0x19),5);
      uVar2 = DAT_0000a1f0;
      if (iVar3 == 0) {
        if (*piVar4 == 0) {
          *piVar4 = extraout_r3;
          k_work_init_delayable(piVar4 + 0xc,uVar2);
        }
        if ((char)piVar4[0x1a] != '\0') {
LAB_0000a1b6:
          piVar4[10] = 0;
                    /* WARNING: Bad instruction - Truncating control flow here */
          halt_baddata();
        }
        iVar3 = (*(code *)piVar4[0x1b])(*piVar4);
        if (-1 < iVar3) {
          *(undefined1 *)(piVar4 + 0x1a) = 1;
          goto LAB_0000a1b6;
        }
      }
      else {
        iVar3 = 0;
      }
      if (*pcVar1 != '\0') {
        thunk_z_impl_k_sem_give(piVar4 + 1);
      }
    }
    else {
      iVar3 = -1;
    }
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x00017ba8
 * name:     pass_through_r0_at_0x17ba8
 * size:     2 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint pass_through_r0_at_0x17ba8(uint incoming_r0)

{
  return incoming_r0;
}

/* ============================================================================
 * address:  0x00017baa
 * name:     storage_device_read
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_device_read(int param_1,int param_2,undefined4 param_3,int param_4)

{
  undefined4 uVar1;
  
  if ((-1 < param_2) && ((uint)(param_4 + param_2) <= *(uint *)(param_1 + 8))) {
                    /* WARNING: Could not recover jumptable at 0x00017bca. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*(code *)**(undefined4 **)(*(int *)(param_1 + 0xc) + 8))
                      (*(int *)(param_1 + 0xc),param_2 + *(int *)(param_1 + 4));
    return uVar1;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00017bd4
 * name:     storage_device_write
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_device_write(int param_1,int param_2,undefined4 param_3,int param_4)

{
  undefined4 uVar1;
  
  if ((-1 < param_2) && ((uint)(param_4 + param_2) <= *(uint *)(param_1 + 8))) {
                    /* WARNING: Could not recover jumptable at 0x00017bf4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 0xc) + 8) + 4))
                      (*(int *)(param_1 + 0xc),param_2 + *(int *)(param_1 + 4));
    return uVar1;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00017bfe
 * name:     storage_device_erase
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_device_erase(int param_1,int param_2,int param_3)

{
  undefined4 uVar1;
  
  if ((-1 < param_2) && ((uint)(param_3 + param_2) <= *(uint *)(param_1 + 8))) {
                    /* WARNING: Could not recover jumptable at 0x00017c1e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(*(int *)(*(int *)(param_1 + 0xc) + 8) + 8))
                      (*(int *)(param_1 + 0xc),param_2 + *(int *)(param_1 + 4));
    return uVar1;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x0001d21e
 * name:     no_op_return
 * size:     2 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void no_op_return(void)

{
  return;
}

/* ============================================================================
 * address:  0x0001d220
 * name:     storage_device_pointer_valid
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool storage_device_pointer_valid(int param_1)

{
  byte bVar1;
  bool bVar2;
  
  bVar2 = false;
  if (param_1 != 0) {
    bVar1 = (*(char **)(param_1 + 0xc))[1];
    bVar2 = (bool)(bVar1 & 1);
    if ((bVar1 & 1) != 0) {
      bVar2 = **(char **)(param_1 + 0xc) == '\0';
    }
  }
  return bVar2;
}

