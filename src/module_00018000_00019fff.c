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
 * (bucket 0x00018000-0x00019fff). */

/* ============================================================================
 * address:  0x00018008
 * name:     thunk_handle_fatal_error_halt_and_abort_thread
 * size:     4 bytes
 * thunk:    true
 * status:   raw-reconstructed
 * ======================================================================== */

int thunk_handle_fatal_error_halt_and_abort_thread(undefined4 param_1,
                                                   undefined4 param_2)

{
  /* The int return type is a reconstruction abstraction for raw B.W r0 flow,
   * not a recovered C signature; it does not establish runtime return
   * behavior. */
  /* Raw body is a four-byte B.W to 0x13974 with no stack adjustment. */
  return handle_fatal_error_halt_and_abort_thread(param_1, param_2);
}

/* ============================================================================
 * address:  0x0001800c
 * name:     tailcall_helper_with_stack_word0_and_stack_pointer
 * size:     8 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

int tailcall_helper_with_stack_word0_and_stack_pointer(undefined4 *param_1)

{
  /* The int return type is a reconstruction abstraction for raw B.W r0 flow,
   * not a recovered C signature; it does not establish runtime return
   * behavior. */
  /* Raw setup is r1=param_1, r0=*param_1, then B.W to 0x13974. */
  return handle_fatal_error_halt_and_abort_thread(*param_1, param_1);
}

/* ============================================================================
 * address:  0x00018014
 * name:     write_irq_priority_from_value_plus_one_by_signed_index
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_irq_priority_from_value_plus_one_by_signed_index(char param_1,int param_2)

{
  write_irq_priority_byte_by_signed_index((int)param_1,(uint)(param_2 + 1));
  return;
}

/* ============================================================================
 * address:  0x0001801c
 * name:     tailcall_13974_with_r0_1_r1_0
 * size:     8 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

int tailcall_13974_with_r0_1_r1_0(void)

{
  /* The int return type is a reconstruction abstraction for raw B.W r0 flow,
   * not a recovered C signature; it does not establish runtime return
   * behavior. */
  return thunk_handle_fatal_error_halt_and_abort_thread(1, 0);
}

/* ============================================================================
 * address:  0x00018024
 * name:     store_word_pair_and_write_irq_priority_from_value_plus_one
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_word_pair_and_write_irq_priority_from_value_plus_one(
    undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4,
    undefined4 param_5)

{
  store_word_pair_at_index_stride_8((int)param_1,param_3,param_4);
  write_irq_priority_byte_by_signed_index((int)(char)param_1,(uint)(param_2 + 1));
  return param_1;
}

/* ============================================================================
 * address:  0x0001803e
 * name:     arm_cmse_mpu_region_get
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint arm_cmse_mpu_region_get(undefined4 param_1)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = TT(param_1);
  uVar1 = uVar2 & 0xff;
  if ((uVar2 & 0x10000) == 0) {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018050
 * name:     mpu_configure_region
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 mpu_configure_region(uint param_1,uint *param_2,undefined4 param_3)

{
  undefined4 uVar1;
  uint local_20;
  uint *puStack_1c;
  byte local_18;
  undefined3 uStack_17;
  uint local_14;
  
  local_20 = *param_2;
  _local_18 = CONCAT31((int3)((uint)param_3 >> 8),
                       (byte)(short)param_2[2] & 0x1f | (byte)(*(short *)((int)param_2 + 10) << 5));
  local_14 = (local_20 & 0xffffffe0) + (param_2[1] - 1) & 0xffffffe0;
  if (param_1 < 8) {
    puStack_1c = param_2;
    uVar1 = region_init(param_1,&local_20);
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018094
 * name:     set_base_priority_zero_then_software_interrupt_2
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw-instruction correction: the prior decompiled body for this 12-byte
 * extent (`eors r0,r0; msr BASEPRI,r0; mov.w r0,#2; svc 2`) had been
 * decompiler-merged with the tail of the next function, call_system_init_then_set_dat_40000308_to_0x4000000
 * (`isCurrentModePrivileged()`/`SystemInit(2)`/`_DAT_40000308 = 0x4000000`
 * do not correspond to any instruction in this extent and have been
 * removed; see docs/ROUND169-SVC2-BODY-SPLIT.md). Note: at least one
 * caller (wait_for_sufficient_range_then_copy_bytes) consumes a 64-bit result via `extraout_r2`,
 * suggesting the underlying SVC handler returns a value this `void`
 * signature does not model; that ABI question is unresolved and is
 * intentionally left open rather than guessed at here. */

void set_base_priority_zero_then_software_interrupt_2(void)

{
  setBasePriority(0);
  software_interrupt(2);
  return;
}

/* ============================================================================
 * address:  0x000180a0
 * name:     call_system_init_then_set_dat_40000308_to_0x4000000
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void call_system_init_then_set_dat_40000308_to_0x4000000(void)

{
  SystemInit();
  _DAT_40000308 = 0x4000000;
  return;
}

/* ============================================================================
 * address:  0x000180b4
 * name:     vfs_open_by_path
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int vfs_open_by_path(int param_1,char *param_2,uint param_3)

{
  uint uVar1;
  int iVar2;
  char *local_14;
  
  if (((param_2 == (char *)0x0) ||
      (iVar2 = param_1, local_14 = param_2, uVar1 = string_length(param_2), uVar1 < 2)) ||
     (*param_2 != '/')) {
    iVar2 = -0x16;
  }
  else if (*(int *)(param_1 + 4) == 0) {
    iVar2 = vfs_path_mount_resolve(&local_14,param_2,0,0x2f,iVar2);
    if (-1 < iVar2) {
      if (((int)((uint)(byte)local_14[0x20] << 0x1e) < 0) && ((param_3 & 0x12) != 0)) {
        iVar2 = -0x1e;
      }
      else if (**(int **)(local_14 + 0x1c) == 0) {
        iVar2 = -0x86;
      }
      else {
        *(char **)(param_1 + 4) = local_14;
        iVar2 = (*(code *)**(undefined4 **)(local_14 + 0x1c))(param_1,param_2,param_3);
        if (iVar2 < 0) {
          *(undefined4 *)(param_1 + 4) = 0;
        }
        else {
          *(char *)(param_1 + 8) = (char)param_3;
        }
      }
    }
  }
  else {
    iVar2 = -0x10;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00018128
 * name:     vfs_close_handle
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int vfs_close_handle(int param_1)

{
  int iVar1;
  code *pcVar2;
  
  if (*(int *)(param_1 + 4) == 0) {
    iVar1 = 0;
  }
  else {
    pcVar2 = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 0x1c);
    if (pcVar2 == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (*pcVar2)();
      if (-1 < iVar1) {
        *(undefined4 *)(param_1 + 4) = 0;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001814c
 * name:     fs_read
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 fs_read(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 4);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018156. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00018164
 * name:     fs_write
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 fs_write(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 8);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001816e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x0001817c
 * name:     fs_seek
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 fs_seek(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 0xc);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018186. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00018194
 * name:     fs_closedir
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_closedir(undefined4 *param_1)

{
  int iVar1;
  code *pcVar2;
  
  if (param_1[1] == 0) {
    *param_1 = 0;
    iVar1 = 0;
  }
  else {
    pcVar2 = *(code **)(*(int *)(param_1[1] + 0x1c) + 0x28);
    if (pcVar2 == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (*pcVar2)();
      if (-1 < iVar1) {
        *param_1 = 0;
        param_1[1] = 0;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000181bc
 * name:     fs_mkdir
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_mkdir(char *param_1,int param_2)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_c;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_c = param_2, uVar1 = string_length(param_1), uVar1 < 2)) || (*param_1 != '/')
     ) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_c,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      if ((int)((uint)*(byte *)(local_c + 0x20) << 0x1e) < 0) {
        iVar2 = -0x1e;
      }
      else {
        UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_c + 0x1c) + 0x3c);
        if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x000181f6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
          iVar2 = (*UNRECOVERED_JUMPTABLE)(local_c,param_1);
          return iVar2;
        }
        iVar2 = -0x86;
      }
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001820c
 * name:     fs_unlink
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_unlink(char *param_1,int param_2)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_c;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_c = param_2, uVar1 = string_length(param_1), uVar1 < 2)) || (*param_1 != '/')
     ) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_c,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      if ((int)((uint)*(byte *)(local_c + 0x20) << 0x1e) < 0) {
        iVar2 = -0x1e;
      }
      else {
        UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_c + 0x1c) + 0x34);
        if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018246. Too many branches */
                    /* WARNING: Treating indirect jump as call */
          iVar2 = (*UNRECOVERED_JUMPTABLE)(local_c,param_1);
          return iVar2;
        }
        iVar2 = -0x86;
      }
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001825c
 * name:     fs_rename
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_rename(char *param_1,char *param_2)

{
  char *pcVar1;
  uint uVar2;
  int iVar3;
  code *UNRECOVERED_JUMPTABLE;
  char *local_18;
  char *local_14;
  
  if ((((param_1 != (char *)0x0) &&
       (local_18 = param_1, local_14 = param_2, uVar2 = string_length(param_1), 1 < uVar2)) &&
      (*param_1 == '/')) &&
     (((param_2 != (char *)0x0 && (uVar2 = string_length(param_2), 1 < uVar2)) && (*param_2 == '/')))
     ) {
    iVar3 = vfs_path_mount_resolve(&local_18,param_1,&local_14);
    pcVar1 = local_18;
    if (iVar3 < 0) {
      return iVar3;
    }
    if ((int)((uint)(byte)local_18[0x20] << 0x1e) < 0) {
      return -0x1e;
    }
    iVar3 = compare_strings_with_limit(param_1,param_2,local_14);
    if (iVar3 == 0) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(pcVar1 + 0x1c) + 0x38);
      if (UNRECOVERED_JUMPTABLE == (code *)0x0) {
        return -0x86;
      }
                    /* WARNING: Could not recover jumptable at 0x000182c6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      iVar3 = (*UNRECOVERED_JUMPTABLE)(pcVar1,param_1,param_2);
      return iVar3;
    }
  }
  return -0x16;
}

/* ============================================================================
 * address:  0x000182d4
 * name:     fs_stat
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_stat(char *param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_14;
  undefined4 uStack_10;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_14 = param_2, uStack_10 = param_3, uVar1 = string_length(param_1), uVar1 < 2)
      ) || (*param_1 != '/')) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_14,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_14 + 0x1c) + 0x40);
      if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001830a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        iVar2 = (*UNRECOVERED_JUMPTABLE)(local_14,param_1,param_2);
        return iVar2;
      }
      iVar2 = -0x86;
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001831a
 * name:     fs_statvfs
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_statvfs(char *param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_14;
  undefined4 uStack_10;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_14 = param_2, uStack_10 = param_3, uVar1 = string_length(param_1), uVar1 < 2)
      ) || (*param_1 != '/')) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_14,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_14 + 0x1c) + 0x44);
      if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018350. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        iVar2 = (*UNRECOVERED_JUMPTABLE)(local_14,param_1,param_2);
        return iVar2;
      }
      iVar2 = -0x86;
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00018360
 * name:     fs_unmount
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int fs_unmount(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  
  if (param_1 == (int *)0x0) {
    iVar1 = -0x16;
  }
  else {
    tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(-1LL);
    if (*param_1 == 0) {
      iVar1 = -0x16;
    }
    else if (*(code **)(param_1[7] + 0x30) == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (**(code **)(param_1[7] + 0x30))(param_1);
      if (-1 < iVar1) {
        iVar3 = *param_1;
        piVar2 = (int *)param_1[1];
        param_1[7] = 0;
        *piVar2 = iVar3;
        *(int **)(iVar3 + 4) = piVar2;
        *param_1 = 0;
        param_1[1] = 0;
      }
    }
    tailcall_to_0x1401c_with_0x200075d0();
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000183b2
 * name:     check_span_fits_and_update_high_water_mark
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 check_span_fits_and_update_high_water_mark(uint *param_1,int *param_2)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = param_1[1];
  uVar1 = *(uint *)(*param_2 + 4);
  if (uVar1 <= (uVar2 - 1) + *param_1) {
    if (*(int *)(*param_2 + 8) + -1 + uVar1 < *param_1) {
      return 0;
    }
    if ((uint)param_2[1] < uVar2) {
      param_2[1] = uVar2;
    }
  }
  return 1;
}

/* ============================================================================
 * address:  0x000183de
 * name:     erase_scaled_storage_span_and_map_status
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int erase_scaled_storage_span_and_map_status(undefined4 *param_1,int param_2)

{
  return map_storage_status_through_error_table_or_minus5(
      storage_device_erase(*param_1,param_1[7] * param_2,param_1[7]));
}

/* ============================================================================
 * address:  0x000183f2
 * name:     write_scaled_storage_span_and_map_status
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int write_scaled_storage_span_and_map_status(undefined4 *param_1,int param_2,int param_3,
                                             undefined4 param_4,int param_5)

{
  return map_storage_status_through_error_table_or_minus5(
      storage_device_write(*param_1,param_1[7] * param_2 + param_3,param_4,param_5));
}

/* ============================================================================
 * address:  0x0001840e
 * name:     read_scaled_storage_span_and_map_status
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_scaled_storage_span_and_map_status(undefined4 *param_1,int param_2,int param_3,
                                            undefined4 param_4,int param_5)

{
  return map_storage_status_through_error_table_or_minus5(
      storage_device_read(*param_1,param_1[7] * param_2 + param_3,param_4,param_5));
}

/* ============================================================================
 * address:  0x0001842a
 * name:     info_to_dirent
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void info_to_dirent(char *param_1,int param_2)

{
  *(bool *)param_2 = *param_1 == '\x02';
  *(undefined4 *)(param_2 + 0x104) = *(undefined4 *)(param_1 + 4);
  copy_string_and_zero_fill_remaining(param_2 + 1,param_1 + 8,0x101);
  *(undefined1 *)(param_2 + 0x101) = 0;
  return;
}

/* ============================================================================
 * address:  0x00018454
 * name:     tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(int param_1)

{
  return z_impl_k_mutex_lock(param_1 + 0xf0,-1LL);
}

/* ============================================================================
 * address:  0x00018462
 * name:     thunk_z_impl_k_mutex_unlock
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_z_impl_k_mutex_unlock(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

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
 * address:  0x00018466
 * name:     littlefs_read
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_read(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_file_read(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x0001849a
 * name:     littlefs_write
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_write(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = thunk_lfs_file_write_(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x000184ce
 * name:     littlefs_seek
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_seek(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = thunk_lfs_file_seek_(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1 & (int)uVar1 >> 0x1f);
}

/* ============================================================================
 * address:  0x00018504
 * name:     littlefs_tell
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 littlefs_tell(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_file_tell_(iVar2 + 0x74,*param_1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return uVar1;
}

/* ============================================================================
 * address:  0x0001852a
 * name:     littlefs_truncate
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_truncate(undefined4 *param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_file_truncate(iVar2 + 0x74,*param_1,param_2);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x0001855a
 * name:     littlefs_sync
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_sync(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = thunk_lfs_file_sync_(iVar2 + 0x74,*param_1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x00018586
 * name:     littlefs_close
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_close(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = thunk_lfs_file_close_(iVar2 + 0x74,*param_1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  release_file_data(param_1);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x000185b8
 * name:     littlefs_readdir
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_readdir(undefined4 *param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined1 auStack_118 [264];
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  iVar1 = lfs_dir_read(iVar2 + 0x74,*param_1,auStack_118);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  if (iVar1 < 1) {
    if (iVar1 != 0) goto LAB_000185ee;
    *(undefined1 *)(param_2 + 1) = 0;
  }
  else {
    info_to_dirent(auStack_118,param_2);
  }
  iVar1 = 0;
LAB_000185ee:
  return lfs_to_errno(iVar1);
}

/* ============================================================================
 * address:  0x00018600
 * name:     littlefs_unmount
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 littlefs_unmount(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x10);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar1);
  thunk_lfs_deinit(iVar1 + 0x74);
  if (-1 < (int)((uint)*(byte *)(param_1 + 0x20) << 0x1c)) {
    pass_through_r0_at_0x17ba8(*(undefined4 *)(iVar1 + 0xec));
  }
  *(undefined4 *)(iVar1 + 0xec) = 0;
  thunk_z_impl_k_mutex_unlock(iVar1 + 0xf0);
  return 0;
}

/* ============================================================================
 * address:  0x00018636
 * name:     littlefs_unlink
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_unlink(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;

  iVar2 = *(int *)(param_1 + 0x10);
  uVar1 = fs_impl_strip_prefix(param_2,param_1);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_remove(iVar2 + 0x74,uVar1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x0001866a
 * name:     littlefs_rename
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_rename(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int iVar3;
  
  iVar3 = *(int *)(param_1 + 0x10);
  uVar1 = fs_impl_strip_prefix(param_2,param_1);
  uVar2 = fs_impl_strip_prefix(param_3,param_1);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar3);
  uVar1 = lfs_rename(iVar3 + 0x74,uVar1,uVar2);
  thunk_z_impl_k_mutex_unlock(iVar3 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x000186ac
 * name:     littlefs_mkdir
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_mkdir(int param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;

  iVar2 = *(int *)(param_1 + 0x10);
  uVar1 = fs_impl_strip_prefix(param_2,param_1);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar2);
  uVar1 = lfs_mkdir(iVar2 + 0x74,uVar1);
  thunk_z_impl_k_mutex_unlock(iVar2 + 0xf0);
  return lfs_to_errno(uVar1);
}

/* ============================================================================
 * address:  0x000186e0
 * name:     littlefs_stat
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_stat(int param_1,undefined4 param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int iVar4;
  undefined1 auStack_108 [264];

  iVar1 = *(int *)(param_1 + 0x10);
  iVar2 = fs_impl_strip_prefix(param_2,param_1);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar1);
  iVar4 = lfs_stat_(iVar1 + 0x74,iVar2,auStack_108);
  thunk_z_impl_k_mutex_unlock(iVar1 + 0xf0);
  if (-1 < iVar4) {
    info_to_dirent((char *)auStack_108,param_3);
    iVar4 = 0;
  }
  return lfs_to_errno(iVar4);
}

/* ============================================================================
 * address:  0x0001872a
 * name:     littlefs_statvfs
 * size:     86 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int littlefs_statvfs(int param_1,undefined4 param_2,int *param_3)

{
  int iVar1;
  int iVar5;
  int *piVar1;

  iVar1 = *(int *)(param_1 + 0x10);
  piVar1 = *(int **)(iVar1 + 0xdc);
  param_3[0] = piVar1[6];
  param_3[1] = piVar1[7];
  param_3[2] = piVar1[8];
  fs_impl_strip_prefix(param_2,param_1);
  tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status(iVar1);
  iVar5 = thunk_lfs_fs_size_(iVar1 + 0x74);
  thunk_z_impl_k_mutex_unlock(iVar1 + 0xf0);
  if (-1 < iVar5) {
    param_3[3] = param_3[2] - iVar5;
    iVar5 = 0;
  }
  return lfs_to_errno(iVar5);
}

/* ============================================================================
 * address:  0x00018780
 * name:     patch_hid_interface_number_and_endpoint_count
 * size:     6 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static ABI model of the interface-row callback. */
void patch_hid_interface_number_and_endpoint_count(undefined1 *param_1,undefined1 param_2)

{
  param_1[2] = param_2;
  param_1[4] = 2;
  return;
}

/* ============================================================================
 * address:  0x000187ce
 * name:     store_byte_at_nested_pointer_offset_7
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_byte_at_nested_pointer_offset_7(int param_1,undefined1 param_2)

{
  *(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 4) + 7) = param_2;
  return 0;
}

/* ============================================================================
 * address:  0x000187d8
 * name:     copy_nested_u16_to_bytes_at_16
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 copy_nested_u16_to_bytes_at_16(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  uVar2 = *(undefined4 *)(*(int *)(param_1 + 0x10) + 4);
  iVar1 = *(int *)(*(int *)(param_1 + 4) + 4);
  *(char *)(iVar1 + 0x10) = (char)uVar2;
  *(char *)(iVar1 + 0x11) = (char)((uint)uVar2 >> 8);
  return 0;
}

/* ============================================================================
 * address:  0x000187ec
 * name:     call_0x17c4c_with_byte_if_flags_allow
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_0x17c4c_with_byte_if_flags_allow(int param_1)

{
  undefined4 uVar1;
  
  if ((*(char *)(*(int *)(param_1 + 0x10) + 0x13) != '\0') &&
     (*(char *)(*(int *)(param_1 + 0x10) + 0x14) == '\0')) {
    uVar1 = usb_write(*(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 0x20) + 4));
    return uVar1;
  }
  return 0xfffffff5;
}

/* ============================================================================
 * address:  0x00018a04
 * name:     apply_lpadc_command_config_under_semaphore_guard
 * size:     234 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Control flow encountered bad instruction data */

undefined4 apply_lpadc_command_config_under_semaphore_guard(int param_1,undefined4 *param_2)

{
  byte bVar1;
  int iVar2;
  undefined4 extraout_r1;
  int iVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 uVar6;
  int *piVar7;
  int iVar8;
  undefined4 uVar9;
  int iVar10;
  uint uVar11;
  uint uVar12;
  int iVar13;
  undefined1 uVar14;
  undefined4 *puVar15;
  
  iVar13 = *(int *)(param_1 + 0x10) + 0x48;
  z_impl_k_sem_take(iVar13,param_2,0xffffffff,0xffffffff);
  bVar1 = *(byte *)(param_2 + 4);
  if (bVar1 < 0xe) {
    if (0xb < bVar1) {
      uVar14 = 0;
LAB_00018a3a:
      bVar1 = *(byte *)((int)param_2 + 0x11);
      if (bVar1 < 8) {
        uVar11 = 0xe;
        uVar12 = 0;
        puVar15 = *(undefined4 **)(param_1 + 4);
        iVar10 = *(int *)(param_1 + 0x10);
        iVar3 = iVar10 + 0x2ac;
        do {
          if ((int)(((uint)param_2[1] >> (uVar11 & 0xff)) << 0x1f) < 0) {
            *(undefined1 *)(iVar3 + 0x20) = uVar14;
            *(byte *)(iVar3 + 0x14) = bVar1;
            if (uVar12 == 0) {
              uVar12 = 0;
            }
            else {
              uVar12 = uVar12 + 1 & 0xff;
            }
            *(uint *)(iVar3 + 8) = uVar12;
            LPADC_SetConvCommandConfig(*puVar15,uVar11 + 1);
            uVar12 = uVar11 & 0xff;
          }
          uVar11 = uVar11 - 1;
          iVar3 = iVar3 + -0x24;
        } while (uVar11 != 0xffffffff);
        *(undefined4 *)(iVar10 + 0xa8) = param_2[2];
        uVar9 = param_2[1];
        uVar4 = param_2[2];
        uVar6 = param_2[3];
        *(undefined4 *)(iVar10 + 0x7c) = *param_2;
        *(undefined4 *)(iVar10 + 0x80) = uVar9;
        *(undefined4 *)(iVar10 + 0x84) = uVar4;
        *(undefined4 *)(iVar10 + 0x88) = uVar6;
        *(undefined4 *)(iVar10 + 0x8c) = param_2[4];
        *(undefined4 *)(iVar10 + 0x78) = 0;
        piVar7 = (int *)*param_2;
        if (piVar7 != (int *)0x0) {
          iVar3 = *piVar7;
          iVar2 = piVar7[1];
          iVar5 = piVar7[2];
          iVar8 = piVar7[3];
          *(int *)(iVar10 + 0x90) = iVar3;
          *(int *)(iVar10 + 0x94) = iVar2;
          *(int *)(iVar10 + 0x98) = iVar5;
          *(int *)(iVar10 + 0x9c) = iVar8;
          *(int **)(iVar10 + 0x7c) = (int *)(iVar10 + 0x90);
          *(undefined2 *)(iVar10 + 0xa0) = 0;
          if (iVar3 != 0) {
                    /* WARNING: Bad instruction - Truncating control flow here */
            halt_baddata();
          }
        }
        configure_lpadc_trigger_for_lowest_active_channel(iVar10 + 8);
        iVar3 = z_impl_k_sem_take(iVar10 + 0x60,extraout_r1,0xffffffff,0xffffffff);
        if (iVar3 != 0) {
          *(int *)(iVar10 + 0x78) = iVar3;
        }
        uVar9 = *(undefined4 *)(iVar10 + 0x78);
        goto LAB_00018afe;
      }
    }
  }
  else if (bVar1 == 0x10) {
    uVar14 = 1;
    goto LAB_00018a3a;
  }
  uVar9 = 0xffffff7a;
LAB_00018afe:
  z_impl_k_sem_give(iVar13);
  return uVar9;
}

/* ============================================================================
 * address:  0x00018b1e
 * name:     process_lpadc_conversion_result_and_signal_completion
 * size:     228 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

void process_lpadc_conversion_result_and_signal_completion(int param_1)

{
  ushort uVar1;
  int iVar2;
  uint uVar3;
  ushort *puVar4;
  int iVar5;
  int local_28 [3];
  ushort local_1c;
  
  iVar5 = *(int *)(param_1 + 0x10);
  LPADC_GetConvResultBlocking(**(undefined4 **)(param_1 + 4),local_28,0);
  uVar3 = (uint)local_1c;
  puVar4 = *(ushort **)(iVar5 + 0xa8);
  if (*(byte *)(iVar5 + 0x8c) < 0xf) {
    uVar1 = (ushort)((uVar3 << 0x11) >> 0x14);
    if ((*(char *)((local_28[0] - 1U & 0xffff) * 0x24 + iVar5 + 0xb4) == '\x02') &&
       ((int)(uVar3 << 0x10) < 0)) {
      uVar1 = (short)((uVar3 & 0x7fff) >> 3) - 0x1000;
    }
    *(ushort **)(iVar5 + 0xa8) = puVar4 + 1;
    *puVar4 = uVar1;
  }
  else {
    *(ushort **)(iVar5 + 0xa8) = puVar4 + 1;
    *puVar4 = local_1c;
  }
  uVar3 = *(uint *)(iVar5 + 0xb0) & ~(1 << (local_28[0] - 1U & 0xff));
  *(uint *)(iVar5 + 0xb0) = uVar3;
  if (uVar3 != 0) {
    return;
  }
  if (*(int *)(iVar5 + 0x7c) == 0) {
LAB_00018bf8:
    z_impl_k_sem_give(iVar5 + 0x60);
  }
  else {
    if (*(code **)(iVar5 + 0x94) == (code *)0x0) {
LAB_00018b9e:
      if (*(ushort *)(iVar5 + 0x9c) <= *(ushort *)(iVar5 + 0xa0)) {
LAB_00018bea:
        if (*(int *)(iVar5 + 0x90) != 0) {
          z_impl_k_timer_stop(iVar5 + 0x10);
        }
        goto LAB_00018bf8;
      }
      *(ushort *)(iVar5 + 0xa0) = *(ushort *)(iVar5 + 0xa0) + 1;
    }
    else {
      iVar2 = (**(code **)(iVar5 + 0x94))(param_1,iVar5 + 0x7c,*(undefined2 *)(iVar5 + 0xa0));
      if (iVar2 != 1) {
        if (iVar2 != 2) goto LAB_00018b9e;
        goto LAB_00018bea;
      }
      *(undefined4 *)(iVar5 + 0xa8) = *(undefined4 *)(iVar5 + 0xac);
    }
    uVar3 = *(uint *)(iVar5 + 0x90);
    if (uVar3 == 0) {
      configure_lpadc_trigger_for_lowest_active_channel(iVar5 + 8);
    }
    else {
      /* Pseudocode-only abstraction (not a firmware call): the LDAEX/STLEX
       * loop at 0x18bd4-0x18be4 decrements the word at +8, retries failed
       * stores, and returns the successfully loaded previous value. The
       * signed BGT at 0x18be4 calls the trigger helper only when that value
       * is greater than 1. */
      uVar3 = exclusive_decrement_word_and_return_previous((uint *)(iVar5 + 8));
      if ((int)uVar3 > 1) {
        configure_lpadc_trigger_for_lowest_active_channel(iVar5 + 8);
      }
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00018c02
 * name:     return_zero_0x18c02
 * size:     4 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

undefined4 return_zero_0x18c02(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00018c06
 * name:     mcux_lpc_syscon_clock_control_get_subsys_rate
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 mcux_lpc_syscon_clock_control_get_subsys_rate(undefined4 param_1,undefined4 param_2,undefined4 *param_3)

{
  undefined4 uVar1;
  
  switch(param_2) {
  case 0:
    uVar1 = 0;
    break;
  case 1:
    uVar1 = 1;
    break;
  case 2:
    uVar1 = 2;
    break;
  case 3:
    uVar1 = 3;
    break;
  case 4:
    uVar1 = 4;
    break;
  case 5:
    uVar1 = 5;
    break;
  case 6:
    uVar1 = 6;
    break;
  case 7:
    uVar1 = 7;
    break;
  case 8:
    uVar1 = 8;
    break;
  case 9:
    uVar1 = 9;
    break;
  case 10:
    uVar1 = 10;
    break;
  case 0xb:
    uVar1 = 0xb;
    break;
  case 0xc:
    uVar1 = 0xc;
    break;
  case 0xd:
    uVar1 = 0xd;
    break;
  case 0xe:
    uVar1 = CLOCK_GetHsLspiClkFreq();
    goto LAB_00018c7a;
  case 0xf:
    uVar1 = 0xf;
    break;
  case 0x10:
    uVar1 = 0x10;
    break;
  default:
    goto switchD_00018c0e_caseD_11;
  case 0x16:
    uVar1 = 0;
    goto LAB_00018c86;
  case 0x17:
    uVar1 = 1;
    goto LAB_00018c86;
  case 0x18:
    uVar1 = 2;
    goto LAB_00018c86;
  case 0x19:
    uVar1 = 3;
    goto LAB_00018c86;
  case 0x1a:
    uVar1 = 4;
LAB_00018c86:
    uVar1 = CLOCK_GetCTimerClkFreq(uVar1);
    goto LAB_00018c7a;
  case 0x1c:
  case 0x22:
    uVar1 = CLOCK_GetFreq(1);
    goto LAB_00018c7a;
  }
  uVar1 = CLOCK_GetFlexCommClkFreq(uVar1);
LAB_00018c7a:
  *param_3 = uVar1;
switchD_00018c0e_caseD_11:
  return 0;
}

/* ============================================================================
 * address:  0x00018ca4
 * name:     return_zero_0x18ca4
 * size:     4 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

undefined4 return_zero_0x18ca4(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00018ca8
 * name:     set_bit_in_context_bitmap
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_bit_in_context_bitmap(int param_1,uint param_2)

{
  uint uVar1;
  
  uVar1 = (param_2 & 0xff) >> 5;
  *(uint *)(param_1 + 0x28 + uVar1 * 4) =
       1 << (param_2 & 0x1f) | *(uint *)(param_1 + 0x28 + uVar1 * 4);
  return;
}

/* ============================================================================
 * address:  0x00018cc4
 * name:     query_dma_transfer_status_for_endpoint
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 query_dma_transfer_status_for_endpoint(int param_1,uint param_2,undefined1 *param_3)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = (int)*(char *)((*(int **)(param_1 + 0x10))[2] + param_2);
  iVar3 = iVar2 * 0x130 + **(int **)(param_1 + 0x10);
  if (*(byte *)(*(int *)(param_1 + 4) + 0xc) < param_2) {
    uVar1 = 0xffffffea;
  }
  else {
    if ((*(char *)(iVar3 + 300) == '\0') || (iVar2 == -1)) {
      uVar1 = 0;
      *param_3 = 0;
    }
    else {
      *param_3 = 1;
      uVar1 = DMA_GetRemainingBytes(**(undefined4 **)(param_1 + 4));
    }
    *(undefined4 *)(param_3 + 4) = uVar1;
    uVar1 = 0;
    param_3[1] = *(undefined1 *)(iVar3 + 0x11c);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018d0e
 * name:     abort_and_clear_active_transfer_for_index
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 abort_and_clear_active_transfer_for_index(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = *(char *)((*(int **)(param_1 + 0x10))[2] + param_2) * 0x130 + **(int **)(param_1 + 0x10);
  if (*(char *)(iVar1 + 300) != '\0') {
    DMA_AbortTransfer(iVar1 + 0x100);
    set_bit_in_context_bitmap(**(undefined4 **)(param_1 + 4),param_2);
    *(undefined1 *)(iVar1 + 300) = 0;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018d46
 * name:     handle_dma_event_extract_bit_and_notify
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void handle_dma_event_extract_bit_and_notify(int param_1,int param_2,int param_3,int param_4)

{
  byte bVar1;
  undefined4 uVar2;
  
  if (param_3 == 0) {
    uVar2 = 0xfffffffb;
  }
  else {
    uVar2 = 0;
  }
  bVar1 = *(byte *)(param_1 + 0xc);
  if (param_4 == 2) {
    DMA_AbortTransfer();
  }
  *(byte *)(param_2 + 300) =
       (byte)(*(uint *)(*(int *)(param_2 + 0x108) + 0x38 + (uint)(bVar1 >> 5) * 4) >> (bVar1 & 0x1f)
             ) & 1;
                    /* WARNING: Could not recover jumptable at 0x00018d8c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(param_2 + 0x118))
            (*(undefined4 *)(param_2 + 0x110),*(undefined4 *)(param_2 + 0x114),(uint)bVar1,uVar2);
  return;
}

/* ============================================================================
 * address:  0x00018d8e
 * name:     mark_mapped_dma_channel_active_and_start
 * size:     42 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

int mark_mapped_dma_channel_active_and_start(int param_1,int param_2)

{
  uint uVar1;
  int iVar2;
  int iVar3;

  uVar1 = *(uint *)(param_1 + 0x10);
  iVar2 = *(int *)(uVar1 + 8);
  iVar3 = *(int *)uVar1;
  iVar2 = (int)*(signed char *)(iVar2 + param_2);
  uVar1 = (uint)iVar2 * 0x130U;
  *(byte *)(iVar3 + uVar1 + 0x12c) = 1;
  DMA_StartTransfer(iVar3 + uVar1 + 0x100);
  return 0;
}

/* ============================================================================
 * address:  0x00018dd6
 * name:     configure_chunked_dma_transfer_across_descriptors
 * size:     310 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 configure_chunked_dma_transfer_across_descriptors(int param_1,int *param_2,int param_3,int param_4)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  byte bVar7;
  uint uVar8;
  int *piVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  int *piVar13;
  int local_48 [5];
  uint local_34;
  int local_30;
  byte local_2c;
  
  uVar11 = *(uint *)(param_1 + 0x128);
  uVar10 = uVar11 * 0x400;
  piVar9 = local_48;
  piVar13 = param_2 + 8;
  do {
    iVar4 = *param_2;
    iVar6 = param_2[1];
    param_2 = param_2 + 2;
    *piVar9 = iVar4;
    piVar9[1] = iVar6;
    piVar9 = piVar9 + 2;
  } while (param_2 != piVar13);
  bVar1 = false;
  uVar12 = uVar11;
  while( true ) {
    uVar3 = local_34;
    if (*(char *)(param_1 + 0x125) == '\0') {
      bVar7 = *(char *)(param_1 + 0x124) + 1;
      uVar8 = (uint)bVar7;
      *(byte *)(param_1 + 0x124) = bVar7;
      if (0xf < uVar8) {
        return 0xfffffff4;
      }
      if ((uVar10 < local_34) || (local_30 != 0)) {
        iVar4 = param_1 + uVar8 * 0x10;
      }
      else {
        iVar4 = 0;
        if (((int)((uint)local_2c << 0x19) < 0) && (iVar4 = param_1, uVar8 == 1)) {
          bVar1 = true;
          iVar4 = param_1 + 0x10;
        }
      }
    }
    else {
      iVar4 = *(int *)(*(int *)(param_1 + 0x120) + 0xc);
    }
    if ((local_2c & 0x3c) == 0x28) {
      param_3 = 0;
      uVar12 = 4;
      param_4 = param_3;
    }
    uVar8 = local_34;
    if (local_34 > uVar10) {
      uVar8 = uVar10;
    }
    uVar5 = DMA_SetChannelXferConfig(iVar4 != 0,local_34 <= uVar10,uVar12 & 0xff,param_3,param_4,uVar8);
    iVar2 = local_48[1];
    iVar6 = local_48[0];
    DMA_SetupDescriptor(*(undefined4 *)(param_1 + 0x120),uVar5,local_48[0],local_48[1],iVar4);
    *(int *)(param_1 + 0x120) = iVar4;
    if (uVar3 <= uVar10) break;
    local_34 = uVar3 + uVar11 * -0x400;
    if (param_3 != 0) {
      local_48[0] = iVar6 + uVar10;
    }
    if (param_4 != 0) {
      local_48[1] = iVar2 + uVar10;
    }
  }
  local_34 = 0;
  if (bVar1) {
    *(char *)(param_1 + 0x124) = *(char *)(param_1 + 0x124) + '\x01';
    uVar10 = DMA_SetChannelXferConfig(1,1,uVar12 & 0xff,param_3,param_4,0);
    DMA_SetupDescriptor(iVar4,uVar10 & 0xfffffffe,iVar6,iVar2,param_1);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018f0c
 * name:     read_memory_via_mpu_region_swap_with_priority_guard
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_memory_via_mpu_region_swap_with_priority_guard(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  ulonglong uVar6;
  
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
  uVar6 = write_region_descriptor_and_wait_for_completion(6,param_2 + *(int *)(*(int *)(param_1 + 0x10) + 0x54),param_4);
  uVar4 = (undefined4)(uVar6 >> 0x20);
  if ((uVar6 & 0xb) == 0) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    copy_bytes(param_3,uVar4,param_4);
  }
  else {
    iVar3 = write_region_descriptor_and_wait_for_completion(5,uVar4,param_4);
    if (iVar3 << 0x1f < 0) {
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar5);
      }
      InstructionSynchronizationBarrier(0xf);
      return 0xfffffffb;
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    fill_bytes_with_value(param_3,0xff,param_4);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018f78
 * name:     init_semaphore_and_configure_record_via_vtable
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 init_semaphore_and_configure_record_via_vtable(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 local_14;
  undefined4 uStack_10;
  
  iVar3 = *(int *)(param_1 + 0x10);
  local_14 = param_2;
  uStack_10 = param_3;
  z_impl_k_sem_init(iVar3 + 0x3c,1,1,param_4,param_1);
  iVar1 = set_field0x28_then_invoke_vtable4_and_fixup_sentinel(iVar3);
  tailcall_pointer_from_0x13001100_base_offset_0x18(iVar3,4,&local_14);
  if (iVar1 == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = 0xfffffffb;
  }
  *(undefined4 *)(iVar3 + 0x54) = local_14;
  return uVar2;
}

/* ============================================================================
 * address:  0x00018fac
 * name:     take_semaphore_then_dispatch_vtable_slot_0x0c
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 take_semaphore_then_dispatch_vtable_slot_0x0c(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  
  iVar4 = *(int *)(param_1 + 0x10);
  iVar3 = z_impl_k_sem_take(iVar4 + 0x3c,param_2,0xffffffff,0xffffffff,param_4);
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
    iVar3 = dispatch_fixed_handler_or_vtable_slot_0x0c_by_flag3(iVar4,param_2 + *(int *)(iVar4 + 0x54),param_3,param_4);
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
 * address:  0x0001900e
 * name:     iterate_table_entries_and_invoke_callback_with_offset
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void iterate_table_entries_and_invoke_callback_with_offset(int param_1,code *param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint *puVar5;
  int iVar6;
  int local_34;
  uint local_30;
  int local_2c;
  uint local_28;
  int local_24;
  
  iVar2 = 0;
  (**(code **)(*(int *)(param_1 + 8) + 0x10))(param_1,&local_34,&local_30);
  uVar3 = 0;
  iVar6 = 0;
  do {
    if (local_30 <= uVar3) {
      return;
    }
    puVar5 = (uint *)(local_34 + uVar3 * 8);
    local_28 = puVar5[1];
    for (uVar4 = 0; local_24 = iVar6 + uVar4, uVar4 < *puVar5; uVar4 = uVar4 + 1) {
      local_2c = iVar2;
      iVar1 = (*param_2)(&local_2c,param_3);
      if (iVar1 == 0) {
        return;
      }
      iVar2 = iVar2 + local_28;
    }
    uVar3 = uVar3 + 1;
    iVar6 = local_24;
  } while( true );
}

/* ============================================================================
 * address:  0x00019066
 * name:     configure_usb_endpoint_control_bits_by_flags
 * size:     192 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 configure_usb_endpoint_control_bits_by_flags(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  int unaff_r7;
  bool bVar7;
  
  iVar1 = *(int *)(param_1 + 4);
  iVar5 = *(int *)(iVar1 + 4);
  iVar4 = *(int *)(iVar1 + 0x10);
  if ((param_3 & 0x30000) == 0x30000) {
    return 0xffffff7a;
  }
  iVar2 = *(int *)(iVar1 + 0xc);
  iVar1 = iVar4 * 0x20;
  if ((param_3 & 2) != 0) {
    unaff_r7 = iVar1 + param_2;
    *(uint *)(iVar2 + unaff_r7 * 4) = *(uint *)(iVar2 + unaff_r7 * 4) | 0x200;
  }
  uVar6 = param_3 << 0xf;
  bVar7 = (int)uVar6 < 0;
  if (bVar7) {
    unaff_r7 = iVar1 + param_2;
    uVar6 = *(uint *)(iVar2 + unaff_r7 * 4);
  }
  iVar1 = iVar1 + param_2;
  if (bVar7) {
    *(uint *)(iVar2 + unaff_r7 * 4) = uVar6 | 0x100;
  }
  *(uint *)(iVar2 + iVar1 * 4) = *(uint *)(iVar2 + iVar1 * 4) & 0xfffffff0;
  if ((param_3 & 0x30) != 0) {
    *(uint *)(iVar2 + iVar1 * 4) = *(uint *)(iVar2 + iVar1 * 4) & 0xffffffcf;
    if ((int)(param_3 << 0x1b) < 0) {
      uVar6 = *(uint *)(iVar2 + iVar1 * 4) | 0x20;
    }
    else {
      if (-1 < (int)(param_3 << 0x1a)) goto LAB_000190d6;
      uVar6 = *(uint *)(iVar2 + iVar1 * 4) | 0x10;
    }
    *(uint *)(iVar2 + iVar1 * 4) = uVar6;
  }
LAB_000190d6:
  uVar6 = 1 << (param_2 & 0xff);
  if ((int)(param_3 << 0xc) < 0) {
    *(uint *)(iVar5 + (iVar4 + 0x880) * 4) = uVar6;
  }
  if ((int)(param_3 << 0xd) < 0) {
    *(uint *)(iVar5 + (iVar4 + 0x8a0) * 4) = uVar6;
  }
  uVar3 = *(uint *)(iVar5 + (iVar4 + 0x800) * 4);
  if ((param_3 & 0x20000) == 0) {
    uVar6 = uVar3 & ~uVar6;
  }
  else {
    uVar6 = uVar6 | uVar3;
  }
  *(uint *)(iVar5 + (iVar4 + 0x800) * 4) = uVar6;
  return 0;
}

/* ============================================================================
 * address:  0x00019126
 * name:     read_u32_from_indexed_table_slot_0x840
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_from_indexed_table_slot_0x840(int param_1,undefined4 *param_2)

{
  *param_2 = *(undefined4 *)
              (*(int *)(*(int *)(param_1 + 4) + 4) +
              (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x840) * 4);
  return 0;
}

/* ============================================================================
 * address:  0x0001913a
 * name:     write_inverted_value_clear_slot_0x820_and_store_r2_at_0x860
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_inverted_value_clear_slot_0x820_and_store_r2_at_0x860(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  uint uVar2;

  iVar1 = *(int *)(param_1 + 4);
  param_2 = ~param_2;
  uVar2 = *(uint *)(iVar1 + 0x10);
  iVar1 = *(int *)(iVar1 + 4);
  *(uint *)(iVar1 + (uVar2 + 0x820) * 4) = param_2;
  *(uint *)(iVar1 + (uVar2 + 0x860) * 4) = param_3;
  *(uint *)(iVar1 + (uVar2 + 0x820) * 4) = 0;
  return 0;
}

/* ============================================================================
 * address:  0x0001915a
 * name:     store_u32_to_indexed_table_slot_0x880
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_u32_to_indexed_table_slot_0x880(int param_1,undefined4 param_2)

{
  *(undefined4 *)
   (*(int *)(*(int *)(param_1 + 4) + 4) + (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x880) * 4) =
       param_2;
  return 0;
}

/* ============================================================================
 * address:  0x0001916c
 * name:     store_u32_to_indexed_table_slot_0x8a0
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_u32_to_indexed_table_slot_0x8a0(int param_1,undefined4 param_2)

{
  *(undefined4 *)
   (*(int *)(*(int *)(param_1 + 4) + 4) + (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x8a0) * 4) =
       param_2;
  return 0;
}

/* ============================================================================
 * address:  0x0001917e
 * name:     store_u32_to_indexed_table_slot_0x8c0
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_u32_to_indexed_table_slot_0x8c0(int param_1,undefined4 param_2)

{
  *(undefined4 *)
   (*(int *)(*(int *)(param_1 + 4) + 4) + (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x8c0) * 4) =
       param_2;
  return 0;
}

/* ============================================================================
 * address:  0x00019190
 * name:     remove_node_from_singly_linked_list
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 remove_node_from_singly_linked_list(int param_1,undefined4 *param_2,int param_3)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  int iVar4;
  
  iVar4 = *(int *)(param_1 + 0x10);
  puVar1 = *(undefined4 **)(iVar4 + 4);
  if (puVar1 == (undefined4 *)0x0) {
LAB_000191d8:
    if (param_3 == 0) {
      return 0xffffffea;
    }
  }
  else {
    if (puVar1 == param_2) {
      uVar2 = *param_2;
      *(undefined4 *)(iVar4 + 4) = uVar2;
      if (param_2 == *(undefined4 **)(iVar4 + 8)) {
        *(undefined4 *)(iVar4 + 8) = uVar2;
      }
    }
    else {
      do {
        puVar3 = puVar1;
        puVar1 = (undefined4 *)*puVar3;
        if (puVar1 == (undefined4 *)0x0) goto LAB_000191d8;
      } while (param_2 != puVar1);
      *puVar3 = *param_2;
      if (param_2 == *(undefined4 **)(iVar4 + 8)) {
        *(undefined4 **)(iVar4 + 8) = puVar3;
      }
    }
    *param_2 = 0;
    if (param_3 == 0) {
      return 0;
    }
  }
  *param_2 = *(undefined4 *)(iVar4 + 4);
  *(undefined4 **)(iVar4 + 4) = param_2;
  if (*(int *)(iVar4 + 8) == 0) {
    *(undefined4 **)(iVar4 + 8) = param_2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x000191e2
 * name:     reset_peripheral_from_device_config_then_return_success
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw-instruction correction: the prior decompiled call site passed four
 * arguments to enable_clock_bit_and_reset_peripheral_by_index, but the raw code only ever sets r0 and r1
 * before the `bl`; the trailing `param_3`/`param_4`/`iVar1` arguments were
 * decompiler guesses not supported by the instructions. Corrected to the
 * two-argument call the raw bytes actually make. This entry's own function
 * pointer is referenced once from a device-table slot at 0x1dff8 alongside
 * already-named NXP MCUX driver init callbacks (e.g. mcux_flexcomm_init in
 * the same table); no direct caller exists, so runtime dispatch through
 * that table is a registration lead, not a proven call path. See
 * docs/ROUND170-RESET-PERIPHERAL-DUPLICATE-PAIR.md. */

undefined4 reset_peripheral_from_device_config_then_return_success(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 4);
  enable_clock_bit_and_reset_peripheral_by_index(*(undefined4 *)(iVar1 + 4),*(undefined4 *)(iVar1 + 0x10));
  return 0;
}

/* ============================================================================
 * address:  0x000191f2
 * name:     invoke_masked_linked_list_callbacks
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invoke_masked_linked_list_callbacks(int param_1,int param_2)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  puVar1 = *(undefined4 **)(*(int *)(param_2 + 0x10) + 4);
  if (puVar1 != (undefined4 *)0x0) {
    iVar2 = *(int *)(*(int *)(param_2 + 4) + 0x10);
    puVar3 = (undefined4 *)*puVar1;
    while (puVar1 != (undefined4 *)0x0) {
      if ((puVar1[2] & 1 << (param_1 + iVar2 * -0x20 & 0xffU)) != 0) {
        (*(code *)puVar1[1])(param_2);
      }
      puVar1 = puVar3;
      if (puVar3 != (undefined4 *)0x0) {
        puVar3 = (undefined4 *)*puVar3;
      }
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00019228
 * name:     reset_peripheral_from_device_config_then_return_success_at_0x19228
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Byte-identical (apart from its own `bl` displacement) to
 * reset_peripheral_from_device_config_then_return_success at 0x191e2; same
 * raw-instruction correction applied (two-argument call, not four). Its own
 * function pointer is referenced once from the adjacent device-table slot
 * at 0x1e000. See docs/ROUND170-RESET-PERIPHERAL-DUPLICATE-PAIR.md. */

undefined4 reset_peripheral_from_device_config_then_return_success_at_0x19228(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 4);
  enable_clock_bit_and_reset_peripheral_by_index(*(undefined4 *)(iVar1 + 4),*(undefined4 *)(iVar1 + 0x10));
  return 0;
}

/* ============================================================================
 * address:  0x00019238
 * name:     set_pwm_period_pulse_ns_with_overflow_check
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 set_pwm_period_pulse_ns_with_overflow_check(int param_1,uint param_2,uint param_3,uint param_4)

{
  longlong lVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  
  if ((((**(uint **)(param_1 + 4) <= param_2) || (CARRY4(param_3,param_4))) ||
      (lVar1 = (ulonglong)(param_3 + param_4) * 1000, (int)((ulonglong)lVar1 >> 0x20) != 0)) ||
     ((int)((ulonglong)param_3 * 1000 >> 0x20) != 0)) {
    uVar2 = 0xffffffea;
  }
  else {
    uVar4 = (*(uint **)(param_1 + 4))[1];
    iVar3 = uVar4 + param_2 * 0x10;
    uVar2 = convert_period_pulse_to_cycles_and_program_timer(*(undefined4 *)(uVar4 + param_2 * 0x10),*(undefined4 *)(iVar3 + 4),
                         (int)lVar1 * 1000,(int)((ulonglong)param_3 * 1000) * 1000,
                         *(undefined2 *)(iVar3 + 0xc),param_2);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001927c
 * name:     set_pwm_duty_cycle_percent
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 set_pwm_duty_cycle_percent(int param_1,uint param_2,uint param_3)

{
  longlong lVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  
  if ((param_2 < **(uint **)(param_1 + 4)) && (param_3 < 0x65)) {
    uVar5 = (*(uint **)(param_1 + 4))[1];
    iVar3 = uVar5 + param_2 * 0x10;
    uVar4 = *(uint *)(iVar3 + 8);
    lVar1 = (ulonglong)param_3 * (ulonglong)uVar4;
    uVar2 = __aeabi_uldivmod((int)lVar1,(int)((ulonglong)lVar1 >> 0x20),100,0,param_1,param_2);
    uVar2 = convert_period_pulse_to_cycles_and_program_timer(*(undefined4 *)(uVar5 + param_2 * 0x10),*(undefined4 *)(iVar3 + 4),uVar4,
                         uVar2,*(undefined2 *)(iVar3 + 0xc));
  }
  else {
    uVar2 = 0xffffffea;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000192c4
 * name:     set_pwm_duty_cycle_percent_to_100
 * size:     6 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

undefined4 set_pwm_duty_cycle_percent_to_100(int param_1,uint param_2)

{
  return set_pwm_duty_cycle_percent(param_1,param_2,100);
}

/* ============================================================================
 * address:  0x000192ca
 * name:     set_pwm_duty_cycle_percent_to_0
 * size:     6 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

undefined4 set_pwm_duty_cycle_percent_to_0(int param_1,uint param_2)

{
  return set_pwm_duty_cycle_percent(param_1,param_2,0);
}

/* ============================================================================
 * address:  0x000192d0
 * name:     storage_dispatch_to_all_devices
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_dispatch_to_all_devices(int param_1,undefined4 param_2)

{
  uint uVar1;
  uint *puVar2;
  
  puVar2 = *(uint **)(param_1 + 4);
  for (uVar1 = 0; uVar1 < *puVar2; uVar1 = uVar1 + 1) {
    validate_and_transition_session_state(*(undefined4 *)(puVar2[1] + uVar1 * 0x10),param_2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x000192f2
 * name:     validate_nonempty_list_of_storage_entries
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 validate_nonempty_list_of_storage_entries(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  piVar4 = *(int **)(param_1 + 4);
  if (*piVar4 == 0) {
LAB_000192fa:
    uVar1 = 0xffffffed;
  }
  else {
    for (iVar3 = 0; iVar3 < *piVar4; iVar3 = iVar3 + 1) {
      iVar2 = storage_device_pointer_valid(*(undefined4 *)(piVar4[1] + iVar3 * 0x10));
      if (iVar2 == 0) goto LAB_000192fa;
    }
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001931e
 * name:     find_config_entry_by_tag
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 find_config_entry_by_tag(uint *param_1,uint param_2,uint *param_3)

{
  uint uVar1;
  
  uVar1 = *param_1;
  while( true ) {
    *param_3 = uVar1;
    if (*param_1 + (uint)(byte)param_1[1] * 8 <= uVar1) {
      return 0xfffffffe;
    }
    if (*(byte *)(uVar1 + 5) == param_2) break;
    uVar1 = uVar1 + 8;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019354
 * name:     write_masked_channel_config_words_to_0x40001000
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_masked_channel_config_words_to_0x40001000(uint *param_1,int param_2)

{
  uint *puVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  puVar1 = param_1;
  while (puVar1 != param_1 + param_2) {
    uVar3 = *puVar1;
    uVar4 = (uVar3 & 0xfffff) >> 0x12;
    uVar2 = uVar3 >> 0x14;
    if (uVar4 == 1) {
      uVar3 = uVar3 & 0xfbff;
    }
    else if (uVar4 == 2) {
      uVar3 = uVar3 & 0x7ff;
    }
    else if (uVar4 == 0) {
      uVar3 = uVar3 & 0x3ff;
    }
    *(uint *)(uVar2 * 4 + 0x40001000) = uVar3;
    puVar1 = puVar1 + 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019398
 * name:     call_callback_and_write_quotient
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_callback_and_write_quotient(int param_1,uint param_2,uint *param_3)

{
  undefined4 uVar1;
  int iVar2;
  code *pcVar3;
  int iVar4;
  uint local_14;
  uint *puStack_10;
  
  iVar4 = *(int *)(param_1 + 4);
  pcVar3 = *(code **)(*(int *)(*(int *)(iVar4 + 0xc) + 8) + 0xc);
  if ((pcVar3 == (code *)0x0) ||
     (local_14 = param_2, puStack_10 = param_3,
     iVar2 = (*pcVar3)(*(int *)(iVar4 + 0xc),*(undefined4 *)(iVar4 + 0x10),&local_14,pcVar3,param_1)
     , iVar2 != 0)) {
    uVar1 = 0xffffffea;
  }
  else {
    *param_3 = local_14 / *(uint *)(iVar4 + 4);
    param_3[1] = 0;
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000193c6
 * name:     mcux_sctimer_pwm_init
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int mcux_sctimer_pwm_init(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined4 *local_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  
  puVar3 = *(undefined4 **)(param_1 + 4);
  iVar4 = *(int *)(param_1 + 0x10);
  local_1c = param_2;
  uStack_18 = param_3;
  uStack_14 = param_4;
  iVar1 = find_config_entry_by_tag(puVar3[2],0,&local_1c,param_4,param_1);
  if (-1 < iVar1) {
    iVar1 = write_masked_channel_config_words_to_0x40001000(*local_1c,*(undefined1 *)(local_1c + 1),0);
    if (iVar1 == 0) {
      SCTIMER_GetDefaultConfig(&local_1c);
      uStack_18._0_2_ = CONCAT11((char)puVar3[1] + -1,(undefined1)uStack_18);
      iVar1 = SCTIMER_Init(*puVar3,&local_1c);
      if (iVar1 == 0) {
        iVar1 = 0;
        iVar2 = iVar4;
        do {
          *(char *)(iVar2 + 0x50) = (char)iVar1;
          iVar1 = iVar1 + 1;
          *(undefined1 *)(iVar2 + 0x51) = 1;
          *(undefined1 *)(iVar2 + 0x52) = 0;
          iVar2 = iVar2 + 3;
        } while (iVar1 != 10);
        fill_bytes_with_value(iVar4,0,0x28);
        iVar1 = 0;
      }
      else {
        iVar1 = -5;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00019438
 * name:     mcux_sctimer_pwm_set_cycles
 * size:     246 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 mcux_sctimer_pwm_set_cycles(int param_1,uint param_2,uint param_3,uint param_4,byte param_5)

{
  undefined4 uVar1;
  int iVar2;
  code *pcVar3;
  uint uVar4;
  uint uVar5;
  int *piVar6;
  int iVar7;
  int iVar8;
  uint local_24;
  
  piVar6 = *(int **)(param_1 + 4);
  iVar7 = *(int *)(param_1 + 0x10);
  if (param_2 < 10) {
    if (param_3 == 0) {
      return 0xffffff7a;
    }
    iVar8 = iVar7 + param_2 * 3;
    *(byte *)(iVar8 + 0x51) = ~param_5 & 1;
    uVar4 = (param_4 * 100) / param_3;
    uVar5 = uVar4 & 0xff;
    if (uVar5 == 0) {
      iVar7 = *piVar6;
      *(uint *)(iVar7 + 4) = *(uint *)(iVar7 + 4) | 4;
      uVar4 = 1 << (param_2 & 0xff);
      if (*(char *)(iVar8 + 0x51) == '\x01') {
        uVar4 = *(uint *)(iVar7 + 0x50) & ~uVar4;
      }
      else {
        uVar4 = uVar4 | *(uint *)(iVar7 + 0x50);
      }
      *(uint *)(iVar7 + 0x50) = uVar4;
    }
    else {
      local_24 = param_4;
      if ((*(uint *)(iVar7 + param_2 * 4) == param_3) || (*(byte *)(iVar8 + 0x52) == uVar5)) {
        *(uint *)(iVar7 + param_2 * 4) = param_3;
        SCTIMER_UpdatePwmDutycycle(*piVar6,param_2 & 0xff,uVar5,*(undefined4 *)(iVar7 + param_2 * 4 + 0x28),
                     param_1,param_2,param_3);
      }
      else {
        *(uint *)(iVar7 + param_2 * 4) = param_3;
        pcVar3 = *(code **)(*(int *)(piVar6[3] + 8) + 0xc);
        if (((pcVar3 == (code *)0x0) ||
            (iVar2 = (*pcVar3)(piVar6[3],piVar6[4],&local_24), iVar2 != 0)) ||
           (uVar5 = piVar6[1], local_24 / uVar5 < param_3)) goto LAB_00019522;
        *(uint *)(*piVar6 + 4) = *(uint *)(*piVar6 + 4) | 4;
        *(char *)(iVar8 + 0x52) = (char)uVar4;
        iVar7 = SCTIMER_SetupPwm(*piVar6,param_2 * 3 + 0x50 + iVar7,0,(local_24 / uVar5) / param_3,
                             local_24,iVar7 + (param_2 + 10) * 4);
        if (iVar7 == 1) {
          return 0xffffff7a;
        }
        *(uint *)(*piVar6 + 4) = *(uint *)(*piVar6 + 4) & 0xfffffffb;
      }
    }
    uVar1 = 0;
  }
  else {
LAB_00019522:
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001968e
 * name:     lock_mutex_and_init_resource_if_first_reference
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lock_mutex_and_init_resource_if_first_reference(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int *piVar5;
  
  piVar5 = *(int **)(param_1 + 8);
  uVar3 = 0;
  if (*piVar5 != 0) {
    bVar1 = *(byte *)(*(int *)(param_1 + 4) + 0x1a);
    uVar3 = bVar1 & 1;
    if ((bVar1 & 1) == 0) {
      iVar4 = *(int *)(param_1 + 0x10);
      z_impl_k_mutex_lock(iVar4,-1LL);
      iVar2 = *(int *)(iVar4 + 0x14) + 1;
      *(int *)(iVar4 + 0x14) = iVar2;
      if (iVar2 == 1) {
        uVar3 = (*(code *)*piVar5)(param_1);
        if ((int)uVar3 < 0) {
          *(int *)(iVar4 + 0x14) = *(int *)(iVar4 + 0x14) + -1;
        }
      }
      z_impl_k_mutex_unlock(iVar4);
    }
    else {
      uVar3 = 0;
    }
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x000196dc
 * name:     USART_GetStatusFlags
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint USART_GetStatusFlags(int param_1)

{
  return *(uint *)(param_1 + 0xe04) & 0xff0000ff | *(uint *)(param_1 + 8) & 0xffff00 |
         (*(uint *)(param_1 + 8) & 0xff) << 0x10;
}

/* ============================================================================
 * address:  0x00019700
 * name:     mcux_flexcomm_poll_in
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 mcux_flexcomm_poll_in(int param_1,undefined1 *param_2)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  
  iVar3 = **(int **)(param_1 + 4);
  iVar1 = USART_GetStatusFlags(iVar3);
  if (iVar1 << 0x19 < 0) {
    uVar2 = 0;
    *param_2 = (char)*(undefined4 *)(iVar3 + 0xe30);
  }
  else {
    uVar2 = 0xffffffff;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019720
 * name:     mcux_flexcomm_poll_out
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mcux_flexcomm_poll_out(int param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  
  piVar3 = *(int **)(param_1 + 4);
  do {
    iVar2 = *piVar3;
    iVar1 = USART_GetStatusFlags(iVar2);
  } while (-1 < iVar1 << 0x1b);
  *(undefined4 *)(iVar2 + 0xe20) = param_2;
  return;
}

/* ============================================================================
 * address:  0x00019738
 * name:     mcux_flexcomm_err_check
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

byte mcux_flexcomm_err_check(int param_1)

{
  uint uVar1;
  int iVar2;
  byte bVar3;
  
  iVar2 = **(int **)(param_1 + 4);
  uVar1 = USART_GetStatusFlags(iVar2);
  bVar3 = (uVar1 & 0x164c) != 0;
  if ((uVar1 & 0x1650) != 0) {
    bVar3 = bVar3 | 2;
  }
  *(undefined4 *)(iVar2 + 8) = 0x1000;
  *(undefined4 *)(iVar2 + 0xe04) = 3;
  if ((uVar1 & 0x164f) != 0) {
    bVar3 = bVar3 | 4;
  }
  return bVar3;
}

/* ============================================================================
 * address:  0x0001977a
 * name:     mcux_flexcomm_fifo_fill
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mcux_flexcomm_fifo_fill(int param_1,int param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  byte bVar3;
  int iVar4;
  int *piVar5;
  
  bVar3 = 0;
  piVar5 = *(int **)(param_1 + 4);
  while( true ) {
    uVar2 = (uint)bVar3;
    if (param_3 <= (int)uVar2) {
      return uVar2;
    }
    iVar4 = *piVar5;
    bVar3 = bVar3 + 1;
    iVar1 = USART_GetStatusFlags(iVar4);
    if (-1 < iVar1 << 0x1a) break;
    *(uint *)(iVar4 + 0xe20) = (uint)*(byte *)(param_2 + uVar2);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000197ac
 * name:     mcux_flexcomm_fifo_read
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mcux_flexcomm_fifo_read(int param_1,int param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  byte bVar3;
  int iVar4;
  int *piVar5;
  
  bVar3 = 0;
  piVar5 = *(int **)(param_1 + 4);
  while( true ) {
    uVar2 = (uint)bVar3;
    if (param_3 <= (int)uVar2) {
      return uVar2;
    }
    iVar4 = *piVar5;
    bVar3 = bVar3 + 1;
    iVar1 = USART_GetStatusFlags(iVar4);
    if (-1 < iVar1 << 0x19) break;
    *(char *)(param_2 + uVar2) = (char)*(undefined4 *)(iVar4 + 0xe30);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000197ea
 * name:     mcux_flexcomm_irq_tx_ready
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mcux_flexcomm_irq_tx_ready(int param_1)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = **(int **)(param_1 + 4);
  uVar1 = USART_GetStatusFlags(iVar3);
  uVar2 = 0;
  if ((*(uint *)(iVar3 + 0xe10) & 4) != 0) {
    uVar2 = (uVar1 & 0x1f) >> 4;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001981c
 * name:     mcux_flexcomm_irq_rx_full
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mcux_flexcomm_irq_rx_full(int param_1)

{
  uint uVar1;
  
  uVar1 = USART_GetStatusFlags(**(undefined4 **)(param_1 + 4));
  return (uVar1 & 0x7f) >> 6;
}

/* ============================================================================
 * address:  0x00019842
 * name:     mcux_flexcomm_irq_callback_set
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mcux_flexcomm_irq_callback_set(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 *puVar1;
  
  puVar1 = *(undefined4 **)(param_1 + 0x10);
  *puVar1 = param_2;
  puVar1[1] = param_3;
  return;
}

/* ============================================================================
 * address:  0x000198da
 * name:     mcux_flexcomm_irq_rx_enable
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mcux_flexcomm_irq_rx_enable(int param_1)

{
  int iVar1;
  
  iVar1 = **(int **)(param_1 + 4);
  *(undefined4 *)(iVar1 + 0xc) = 0;
  *(undefined4 *)(iVar1 + 0xe10) = 8;
  return;
}

/* ============================================================================
 * address:  0x000198ea
 * name:     mcux_flexcomm_irq_is_pending
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 mcux_flexcomm_irq_is_pending(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined8 uVar3;
  
  uVar3 = mcux_flexcomm_irq_tx_ready();
  if ((int)uVar3 == 0) {
    uVar2 = 0;
    if ((*(int *)(**(int **)(param_1 + 4) + 0xe10) << 0x1c < 0) &&
       (iVar1 = mcux_flexcomm_irq_rx_full(param_1,(int)((ulonglong)uVar3 >> 0x20),
                             *(undefined4 *)(**(int **)(param_1 + 4) + 0xc)), uVar2 = 0, iVar1 != 0)
       ) {
      uVar2 = 1;
    }
  }
  else {
    uVar2 = 1;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019916
 * name:     mcux_flexcomm_init
 * size:     172 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int mcux_flexcomm_init(int param_1)

{
  int iVar1;
  code *pcVar2;
  undefined4 *puVar3;
  char cVar4;
  int iVar5;
  undefined4 local_30;
  undefined4 *local_2c;
  char local_28;
  undefined2 local_24;
  
  puVar3 = *(undefined4 **)(param_1 + 4);
  iVar5 = *(int *)(param_1 + 0x10);
  iVar1 = find_config_entry_by_tag(puVar3[6],0,&local_2c);
  if (-1 < iVar1) {
    iVar1 = write_masked_channel_config_words_to_0x40001000(*local_2c,*(undefined1 *)(local_2c + 1),0);
    if (iVar1 == 0) {
      iVar1 = storage_device_pointer_valid(puVar3[1]);
      if (iVar1 == 0) {
        iVar1 = -0x13;
      }
      else {
        pcVar2 = *(code **)(*(int *)(puVar3[1] + 8) + 0xc);
        if ((pcVar2 == (code *)0x0) ||
           (iVar1 = (*pcVar2)(puVar3[1],puVar3[2],&local_30), iVar1 != 0)) {
          iVar1 = -0x16;
        }
        else {
          if (*(char *)(puVar3 + 4) == '\x01') {
            cVar4 = '\x03';
          }
          else {
            cVar4 = (*(char *)(puVar3 + 4) == '\x02') * '\x02';
          }
          usart_config_set_defaults(&local_2c);
          local_24 = 0x101;
          local_2c = (undefined4 *)puVar3[3];
          *(undefined4 **)(iVar5 + 8) = local_2c;
          *(undefined1 *)(iVar5 + 0xc) = *(undefined1 *)(puVar3 + 4);
          *(undefined1 *)(iVar5 + 0xd) = 1;
          *(undefined2 *)(iVar5 + 0xe) = 3;
          local_28 = cVar4;
          USART_Init(*puVar3,&local_2c,local_30);
          (*(code *)puVar3[5])(param_1);
          iVar1 = 0;
        }
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000199c2
 * name:     disable_systick_timer
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Clears bit 0 (ENABLE) of the Cortex-M SysTick CTRL register at the
 * ARM-architectural SysTick base 0xe000e000, offset 0x10. */

void disable_systick_timer(void)

{
  *(uint *)0xe000e010 = *(uint *)0xe000e010 & ~1U;
  return;
}

/* ============================================================================
 * address:  0x000199d0
 * name:     initialize_field_cursor_from_descriptor_variant
 * size:     244 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_field_cursor_from_descriptor_variant(undefined4 *param_1)

{
  uint uVar1;
  ushort uVar2;
  uint uVar3;
  undefined4 *puVar4;
  int iVar5;
  uint uVar6;
  undefined4 uVar7;
  undefined4 *puVar8;
  uint uVar9;
  ushort uVar10;
  int *piVar11;
  uint uVar12;
  ushort uVar13;
  
  piVar11 = (int *)*param_1;
  if (*(ushort *)(piVar11 + 4) <= *(ushort *)(param_1 + 2)) {
    return 0;
  }
  iVar5 = (uint)*(ushort *)((int)param_1 + 10) * 4;
  uVar3 = *(uint *)(*piVar11 + (uint)*(ushort *)((int)param_1 + 10) * 4);
  uVar1 = uVar3 & 3;
  uVar9 = (uVar3 & 0xffff) >> 8;
  *(char *)((int)param_1 + 0x16) = (char)(uVar3 >> 8);
  uVar2 = (ushort)((uVar3 << 0x18) >> 0x10);
  uVar10 = uVar2 >> 10;
  if (uVar1 == 1) {
    uVar13 = (ushort)((uVar3 << 4) >> 0x14);
    uVar1 = *(uint *)(*piVar11 + iVar5 + 4);
    uVar10 = uVar2 >> 10 | (ushort)((uVar1 >> 0x1c) << 6);
    uVar12 = uVar1 & 0xffff;
    uVar6 = uVar3 >> 0x1c;
    uVar2 = (ushort)((uVar1 << 4) >> 0x14);
  }
  else {
    uVar13 = (ushort)(uVar3 >> 0x10);
    if (uVar1 == 2) {
      iVar5 = *piVar11 + iVar5;
      uVar12 = *(uint *)(iVar5 + 8);
      uVar10 = uVar2 >> 10 | (ushort)((*(uint *)(iVar5 + 4) >> 8) << 6);
      uVar6 = (uint)(char)*(uint *)(iVar5 + 4);
      uVar2 = *(ushort *)(iVar5 + 0xc);
    }
    else if (uVar1 == 0) {
      uVar6 = (uVar3 & 0xfffffff) >> 0x18;
      uVar12 = (uVar3 & 0xffffff) >> 0x10;
      uVar2 = uVar13 >> 0xc;
      uVar13 = 1;
    }
    else {
      iVar5 = *piVar11 + iVar5;
      uVar12 = *(uint *)(iVar5 + 8);
      uVar10 = uVar2 >> 10 | (ushort)((*(uint *)(iVar5 + 4) >> 8) << 6);
      uVar13 = *(ushort *)(iVar5 + 0x10);
      uVar2 = *(ushort *)(iVar5 + 0xc);
      uVar6 = (uint)(char)*(uint *)(iVar5 + 4);
    }
  }
  *(ushort *)((int)param_1 + 0x12) = uVar2;
  *(ushort *)(param_1 + 5) = uVar13;
  *(ushort *)(param_1 + 4) = uVar10;
  if (param_1[1] == 0) {
    param_1[6] = 0;
    param_1[8] = 0;
    goto LAB_00019a20;
  }
  puVar4 = (undefined4 *)(param_1[1] + uVar12);
  param_1[6] = puVar4;
  if (uVar6 == 0) {
    iVar5 = 0;
    if ((uVar9 & 0x30) != 0x20) goto LAB_00019a92;
    if (uVar9 < 0x40) {
      puVar8 = param_1 + 5;
LAB_00019aaa:
      param_1[8] = puVar8;
      goto LAB_00019aac;
    }
    puVar8 = (undefined4 *)0x0;
    if ((uVar9 & 0xc0) != 0x80) goto LAB_00019aaa;
    param_1[8] = param_1 + 5;
  }
  else {
    iVar5 = (int)puVar4 - uVar6;
LAB_00019a92:
    param_1[8] = iVar5;
    if ((uVar9 & 0xc0) != 0x80) {
LAB_00019aac:
      param_1[7] = puVar4;
      goto LAB_00019a20;
    }
  }
  param_1[7] = *puVar4;
LAB_00019a20:
  if ((uVar9 & 0xe) == 8) {
    uVar7 = *(undefined4 *)(piVar11[1] + (uint)*(ushort *)((int)param_1 + 0xe) * 4);
  }
  else {
    uVar7 = 0;
  }
  param_1[9] = uVar7;
  return 1;
}

/* ============================================================================
 * address:  0x00019ac4
 * name:     advance_packed_entry_cursor
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void advance_packed_entry_cursor(int *param_1)

{
  uint uVar1;
  short sVar2;
  ushort uVar3;
  uint uVar4;
  
  uVar3 = (short)param_1[2] + 1;
  *(ushort *)(param_1 + 2) = uVar3;
  if (uVar3 < *(ushort *)((int *)*param_1 + 4)) {
    uVar1 = *(uint *)(*(int *)*param_1 + (uint)*(ushort *)((int)param_1 + 10) * 4);
    uVar4 = uVar1 >> 8;
    *(ushort *)((int)param_1 + 10) = *(ushort *)((int)param_1 + 10) + (short)(1 << (uVar1 & 3));
    sVar2 = (short)param_1[3];
    if ((uVar4 & 0x30) == 0) {
      sVar2 = sVar2 + 1;
    }
    *(short *)(param_1 + 3) = sVar2;
    sVar2 = *(short *)((int)param_1 + 0xe);
    if ((uVar4 & 0xe) == 8) {
      sVar2 = sVar2 + 1;
    }
    *(short *)((int)param_1 + 0xe) = sVar2;
  }
  else {
    param_1[2] = 0;
    param_1[3] = 0;
  }
  return;
}

/* ============================================================================
 * address:  0x00019b14
 * name:     zero_32_bytes_store_two_words_tailcall_0x199d0
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 zero_32_bytes_store_two_words_tailcall_0x199d0(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  fill_bytes_with_value(param_1 + 2,0,0x20);
  *param_1 = param_2;
  param_1[1] = param_3;
  return initialize_field_cursor_from_descriptor_variant(param_1);
}

/* ============================================================================
 * address:  0x00019b34
 * name:     initialize_40_byte_record_from_flag_selected_pointers
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_40_byte_record_from_flag_selected_pointers(undefined4 *param_1,int *param_2)

{
  int *piVar1;
  uint uVar2;
  undefined4 uVar3;
  
  uVar2 = *(uint *)**(undefined4 **)(*param_2 + 8) >> 8 & 0xc0;
  if (uVar2 == 0x80) {
    piVar1 = param_2 + 1;
  }
  else {
    piVar1 = (int *)param_2[1];
  }
  uVar3 = zero_32_bytes_store_two_words_tailcall_0x199d0(param_1,*(undefined4 **)(*param_2 + 8),piVar1);
  *(int **)((int)param_1 + 0x20) = param_2 + 3;
  return uVar3;
}

/* ============================================================================
 * address:  0x00019b5a
 * name:     advance_packed_cursor_and_test_index_nonzero
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool advance_packed_cursor_and_test_index_nonzero(int *param_1)

{
  advance_packed_entry_cursor(param_1);
  initialize_field_cursor_from_descriptor_variant((undefined4 *)param_1);
  return *(short *)((int)param_1 + 8) != 0;
}

/* ============================================================================
 * address:  0x00019b70
 * name:     seek_cursor_to_matching_6bit_value
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 seek_cursor_to_matching_6bit_value(undefined4 *param_1,uint param_2)

{
  short sVar1;
  undefined4 uVar2;
  ushort uVar3;
  uint uVar4;
  int *piVar5;
  
  uVar3 = *(ushort *)(param_1 + 4);
  uVar4 = (uint)uVar3;
  if (uVar4 == param_2) {
LAB_00019b7c:
    uVar2 = 1;
  }
  else {
    piVar5 = (int *)*param_1;
    if (param_2 <= *(ushort *)(piVar5 + 5)) {
      if (param_2 < uVar4) {
        uVar3 = *(ushort *)(piVar5 + 4);
      }
      sVar1 = *(short *)(param_1 + 2);
      if (param_2 < uVar4) {
        *(ushort *)(param_1 + 2) = uVar3;
      }
      do {
        advance_packed_entry_cursor(param_1);
        if (((((param_2 ^ *(uint *)(*piVar5 + (uint)*(ushort *)((int)param_1 + 10) * 4) >> 2) & 0x3f
              ) == 0) && (initialize_field_cursor_from_descriptor_variant(param_1), *(ushort *)(param_1 + 4) == param_2)) &&
           ((*(byte *)((int)param_1 + 0x16) & 0xf) != 10)) goto LAB_00019b7c;
      } while (*(short *)(param_1 + 2) != sVar1);
      initialize_field_cursor_from_descriptor_variant(param_1);
    }
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019bd2
 * name:     seek_cursor_to_entry_kind_10
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 seek_cursor_to_entry_kind_10(undefined4 *param_1)

{
  short sVar1;
  undefined4 uVar2;
  
  if ((*(byte *)((int)param_1 + 0x16) & 0xf) == 10) {
    uVar2 = 1;
  }
  else {
    sVar1 = *(short *)(param_1 + 2);
    do {
      advance_packed_entry_cursor(param_1);
      if ((*(uint *)(*(int *)*param_1 + (uint)*(ushort *)((int)param_1 + 10) * 4) & 0xfff) >> 8 ==
          10) {
        uVar2 = initialize_field_cursor_from_descriptor_variant(param_1);
        return uVar2;
      }
    } while (*(short *)(param_1 + 2) != sVar1);
    initialize_field_cursor_from_descriptor_variant(param_1);
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019c14
 * name:     thunk_zero_32_bytes_store_two_words_tailcall_0x199d0
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_zero_32_bytes_store_two_words_tailcall_0x199d0(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  return zero_32_bytes_store_two_words_tailcall_0x199d0(param_1,param_2,param_3);
}

/* ============================================================================
 * address:  0x00019c18
 * name:     thunk_initialize_40_byte_record_from_flag_selected_pointers
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_initialize_40_byte_record_from_flag_selected_pointers(undefined4 *param_1,int *param_2)

{
  return initialize_40_byte_record_from_flag_selected_pointers(param_1,param_2);
}

/* ============================================================================
 * address:  0x00019c1c
 * name:     dispatch_via_resolved_jumptable_pointer
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_via_resolved_jumptable_pointer(int param_1,int param_2,int param_3)

{
  undefined4 uVar1;
  int *piVar2;
  code *UNRECOVERED_JUMPTABLE;
  
  if (((*(short *)(param_3 + 0x12) == 8) &&
      (piVar2 = *(int **)(param_3 + 0x1c), piVar2 != (int *)0x0)) &&
     (((param_1 != 0 &&
       (UNRECOVERED_JUMPTABLE = (code *)*piVar2, UNRECOVERED_JUMPTABLE != (code *)0x0)) ||
      ((param_2 != 0 &&
       (UNRECOVERED_JUMPTABLE = (code *)*piVar2, param_1 = param_2,
       UNRECOVERED_JUMPTABLE != (code *)0x0)))))) {
                    /* WARNING: Could not recover jumptable at 0x00019c3a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)(param_1,param_3,piVar2 + 1);
    return uVar1;
  }
  return 1;
}

/* ============================================================================
 * address:  0x00019c50
 * name:     advance_offset_after_optional_callback
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 advance_offset_after_optional_callback(undefined4 *param_1,undefined4 param_2,uint param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  if (((param_3 == 0) || ((code *)*param_1 == (code *)0x0)) ||
     ((!CARRY4(param_3,param_1[3]) &&
      ((param_3 + param_1[3] <= (uint)param_1[2] && (iVar2 = (*(code *)*param_1)(), iVar2 != 0))))))
  {
    uVar1 = 1;
    param_1[3] = param_1[3] + param_3;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00019c80
 * name:     write_u32_varint_to_output_context
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_u32_varint_to_output_context(undefined4 param_1,uint param_2)

{
  int iVar3;
  byte encoded[5];
  
  iVar3 = 0;
  while ((0x7f < param_2) && (iVar3 < 4)) {
    encoded[iVar3] = (byte)(param_2 & 0x7f) | 0x80;
    param_2 = param_2 >> 7;
    iVar3 = iVar3 + 1;
  }
  encoded[iVar3] = (byte)param_2;
  return advance_offset_after_optional_callback(param_1,encoded,iVar3 + 1);
}

/* ============================================================================
 * address:  0x00019cda
 * name:     write_width_selected_integer_as_varint
 * size:     190 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_width_selected_integer_as_varint(undefined4 param_1,int param_2)

{
  short sVar1;
  undefined4 uVar2;
  uint uVar3;
  byte bVar4;
  uint uVar5;
  int iVar6;
  byte *pbVar7;
  byte abStack_1c [4];
  byte local_18 [5];
  undefined1 local_13;
  
  sVar1 = *(short *)(param_2 + 0x12);
  bVar4 = *(byte *)(param_2 + 0x16) & 0xf;
  if (bVar4 == 2) {
    if (sVar1 == 1) {
      uVar3 = (uint)**(byte **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
    if (sVar1 == 2) {
      uVar3 = (uint)**(ushort **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
    if (sVar1 == 4) {
      uVar3 = **(uint **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
LAB_00019d94:
    uVar2 = 0;
  }
  else {
    if (sVar1 == 1) {
      uVar3 = (uint)**(char **)(param_2 + 0x1c);
    }
    else if (sVar1 == 2) {
      uVar3 = (uint)**(short **)(param_2 + 0x1c);
    }
    else {
      if (sVar1 != 4) goto LAB_00019d94;
      uVar3 = **(uint **)(param_2 + 0x1c);
    }
    if (bVar4 == 3) {
      uVar2 = write_u32_varint_to_output_context(param_1,uVar3 << 1 ^ (int)uVar3 >> 0x1f);
      return uVar2;
    }
    if (-1 < (int)uVar3) {
LAB_00019cf2:
      uVar2 = write_u32_varint_to_output_context(param_1,uVar3);
      return uVar2;
    }
    uVar5 = uVar3 & 0x7f;
    iVar6 = 4;
    pbVar7 = abStack_1c;
    do {
      uVar3 = uVar3 >> 7;
      iVar6 = iVar6 + -1;
      *pbVar7 = (byte)uVar5 | 0x80;
      uVar5 = uVar3 & 0x7f;
      pbVar7 = pbVar7 + 1;
    } while (iVar6 != 0);
    uVar3 = 0x1fffffff;
    iVar6 = 4;
    uVar5 = uVar5 | 0x70;
    pbVar7 = abStack_1c + 3;
    do {
      iVar6 = iVar6 + 1;
      pbVar7 = pbVar7 + 1;
      *pbVar7 = (byte)uVar5 | 0x80;
      uVar5 = uVar3 & 0x7f;
      uVar3 = uVar3 >> 7;
    } while (iVar6 != 9);
    local_13 = (undefined1)uVar5;
    uVar2 = advance_offset_after_optional_callback(param_1,abStack_1c,10);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019d98
 * name:     write_four_bytes_from_pointer
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_four_bytes_from_pointer(undefined4 param_1,undefined4 param_2)

{
  return advance_offset_after_optional_callback(param_1,param_2,4);
}

/* ============================================================================
 * address:  0x00019d9e
 * name:     write_tagged_value_as_varint
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_tagged_value_as_varint(undefined4 param_1,uint param_2,uint param_3)

{
  return write_u32_varint_to_output_context(param_1,param_2 | param_3 << 3);
}

/* ============================================================================
 * address:  0x00019da6
 * name:     write_mapped_u16_field_as_varint
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_mapped_u16_field_as_varint(undefined4 param_1,int param_2)

{
  undefined4 uVar1;
  
  switch(*(byte *)(param_2 + 0x16) & 0xf) {
  case 0:
  case 1:
  case 2:
  case 3:
    uVar1 = 0;
    break;
  case 4:
    uVar1 = 5;
    break;
  case 5:
    uVar1 = 1;
    break;
  case 6:
  case 7:
  case 8:
  case 9:
  case 0xb:
    uVar1 = 2;
    break;
  default:
    return 0;
  }
  uVar1 = write_tagged_value_as_varint(param_1,uVar1,*(undefined2 *)(param_2 + 0x10));
  return uVar1;
}

/* ============================================================================
 * address:  0x00019dda
 * name:     write_length_prefixed_buffer
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_length_prefixed_buffer(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = write_u32_varint_to_output_context(param_1,param_3);
  if (iVar1 != 0) {
    return advance_offset_after_optional_callback(param_1,param_2,param_3);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019dfa
 * name:     write_length_prefixed_nested_message
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_length_prefixed_nested_message(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  int local_28;
  int local_24;
  int iStack_20;
  int local_1c;
  
  fill_bytes_with_value(&local_28,0,0x10);
  iVar1 = serialize_all_fields_or_dispatch_nested_handlers(&local_28,param_2,param_3);
  if ((iVar1 != 0) && (iVar2 = write_u32_varint_to_output_context(param_1,local_1c), iVar1 = local_1c, iVar2 != 0)) {
    local_28 = *param_1;
    if (local_28 == 0) {
      uVar3 = advance_offset_after_optional_callback(param_1,0,local_1c);
      return uVar3;
    }
    if ((uint)(param_1[3] + local_1c) <= (uint)param_1[2]) {
      local_24 = param_1[1];
      iStack_20 = local_1c;
      local_1c = 0;
      uVar3 = serialize_all_fields_or_dispatch_nested_handlers(&local_28,param_2,param_3);
      param_1[3] = param_1[3] + local_1c;
      param_1[1] = local_24;
      if (iVar1 == local_1c) {
        return uVar3;
      }
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019e6e
 * name:     serialize_field_value_including_repeated_and_nested
 * size:     448 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint serialize_field_value_including_repeated_and_nested(int *param_1,int *param_2)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  byte bVar4;
  ushort uVar5;
  int *piVar6;
  undefined1 local_30 [12];
  int local_24;
  
  bVar4 = *(byte *)((int)param_2 + 0x16) & 0x30;
  if (bVar4 == 0x30) {
    if (*(short *)param_2[8] != (short)param_2[4]) {
      return 1;
    }
  }
  else if (bVar4 == 0x10) {
    if ((char *)param_2[8] == (char *)0x0) {
      if ((*(byte *)((int)param_2 + 0x16) < 0x40) && (iVar2 = is_tagged_value_empty_or_zero(param_2), iVar2 != 0)) {
        return 1;
      }
    }
    else if (*(char *)param_2[8] == '\0') {
      return 1;
    }
  }
  bVar4 = *(byte *)((int)param_2 + 0x16);
  if (param_2[7] == 0) {
    return (uint)((bVar4 & 0x30) != 0);
  }
  if ((bVar4 & 0xc0) == 0x40) {
    if (*(code **)(*param_2 + 0xc) != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00019ee0. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar1 = (**(code **)(*param_2 + 0xc))(0,param_1,param_2);
      return uVar1;
    }
  }
  else {
    if ((bVar4 & 0x30) != 0x20) {
      uVar1 = write_value_by_field_type_tag(param_1,param_2);
      return uVar1;
    }
    uVar1 = (uint)*(ushort *)param_2[8];
    if (uVar1 != 0) {
      if (((bVar4 & 0xc0) == 0x80) || (uVar1 <= *(ushort *)(param_2 + 5))) {
        if (5 < (bVar4 & 0xf)) {
          uVar5 = 0;
          do {
            if ((*(byte *)((int)param_2 + 0x16) & 0xce) == 0x86) {
              piVar6 = (int *)param_2[7];
              iVar2 = *piVar6;
              param_2[7] = iVar2;
              if (iVar2 != 0) {
                iVar2 = write_value_by_field_type_tag(param_1,param_2);
                param_2[7] = (int)piVar6;
                goto LAB_0001a010;
              }
              iVar2 = write_mapped_u16_field_as_varint(param_1,param_2);
              if (iVar2 == 0) {
LAB_00019fdc:
                param_2[7] = (int)piVar6;
                return 0;
              }
              local_30[0] = 0;
              iVar2 = advance_offset_after_optional_callback(param_1,local_30,1);
              if (iVar2 == 0) goto LAB_00019fdc;
              param_2[7] = (int)piVar6;
            }
            else {
              iVar2 = write_value_by_field_type_tag(param_1,param_2);
LAB_0001a010:
              if (iVar2 == 0) {
                return 0;
              }
            }
            uVar5 = uVar5 + 1;
            param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
            if (uVar1 <= uVar5) {
              return 1;
            }
          } while( true );
        }
        iVar2 = write_tagged_value_as_varint(param_1,2,(ushort)param_2[4]);
        if (iVar2 != 0) {
          bVar4 = *(byte *)((int)param_2 + 0x16) & 0xf;
          if (bVar4 == 4) {
            iVar2 = uVar1 << 2;
          }
          else if (bVar4 == 5) {
            iVar2 = uVar1 << 3;
          }
          else {
            uVar5 = 0;
            fill_bytes_with_value(local_30,0,0x10);
            iVar2 = param_2[7];
            do {
              iVar3 = write_width_selected_integer_as_varint(local_30,param_2);
              if (iVar3 == 0) {
                return 0;
              }
              uVar5 = uVar5 + 1;
              param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
            } while (uVar5 < uVar1);
            param_2[7] = iVar2;
            iVar2 = local_24;
          }
          iVar3 = write_u32_varint_to_output_context(param_1,iVar2);
          if (iVar3 != 0) {
            if (*param_1 == 0) {
              uVar1 = advance_offset_after_optional_callback(param_1,0,iVar2);
              return uVar1;
            }
            uVar5 = 0;
            while( true ) {
              if ((*(byte *)((int)param_2 + 0x16) & 0xe) == 4) {
                if (*(short *)((int)param_2 + 0x12) != 4) {
                  return 0;
                }
                iVar2 = write_four_bytes_from_pointer(param_1,param_2[7]);
              }
              else {
                iVar2 = write_width_selected_integer_as_varint(param_1,param_2);
              }
              if (iVar2 == 0) break;
              uVar5 = uVar5 + 1;
              param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
              if (uVar1 <= uVar5) {
                return 1;
              }
            }
            return 0;
          }
        }
      }
      return 0;
    }
  }
  return 1;
}

