extern unsigned char * find_transfer_slot_by_endpoint_nonzero_status(unsigned int);
extern int settings_load_source_callbacks_then_commit(unsigned int);
extern unsigned char read_u8_at_0x20009bff_plus_index_or_0xff(unsigned int);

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
 * (bucket 0x00016000-0x00017fff). */

/* ============================================================================
 * address:  0x00016004
 * name:     gpio_pin_set
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void gpio_pin_set(int param_1,uint param_2,uint param_3)

{
  code *UNRECOVERED_JUMPTABLE;
  
  if ((1 << (param_2 & 0xff) & **(uint **)(param_1 + 0x10)) != 0) {
    param_3 = param_3 ^ 1;
  }
  if (param_3 == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(param_1 + 8) + 0x10);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(param_1 + 8) + 0xc);
  }
                    /* WARNING: Could not recover jumptable at 0x0001601c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}

/* ============================================================================
 * address:  0x00016024
 * name:     set_or_clear_indexed_bit_and_tailcall_handler
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

unsigned int set_or_clear_indexed_bit_and_tailcall_handler(int *param_1)

{
  byte bVar1;
  ushort uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  undefined4 *puVar6;
  
  bVar1 = *(byte *)(param_1 + 1);
  uVar2 = *(ushort *)((int)param_1 + 6);
  iVar3 = *param_1;
  uVar4 = **(uint **)(iVar3 + 0x10);
  uVar5 = (bVar1 < 32) ? (1U << bVar1) : 0U;
  puVar6 = *(undefined4 **)(iVar3 + 8);
  if ((uVar2 & 1) == 0) {
    uVar4 = uVar4 & ~uVar5;
  }
  else {
    uVar4 = uVar4 | uVar5;
  }
  **(uint **)(iVar3 + 0x10) = uVar4;
                    /* WARNING: Could not recover jumptable at 0x0001604e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  return ((unsigned int (*)(unsigned int,unsigned int,unsigned int))*puVar6)
      ((unsigned int)iVar3,(unsigned int)bVar1,(unsigned int)uVar2 | 0x20000);
}

/* ============================================================================
 * address:  0x00016050
 * name:     tailcall_0x6c3c_with_first_arg_1
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_0x6c3c_with_first_arg_1(undefined4 param_1,undefined1 param_2)

{
  build_and_emit_escaped_crc16_framed_packet(1,param_1,param_2);
  return;
}

/* ============================================================================
 * address:  0x0001605a
 * name:     normalize_byte_and_tailcall_0x6c3c_if_length_one
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void normalize_byte_and_tailcall_0x6c3c_if_length_one(char *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  if (param_2 == 1) {
    write_u8_to_0x20001216(*param_1 != '\0');
    build_and_emit_escaped_crc16_framed_packet(1,param_1,1,param_4);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00016080
 * name:     apply_boolean_value_and_forward_opcode_06
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void apply_boolean_value_and_forward_opcode_06(char *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  if (param_2 == 1) {
    set_gpio_pin_13_and_cache_state(*param_1 != '\0');
    build_and_emit_escaped_crc16_framed_packet(6,param_1,1,param_4);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x000160a6
 * name:     tailcall_0x6c3c_with_opcode_0x10_one_byte
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_0x6c3c_with_opcode_0x10_one_byte(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined1 local_c;
  undefined3 uStack_b;
  undefined4 uStack_8;
  
  _local_c = CONCAT31((int3)((uint)param_2 >> 8),(char)param_1);
  uStack_8 = param_3;
  build_and_emit_escaped_crc16_framed_packet(0x10,&local_c,1,param_4,param_1);
  return;
}

/* ============================================================================
 * address:  0x000160bc
 * name:     notify_highest_eligible_slot_if_record_tag_matches
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 notify_highest_eligible_slot_if_record_tag_matches(int *param_1)

{
  int *iVar1;
  
  iVar1 = select_r0_plus_8_if_first_word_is_0x21934_else_zero(param_1);
  if (iVar1 != 0) {
    find_highest_eligible_slot();
    tailcall_0x6c3c_with_opcode_0x10_one_byte();
  }
  return 0;
}

/* ============================================================================
 * address:  0x000160d0
 * name:     read_byte_0x20001217_and_dispatch_code_0x1b_with_packed_args
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_byte_0x20001217_and_dispatch_code_0x1b_with_packed_args(undefined4 param_1,undefined4 param_2)

{
  undefined1 uVar1;
  undefined4 extraout_r3;
  
  uVar1 = read_u8_at_0x20001217();
  build_and_emit_escaped_crc16_framed_packet(0x1b,&stack0xfffffff7,1,extraout_r3,param_1,CONCAT13(uVar1,(int3)param_2));
  return;
}

/* ============================================================================
 * address:  0x000160ec
 * name:     validate_crc16_and_dispatch_command_byte
 * size:     162 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 validate_crc16_and_dispatch_command_byte(byte *param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  uint uVar4;
  undefined4 uVar5;
  byte *pbVar6;
  byte *pbVar7;
  int iVar8;
  
  if (param_2 < 3) {
    uVar5 = 0xffffffff;
  }
  else if (param_2 < 0x40) {
    pbVar6 = param_1 + param_2;
    bVar1 = pbVar6[-2];
    bVar2 = pbVar6[-1];
    iVar8 = param_2 - 3;
    pbVar7 = param_1 + 1;
    bVar3 = *param_1;
    uVar4 = fold_u16_state_over_buffer(param_1,param_2 - 2,0);
    if ((uVar4 == CONCAT11(bVar1,bVar2)) && (bVar3 < 0x1d)) {
      if (bVar3 < 8) {
        switch(bVar3) {
        case 0:
          tailcall_0x6c3c_with_first_arg_1(pbVar7,iVar8);
          break;
        case 1:
          normalize_byte_and_tailcall_0x6c3c_if_length_one(pbVar7,iVar8);
          break;
        case 6:
          apply_boolean_value_and_forward_opcode_06(pbVar7,iVar8);
          break;
        case 7:
          store_two_return_words_from_0x1629e();
        }
      }
      else if (bVar3 == 0x1b) {
        read_byte_0x20001217_and_dispatch_code_0x1b_with_packed_args(pbVar7,iVar8);
      }
      else if (bVar3 == 0x1c) {
        store_first_u16_when_length_is_3n_plus_1(pbVar7,iVar8);
      }
      else if (bVar3 == 0x1a) {
        build_and_emit_68_action_codes_for_selector(pbVar7,iVar8);
      }
      uVar5 = 0;
    }
    else {
      uVar5 = 0xfffffffd;
    }
  }
  else {
    uVar5 = 0xfffffffe;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x00016196
 * name:     update_crc16_state_with_byte
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint update_crc16_state_with_byte(uint param_1,uint param_2)

{
  param_2 = param_2 ^ ((param_1 & 0xff) << 8 | param_1 >> 8 & 0xff);
  param_2 = (param_2 & 0xff) >> 4 ^ param_2;
  param_2 = param_2 ^ param_2 << 0xc;
  return (param_2 & 0xff) << 5 ^ param_2 & 0xffff;
}

/* ============================================================================
 * address:  0x000161b2
 * name:     fold_u16_state_over_buffer
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint fold_u16_state_over_buffer(undefined1 *param_1,uint param_2,ushort *param_3)

{
  uint uVar1;
  undefined1 *puVar2;
  
  if (param_3 == (ushort *)0x0) {
    uVar1 = 0xffff;
  }
  else {
    uVar1 = (uint)*param_3;
  }
  puVar2 = param_1 + param_2;
  while (param_1 != puVar2) {
    uVar1 = update_crc16_state_with_byte(uVar1,*param_1);
    param_1 = param_1 + 1;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000161d4
 * name:     gpio_pin_set_dt
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void gpio_pin_set_dt(int *param_1,uint param_2)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  iVar1 = *param_1;
  if ((1 << (sbyte)param_1[1] & **(uint **)(iVar1 + 0x10)) != 0) {
    param_2 = param_2 ^ 1;
  }
  if (param_2 == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0x10);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0xc);
  }
                    /* WARNING: Could not recover jumptable at 0x000161f4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)();
  return;
}

/* ============================================================================
 * address:  0x000161fc
 * name:     set_or_clear_bit_then_invoke_callback_with_config
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 set_or_clear_bit_then_invoke_callback_with_config(int *param_1,ushort param_2)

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
                    /* WARNING: Could not recover jumptable at 0x00016224. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  return ((undefined4 (*)(undefined4,undefined4,undefined4))*puVar3)
         (*param_1,*(byte *)(param_1 + 1),
          *(ushort *)((int)param_1 + 6) | param_2);
}

/* ============================================================================
 * address:  0x00016242
 * name:     run_gpio_ramp_sequence_and_clamp_result
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void run_gpio_ramp_sequence_and_clamp_result(void)

{
  uint uVar1;
  undefined1 uVar2;
  
  initialize_gpio_pins_and_configure_devices();
  set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(0);
  set_gpio_dt_spec_0x20508_and_cache_state(1);
  z_impl_k_sleep(0x1004,0);
  uVar1 = sequence_gpio_13_23_ramp_and_start_timer_if_storage_valid_return_ramp_value();
  if ((int)uVar1 < 0) {
    uVar1 = 0;
  }
  else if (0x3b < (int)uVar1) {
    uVar1 = 0x3c;
    goto LAB_0001626c;
  }
  uVar1 = uVar1 & 0xff;
LAB_0001626c:
  clamp_3_to_100_store_byte_and_invoke_callback(uVar1);
  uVar2 = read_u8_at_0x20001217();
  set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(uVar2 != 0);
  return;
}

/* ============================================================================
 * address:  0x0001628a
 * name:     invoke_nested_0x20_callback_if_nonnull
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invoke_nested_0x20_callback_if_nonnull(int param_1)

{
  code *UNRECOVERED_JUMPTABLE;
  
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(param_1 + 8) + 0x20);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00016290. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*UNRECOVERED_JUMPTABLE)();
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00016294
 * name:     tailcall_if_table_slot_2c_present
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_if_table_slot_2c_present(int param_1)

{
  code *UNRECOVERED_JUMPTABLE;
  
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(param_1 + 8) + 0x2c);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001629a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    (*UNRECOVERED_JUMPTABLE)();
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0001629e
 * name:     get_sys_clock_ticks_divided_by_10
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 get_sys_clock_ticks_divided_by_10(void)

{
  undefined8 uVar1;
  
  uVar1 = thunk_sys_clock_tick_get();
  return __aeabi_uldivmod((int)uVar1,(int)((ulonglong)uVar1 >> 0x20),10,0);
}

/* ============================================================================
 * address:  0x000162ae
 * name:     dispatch_code_4_minus_param_with_packed_args
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_code_4_minus_param_with_packed_args(undefined4 param_1,int3 param_2,undefined4 param_3,undefined4 param_4)

{
  build_and_emit_escaped_crc16_framed_packet(4U - param_2 & 0xff,&stack0xfffffff7,1,param_4,param_1,
               CONCAT13((char)param_1,param_2));
  return;
}

/* ============================================================================
 * address:  0x000162ca
 * name:     tailcall_0x6c3c_with_args_8_0_0
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_0x6c3c_with_args_8_0_0(void)

{
  build_and_emit_escaped_crc16_framed_packet(8,0,0);
  return;
}

/* ============================================================================
 * address:  0x000162d4
 * name:     call_0x6c3c_with_first_arg_9_and_r0_as_4_byte_payload_return_r0
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint call_0x6c3c_with_first_arg_9_and_r0_as_4_byte_payload_return_r0(undefined4 param_1)

{
  return build_and_emit_escaped_crc16_framed_packet(9,(undefined1 *)&param_1,4);
}

/* ============================================================================
 * address:  0x00016392
 * name:     append_escaped_byte
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void append_escaped_byte(int param_1,int param_2,int *param_3)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = *param_3;
  iVar3 = iVar2 + 1;
  if (param_1 == 0xc0) {
    *param_3 = iVar3;
    *(undefined1 *)(param_2 + iVar2) = 0xdb;
    iVar2 = *param_3;
    *param_3 = iVar2 + 1;
    uVar1 = 0xdc;
  }
  else {
    if (param_1 != 0xdb) {
      *param_3 = iVar3;
      *(char *)(param_2 + iVar2) = (char)param_1;
      return;
    }
    *param_3 = iVar3;
    *(undefined1 *)(param_2 + iVar2) = 0xdb;
    iVar2 = *param_3;
    *param_3 = iVar2 + 1;
    uVar1 = 0xdd;
  }
  *(undefined1 *)(param_2 + iVar2) = uVar1;
  return;
}

/* ============================================================================
 * address:  0x000163c8
 * name:     initialize_delimited_buffer
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_delimited_buffer(undefined1 *param_1,undefined4 *param_2)

{
  *param_2 = 1;
  *param_1 = 0xc0;
  return 0;
}

/* ============================================================================
 * address:  0x000163d4
 * name:     append_escaped_byte_and_return_zero
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 append_escaped_byte_and_return_zero(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  append_escaped_byte(param_3,param_1,param_2,param_3,param_4);
  return 0;
}

/* ============================================================================
 * address:  0x000163e6
 * name:     append_escaped_byte_sequence
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 append_escaped_byte_sequence(undefined4 param_1,undefined4 param_2,undefined1 *param_3,int param_4)

{
  undefined1 *puVar1;
  
  puVar1 = param_3 + param_4;
  for (; param_3 != puVar1; param_3 = param_3 + 1) {
    append_escaped_byte(*param_3,param_1,param_2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00016406
 * name:     append_frame_delimiter
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 append_frame_delimiter(int param_1,int *param_2)

{
  int iVar1;
  
  iVar1 = *param_2;
  *param_2 = iVar1 + 1;
  *(undefined1 *)(param_1 + iVar1) = 0xc0;
  return 0;
}

/* ============================================================================
 * address:  0x00016414
 * name:     consume_c0_db_encoded_byte
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int consume_c0_db_encoded_byte(int *param_1,int param_2)

{
  char cVar1;
  int iVar2;
  undefined1 uVar3;
  uint uVar4;
  
  cVar1 = (char)param_1[3];
  if (cVar1 == '\x01') {
    if (param_2 == 0xdb) {
      uVar3 = 2;
LAB_0001642a:
      *(undefined1 *)(param_1 + 3) = uVar3;
      return 0;
    }
    iVar2 = param_1[1];
    if (param_2 == 0xc0) {
      param_1[1] = 0;
      return iVar2;
    }
  }
  else if (cVar1 == '\x02') {
    if (param_2 == 0xdc) {
      param_2 = 0xc0;
    }
    else {
      if (param_2 != 0xdd) {
        *(undefined1 *)(param_1 + 3) = 0;
        return -1;
      }
      param_2 = 0xdb;
    }
    *(undefined1 *)(param_1 + 3) = 1;
  }
  else if (cVar1 == '\0') {
    if (param_2 != 0xc0) {
      return 0;
    }
    uVar3 = 1;
    goto LAB_0001642a;
  }
  uVar4 = param_1[1];
  if (uVar4 < (uint)param_1[2]) {
    param_1[1] = uVar4 + 1;
    *(char *)(*param_1 + uVar4) = (char)param_2;
    return 0;
  }
  *(undefined1 *)(param_1 + 3) = 1;
  param_1[1] = 0;
  return -0xc;
}

/* ============================================================================
 * address:  0x00016480
 * name:     initialize_record_if_two_inputs_nonzero
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_record_if_two_inputs_nonzero(int *param_1,int param_2,int param_3)

{
  if ((param_1 != (int *)0x0) && (param_2 != 0)) {
    *(undefined1 *)(param_1 + 3) = 1;
    *param_1 = param_2;
    param_1[2] = param_3;
    param_1[1] = 0;
    return 0;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x00016710
 * name:     fs_file_t_init
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void fs_file_t_init(undefined4 *param_1)

{
  *param_1 = 0;
  param_1[1] = 0;
  param_1[2] = 0;
  return;
}

/* ============================================================================
 * address:  0x0001671a
 * name:     settings_backend_field_0x8_getter
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * note:     flagged in docs/KNOWN-UNKNOWNS.md ("0x1671a, settings backend
 *           +8 callback, must be resolved separately"). Not previously a
 *           Ghidra-recognized function -- it sat as orphan, already-
 *           disassembled instructions with no function boundary and no
 *           direct call xref found by the original generic analysis
 *           pass. Seeded/created this pass by direct disassembly +
 *           createFunction at 0x1671a; decompiles cleanly to a trivial
 *           one-line struct-field getter. This resolves the
 *           disassembly/decompilation gap only -- the callers/registration
 *           that would actually invoke this getter (e.g. via a settings
 *           backend vtable-like "+8" slot) remain unknown, exactly as the
 *           cited KNOWN-UNKNOWNS entry already says; see that document for
 *           the still-open half of this item.
 * ======================================================================== */

undefined4 settings_backend_field_0x8_getter(int param_1)

{
  return *(undefined4 *)(param_1 + 8);
}

/* ============================================================================
 * address:  0x00016722
 * name:     kv_record_store_open_iterate
 * size:     220 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int kv_record_store_open_iterate(int param_1,code *param_2,undefined4 param_3,int param_4)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  int local_ec;
  int local_e8;
  undefined1 auStack_e4 [12];
  undefined1 *local_d8;
  undefined4 local_d4;
  uint local_d0;
  undefined1 *local_cc;
  undefined4 uStack_c8;
  uint local_c4;
  undefined1 auStack_c0 [76];
  undefined1 auStack_74 [80];
  
  local_d4 = 0;
  local_d0 = 0;
  local_d8 = auStack_e4;
  uVar1 = fs_file_t_init(auStack_e4,param_2,1);
  iVar2 = vfs_open_by_path(uVar1,*(undefined4 *)(param_1 + 8));
  if (iVar2 == 0) {
    iVar3 = 0;
    while ((((iVar2 = settings_next_line_ctx(&local_d8), iVar2 == 0 && (local_d0 != 0)) &&
            (iVar2 = settings_line_name_read(auStack_c0,0x4a,&local_ec,&local_d8), iVar2 == 0)) &&
           (local_ec != 0))) {
      auStack_c0[local_ec] = 0;
      if (param_4 == 0) {
LAB_000167a4:
        (*param_2)(auStack_c0,&local_d8,local_ec + 1,param_3);
      }
      else if (local_ec + 1U < local_d0) {
        local_cc = local_d8;
        uStack_c8 = local_d4;
        local_c4 = local_d0;
        do {
          do {
            iVar2 = settings_next_line_ctx(&local_cc);
            if ((iVar2 != 0) || (local_c4 == 0)) goto LAB_000167a4;
            iVar2 = settings_line_name_read(auStack_74,0x4a,&local_e8,&local_cc);
          } while (iVar2 != 0);
          auStack_74[local_e8] = 0;
          iVar2 = compare_strings(auStack_c0,auStack_74);
        } while (iVar2 != 0);
      }
      iVar3 = iVar3 + 1;
    }
    iVar2 = vfs_close_handle(auStack_e4);
    *(int *)(param_1 + 0x14) = iVar3;
  }
  else if (iVar2 != -2) {
    iVar2 = -0x16;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x000167fe
 * name:     write_handler
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint write_handler(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  undefined4 uVar2;
  
  uVar2 = *param_1;
  uVar1 = fs_seek(uVar2,0,2);
  if (uVar1 == 0) {
    uVar1 = fs_write(uVar2,param_3,param_4);
    uVar1 = uVar1 & (int)uVar1 >> 0x1f;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00016822
 * name:     read_handler
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_handler(undefined4 *param_1,uint param_2,undefined4 param_3,int *param_4)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  
  uVar2 = param_1[2];
  uVar3 = *param_1;
  if (uVar2 != 0) {
    if (uVar2 <= param_2) {
      iVar1 = 0;
      goto LAB_0001685a;
    }
    if (uVar2 < *param_4 + param_2) {
      *param_4 = uVar2 - param_2;
    }
  }
  iVar1 = fs_seek(uVar3,param_2 + param_1[1],0);
  if (iVar1 != 0) {
    return iVar1;
  }
  iVar1 = fs_read(uVar3,param_3,*param_4);
  if (iVar1 < 0) {
    return iVar1;
  }
LAB_0001685a:
  *param_4 = iVar1;
  return 0;
}

/* ============================================================================
 * address:  0x00016864
 * name:     stat_and_create_missing_directory_prefixes
 * size:     102 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int stat_and_create_missing_directory_prefixes(char *param_1)

{
  int iVar1;
  char *pcVar4;
  char *pcVar5;
  char acStack_148 [32];
  char local_128 [272];

  pcVar4 = param_1 + -1;
  pcVar5 = acStack_148;
  do {
    pcVar4 = pcVar4 + 1;
    if (*pcVar4 == '\\0') {
      return 0;
    }
    if ((param_1 != pcVar4) && (*pcVar4 == '/')) {
      *pcVar5 = '\\0';
      iVar1 = fs_stat(acStack_148,local_128);
      if (iVar1 == -2) {
        BOARD_BootClockFROHF96M();
        iVar1 = fs_mkdir(acStack_148);
        boot_clock_pll150m_then_update_core_clock();
        if (iVar1 != 0) {
          return iVar1;
        }
      }
      else {
        if (iVar1 != 0) {
          return iVar1;
        }
        if (local_128[0] != '\\x01') {
          return -0x11;
        }
      }
    }
    *pcVar5 = *pcVar4;
    pcVar5 = pcVar5 + 1;
  } while( true );
}

/* ============================================================================
 * address:  0x000168ca
 * name:     write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22
              (int param_1,int param_2,uint param_3,uint *param_4)

{
  uint iVar1;

  if ((param_1 | param_2) != 0) {
    return -0x16;
  }
  iVar1 = 0;
  while (iVar1 < param_3) {
    param_4[iVar1] = iVar1;
    iVar1 = iVar1 + 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x000168e8
 * name:     return_zero_0x168e8
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_zero_0x168e8(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x000168ec
 * name:     dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x168ec
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x168ec(undefined2 *param_1,int param_2,
                 undefined4 param_3)

{
  dispatch_command_by_opcode_table_scan(param_1,param_2,param_3,*(byte *)(param_3 + 8));
  return param_1;
}

/* ============================================================================
 * address:  0x000168fa
 * name:     write_table_entry_name_as_length_prefixed_field
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_table_entry_name_as_length_prefixed_field(undefined4 param_1,undefined4 param_2,undefined4 *param_3)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar1 = get_table_entry_pointer_for_index_0_to_3(*(undefined1 *)*param_3);
  if (iVar1 == 0) {
    uVar3 = 1;
  }
  else {
    iVar2 = write_mapped_u16_field_as_varint(param_1,param_2);
    uVar3 = 0;
    if (iVar2 != 0) {
      uVar3 = string_length(iVar1);
      uVar3 = write_length_prefixed_buffer(param_1,iVar1,uVar3);
      return uVar3;
    }
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00016992
 * name:     initialize_keymap_root_callback_metadata
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint initialize_keymap_root_callback_metadata(uint *param_1)

{
  uint index;
  uint result;

  param_1[2] = 0;
  param_1[3] = 20;
  index = 0;
  do {
    result = read_u8_at_0x20009bff_plus_index_or_0xff(index);
    if (result == 0xff) {
      param_1[2] = 4 - index;
      return result;
    }
    index = index + 1;
  } while (index < 4);
  return result;
}

/* ============================================================================
 * address:  0x000169b8
 * name:     return_zero_0x169b8
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_zero_0x169b8(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x000169f0
 * name:     copy_prefix_zero_capacity_tail_return_length
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint copy_prefix_zero_capacity_tail_return_length(int param_1,undefined4 param_2,int param_3)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  
  uVar1 = string_length(param_2);
  if (param_3 != 0) {
    uVar3 = param_3 - 1;
    uVar2 = uVar3;
    if (uVar1 <= uVar3) {
      uVar2 = uVar1;
    }
    copy_bytes(param_1,param_2,uVar2);
    *(undefined1 *)(param_1 + uVar3) = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00016a1c
 * name:     thunk_find_storage_device_by_pointer_or_name
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 * thunk_find_storage_device_by_pointer_or_name(char *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  
  puVar1 = DAT_00008034;
  if ((param_1 != (char *)0x0) && (puVar3 = DAT_00008030, *param_1 != '\0')) {
    for (; puVar4 = DAT_00008030, puVar3 < puVar1; puVar3 = puVar3 + 2) {
      iVar2 = storage_device_pointer_valid(*puVar3);
      if ((iVar2 != 0) && (*(char **)*puVar3 == param_1)) {
        return (undefined4 *)*puVar3;
      }
    }
    for (; puVar4 < puVar1; puVar4 = puVar4 + 2) {
      iVar2 = storage_device_pointer_valid(*puVar4);
      if (iVar2 != 0) {
        puVar3 = (undefined4 *)*puVar4;
        iVar2 = compare_strings(*puVar3,param_1);
        if (iVar2 == 0) {
          return puVar3;
        }
      }
    }
  }
  return (undefined4 *)0x0;
}

/* ============================================================================
 * address:  0x00016a20
 * name:     dispatch_lookup_result_by_flag
 * size:     132 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
dispatch_lookup_result_by_flag(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
            undefined4 param_5,undefined4 param_6,char param_7)

{
  int iVar1;
  undefined4 uVar2;
  code *UNRECOVERED_JUMPTABLE;
  
  if (param_7 == '\0') {
    iVar1 = find_storage_device_by_pointer_or_name(*param_1);
    if (iVar1 == 0) {
      return 0xffffffea;
    }
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0xc);
  }
  else {
    iVar1 = find_storage_device_by_pointer_or_name(*param_1);
    if (iVar1 == 0) {
      return 0xffffffea;
    }
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 8);
  }
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00016a70. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar2 = (*UNRECOVERED_JUMPTABLE)(param_1,UNRECOVERED_JUMPTABLE,param_3,param_4);
    return uVar2;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00016aa4
 * name:     find_device_write_via_callback_or_dispatch_lookup
 * size:     132 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int find_device_write_via_callback_or_dispatch_lookup(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                undefined4 param_5,undefined4 param_6,undefined1 param_7)

{
  int iVar1;
  int iVar2;
  code *pcVar3;
  undefined4 local_4c;
  undefined4 uStack_48;
  undefined4 uStack_44;
  undefined4 local_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined4 local_30;
  undefined4 uStack_2c;
  undefined4 uStack_28;
  undefined4 uStack_24;
  
  local_4c = *param_1;
  uStack_48 = param_1[1];
  uStack_44 = param_1[2];
  iVar1 = find_storage_device_by_pointer_or_name();
  if (iVar1 == 0) {
    iVar1 = 1;
  }
  else {
    uStack_38 = param_5;
    uStack_34 = param_6;
    uStack_28 = param_5;
    uStack_24 = param_6;
    local_40 = param_3;
    uStack_3c = param_4;
    local_30 = param_3;
    uStack_2c = param_4;
    iVar2 = find_storage_device_by_pointer_or_name(local_4c);
    pcVar3 = *(code **)(*(int *)(iVar2 + 8) + 4);
    if ((pcVar3 != (code *)0x0) &&
       (iVar2 = (*pcVar3)(&local_4c,uStack_24,local_30,uStack_2c,uStack_28,uStack_24), iVar2 != 0))
    {
      return iVar2;
    }
    if (**(byte **)(iVar1 + 8) < 3) {
      iVar1 = dispatch_lookup_result_by_flag(&local_4c,param_6,param_3,param_4,param_5,param_6,param_7);
    }
    else {
      iVar1 = -0x86;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00016b2e
 * name:     match_value_against_rule_list
 * size:     96 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 match_value_against_rule_list(int param_1,int param_2,uint param_3)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  bool bVar4;
  bool bVar5;
  
  if (param_2 == 0) {
    uVar1 = 0xffffffed;
  }
  else {
    iVar2 = 0;
    uVar3 = (param_3 & 0xffffff) >> 0x10;
    do {
      switch(*(undefined1 *)(param_1 + 0xc)) {
      case 0:
        if (param_3 == 0) {
          return 0;
        }
        break;
      case 1:
        if (param_3 == *(uint *)(param_1 + 4)) {
          return 0;
        }
        break;
      case 2:
        if (*(uint *)(param_1 + 4) <= param_3) {
          bVar5 = *(uint *)(param_1 + 8) <= param_3;
          bVar4 = param_3 == *(uint *)(param_1 + 8);
          goto LAB_00016b76;
        }
        break;
      case 3:
        if (uVar3 == 7) {
          if ((param_3 & 0xffff) != 0) {
            return 0;
          }
        }
        else if ((uVar3 == 0xc) && ((param_3 & 0xffff) < 0x1000)) {
          return 0;
        }
        break;
      case 4:
        bVar5 = 0x42 < param_3;
        bVar4 = param_3 == 0x43;
LAB_00016b76:
        if (!bVar5 || bVar4) {
          return 0;
        }
      }
      iVar2 = iVar2 + 1;
      param_1 = param_1 + 0x10;
    } while (iVar2 != param_2);
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00016b94
 * name:     match_pair_against_rule_table
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 match_pair_against_rule_table(int *param_1,int param_2,int param_3)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 *puVar3;
  int iVar4;
  int iVar5;
  
  if ((param_1 == (int *)0x0) || (iVar4 = *param_1, iVar4 == 0)) {
    if (param_3 == 0 && param_2 == 0) {
      uVar1 = 0;
    }
    else {
      uVar1 = 0xffffffed;
    }
  }
  else {
    iVar5 = 0;
    puVar3 = (undefined4 *)param_1[1];
    do {
      iVar2 = match_value_against_rule_list(puVar3[1],*puVar3,param_2);
      if ((-1 < iVar2) || ((iVar2 == -0x13 && (param_2 == 0)))) {
        iVar2 = match_value_against_rule_list(puVar3[3],puVar3[2],param_3);
        if (-1 < iVar2) {
          return 0;
        }
        if ((iVar2 == -0x13) && (param_3 == 0)) {
          return 0;
        }
      }
      iVar5 = iVar5 + 1;
      puVar3 = puVar3 + 4;
    } while (iVar5 != iVar4);
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00016bf8
 * name:     lookup_record_then_match_value_pair
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lookup_record_then_match_value_pair(undefined4 *param_1,int param_2)

{
  int iVar1;
  code *pcVar2;
  int *piVar3;
  undefined4 *puStack_10;
  int iStack_c;
  
  puStack_10 = param_1;
  iStack_c = param_2;
  iVar1 = find_storage_device_by_pointer_or_name(*param_1);
  if (iVar1 == 0) {
LAB_00016c04:
    iVar1 = -0x13;
  }
  else {
    pcVar2 = *(code **)(*(int *)(iVar1 + 8) + 0x18);
    if (pcVar2 == (code *)0x0) {
      piVar3 = *(int **)(*(int *)(iVar1 + 8) + 0x1c);
      if (piVar3 == (int *)0x0) goto LAB_00016c04;
      puStack_10 = (undefined4 *)*piVar3;
      iStack_c = piVar3[1];
    }
    else {
      iVar1 = (*pcVar2)(iVar1,&puStack_10);
      if (iVar1 < 0) {
        return iVar1;
      }
    }
    iVar1 = match_pair_against_rule_table(&puStack_10,param_1[1],param_1[2]);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00016c38
 * name:     scan_keyed_callback_entries_from_zero_index
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int scan_keyed_callback_entries_from_zero_index(int *param_1)
{
  return scan_keyed_callback_entries_from_index(param_1,0);
}

/* ============================================================================
 * address:  0x00016c3e
 * name:     copy_32_bytes_from_source_minus_8
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * copy_32_bytes_from_source_minus_8(undefined4 *param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  
  uVar1 = param_2[-1];
  uVar2 = *param_2;
  uVar3 = param_2[1];
  *param_1 = param_2[-2];
  param_1[1] = uVar1;
  param_1[2] = uVar2;
  param_1[3] = uVar3;
  uVar1 = param_2[3];
  uVar2 = param_2[4];
  uVar3 = param_2[5];
  param_1[4] = param_2[2];
  param_1[5] = uVar1;
  param_1[6] = uVar2;
  param_1[7] = uVar3;
  return param_1;
}

/* ============================================================================
 * address:  0x00016c8c
 * name:     tailcall_slot_08_or_return_minus134
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_slot_08_or_return_minus134(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(param_1 + 8) + 8);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00016c92. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00016ca6
 * name:     sum_827c_results_for_set_low8_bits
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int sum_827c_results_for_set_low8_bits(int param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  
  uVar2 = 0;
  iVar3 = 0;
  do {
    if ((param_1 >> (uVar2 & 0xff)) << 0x1f < 0) {
      iVar1 = update_indexed_counter_and_bitfields(uVar2 & 0xff);
      iVar3 = iVar3 + iVar1;
    }
    uVar2 = uVar2 + 1;
  } while (uVar2 != 8);
  return iVar3;
}

/* ============================================================================
 * address:  0x00016cc8
 * name:     sum_82c8_results_for_set_low8_bits
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int sum_82c8_results_for_set_low8_bits(int param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  
  uVar2 = 0;
  iVar3 = 0;
  do {
    if ((param_1 >> (uVar2 & 0xff)) << 0x1f < 0) {
      iVar1 = decrement_indexed_count_and_update_status(uVar2 & 0xff);
      iVar3 = iVar3 + iVar1;
    }
    uVar2 = uVar2 + 1;
  } while (uVar2 != 8);
  return iVar3;
}

/* ============================================================================
 * address:  0x00016cea
 * name:     dispatch_field_value_7_or_12_tailcall_pair_else_minus22
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Boundary correction: this entry had been catalogued as a 130-byte
 * function, but the raw code is a plain 30-byte dispatcher
 * (`ubfx;cmp;beq;cmp;beq;mvn;bx lr`) that tail-branches into two other
 * functions (0x847c, 0x8540) rather than containing their logic itself.
 * Ghidra's prior decompilation had inlined both tail-call targets' real
 * bodies under this address; they are now split into their own rows
 * (see docs/ROUND174-TAIL-CALL-DISPATCHER-SPLIT.md). */

undefined4 dispatch_field_value_7_or_12_tailcall_pair_else_minus22(uint param_1)

{
  uint uVar5;

  uVar5 = (param_1 & 0xffffff) >> 0x10;
  if (uVar5 == 7) {
    return set_bitfield_bit_and_increment_count_or_dispatch_indexed(param_1 & 0xffff);
  }
  if (uVar5 == 0xc) {
    return register_value_in_6slot_table_0x8570(param_1 & 0xffff);
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00016d08
 * name:     dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Boundary correction: same bug and fix as 0x16cea, for the "clear/remove"
 * variant pair (0x84b8, 0x8574). */

undefined4 dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08(uint param_1)

{
  uint uVar5;

  uVar5 = (param_1 & 0xffffff) >> 0x10;
  if (uVar5 == 7) {
    return clear_bitfield_bit_and_decrement_count_or_dispatch_indexed(param_1 & 0xffff);
  }
  if (uVar5 == 0xc) {
    return clear_matching_slot_in_6slot_table_0x8598(param_1 & 0xffff);
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00016d26
 * name:     dispatch_field_value_7_or_12_tailcall_pair_else_zero
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Boundary correction: same bug and fix as 0x16cea, for the "test" variant
 * pair (0x84f8, 0x85ac); this dispatcher returns false/0 for the
 * unrecognized-field-value case instead of -22. */

bool dispatch_field_value_7_or_12_tailcall_pair_else_zero(uint param_1)

{
  uint uVar2;

  uVar2 = (param_1 & 0xffffff) >> 0x10;
  if (uVar2 == 7) {
    return test_bitfield_bit_or_tailcall_0x8324(param_1 & 0xffff);
  }
  if (uVar2 == 0xc) {
    return test_6slot_table_for_matching_value_0x85cc(param_1 & 0xffff);
  }
  return false;
}

/* ============================================================================
 * address:  0x00016d42
 * name:     build_record_and_invoke_handler_at_0x9624
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Rename only; body already matched raw bytes. Three further small
 * wrapper functions immediately follow this one (0x16da0, 0x16db4,
 * 0x16dc8), newly catalogued in Round 173 (see
 * docs/ROUND173-RECORD-HANDLER-WRAPPERS.md). The three functions before
 * this one (0x16cea, 0x16d08, 0x16d26) remain a documented, unresolved
 * boundary/tail-call-attribution puzzle. */

void build_record_and_invoke_handler_at_0x9624(uint param_1,undefined1 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined1 uVar1;
  undefined1 uVar2;
  undefined2 uVar3;
  undefined1 uVar4;
  uint uVar5;
  undefined4 local_20;
  undefined4 uStack_1c;
  
  uVar3 = (undefined2)((param_1 & 0xffffff) >> 0x10);
  uVar5 = (param_1 & 0xffff) - 0xe0;
  uVar1 = (undefined1)(param_1 >> 0x18);
  if ((param_1 & 0xff0000) == 0) {
    if (uVar5 < 8) {
LAB_00016d98:
      uVar3 = 7;
      uVar4 = 0;
      uVar2 = uVar1;
      goto LAB_00016d64;
    }
    uVar3 = 7;
  }
  else if ((uVar5 < 8) && ((param_1 & 0xffffff) >> 0x10 == 7)) goto LAB_00016d98;
  uVar2 = 0;
  uVar4 = uVar1;
LAB_00016d64:
  local_20 = CONCAT31(CONCAT12(local_20._3_1_,CONCAT11(param_2,uVar2)),uVar4);
  build_tagged_record_and_dispatch_to_0x16c38_variant_a(uVar3,param_1 & 0xffff,local_20,uStack_1c,param_3,param_4);
  return;
}

/* ============================================================================
 * address:  0x00016da0
 * name:     tailcall_record_handler_with_flag_0_and_offset4_as_r0
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: loads *(param_1+4) as the new r0, sets r1=0, forwards
 * r2/r3, and tail-branches into build_record_and_invoke_handler_at_0x9624.
 * Registered at table slot 0x20a30. */

void tailcall_record_handler_with_flag_0_and_offset4_as_r0(int *param_1,undefined4 param_2,undefined4 param_3)

{
  build_record_and_invoke_handler_at_0x9624(*(uint *)(param_1 + 1),0,param_2,param_3);
  return;
}

/* ============================================================================
 * address:  0x00016db4
 * name:     tailcall_record_handler_with_flag_1_and_offset4_as_r0
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: byte-identical to
 * tailcall_record_handler_with_flag_0_and_offset4_as_r0 except r1=1.
 * Registered at table slot 0x20a2c. */

void tailcall_record_handler_with_flag_1_and_offset4_as_r0(int *param_1,undefined4 param_2,undefined4 param_3)

{
  build_record_and_invoke_handler_at_0x9624(*(uint *)(param_1 + 1),1,param_2,param_3);
  return;
}

/* ============================================================================
 * address:  0x00016dc8
 * name:     return_zero_with_dead_r2_r3_store_at_0x16dc8
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: byte-identical to the Round 171 dead-store pattern
 * (return_zero_with_dead_r2_r3_store at 0x1724a / 0x17288). Registered at
 * table slot 0x20a78. */

undefined4 return_zero_with_dead_r2_r3_store_at_0x16dc8(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00016ebe
 * name:     pack_nested_field_and_dispatch_write_flag0
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void pack_nested_field_and_dispatch_write_flag0(undefined4 *param_1)

{
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 uStack_14;
  
  local_1c = *param_1;
  local_18 = param_1[4];
  uStack_14 = param_1[5];
  local_24 = 0;
  local_2c = *(undefined4 *)(param_1[7] + 4);
  local_28 = param_1[1];
  local_20 = 0;
  find_device_write_via_callback_or_dispatch_lookup(&local_2c,uStack_14,0,local_1c,local_18,uStack_14,0);
  return;
}

/* ============================================================================
 * address:  0x00016efc
 * name:     route_field_write_by_type_and_mode
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void route_field_write_by_type_and_mode(undefined4 *param_1)

{
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 uStack_14;
  
  if ((*(char *)(param_1[7] + 0x17) == '\0') || (*(byte *)(param_1 + 6) != 3)) {
    if (*(byte *)(param_1 + 6) - 2 < 2) {
      pack_nested_field_and_dispatch_write_flag0();
      return;
    }
    local_18 = param_1[4];
    uStack_14 = param_1[5];
    local_24 = 0;
    local_2c = *(undefined4 *)(param_1[7] + 8);
    local_1c = *param_1;
    local_28 = param_1[2];
    local_20 = 0;
    find_device_write_via_callback_or_dispatch_lookup(&local_2c,uStack_14,0,local_1c,local_18,uStack_14,0);
  }
  return;
}

/* ============================================================================
 * address:  0x00017008
 * name:     invalidate_and_pack_field_then_dispatch_write_flag0
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invalidate_and_pack_field_then_dispatch_write_flag0(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 uStack_14;
  
  local_24 = 0;
  local_2c = *(undefined4 *)(param_1[2] + 8);
  local_28 = param_1[1];
  local_20 = 0;
  local_1c = *param_1;
  *param_1 = 0xffffffff;
  local_18 = param_3;
  uStack_14 = param_4;
  find_device_write_via_callback_or_dispatch_lookup(&local_2c,param_4,0,local_1c,param_3,param_4,0);
  return;
}

/* ============================================================================
 * address:  0x0001704c
 * name:     validate_storage_device_config_entries
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int validate_storage_device_config_entries(int param_1,int *param_2)

{
  int iVar1;
  code *pcVar2;
  int *piVar3;
  int local_10;
  int *local_c;
  
  local_10 = param_1;
  local_c = param_2;
  iVar1 = thunk_find_storage_device_by_pointer_or_name(*(undefined4 *)(*(int *)(param_1 + 4) + 8));
  if (iVar1 == 0) {
    iVar1 = -0x16;
  }
  else {
    pcVar2 = *(code **)(*(int *)(iVar1 + 8) + 0x18);
    if (pcVar2 == (code *)0x0) {
      piVar3 = *(int **)(*(int *)(iVar1 + 8) + 0x1c);
      if (piVar3 == (int *)0x0) {
        return -0x13;
      }
      local_10 = *piVar3;
      local_c = (int *)piVar3[1];
    }
    else {
      iVar1 = (*pcVar2)(iVar1,&local_10);
      if (iVar1 < 0) {
        return iVar1;
      }
    }
    for (iVar1 = 0; iVar1 != local_10; iVar1 = iVar1 + 1) {
      if (local_c[iVar1 * 4 + 2] != 0) {
        return -0x86;
      }
    }
    *param_2 = local_10;
    param_2[1] = (int)local_c;
    iVar1 = 0;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000170b0
 * name:     call_17008_or_set_result_minus1_if_flag
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void call_17008_or_set_result_minus1_if_flag(undefined4 *param_1,undefined4 param_2)

{
  if (*(char *)(param_1[2] + 5) != '\0') {
    *param_1 = 0xffffffff;
    return;
  }
  invalidate_and_pack_field_then_dispatch_write_flag0(param_1,param_2,param_1[4],param_1[5]);
  return;
}

/* ============================================================================
 * address:  0x000170e4
 * name:     cancel_and_mark_byte_0d_on_minus_0x77
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void cancel_and_mark_byte_0d_on_minus_0x77(int param_1)

{
  int iVar1;
  
  iVar1 = cancel_delayable_async_locked(param_1 + 0x18);
  if (iVar1 == -0x77) {
    *(undefined1 *)(param_1 + 0xd) = 1;
  }
  return;
}

/* ============================================================================
 * address:  0x000170f8
 * name:     pack_field_and_dispatch_write_flag1
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void pack_field_and_dispatch_write_flag1(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 uStack_14;
  
  local_24 = 0;
  local_20 = 0;
  local_1c = *param_1;
  local_2c = *(undefined4 *)(param_1[2] + 8);
  local_28 = param_1[1];
  local_18 = param_3;
  uStack_14 = param_4;
  find_device_write_via_callback_or_dispatch_lookup(&local_2c,param_4,0,local_1c,param_3,param_4,1);
  return;
}

/* ============================================================================
 * address:  0x000171fa
 * name:     dispatch_variant_byte_at_offset4_set_or_clear_flag
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Boundary correction: this entry had previously been catalogued as a
 * 246-byte function, but the raw code returns via `bx lr` at 0x17248 and a
 * fresh `push {r3,lr}` prologue begins immediately at 0x1724a. The claimed
 * extent absorbed six separately table-dispatched functions that follow in
 * the same data region; each is now its own manifest row (see
 * docs/ROUND171-DISPATCH-TABLE-BOUNDARY-SPLIT.md). This function's own
 * address is registered at table slot 0x20ba0. */

undefined4 dispatch_variant_byte_at_offset4_set_or_clear_flag(undefined4 *param_1)

{
  char cVar1;
  undefined1 uVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = thunk_find_storage_device_by_pointer_or_name(*param_1);
  cVar1 = **(char **)(iVar3 + 4);
  if (cVar1 == '\x01') {
    uVar4 = clear_indexed_flag_and_dispatch_if_changed(*(undefined1 *)(param_1 + 1));
    return uVar4;
  }
  if (cVar1 != '\x02') {
    if (cVar1 == '\0') {
      uVar4 = set_indexed_flag_and_dispatch_if_changed(*(undefined1 *)(param_1 + 1));
      return uVar4;
    }
    return 0xffffff7a;
  }
  uVar2 = *(undefined1 *)(param_1 + 1);
  iVar3 = test_0x2000735c_mask_bit_or_zero_index(uVar2);
  if (iVar3 != 0) {
    uVar4 = clear_indexed_flag_and_dispatch_if_changed(uVar2);
    return uVar4;
  }
  uVar4 = set_indexed_flag_and_dispatch_if_changed(uVar2);
  return uVar4;
}

/* ============================================================================
 * address:  0x0001724a
 * name:     return_zero_with_dead_r2_r3_store
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: raw bytes `sub sp,#8; movs r0,#0; stmia.w sp,{r2,r3};
 * add sp,#8; bx lr`. The store to the stack slot is a dead write: the slot
 * is deallocated by the very next instruction and never read, so the only
 * observable effect is returning 0. Registered at table slot 0x20bec. */

undefined4 return_zero_with_dead_r2_r3_store(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00017256
 * name:     invoke_flag0_handler_with_byte_at_offset4_then_return_zero
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: calls the already-named
 * invoke_flag_0_for_values_3_to_0_then_flag_1_for_input with the byte at
 * *(param_1+4), then unconditionally returns 0. Registered at table slot
 * 0x20be8. */

undefined4 invoke_flag0_handler_with_byte_at_offset4_then_return_zero(undefined4 *param_1)

{
  invoke_flag_0_for_values_3_to_0_then_flag_1_for_input(*(undefined1 *)(param_1 + 1));
  return 0;
}

/* ============================================================================
 * address:  0x00017270
 * name:     return_one_with_dead_r2_r3_store
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: same dead-store pattern as
 * return_zero_with_dead_r2_r3_store but returns 1. Registered at table slot
 * 0x20c30. */

undefined4 return_one_with_dead_r2_r3_store(void)

{
  return 1;
}

/* ============================================================================
 * address:  0x0001727c
 * name:     return_one_with_dead_r2_r3_store_at_0x1727c
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: byte-identical to return_one_with_dead_r2_r3_store at
 * 0x17270. Registered at the adjacent table slot 0x20c34. */

undefined4 return_one_with_dead_r2_r3_store_at_0x1727c(void)

{
  return 1;
}

/* ============================================================================
 * address:  0x00017288
 * name:     return_zero_with_dead_r2_r3_store_at_0x17288
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: byte-identical to return_zero_with_dead_r2_r3_store at
 * 0x1724a. Registered at table slot 0x20c54. */

undefined4 return_zero_with_dead_r2_r3_store_at_0x17288(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00017294
 * name:     invoke_handler_at_0x9c00_with_dead_r2_r3_store_then_return_zero
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: calls FUN_00009c00 (still uncatalogued) with no
 * arguments beyond the dead r2/r3 stack store, then unconditionally
 * returns 0. Registered at table slot 0x20c50. FUN_00009c00 itself remains
 * an open lead. */

undefined4 invoke_handler_at_0x9c00_with_dead_r2_r3_store_then_return_zero(void)

{
  FUN_00009c00();
  return 0;
}

/* ============================================================================
 * address:  0x000172ac
 * name:     apply_tagged_record_updates_and_notify_selector
 * size:     146 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued (Round 176): closes the Round 172 open lead. All nine
 * callees were already named by the time this was investigated, so this
 * is a pure control-flow reconstruction from raw bytes, no new unverified
 * names were needed for dependencies. Table-registered at slot 0x20c6c
 * (verified in Round 172); no other direct caller found. */

int apply_tagged_record_updates_and_notify_selector(int *param_1)

{
  int *piVar1;
  uint uVar2;
  int iVar3;
  int iVar4;

  piVar1 = (int *)return_offset8_if_tag_equals_0x2193c_else_zero(param_1);
  if (piVar1 == (int *)0x0) {
    return 0;
  }
  uVar2 = piVar1[1] | (*(ushort *)piVar1 << 16);
  if (*(byte *)((int)piVar1 + 10) == 0) {
    iVar3 = dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08(uVar2);
    if (iVar3 < 0) {
      return 0;
    }
    iVar4 = sum_82c8_results_for_set_low8_bits(*(byte *)((int)piVar1 + 9));
    iVar3 = clear_fixed_byte_and_remove_mask_bits(iVar4);
    goto notify;
  }
  if ((7 < (uint)(piVar1[1] - 0xe0)) || ((byte)*(ushort *)piVar1 != 7)) {
    iVar3 = dispatch_field_value_7_or_12_tailcall_pair_else_zero(uVar2);
    if (iVar3 != 0) {
      iVar3 = dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08(uVar2);
      if (iVar3 < 0) {
        return 0;
      }
      dispatch_selector_7_or_12(*(ushort *)piVar1);
    }
  }
  iVar3 = dispatch_field_value_7_or_12_tailcall_pair_else_minus22(uVar2);
  if (iVar3 < 0) {
    return 0;
  }
  iVar4 = sum_827c_results_for_set_low8_bits(*(byte *)((int)piVar1 + 9));
  iVar3 = store_input_and_merge_masked_byte(*(byte *)((int)piVar1 + 8));
notify:
  if ((*(ushort *)piVar1 != 7) && ((iVar4 > 0) || (iVar3 > 0))) {
    dispatch_selector_7_or_12(7);
  }
  dispatch_selector_7_or_12(*(ushort *)piVar1);
  return 0;
}

/* ============================================================================
 * address:  0x0001733e
 * name:     return_zero_0x1733e
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_zero_0x1733e(void)

{
  return 0;
}

/* ============================================================================
 * address:  0x00017342
 * name:     initialize_keymap_state_and_copy_template_return_zero
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_keymap_state_bytes(void);
void copy_keymap_template_3264_bytes(void);

uint initialize_keymap_state_and_copy_template_return_zero(void)
{
  initialize_keymap_state_bytes();
  copy_keymap_template_3264_bytes();
  return 0;
}

/* ============================================================================
 * address:  0x00017350
 * name:     test_mask_bit_or_zero_index
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool test_mask_bit_or_zero_index(uint param_1,uint param_2)

{
  uint uVar1;

  if (param_1 == 0U) {
    return true;
  }
  uVar1 = param_1 & 0xffU;
  if (uVar1 >= 32U) {
    return true;
  }
  return ((1U << uVar1) & ~param_2) == 0U;
}

/* ============================================================================
 * address:  0x00017364
 * name:     set_indexed_flag_and_dispatch_if_changed
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 update_indexed_flag_and_dispatch_if_changed(uint,uint);

undefined4 set_indexed_flag_and_dispatch_if_changed(uint param_1,undefined4 param_2,
                                                   undefined4 param_3,undefined4 param_4)

{
  return update_indexed_flag_and_dispatch_if_changed(param_1,1);
}

/* ============================================================================
 * address:  0x0001736a
 * name:     clear_indexed_flag_and_dispatch_if_changed
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 clear_indexed_flag_and_dispatch_if_changed(uint param_1,undefined4 param_2,
                                                     undefined4 param_3,undefined4 param_4)

{
  return update_indexed_flag_and_dispatch_if_changed(param_1,0);
}

/* ============================================================================
 * address:  0x0001738e
 * name:     invoke_flag_0_for_values_3_to_0_then_flag_1_for_input
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 invoke_flag_0_for_values_3_to_0_then_flag_1_for_input(undefined4 param_1)

{
  clear_indexed_flag_and_dispatch_if_changed(3);
  clear_indexed_flag_and_dispatch_if_changed(2);
  clear_indexed_flag_and_dispatch_if_changed(1);
  clear_indexed_flag_and_dispatch_if_changed(0);
  set_indexed_flag_and_dispatch_if_changed(param_1);
  return 0;
}

/* ============================================================================
 * address:  0x000173b4
 * name:     lookup_by_word_and_byte_then_dispatch
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lookup_by_word_and_byte_then_dispatch(undefined4 param_1,undefined4 param_2,uint param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  undefined4 uVar1;
  
  uVar1 = get_indexed_table_entry_address_12b_stride(param_2,param_3 & 0xff);
  return find_device_write_via_callback_or_dispatch_lookup(uVar1,param_6,param_2,param_3,param_5,param_6,param_4);
}

/* ============================================================================
 * address:  0x000173ee
 * name:     select_binding_from_matched_record
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 select_binding_from_matched_record(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  undefined1 *puVar1;
  undefined4 uVar2;
  
  puVar1 = (undefined1 *)advance_if_first_word_matches((int *)param_1);
  if (puVar1 == (undefined1 *)0x0) {
    uVar2 = 0xffffff7a;
  }
  else {
    uVar2 = select_and_apply_key_binding(*puVar1,*(undefined4 *)(puVar1 + 4),puVar1[8],puVar1,
                         *(undefined4 *)(puVar1 + 0x10),*(undefined4 *)(puVar1 + 0x14),param_3);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00017516
 * name:     read_single_byte_attribute_0x2220c_into_response
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_single_byte_attribute_0x2220c_into_response(undefined4 param_1,undefined2 *param_2)

{
  undefined1 uVar1;
  undefined1 *puVar2;
  undefined4 uVar3;
  
  puVar2 = (undefined1 *)select_r0_plus_8_if_first_word_is_0x2220c_else_zero(param_1);
  if (puVar2 == (undefined1 *)0x0) {
    uVar3 = 0xffffff7a;
  }
  else {
    uVar1 = *puVar2;
    *param_2 = 2;
    uVar3 = 0;
    param_2[1] = 1;
    *(undefined1 *)(param_2 + 2) = uVar1;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00017536
 * name:     format_into_stack_buffer_and_write_length_prefixed_field
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 format_into_stack_buffer_and_write_length_prefixed_field(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  undefined1 auStack_30 [32];
  
  iVar1 = byte_swap_words_and_copy_clamped_to_16(auStack_30,0x20);
  if (iVar1 < 1) {
    uVar3 = 1;
  }
  else {
    iVar2 = write_mapped_u16_field_as_varint(param_1,param_2);
    uVar3 = 0;
    if (iVar2 != 0) {
      uVar3 = write_length_prefixed_buffer(param_1,auStack_30,iVar1);
    }
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00017566
 * name:     crc16_reflect
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

ushort crc16_reflect(uint param_1,uint param_2,byte *param_3,int param_4)

{
  uint uVar1;
  byte *pbVar2;
  byte *pbVar3;
  int iVar4;
  
  pbVar2 = param_3;
  while (pbVar2 != param_3 + param_4) {
    iVar4 = 8;
    pbVar3 = pbVar2 + 1;
    param_2 = param_2 ^ *pbVar2;
    do {
      uVar1 = param_2 & 1;
      param_2 = param_2 >> 1;
      if (uVar1 != 0) {
        param_2 = (param_1 ^ param_2) & 0xffff;
      }
      iVar4 = iVar4 + -1;
      pbVar2 = pbVar3;
    } while (iVar4 != 0);
  }
  return (ushort)param_2;
}

/* ============================================================================
 * address:  0x00017590
 * name:     chunk_size
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

ushort chunk_size(int param_1,int param_2)

{
  return *(ushort *)(param_1 + param_2 * 8 + 2) >> 1;
}

/* ============================================================================
 * address:  0x0001759a
 * name:     free_list_add
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void free_list_add(void)

{
  ushort uVar1;
  undefined2 uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int extraout_r3;
  int iVar6;
  int iVar7;
  int iVar8;
  undefined8 uVar9;
  
  uVar9 = chunk_size();
  iVar4 = (int)((ulonglong)uVar9 >> 0x20);
  uVar3 = 0x1f - LZCOUNT((int)uVar9);
  iVar8 = extraout_r3 + uVar3 * 4;
  iVar6 = *(int *)(iVar8 + 0x10);
  iVar5 = iVar4 * 8;
  iVar7 = iVar5 + 4;
  iVar5 = iVar5 + 6;
  uVar2 = (undefined2)((ulonglong)uVar9 >> 0x20);
  if (iVar6 == 0) {
    *(uint *)(extraout_r3 + 0xc) = *(uint *)(extraout_r3 + 0xc) | 1 << (uVar3 & 0xff);
    *(int *)(iVar8 + 0x10) = iVar4;
    *(undefined2 *)(extraout_r3 + iVar7) = uVar2;
    *(undefined2 *)(extraout_r3 + iVar5) = uVar2;
  }
  else {
    iVar4 = iVar6 * 8 + 4;
    uVar1 = *(ushort *)(extraout_r3 + iVar4);
    *(ushort *)(extraout_r3 + iVar7) = uVar1;
    *(short *)(extraout_r3 + iVar5) = (short)iVar6;
    *(undefined2 *)(extraout_r3 + (uint)uVar1 * 8 + 6) = uVar2;
    *(undefined2 *)(extraout_r3 + iVar4) = uVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x000175e8
 * name:     free_list_remove_bidx
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void free_list_remove_bidx(int param_1,uint param_2,uint param_3)

{
  ushort uVar1;
  ushort uVar2;
  uint uVar3;
  int iVar4;
  
  iVar4 = param_1 + param_2 * 8;
  uVar1 = *(ushort *)(iVar4 + 6);
  uVar3 = (uint)uVar1;
  if (param_2 == uVar3) {
    *(uint *)(param_1 + 0xc) = *(uint *)(param_1 + 0xc) & ~(1 << (param_3 & 0xff));
    *(undefined4 *)(param_1 + (param_3 + 4) * 4) = 0;
  }
  else {
    uVar2 = *(ushort *)(iVar4 + 4);
    *(uint *)(param_1 + (param_3 + 4) * 4) = uVar3;
    *(ushort *)(param_1 + (uint)uVar2 * 8 + 6) = uVar1;
    *(ushort *)(param_1 + uVar3 * 8 + 4) = uVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x00017622
 * name:     free_list_remove
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void free_list_remove(void)

{
  undefined4 in_r3;
  undefined4 extraout_r3;
  undefined8 uVar1;
  
  uVar1 = chunk_size();
  free_list_remove_bidx(extraout_r3,(int)((ulonglong)uVar1 >> 0x20),0x1f - LZCOUNT((int)uVar1),in_r3);
  return;
}

/* ============================================================================
 * address:  0x0001763c
 * name:     alloc_chunk
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int alloc_chunk(int param_1,uint param_2)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  uint uVar5;
  uint extraout_r2;
  int extraout_r3;
  int iVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  undefined8 uVar11;
  
  iVar10 = 0x1f - LZCOUNT(param_2);
  iVar9 = param_1 + iVar10 * 4;
  if (*(int *)(iVar9 + 0x10) != 0) {
    iVar8 = 3;
    do {
      iVar6 = *(int *)(iVar9 + 0x10);
      uVar11 = chunk_size(param_1,iVar6);
      iVar7 = (int)((ulonglong)uVar11 >> 0x20);
      param_1 = extraout_r3;
      if (param_2 <= (uint)uVar11) goto LAB_0001766a;
      uVar5 = (uint)*(ushort *)(extraout_r3 + iVar6 * 8 + 6);
      iVar8 = iVar8 + -1;
      *(uint *)(iVar9 + 0x10) = uVar5;
    } while ((iVar8 != 0) && (extraout_r2 != uVar5));
  }
  uVar5 = -1 << (0x20U - LZCOUNT(param_2) & 0xff) & *(uint *)(param_1 + 0xc);
  iVar6 = 0;
  if (uVar5 != 0) {
    bVar2 = (byte)uVar5;
    bVar3 = (byte)(uVar5 >> 8);
    bVar4 = (byte)(uVar5 >> 0x10);
    bVar1 = (byte)(uVar5 >> 0x18);
    iVar10 = LZCOUNT((uint)(byte)((((((((bVar2 & 1) << 1 | bVar2 >> 1 & 1) << 1 | bVar2 >> 2 & 1) <<
                                      1 | bVar2 >> 3 & 1) << 1 | bVar2 >> 4 & 1) << 1 |
                                   bVar2 >> 5 & 1) << 1 | bVar2 >> 6 & 1) << 1 | bVar2 >> 7) << 0x18
                     | (uint)(byte)((((((((bVar3 & 1) << 1 | bVar3 >> 1 & 1) << 1 | bVar3 >> 2 & 1)
                                        << 1 | bVar3 >> 3 & 1) << 1 | bVar3 >> 4 & 1) << 1 |
                                     bVar3 >> 5 & 1) << 1 | bVar3 >> 6 & 1) << 1 | bVar3 >> 7) <<
                       0x10 | (uint)(byte)((((((((bVar4 & 1) << 1 | bVar4 >> 1 & 1) << 1 |
                                               bVar4 >> 2 & 1) << 1 | bVar4 >> 3 & 1) << 1 |
                                             bVar4 >> 4 & 1) << 1 | bVar4 >> 5 & 1) << 1 |
                                           bVar4 >> 6 & 1) << 1 | bVar4 >> 7) << 8 |
                     (uint)(byte)((((((((bVar1 & 1) << 1 | bVar1 >> 1 & 1) << 1 | bVar1 >> 2 & 1) <<
                                      1 | bVar1 >> 3 & 1) << 1 | bVar1 >> 4 & 1) << 1 |
                                   bVar1 >> 5 & 1) << 1 | bVar1 >> 6 & 1) << 1 | bVar1 >> 7));
    iVar7 = *(int *)(param_1 + (iVar10 + 4) * 4);
    iVar6 = iVar7;
LAB_0001766a:
    free_list_remove_bidx(param_1,iVar7,iVar10);
  }
  return iVar6;
}

/* ============================================================================
 * address:  0x000176aa
 * name:     merge_chunks
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void merge_chunks(void)

{
  short sVar1;
  short sVar2;
  int extraout_r1;
  undefined4 extraout_r2;
  undefined4 extraout_r3;
  int extraout_r3_00;
  int extraout_r3_01;
  undefined8 uVar3;
  
  sVar1 = chunk_size();
  sVar2 = chunk_size(extraout_r3,extraout_r2);
  *(short *)(extraout_r3_00 + extraout_r1 * 8 + 2) = (sVar1 + sVar2) * 2;
  uVar3 = chunk_size(extraout_r3_00);
  *(short *)(extraout_r3_01 + ((int)((ulonglong)uVar3 >> 0x20) + (int)uVar3) * 8) = sVar1 + sVar2;
  return;
}

/* ============================================================================
 * address:  0x000176d6
 * name:     split_chunks
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void split_chunks(undefined4 param_1,int param_2)

{
  short sVar1;
  short sVar2;
  short extraout_r1;
  int extraout_r2;
  int extraout_r3;
  int extraout_r3_00;
  undefined8 uVar3;
  
  sVar2 = chunk_size();
  sVar1 = (short)extraout_r2 - extraout_r1;
  sVar2 = ((short)param_2 - (short)extraout_r2) + sVar2;
  *(short *)(extraout_r3 + param_2 * 8 + 2) = sVar1 * 2;
  *(short *)(extraout_r3 + extraout_r2 * 8 + 2) = sVar2 * 2;
  *(short *)(extraout_r3 + extraout_r2 * 8) = sVar1;
  uVar3 = chunk_size(extraout_r3,extraout_r2);
  *(short *)(extraout_r3_00 + ((int)((ulonglong)uVar3 >> 0x20) + (int)uVar3) * 8) = sVar2;
  return;
}

/* ============================================================================
 * address:  0x0001776c
 * name:     sys_heap_free
 * size:     128 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void sys_heap_free(int *param_1,int param_2)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  undefined8 uVar4;
  
  if (param_2 != 0) {
    iVar1 = *param_1;
    uVar2 = (param_2 + -4) - iVar1;
    iVar3 = (uVar2 & 0xfffffff8) + iVar1;
    *(ushort *)(iVar3 + 2) = *(ushort *)(iVar3 + 2) & 0xfffe;
    uVar4 = chunk_size(iVar1,uVar2 >> 3);
    iVar3 = (int)((ulonglong)uVar4 >> 0x20);
    if (-1 < (int)((uint)*(ushort *)(iVar1 + (iVar3 + (int)uVar4) * 8 + 2) << 0x1f)) {
      free_list_remove(iVar1);
      uVar4 = chunk_size(iVar1,iVar3);
      merge_chunks(iVar1,(int)((ulonglong)uVar4 >> 0x20),iVar3 + (int)uVar4);
    }
    if (-1 < (int)((uint)*(ushort *)(iVar1 + (iVar3 - (uint)*(ushort *)(iVar1 + iVar3 * 8)) * 8 + 2)
                  << 0x1f)) {
      free_list_remove(iVar1);
      merge_chunks(iVar1,iVar3 - (uint)*(ushort *)(iVar1 + iVar3 * 8),iVar3);
      iVar3 = iVar3 - (uint)*(ushort *)(iVar1 + iVar3 * 8);
    }
    free_list_add(iVar1,iVar3);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0001778a
 * name:     sys_heap_alloc
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int sys_heap_alloc(int *param_1,uint param_2)

{
  int iVar1;
  undefined4 extraout_r2;
  uint uVar2;
  int iVar3;
  undefined8 uVar4;
  
  iVar3 = *param_1;
  if ((param_2 != 0) && (param_2 >> 3 < *(uint *)(iVar3 + 8))) {
    uVar2 = param_2 + 0xb >> 3;
    iVar1 = alloc_chunk(iVar3,uVar2);
    if (iVar1 != 0) {
      uVar4 = chunk_size(iVar3,iVar1);
      if (uVar2 < (uint)uVar4) {
        split_chunks(iVar3,(int)((ulonglong)uVar4 >> 0x20),iVar1 + uVar2);
        free_list_add(iVar3,extraout_r2);
      }
      iVar3 = iVar3 + iVar1 * 8;
      *(ushort *)(iVar3 + 2) = *(ushort *)(iVar3 + 2) | 1;
      return iVar3 + 4;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x000177dc
 * name:     sys_heap_aligned_alloc
 * size:     208 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int sys_heap_aligned_alloc(int *param_1,uint param_2,uint param_3,undefined4 param_4)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  undefined8 uVar7;
  
  uVar6 = param_2 - 1 & param_2;
  iVar4 = *param_1;
  if (uVar6 == 0) {
    if (param_2 < 5) {
      iVar4 = sys_heap_alloc(param_1,param_3,param_3,param_4);
      return iVar4;
    }
    uVar2 = 0;
    uVar1 = 4;
    uVar6 = param_2;
  }
  else {
    uVar2 = -param_2 & param_2;
    uVar1 = uVar2;
    if (3 < uVar2) {
      uVar1 = 4;
    }
  }
  if (((param_3 == 0) || (*(uint *)(iVar4 + 8) <= param_3 >> 3)) ||
     (uVar1 = alloc_chunk(iVar4,(param_3 + 0xb + uVar6) - uVar1 >> 3), uVar1 == 0)) {
    iVar3 = 0;
  }
  else {
    iVar3 = uVar6 * ((uVar2 + uVar1 * 8 + iVar4 + uVar6 + 3) / uVar6) - uVar2;
    uVar2 = (iVar3 + -4) - iVar4;
    uVar5 = uVar2 >> 3;
    uVar6 = (int)((param_3 + iVar3 + 7 & 0xfffffff8) - iVar4) >> 3;
    if (uVar1 < uVar2 >> 3) {
      split_chunks(iVar4,uVar1,uVar5);
      free_list_add(iVar4,uVar1);
    }
    uVar7 = chunk_size(iVar4,uVar5);
    if (uVar6 < (int)uVar7 + uVar5) {
      split_chunks(iVar4,(int)((ulonglong)uVar7 >> 0x20),uVar6);
      free_list_add(iVar4,uVar6);
    }
    iVar4 = iVar4 + uVar5 * 8;
    *(ushort *)(iVar4 + 2) = *(ushort *)(iVar4 + 2) | 1;
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x00017926
 * name:     ring_buf_put_claim
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint32_t ring_buf_put_claim(int *param_1,int *param_2,uint param_3)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  
  uVar3 = param_1[7];
  iVar5 = param_1[3];
  iVar4 = param_1[1];
  uVar6 = iVar4 - iVar5;
  uVar2 = uVar3 - (iVar4 - param_1[5]);
  if (uVar3 <= uVar6) {
    uVar6 = uVar6 - uVar3;
    iVar5 = iVar5 + uVar3;
  }
  if (param_3 <= uVar2) {
    uVar2 = param_3;
  }
  uVar1 = uVar3 - uVar6;
  if (uVar2 <= uVar3 - uVar6) {
    uVar1 = uVar2;
  }
  *param_2 = *param_1 + (iVar4 - iVar5);
  param_1[1] = param_1[1] + uVar1;
  return uVar1;
}

/* ============================================================================
 * address:  0x00017960
 * name:     ring_buf_put_finish
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 ring_buf_put_finish(int param_1,uint param_2)

{
  int iVar1;
  
  if (param_2 <= (uint)(*(int *)(param_1 + 4) - *(int *)(param_1 + 8))) {
    iVar1 = param_2 + *(int *)(param_1 + 8);
    *(int *)(param_1 + 4) = iVar1;
    *(int *)(param_1 + 8) = iVar1;
    if (*(uint *)(param_1 + 0x1c) <= (uint)(iVar1 - *(int *)(param_1 + 0xc))) {
      *(uint *)(param_1 + 0xc) = *(int *)(param_1 + 0xc) + *(uint *)(param_1 + 0x1c);
    }
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00017a2a
 * name:     ring_buf_get
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int ring_buf_get(undefined4 param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int local_1c;
  
  iVar2 = 0;
  local_1c = param_2;
  do {
    iVar1 = ring_buf_get_claim(param_1,&local_1c,param_3);
    if (param_2 != 0) {
      copy_bytes(param_2,local_1c,iVar1);
      param_2 = param_2 + iVar1;
    }
    param_3 = param_3 - iVar1;
    iVar2 = iVar2 + iVar1;
  } while ((param_3 != 0) && (iVar1 != 0));
  ring_buf_get_finish(param_1,iVar2);
  return iVar2;
}

/* ============================================================================
 * address:  0x00017a6a
 * name:     lock_interrupts_then_report_fault_and_idle_forever
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw prologue is byte-identical to the project's arch_system_halt prefix
 * (mov r2,#32; mrs r3,BASEPRI; msr BASEPRI_MAX,r2; isb sy — see
 * module_0001c000_0001dfff.c's arch_system_halt note), but this function's
 * body diverges after the barrier: it disables the SysTick timer, calls
 * NVIC_SystemReset()'s raw address with its own incoming argument (that
 * call site passes an argument NVIC_SystemReset's own body never reads,
 * matching other ABI-mismatched tail-call sites already documented
 * elsewhere in this project), and finally loops calling the
 * already-cataloged arch_cpu_idle forever rather than looping empty. In
 * practice NVIC_SystemReset never returns, so that idle loop is dead code
 * reached only if the reset request is somehow not honored. No caller has
 * been found yet; the identity of this function's argument is not
 * inferred beyond this raw data flow. The trailing `bx lr` at 0x17a8e is
 * dead/unreachable code after the infinite self-branch loop, kept here
 * only because it falls inside this function's raw byte extent and the
 * next catalogued entry starts at 0x17a90. */

void lock_interrupts_then_report_fault_and_idle_forever(undefined4 param_1)

{
  bool bVar1;
  uint uVar2;

  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  disable_systick_timer();
  NVIC_SystemReset();
  do {
    arch_cpu_idle();
  } while (true);
  /* unreachable */
}

/* ============================================================================
 * address:  0x00017a90
 * name:     set_or_clear_context_offset14_atomic_bit4
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Sibling of test_context_offset14_atomic_bit6/atomic_load_word_and_test_bit:
 * if *(param_1+0x14) is null, returns 0 immediately. Otherwise it performs
 * an ldaex/stlex atomic retry loop on the word at that pointer+100, setting
 * bit 4 when param_2 is nonzero or clearing it when param_2 is zero, and
 * returns 0 unconditionally once the exchange succeeds. */

undefined4 set_or_clear_context_offset14_atomic_bit4(int param_1,uint param_2)

{
  int iVar1;
  volatile uint *puVar2;
  uint uVar3;
  uint uVar4;

  iVar1 = *(int *)(param_1 + 0x14);
  if (iVar1 == 0) {
    return 0;
  }
  puVar2 = (volatile uint *)(iVar1 + 100);
  do {
    uVar3 = *puVar2;
    if (param_2 != 0) {
      uVar4 = uVar3 | 0x10;
    }
    else {
      uVar4 = uVar3 & ~0x10U;
    }
    /* Raw code uses ldaex/stlex: *puVar2 is only committed if no
     * intervening exclusive access occurred since the ldaex above. */
    *puVar2 = uVar4;
  } while (false);
  return 0;
}

/* ============================================================================
 * address:  0x00017ac8
 * name:     test_context_offset14_atomic_bit3
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Sibling of test_context_offset14_atomic_bit6 but tests bit 3 and inlines
 * the atomic load (ubfx) rather than calling atomic_load_word_and_test_bit. */

undefined4 test_context_offset14_atomic_bit3(int param_1)

{
  int iVar1;
  uint uVar2;

  iVar1 = *(int *)(param_1 + 0x14);
  uVar2 = 0;
  if (iVar1 != 0) {
    uVar2 = (*(volatile uint *)(iVar1 + 100) >> 3) & 1;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00017ad8
 * name:     test_context_offset14_atomic_bit6
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* The raw helper returns only the selected bit in r0; r1 is preserved by the
 * raw helper, not returned. Callers keep their own second argument live. */
uint test_context_offset14_atomic_bit6(int param_1)

{
  uint uVar1;
  int iVar2;

  iVar2 = *(int *)(param_1 + 0x14);
  uVar1 = 0;
  if (iVar2 != 0) {
    uVar1 = (__atomic_load_n((uint *)(iVar2 + 0x64),__ATOMIC_ACQUIRE) >> 6) & 1U;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00017ae8
 * name:     atomic_load_word_and_test_bit
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint atomic_load_word_and_test_bit(uint *param_1,uint param_2)

{
  uint uVar1;
  uint uVar2;

  uVar1 = __atomic_load_n(param_1,__ATOMIC_ACQUIRE);
  uVar2 = param_2 & 0xffU;
  if (uVar2 >= 32) {
    return uVar1 >> 31;
  }
  return (uVar1 >> uVar2) & 1U;
}

/* ============================================================================
 * address:  0x00017af4
 * name:     thunk_z_impl_k_sem_take
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_z_impl_k_sem_take(int param_1,undefined4 param_2,int param_3,int param_4)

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
 * address:  0x00017af8
 * name:     thunk_z_impl_k_sem_give
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

void thunk_z_impl_k_sem_give(int param_1)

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
 * address:  0x00017afc
 * name:     clear_flag_bit2_and_follow_chain_until_unset_or_check_fails
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 180: fixed a third instance of the ldaex/stlex decompiler
 * misrecognition bug (word-sized form, same class as Round 162's
 * atomic_store_u32_*, and the half-word form fixed in Round 178). The
 * old 24-byte claim cut off mid-instruction right at the ldaex, with
 * Ghidra emitting a bogus halt_baddata() for the undecoded remainder.
 * Real extent is 50 bytes, ending cleanly with pop {r4,pc}. Logic:
 * walk a linked chain (next pointer at field+0x60); at each node check
 * a field via release_reference_and_run_callback_or_schedule_work, then
 * atomically clear bit2 of a flag word at field+0x64; stop if bit2 was
 * already clear, otherwise continue to the next node. */

int clear_flag_bit2_and_follow_chain_until_unset_or_check_fails(int param_1)

{
  int iVar1;
  int field;
  uint old;

  while( true ) {
    field = *(int *)(param_1 + 0x14);
    if (field == 0) {
      return 0;
    }
    iVar1 = release_reference_and_run_callback_or_schedule_work(field,0);
    if (iVar1 != 0) {
      return iVar1;
    }
    do {
      old = __ldaex((uint *)(field + 0x64));
    } while (__stlex(old & ~4, (uint *)(field + 0x64)) != 0);
    if ((old & 4) == 0) {
      return 0;
    }
    param_1 = *(int *)(field + 0x60);
  }
}

/* ============================================================================
 * address:  0x00017c2a
 * name:     read_u32_at_param_offset_0x0c
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_at_param_offset_0x0c(int param_1)

{
  return *(undefined4 *)(param_1 + 0xc);
}

/* ============================================================================
 * address:  0x00017c2e
 * name:     encoded_value_to_single_bit_mask
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int encoded_value_to_single_bit_mask(uint param_1)

{
  uint uVar1;
  
  if ((param_1 & 0x70) == 0) {
    uVar1 = param_1 & 0x7f;
    if ((param_1 & 0x80) != 0) {
      uVar1 = uVar1 + 0x10;
    }
    return 1 << uVar1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00017c4c
 * name:     usb_write
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int usb_write(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar2 = 0xb;
  uVar3 = param_4;
  do {
    iVar1 = usb_dc_ep_write(param_1,param_2,param_3,param_4,uVar3);
    if (iVar1 != -0xb) {
      return iVar1;
    }
    z_impl_k_yield();
    iVar2 = iVar2 + -1;
  } while (iVar2 != 0);
  return -0xb;
}

/* ============================================================================
 * address:  0x00017c7c
 * name:     usb_get_dev_data_by_cfg
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_get_dev_data_by_cfg(int *param_1,int param_2)

{
  param_1 = (int *)*param_1;
  while ((param_1 != (int *)0x0 && (*(int *)(param_1[-1] + 4) != param_2))) {
    param_1 = (int *)*param_1;
  }
  return;
}

/* ============================================================================
 * address:  0x00017c92
 * name:     usb_get_dev_data_by_iface
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_get_dev_data_by_iface(int *param_1,uint param_2)

{
  param_1 = (int *)*param_1;
  while ((param_1 != (int *)0x0 &&
         (*(byte *)(*(int *)(*(int *)(param_1[-1] + 4) + 4) + 2) != param_2))) {
    param_1 = (int *)*param_1;
  }
  return;
}

/* ============================================================================
 * address:  0x00017cac
 * name:     usb_get_dev_data_by_ep
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * usb_get_dev_data_by_ep(int *param_1,uint param_2)

{
  uint uVar1;
  
  param_1 = (int *)*param_1;
  do {
    if (param_1 == (int *)0x0) {
      return (int *)0x0;
    }
    uVar1 = 0;
    while ((uVar1 & 0xff) < (uint)*(byte *)(*(int *)(param_1[-1] + 4) + 0x1c)) {
      uVar1 = uVar1 + 1;
      if (*(byte *)(*(int *)(*(int *)(param_1[-1] + 4) + 0x20) + -4 + uVar1 * 8) == param_2) {
        return param_1 - 1;
      }
    }
    param_1 = (int *)*param_1;
  } while( true );
}

/* ============================================================================
 * address:  0x00017cd8
 * name:     lookup_result_field_4_equals_minus_16
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lookup_result_field_4_equals_minus_16(uint param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = find_transfer_slot_by_endpoint_nonzero_status(param_1);
  uVar2 = 0;
  if (iVar1 != 0) {
    if (*(int *)(iVar1 + 4) == -0x10) {
      uVar2 = 1;
    }
    else {
      uVar2 = 0;
    }
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00017cee
 * name:     patch_cdc_composite_interface_numbers
 * size:     20 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static ABI model of the interface-row callback. */
void patch_cdc_composite_interface_numbers(undefined1 *param_1,undefined1 param_2)

{
  undefined1 bVar1;

  bVar1 = (undefined1)(param_2 + 1U);
  param_1[2] = param_2;
  param_1[26] = param_2;
  param_1[37] = bVar1;
  param_1[27] = bVar1;
  param_1[-6] = param_2;
  return;
}

/* ============================================================================
 * address:  0x00017d64
 * name:     cdc_acm_config_get
 * size:     84 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void cdc_acm_config_get(int param_1,undefined4 *param_2)

{
  char cVar1;
  undefined1 uVar2;
  int iVar3;
  
  iVar3 = *(int *)(param_1 + 0x10);
  *param_2 = *(undefined4 *)(iVar3 + 0x254);
  if (*(char *)(iVar3 + 600) == '\0') {
    uVar2 = 1;
  }
  else if (*(char *)(iVar3 + 600) == '\x01') {
    uVar2 = 2;
  }
  else {
    uVar2 = 3;
  }
  *(undefined1 *)((int)param_2 + 5) = uVar2;
  uVar2 = *(undefined1 *)(iVar3 + 0x259);
  switch(uVar2) {
  case 1:
  case 2:
  case 3:
  case 4:
    break;
  default:
    uVar2 = 0;
  }
  *(undefined1 *)(param_2 + 1) = uVar2;
  cVar1 = *(char *)(iVar3 + 0x25a);
  if (cVar1 == '\x06') {
    uVar2 = 1;
  }
  else if (cVar1 == '\a') {
    uVar2 = 2;
  }
  else if (cVar1 == '\x05') {
    uVar2 = 0;
  }
  else {
    uVar2 = 3;
  }
  *(undefined1 *)((int)param_2 + 6) = uVar2;
  *(undefined1 *)((int)param_2 + 7) = 0;
  return;
}

/* ============================================================================
 * address:  0x00017dbc
 * name:     cdc_acm_fifo_read
 * size:     86 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 cdc_acm_fifo_read(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  iVar3 = *(int *)(param_1 + 0x10);
  uVar1 = ring_buf_get(*(undefined4 *)(iVar3 + 0x24c));
  iVar2 = *(int *)(iVar3 + 0x24c);
  if (*(int *)(iVar2 + 0x10) == *(int *)(iVar2 + 8)) {
    *(undefined1 *)(iVar3 + 0x49) = 0;
  }
  if ((*(char *)(iVar3 + 0x260) != '\0') &&
     (0x1ff < (uint)(*(int *)(iVar2 + 0x1c) - (*(int *)(iVar2 + 4) - *(int *)(iVar2 + 0x14))))) {
    if (*(char *)(iVar3 + 0x25e) != '\0') {
      cdc_acm_read_cb(*(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 0x20) + 0xc),0,iVar3);
    }
    *(undefined1 *)(iVar3 + 0x260) = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00017e24
 * name:     settings_load
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_load(void)

{
  return settings_load_source_callbacks_then_commit(0);
}

/* ============================================================================
 * address:  0x00017e2a
 * name:     tailcall_storage_kv_write_dispatch_with_r1_r2_zero
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_storage_kv_write_dispatch_with_r1_r2_zero(undefined4 param_1)

{
  storage_kv_write_dispatch(param_1,0,0);
  return;
}

/* ============================================================================
 * address:  0x00017e32
 * name:     settings_name_steq
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool settings_name_steq(char *param_1,int param_2,undefined4 *param_3)

{
  char cVar1;
  char *pcVar2;
  
  if (param_3 != (undefined4 *)0x0) {
    *param_3 = 0;
  }
  if (param_1 != (char *)0x0) {
    if (param_2 == 0) {
      return false;
    }
    pcVar2 = (char *)(param_2 + -1);
    do {
      pcVar2 = pcVar2 + 1;
      cVar1 = *pcVar2;
      if (cVar1 == '\0') {
        cVar1 = *param_1;
        if (cVar1 == '/') {
          if (param_3 != (undefined4 *)0x0) {
            *param_3 = param_1 + 1;
          }
        }
        else if (cVar1 != '=') {
          return cVar1 == '\0';
        }
        return true;
      }
    } while ((cVar1 == *param_1) && (param_1 = param_1 + 1, cVar1 != '='));
  }
  return false;
}

/* ============================================================================
 * address:  0x00017e7a
 * name:     settings_call_set_handler
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
settings_call_set_handler(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
            int *param_5)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 local_1c;
  
  local_1c = param_1;
  if (param_5 != (int *)0x0) {
    if ((*param_5 != 0) &&
       (iVar1 = settings_name_steq(param_1,*param_5,&local_1c,param_4,param_1), iVar1 == 0)) {
      return 0;
    }
    if ((code *)param_5[1] != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00017ee2. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar2 = (*(code *)param_5[1])(local_1c,param_2,param_3,param_4);
      return uVar2;
    }
  }
  iVar1 = settings_parse_and_lookup(param_1,&local_1c);
  if (iVar1 != 0) {
    (**(code **)(iVar1 + 8))(local_1c,param_2,param_3,param_4);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00017ee4
 * name:     settings_line_len_calc
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_line_len_calc(undefined4 param_1,int param_2)

{
  int iVar1;
  
  iVar1 = string_length((char *)param_1);
  return iVar1 + param_2 + 1;
}

/* ============================================================================
 * address:  0x00017ef2
 * name:     settings_line_raw_read
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void settings_line_raw_read(void)

{
  settings_line_raw_read_until();
  return;
}

/* ============================================================================
 * address:  0x00017f04
 * name:     settings_next_line_ctx
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_next_line_ctx(int param_1,undefined4 param_2,uint param_3,int param_4)

{
  int iVar1;
  undefined4 uStack_10;
  int local_c;
  
  *(int *)(param_1 + 4) = *(int *)(param_1 + 4) + *(int *)(param_1 + 8);
  *(undefined4 *)(param_1 + 8) = 0;
  uStack_10 = param_3;
  local_c = param_4;
  iVar1 = settings_line_raw_read(0,(int)&uStack_10 + 2,2,&local_c,param_1,param_2);
  if (iVar1 == 0) {
    if (local_c == 2) {
      *(int *)(param_1 + 4) = *(int *)(param_1 + 4) + 2;
      *(uint *)(param_1 + 8) = uStack_10 >> 0x10;
    }
    else if (local_c != 0) {
      iVar1 = -0x1d;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00017f44
 * name:     settings_line_read_cb
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
settings_line_read_cb(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 local_c;
  
  local_c = param_4;
  iVar1 = settings_line_raw_read(param_1[1],param_2,param_3,&local_c,*param_1,param_2,param_3);
  if (iVar1 != 0) {
    local_c = 0xffffffff;
  }
  return local_c;
}

/* ============================================================================
 * address:  0x00017f62
 * name:     settings_line_name_read
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void settings_line_name_read(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  settings_line_raw_read_until(0,param_1,param_2,param_3,&stack0xfffffff7,param_4,param_3,
               CONCAT13(0x3d,(int3)param_4));
  return;
}

/* ============================================================================
 * address:  0x00017f82
 * name:     settings_line_dup_check_cb
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 settings_line_dup_check_cb(undefined4 param_1,undefined4 param_2,int param_3,undefined4 *param_4)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  uint uVar5;
  int iVar6;
  uint local_34;
  undefined1 auStack_30 [16];
  
  iVar1 = compare_strings(param_1,*param_4);
  if (iVar1 == 0) {
    uVar2 = settings_line_val_get_len(param_3,param_2);
    if (param_4[2] == uVar2) {
      if (uVar2 != 0) {
        iVar6 = param_4[1];
        iVar1 = 0;
        do {
          uVar5 = uVar2;
          if (0xf < uVar2) {
            uVar5 = 0x10;
          }
          local_34 = uVar5;
          iVar3 = settings_line_raw_read(param_3 + iVar1,auStack_30,uVar5,&local_34,param_2);
          if (((iVar3 != 0) || (uVar5 != local_34)) ||
             (iVar3 = compare_byte_ranges(iVar6,auStack_30,uVar5), iVar3 != 0)) goto LAB_00017fa8;
          uVar2 = uVar2 - uVar5;
          iVar6 = iVar6 + uVar5;
          iVar1 = iVar1 + uVar5;
        } while (uVar2 != 0);
      }
      uVar4 = 1;
    }
    else {
LAB_00017fa8:
      uVar4 = 0;
    }
    param_4[3] = uVar4;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00017ffc
 * name:     zero_first_8_bytes_at_param
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void zero_first_8_bytes_at_param(undefined2 *param_1)

{
  *(undefined4 *)(param_1 + 1) = 0;
  param_1[3] = 0;
  *param_1 = 0;
  return;
}

