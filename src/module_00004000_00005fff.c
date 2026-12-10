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
 * (bucket 0x00004000-0x00005fff). */

/* ============================================================================
 * address:  0x0000404c
 * name:     periodic_health_check_and_reschedule_work
 * size:     112 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void periodic_health_check_and_reschedule_work(void)

{
  int iVar1;
  undefined4 extraout_r1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined8 uVar4;
  undefined1 auStack_98 [136];
  
  uVar4 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
  uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
  uVar3 = DAT_000040c8;
  if ((int)uVar4 != 0) {
    uVar4 = is_pending_slot_transition_armed();
    uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
    uVar3 = DAT_000040c8;
    if ((int)uVar4 != 0) {
      uVar4 = is_global_state_byte_nonzero();
      uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
      uVar3 = DAT_000040c8;
      if ((int)uVar4 == 0) {
        iVar1 = test_u32_0x20007820_nonzero();
        uVar3 = DAT_000040c8;
        if (iVar1 == 0) {
          uVar4 = scan_72_records_offset_0xc_return_first_nonzero_or_zero();
          uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
          uVar3 = DAT_000040c8;
          if ((int)uVar4 == 0) {
            uVar4 = thunk_sys_clock_tick_get();
            iVar1 = read_u32_at_0x2000781c();
            uVar4 = __aeabi_uldivmod((int)uVar4,(int)((ulonglong)uVar4 >> 0x20),10,0);
            uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
            uVar3 = DAT_000040c8;
            if (29999 < (uint)((int)uVar4 - iVar1)) {
              uVar4 = average_calibration_samples_and_build_fault_record(auStack_98);
              uVar2 = (undefined4)((ulonglong)uVar4 >> 0x20);
              uVar3 = DAT_000040c8;
              if (-1 < (int)uVar4) {
                *DAT_000040bc = 2;
                smooth_and_rescale_calibration_curve_row(auStack_98);
                uVar2 = extraout_r1;
                uVar3 = DAT_000040c0;
              }
            }
          }
        }
      }
    }
  }
  k_work_schedule(DAT_000040c4,uVar2,uVar3,0);
  return;
}

/* ============================================================================
 * address:  0x000040fc
 * name:     copy_0x1710_bytes_from_0x4001680_to_0x20007d50
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * note:     Copies 0x1710 bytes from the literal source 0x4001680 to the
 *           literal destination 0x20007d50 through copy_bytes. Raw r0 remains
 *           the destination pointer on return; the sole direct caller ignores it.
 * ======================================================================== */

unsigned char *copy_0x1710_bytes_from_0x4001680_to_0x20007d50(void)

{
  copy_bytes(DAT_00004110,DAT_0000410c,0x1710);
  return (unsigned char *)0x20007d50;
}

/* ============================================================================
 * address:  0x00004114
 * name:     init_and_schedule_delayed_work
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void init_and_schedule_delayed_work(void)

{
  undefined4 uVar1;
  undefined4 extraout_r1;
  
  uVar1 = DAT_00004130;
  k_work_init_delayable(DAT_00004130,DAT_00004134);
  k_work_schedule(uVar1,extraout_r1,DAT_00004138,0);
  return;
}

/* ============================================================================
 * address:  0x0000413c
 * name:     BOARD_BootClockPLL150M
 * size:     164 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void BOARD_BootClockPLL150M(void)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 local_38;
  undefined4 uStack_34;
  undefined4 local_30;
  undefined4 local_2c;
  undefined4 uStack_28;
  undefined4 local_24;
  undefined4 uStack_20;
  undefined4 local_1c;
  
  iVar1 = DAT_000041e0;
  *(undefined4 *)(DAT_000041e0 + 200) = 0x20;
  CLOCK_SetupFROClocking(DAT_000041e4);
  CLOCK_AttachClk(DAT_000041e8);
  *(undefined4 *)(iVar1 + 200) = 0x100;
  uVar2 = DAT_000041ec;
  *(undefined4 *)(iVar1 + 200) = 0x100000;
  CLOCK_SetupExtClocking(uVar2);
  uVar2 = DAT_000041f0;
  _DAT_40000a18 = _DAT_40000a18 | 0x20;
  _DAT_40013020 = _DAT_40013020 | 0x1000000;
  select_measured_clock_channel_and_relay_to_trim_selector(DAT_000041f0);
  CLOCK_SetFLASHAccessCyclesForFreq(uVar2);
  CLOCK_AttachClk(0x20c);
  *(undefined4 *)(iVar1 + 200) = 0x200;
  *(undefined4 *)(iVar1 + 200) = 0x800000;
  local_38 = DAT_000041f4;
  uStack_34 = 8;
  local_24 = DAT_000041f8;
  uStack_20 = uVar2;
  local_1c = 2;
  local_2c = 0;
  uStack_28 = 0;
  local_30 = 1;
  CLOCK_SetPLL0Freq(&local_38);
  CLOCK_SetClkDiv(0x20,1,0);
  CLOCK_AttachClk(DAT_000041fc);
  return;
}

/* ============================================================================
 * address:  0x00004200
 * name:     configure_clock_tree_and_store_frequency
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_clock_tree_and_store_frequency(undefined4 param_1)

{
  undefined4 uVar1;
  
  uVar1 = DAT_00004244;
  *(undefined4 *)(DAT_00004240 + 200) = 0x20;
  CLOCK_SetupFROClocking(uVar1);
  CLOCK_AttachClk(DAT_00004248);
  CLOCK_SetupFROClocking(param_1);
  select_measured_clock_channel_and_relay_to_trim_selector(param_1);
  CLOCK_SetFLASHAccessCyclesForFreq(param_1);
  CLOCK_SetClkDiv(0x20,1,0);
  CLOCK_AttachClk(DAT_0000424c);
  *DAT_00004250 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00004254
 * name:     BOARD_BootClockFROHF96M
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void BOARD_BootClockFROHF96M(void)

{
  configure_clock_tree_and_store_frequency(DAT_00004264);
  SystemCoreClockUpdate();
  return;
}

/* ============================================================================
 * address:  0x00004268
 * name:     create_worker_thread_with_fixed_stack
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 create_worker_thread_with_fixed_stack(void)

{
  undefined4 uVar1;
  
  uVar1 = DAT_000042a0;
  z_impl_k_thread_create(DAT_000042a0,DAT_000042a8,0x200,DAT_000042a4,0,0,0,0,0);
  return_minus88(uVar1,DAT_000042ac);
  return 0;
}

/* ============================================================================
 * address:  0x000042b0
 * name:     poll_and_dispatch_from_dual_message_queues
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void poll_and_dispatch_from_dual_message_queues(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int iVar3;
  undefined1 auStack_78 [12];
  undefined4 local_6c;
  undefined4 local_68;
  undefined4 local_58;
  undefined4 local_54;
  undefined1 auStack_50 [68];
  
  fill_bytes_with_value(auStack_78,0,0x24);
  uVar2 = DAT_00004320;
  uVar1 = DAT_0000431c;
  local_6c._0_2_ = CONCAT11(8,(undefined1)local_6c);
  local_68 = DAT_0000431c;
  local_58._0_2_ = CONCAT11(8,(undefined1)local_58);
  local_54 = DAT_00004320;
  do {
    z_impl_k_poll(auStack_78,2,0xffffffff,0xffffffff);
    while ((iVar3 = z_impl_k_msgq_get(uVar1,auStack_50,0,0), iVar3 == 0 ||
           (iVar3 = z_impl_k_msgq_get(uVar2,auStack_50,0,0), iVar3 == 0))) {
      handle_mode_transition_with_semaphore_guard(auStack_50,0x40,0);
    }
    local_6c = local_6c & 0xffe03fff;
    local_58 = local_58 & 0xffe03fff;
  } while( true );
}

/* ============================================================================
 * address:  0x00004b10
 * name:     format_key_and_write_72_byte_record_slice
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void format_key_and_write_72_byte_record_slice(undefined4 param_1)

{
  undefined1 auStack_28 [32];
  
  format_into_sized_buffer_and_terminate_current_pointer(auStack_28,0x20,DAT_00004b3c,param_1);
  storage_kv_write_dispatch(auStack_28,DAT_00004b40 + (short)param_1 * 0xfb + 0x20,0x48);
  return;
}

/* ============================================================================
 * address:  0x00004b44
 * name:     write_two_72_byte_record_fields
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_two_72_byte_record_fields(int param_1)

{
  undefined1 *puVar1;
  int iVar2;
  undefined1 *puVar3;
  undefined1 auStack_c0 [32];
  undefined1 auStack_a0 [72];
  undefined1 auStack_58 [72];
  
  format_into_sized_buffer_and_terminate_current_pointer(auStack_c0,0x20,DAT_00004b94,param_1);
  iVar2 = 0;
  puVar3 = (undefined1 *)(param_1 * 0xfb + 0x67 + DAT_00004b98);
  puVar1 = auStack_a0;
  do {
    puVar3 = puVar3 + 1;
    iVar2 = iVar2 + 1;
    *puVar1 = *puVar3;
    puVar1 = puVar1 + 1;
  } while (iVar2 != 0x48);
  copy_bytes(auStack_58,DAT_00004b98 + param_1 * 0xfb + 0xb0);
  storage_kv_write_dispatch(auStack_c0,auStack_a0,0x90);
  return;
}

/* ============================================================================
 * address:  0x00004b9c
 * name:     write_record_variable_length_field
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_record_variable_length_field(int param_1)

{
  int iVar1;
  int iVar2;
  undefined1 auStack_28 [32];
  
  format_into_sized_buffer_and_terminate_current_pointer(auStack_28,0x20,DAT_00004bd0,param_1);
  iVar2 = param_1 * 0xfb + DAT_00004bd4;
  iVar1 = string_length(iVar2);
  storage_kv_write_dispatch(auStack_28,iVar2,iVar1 + 1);
  return;
}

/* ============================================================================
 * address:  0x00004bd8
 * name:     compare_name_and_set_flag_if_callback_succeeds
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint compare_name_and_set_flag_if_callback_succeeds(undefined4 param_1,int param_2,code *param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  undefined1 *extraout_r3;
  undefined1 *puVar4;
  
  iVar1 = compare_strings(param_1,DAT_00004c10);
  if (iVar1 == 0) {
    if (param_2 == 1) {
      uVar2 = (*param_3)(param_4,DAT_00004c14,1);
      puVar4 = extraout_r3;
      if (-1 < (int)uVar2) {
        puVar4 = DAT_00004c18;
      }
      uVar3 = uVar2 & (int)uVar2 >> 0x1f;
      if (-1 < (int)uVar2) {
        *puVar4 = 1;
      }
    }
    else {
      uVar3 = 0xffffffea;
    }
  }
  else {
    uVar3 = 0xfffffffe;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00004d9c
 * name:     handle_settings_set_for_device_config_subtree
 * size:     446 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint handle_settings_set_for_device_config_subtree(undefined4 param_1,uint param_2,code *param_3,undefined4 param_4)

{
  byte *pbVar1;
  byte bVar2;
  int iVar3;
  uint uVar4;
  int iVar5;
  char *pcVar6;
  int iVar7;
  byte local_c9;
  undefined1 auStack_c8 [32];
  char local_a8 [72];
  undefined1 auStack_60 [72];
  
  iVar3 = compare_strings(param_1,DAT_00004f5c);
  if (iVar3 == 0) {
    if (param_2 == 0x3ec) {
      uVar4 = (*param_3)(param_4,DAT_00004f64,0x3ec);
      if ((int)uVar4 < 0) {
        return uVar4;
      }
    }
    else {
      if (param_2 != 0x3e0) {
        tailcall_storage_kv_write_dispatch_with_r1_r2_zero(DAT_00004f60);
        return 0xffffffea;
      }
      uVar4 = (*param_3)(param_4,DAT_00004f6c,0x3e0);
      if ((int)uVar4 < 0) {
        return uVar4;
      }
      iVar3 = 0;
      iVar5 = DAT_00004f64;
      iVar7 = DAT_00004f6c;
      do {
        iVar5 = copy_bytes(iVar5,iVar7,0xf8);
        iVar3 = iVar3 + 1;
        *(undefined1 *)(iVar5 + 0xf8) = 0;
        *(undefined1 *)(iVar5 + 0xf9) = 0x48;
        *(undefined1 *)(iVar5 + 0xfa) = 0x48;
        iVar5 = iVar5 + 0xfb;
        iVar7 = iVar7 + 0xf8;
      } while (iVar3 != 4);
    }
    *DAT_00004f68 = 1;
    return 0;
  }
  iVar3 = compare_strings(param_1,DAT_00004f70);
  pbVar1 = DAT_00004f88;
  if (iVar3 == 0) {
    if (param_2 != 1) {
      return 0xffffffea;
    }
    uVar4 = (*param_3)(param_4,DAT_00004f88,1);
    if ((-1 < (int)uVar4) && (3 < *pbVar1)) {
      *pbVar1 = 0;
    }
    return uVar4 & (int)uVar4 >> 0x1f;
  }
  iVar3 = scan_formatted_input_with_context(param_1,DAT_00004f74,&local_c9,auStack_c8);
  bVar2 = local_c9;
  if (iVar3 != 2) {
    return 0xfffffffe;
  }
  uVar4 = (uint)local_c9;
  if (3 < uVar4) {
    return 0xffffffea;
  }
  iVar3 = compare_strings(auStack_c8,DAT_00004f78);
  if (iVar3 == 0) {
    if (0x1f < param_2) {
      param_2 = 0x20;
    }
    iVar3 = DAT_00004f64 + uVar4 * 0xfb;
  }
  else {
    iVar3 = compare_strings(auStack_c8,DAT_00004f7c);
    if (iVar3 != 0) {
      iVar3 = compare_strings(auStack_c8,DAT_00004f80);
      if (iVar3 == 0) {
        if (param_2 != 0x90) {
          return 0xffffffea;
        }
        uVar4 = (*param_3)(param_4,local_a8,0x90);
        iVar3 = DAT_00004f64;
        if (-1 < (int)uVar4) {
          iVar5 = (uint)local_c9 * 0xfb + 0x67 + DAT_00004f64;
          iVar7 = 0;
          pcVar6 = local_a8;
          do {
            iVar7 = iVar7 + 1;
            iVar5 = iVar5 + 1;
            *(bool *)iVar5 = *pcVar6 != '\0';
            pcVar6 = pcVar6 + 1;
          } while (iVar7 != 0x48);
          copy_bytes(iVar3 + (uint)local_c9 * 0xfb + 0xb0,auStack_60,0x48);
        }
      }
      else {
        iVar3 = compare_strings(auStack_c8,DAT_00004f84);
        if (iVar3 != 0) {
          return 0xfffffffe;
        }
        if (param_2 != 3) {
          return 0xffffffea;
        }
        uVar4 = (*param_3)(param_4,local_a8,3);
        if (-1 < (int)uVar4) {
          iVar3 = (uint)local_c9 * 0xfb + DAT_00004f64;
          *(bool *)(iVar3 + 0xf8) = local_a8[0] != '\0';
          *(char *)(iVar3 + 0xf9) = local_a8[1];
          *(char *)(iVar3 + 0xfa) = local_a8[2];
        }
      }
      goto LAB_00004e92;
    }
    if (param_2 != 0x48) {
      return 0xffffffea;
    }
    iVar3 = DAT_00004f64 + (short)(ushort)bVar2 * 0xfb + 0x20;
  }
  uVar4 = (*param_3)(param_4,iVar3,param_2);
LAB_00004e92:
  return uVar4 & (int)uVar4 >> 0x1f;
}

/* ============================================================================
 * address:  0x00004f8c
 * name:     write_record_metadata_bytes
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_record_metadata_bytes(int param_1)

{
  int iVar1;
  undefined1 local_2c;
  undefined1 local_2b;
  undefined1 local_2a;
  undefined1 auStack_28 [32];
  
  format_into_sized_buffer_and_terminate_current_pointer(auStack_28,0x20,DAT_00004fcc,param_1);
  iVar1 = param_1 * 0xfb + DAT_00004fd0;
  local_2c = *(undefined1 *)(iVar1 + 0xf8);
  local_2b = *(undefined1 *)(iVar1 + 0xf9);
  local_2a = *(undefined1 *)(iVar1 + 0xfa);
  storage_kv_write_dispatch(auStack_28,&local_2c,3);
  return;
}

/* ============================================================================
 * address:  0x0000500c
 * name:     wait_for_pending_slot_transition_or_log_timeout
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 wait_for_pending_slot_transition_or_log_timeout(void)

{
  int iVar1;
  undefined4 in_r3;
  undefined8 uVar2;
  longlong lVar3;
  longlong lVar4;
  
  uVar2 = thunk_sys_clock_tick_get();
  lVar3 = __aeabi_uldivmod((int)uVar2,(int)((ulonglong)uVar2 >> 0x20),10,0,in_r3);
  while( true ) {
    iVar1 = is_pending_slot_transition_armed();
    if (iVar1 == 0) {
      return 1;
    }
    uVar2 = thunk_sys_clock_tick_get();
    lVar4 = __aeabi_uldivmod((int)uVar2,(int)((ulonglong)uVar2 >> 0x20),10,0);
    if ((int)(uint)((uint)(lVar4 - lVar3) < 0x65) <= (int)((ulonglong)(lVar4 - lVar3) >> 0x20))
    break;
    z_impl_k_sleep(10,0);
  }
  write_c_string_and_lf_via_callback(DAT_00005058);
  return 0;
}

/* ============================================================================
 * address:  0x0000505c
 * name:     mount_fs_if_needed_then_get_statvfs
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint mount_fs_if_needed_then_get_statvfs(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  char *pcVar1;
  uint uVar2;
  undefined4 uStack_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
  pcVar1 = DAT_00005084;
  uStack_18 = param_1;
  uStack_14 = param_2;
  uStack_10 = param_3;
  uStack_c = param_4;
  if (*DAT_00005084 == '\0') {
    uVar2 = fs_mount(DAT_00005088);
    if ((int)uVar2 < 0) {
      return uVar2;
    }
    *pcVar1 = '\x01';
  }
  uVar2 = fs_statvfs(*(undefined4 *)(DAT_00005088 + 0xc),&uStack_18);
  return uVar2 & (int)uVar2 >> 0x1f;
}

/* ============================================================================
 * address:  0x0000508c
 * name:     dispatch_record_storage_operation
 * size:     152 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_record_storage_operation(int param_1)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  undefined4 uVar4;
  undefined1 *puVar5;
  
  iVar2 = is_pending_slot_transition_armed();
  if (iVar2 != 0) {
    process_pending_slot_transition_and_sleep();
    iVar3 = wait_for_pending_slot_transition_or_log_timeout();
    if (iVar3 == 0) {
      write_c_string_and_lf_via_callback(DAT_0000512c);
      return;
    }
  }
  if (param_1 == 0) {
    write_complete_record_with_variable_length_field(0);
    write_complete_record_with_variable_length_field(1);
    write_complete_record_with_variable_length_field(2);
    uVar1 = 3;
LAB_000050c2:
    write_complete_record_with_variable_length_field(uVar1);
    goto switchD_000050ce_default;
  }
  switch(param_1) {
  case 1:
    write_record_variable_length_field(*DAT_00005130);
    break;
  case 2:
    format_key_and_write_72_byte_record_slice(*DAT_00005130);
    break;
  case 3:
    write_two_72_byte_record_fields(*DAT_00005130);
    break;
  case 4:
    write_record_metadata_bytes(*DAT_00005130);
    break;
  case 5:
    uVar1 = *DAT_00005130;
    goto LAB_000050c2;
  case 6:
    uVar4 = DAT_00005134;
    puVar5 = DAT_00005130;
    goto LAB_00005116;
  case 7:
    uVar4 = DAT_0000513c;
    puVar5 = DAT_00005138;
LAB_00005116:
    storage_kv_write_dispatch(uVar4,puVar5,1);
    break;
  case 8:
    settings_save_subtree();
  }
switchD_000050ce_default:
  if (iVar2 == 0) {
    return;
  }
  clear_second_pending_flag_and_release_paired_slots();
  return;
}

/* ============================================================================
 * address:  0x000051d4
 * name:     load_record_fields_into_runtime_state
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void load_record_fields_into_runtime_state(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined1 *puVar3;
  int iVar4;
  
  iVar4 = DAT_00005238;
  if (param_1 < 4) {
    iVar2 = 0;
    iVar1 = DAT_0000523c;
    puVar3 = (undefined1 *)((short)param_1 * 0xfb + 0x1f + DAT_00005238);
    do {
      iVar2 = iVar2 + 1;
      *(undefined1 *)(iVar1 + 0xe) = puVar3[1];
      *(undefined1 *)(iVar1 + 0xf) = puVar3[0x49];
      iVar1 = iVar1 + 0x10;
      puVar3 = puVar3 + 1;
    } while (iVar2 != 0x48);
    iVar4 = param_1 * 0xfb + iVar4;
    copy_bytes(DAT_00005240,iVar4 + 0xb0,0x48,0xfb,param_4);
    *DAT_00005244 = *(undefined1 *)(iVar4 + 0xf8);
    *DAT_00005248 = *(undefined1 *)(iVar4 + 0xf9);
    *DAT_0000524c = *(undefined1 *)(iVar4 + 0xfa);
    populate_two_indexed_u16_outputs_for_72_records();
    initialize_72_records_from_stride_41_u16_table();
    *DAT_00005250 = (char)param_1;
  }
  return;
}

/* ============================================================================
 * address:  0x00005254
 * name:     initialize_settings_and_restore_record_state
 * size:     240 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_settings_and_restore_record_state(void)

{
  char *pcVar1;
  char *pcVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  
  iVar3 = mount_fs_if_needed_then_get_statvfs();
  if (((iVar3 < 0) || (*DAT_00005344 == '\0')) ||
     (iVar4 = settings_subsys_init(), pcVar2 = DAT_0000535c, iVar6 = DAT_00005350, iVar3 = DAT_0000534c,
     pcVar1 = DAT_00005348, iVar4 != 0)) {
    uVar5 = 0xffffffff;
  }
  else {
    *DAT_0000535c = '\0';
    *pcVar1 = '\0';
    iVar4 = 0;
    do {
      copy_string_and_zero_fill_remaining(iVar3,iVar6,0x1f);
      *(undefined1 *)(iVar3 + 0x1f) = 0;
      copy_bytes(iVar3 + 0x20,iVar6 + 0x20,0x48);
      copy_bytes(iVar3 + 0x68,iVar6 + 0x68,0x48);
      copy_bytes(iVar3 + 0xb0,iVar6 + 0xb0,0x48);
      iVar4 = iVar4 + 1;
      *(undefined1 *)(iVar3 + 0xf8) = *(undefined1 *)(iVar6 + 0xf8);
      *(undefined1 *)(iVar3 + 0xf9) = *(undefined1 *)(iVar6 + 0xf9);
      *(undefined1 *)(iVar3 + 0xfa) = *(undefined1 *)(iVar6 + 0xfa);
      iVar6 = iVar6 + 0xfb;
      iVar3 = iVar3 + 0xfb;
    } while (iVar4 != 4);
    uVar5 = settings_load();
    if (*pcVar1 != '\0') {
      iVar3 = is_pending_slot_transition_armed();
      if (iVar3 != 0) {
        process_pending_slot_transition_and_sleep();
        wait_for_pending_slot_transition_or_log_timeout();
      }
      write_complete_record_with_variable_length_field(0);
      write_complete_record_with_variable_length_field(1);
      write_complete_record_with_variable_length_field(2);
      write_complete_record_with_variable_length_field(3);
      tailcall_storage_kv_write_dispatch_with_r1_r2_zero(DAT_00005354);
      if (iVar3 != 0) {
        clear_second_pending_flag_and_release_paired_slots();
      }
      *pcVar1 = '\0';
    }
    if (*pcVar2 == '\0') {
      dispatch_record_storage_operation(7);
    }
    load_record_fields_into_runtime_state(*DAT_00005358);
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x00005360
 * name:     read_u8_at_0x200094fb
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x200094fb(void)

{
  return *DAT_00005368;
}

/* ============================================================================
 * address:  0x000055a8
 * name:     read_u8_at_0x20001213
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x20001213(void)

{
  return *DAT_000055b0;
}

/* ============================================================================
 * address:  0x000055b4
 * name:     clamp_3_to_100_store_byte_and_call_helper_7
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 clamp_3_to_100_store_byte_and_call_helper_7(uint param_1)

{
  if (param_1 < 3) {
    param_1 = 3;
  }
  if (99 < param_1) {
    param_1 = 100;
  }
  *DAT_000055d0 = (char)param_1;
  dispatch_record_storage_operation(7);
  return 0;
}

/* ============================================================================
 * address:  0x00005674
 * name:     attach_clock_then_configure_peripheral_descriptor
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void attach_clock_then_configure_peripheral_descriptor(undefined1 param_1)

{
  undefined4 uVar1;
  undefined1 auStack_24 [8];
  undefined4 local_1c;
  undefined1 local_18;
  undefined1 local_17;
  undefined2 local_16;
  undefined1 local_14;
  
  uVar1 = DAT_000056b8;
  CLOCK_AttachClk(0x104);
  zero_first_8_bytes_at_param(auStack_24);
  enable_clock_reset_peripheral_and_configure_descriptor_by_region(uVar1,auStack_24);
  local_18 = 1;
  local_1c = 0x96;
  local_16 = 3;
  local_14 = 0;
  local_17 = param_1;
  pack_channel_config_bits_and_enable_irq_if_region_valid(uVar1,3,&local_1c);
  return;
}

/* ============================================================================
 * address:  0x000056bc
 * name:     set_then_clear_bit1_and_set_bit0_at_offset4
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_then_clear_bit1_and_set_bit0_at_offset4(void)

{
  int iVar1;
  
  iVar1 = DAT_000056d8;
  *(uint *)(DAT_000056d8 + 4) = *(uint *)(DAT_000056d8 + 4) | 2;
  *(uint *)(iVar1 + 4) = *(uint *)(iVar1 + 4) & 0xfffffffd;
  *(uint *)(iVar1 + 4) = *(uint *)(iVar1 + 4) | 1;
  return;
}

/* ============================================================================
 * address:  0x000056dc
 * name:     clear_bit0_in_u32_at_0x40009004
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_bit0_in_u32_at_0x40009004(void)

{
  *(uint *)(DAT_000056e8 + 4) = *(uint *)(DAT_000056e8 + 4) & 0xfffffffe;
  return;
}

/* ============================================================================
 * address:  0x000056ec
 * name:     update_and_dispatch_indexed_flags_for_three_regions
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void update_and_dispatch_indexed_flags_for_three_regions(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  
  uVar2 = DAT_00005734;
  uVar1 = DAT_00005730;
  update_indexed_flag_and_dispatch(DAT_0000573c,DAT_00005738);
  uVar3 = DAT_00005740;
  update_indexed_flag_and_dispatch(uVar1,0x20000);
  update_indexed_flag_and_dispatch(uVar2,0x20000);
  update_indexed_flag_and_dispatch(uVar3,0x10000);
  dispatch_by_indexed_flag(uVar1);
  dispatch_by_indexed_flag(uVar2);
  dispatch_by_indexed_flag(uVar3);
  return;
}

/* ============================================================================
 * address:  0x00005744
 * name:     invoke_callback_and_test_bit18_mismatch
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool invoke_callback_and_test_bit18_mismatch(undefined4 param_1,uint param_2,undefined4 param_3)

{
  uint uVar1;
  code *pcVar2;
  uint *puVar3;
  uint local_c;
  
  puVar3 = *(uint **)(DAT_00005768 + 0x10);
  pcVar2 = *(code **)(*(int *)(DAT_00005768 + 8) + 4);
  local_c = param_2;
  uVar1 = (*pcVar2)(DAT_00005768,&local_c,param_3,pcVar2,param_1);
  if (uVar1 == 0) {
    uVar1 = ((local_c ^ *puVar3) & 0x7ffff) >> 0x12;
  }
  return uVar1 != 0;
}

/* ============================================================================
 * address:  0x00005ef4
 * name:     resolve_index_then_configure_and_enqueue_context
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int resolve_index_then_configure_and_enqueue_context(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  
  iVar1 = match_name_against_primary_or_alias_return_status();
  if (-1 < iVar1) {
    iVar2 = configure_indexed_context_slot(iVar1,*DAT_00005f2c,DAT_00005f2c[1],
                                            DAT_00005f2c[2],DAT_00005f2c[3],
                                            DAT_00005f2c[4]);
    if (iVar2 == 0) {
      enqueue_valid_node_in_indexed_queue(iVar1,DAT_00005f30);
      iVar1 = 0;
    }
    else {
      iVar1 = -1;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00005f70
 * name:     configure_sctimer_pwm_edge_event_and_outputs
 * size:     292 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_sctimer_pwm_edge_event_and_outputs(int param_1,uint param_2,uint *param_3,int param_4,char param_5,char param_6)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint *puVar4;
  
  iVar1 = DAT_00006094;
  puVar4 = param_3;
  uVar2 = read_u32_at_0x200079ec(DAT_00006094);
  param_1 = param_1 * 8;
  *(uint *)(param_1 + 0x40085300) = 1 << (uVar2 & 0xff) & 0xffffU | *(uint *)(param_1 + 0x40085300);
  uVar2 = read_u32_at_0x200079ec(iVar1);
  *(uint *)(param_1 + 0x40085308) = 1 << (uVar2 & 0xff) & 0xffffU | *(uint *)(param_1 + 0x40085308);
  iVar3 = SCTIMER_CreateAndScheduleEvent(iVar1,0x2400,0,2,0,param_3,puVar4);
  if (iVar3 == 0) {
    *(uint *)(*param_3 * 8 + 0x40085304) =
         (param_2 & 0x1f) << 0xf | *(uint *)(*param_3 * 8 + 0x40085304) & 0xfff03fff | 0x4000;
    if (param_4 == 0) {
      *(uint *)(iVar1 + 0x504) = 1 << (*param_3 & 0xff) | *(uint *)(iVar1 + 0x504);
    }
    else {
      *(uint *)(iVar1 + 0x500) = 1 << (*param_3 & 0xff) | *(uint *)(iVar1 + 0x500);
    }
    uVar2 = 1 << (*param_3 & 0xff);
    if (param_5 == '\0') {
      *(uint *)(DAT_00006094 + 0x534) = uVar2 | *(uint *)(DAT_00006094 + 0x534);
    }
    else {
      *(uint *)(DAT_00006094 + 0x530) = uVar2 | *(uint *)(DAT_00006094 + 0x530);
    }
    iVar1 = DAT_00006094;
    uVar2 = 1 << (*param_3 & 0xff);
    if (param_6 == '\0') {
      *(uint *)(DAT_00006094 + 0x514) = uVar2 | *(uint *)(DAT_00006094 + 0x514);
    }
    else {
      *(uint *)(DAT_00006094 + 0x510) = uVar2 | *(uint *)(DAT_00006094 + 0x510);
    }
    *(uint *)(iVar1 + 8) = 1 << (*param_3 & 0xff) & 0xffffU | *(uint *)(iVar1 + 8);
    *(uint *)(iVar1 + 0x14) = 1 << (*param_3 & 0xff) & 0xffffU | *(uint *)(iVar1 + 0x14);
    *(uint *)(iVar1 + 0x5c) = 1 << (*param_3 & 0xff) | *(uint *)(iVar1 + 0x5c);
  }
  return;
}

