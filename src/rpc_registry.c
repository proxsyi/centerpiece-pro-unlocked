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
 *   - RPC response worker/encoder chain 0x1a068..0x1a6bc
 *   - input framing state machine 0x1743c and core.getLockState handler
 *   - keymap RPC method handlers (addLayer/removeLayer/setLayerBinding/etc, field group 5)
 *   - keymap.checkUnsavedChanges RPC method handler
 *   - marker-0x10 ring consumer (0x97ac) and two-level RPC registry dispatch (0x98dc/0x99f4/0x9b30)
 *   - ring consumer helpers 0x1798a/0x179c8/0x17a00
 *
 * This file groups every Ghidra-recognized function (46 found) whose entry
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
 * address:  0x00007804
 * name:     handle_update_binding_command_and_build_response
 * size:     202 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * handle_update_binding_command_and_build_response(undefined2 *param_1,int param_2)

{
  int iVar1;
  undefined1 uVar2;
  undefined2 *puVar3;
  int local_24;
  undefined4 local_20;
  undefined4 local_1c;
  
  local_24 = lookup_valid_entry_word_by_u16_key(*(undefined2 *)(param_2 + 0x18));
  puVar3 = param_1 + 1;
  if (local_24 == 0) {
    fill_bytes_with_value(puVar3,0,0x2e);
    *param_1 = 1;
    param_1[4] = 5;
    uVar2 = 2;
    param_1[6] = 2;
  }
  else {
    local_20 = *(undefined4 *)(param_2 + 0x1c);
    local_1c = *(undefined4 *)(param_2 + 0x20);
    iVar1 = lookup_record_then_match_value_pair(&local_24,local_24);
    if (-1 < iVar1) {
      iVar1 = update_binding_record_and_mark_dirty(*(undefined1 *)(param_2 + 0xc),*(undefined1 *)(param_2 + 0x10),local_24,
                           local_20,local_1c);
      if (iVar1 < 0) {
        if (iVar1 == -0x16) {
          fill_bytes_with_value(puVar3,0,0x2e);
          uVar2 = 1;
          param_1[4] = 5;
          *param_1 = 1;
          param_1[6] = 2;
          goto LAB_0000782c;
        }
        fill_bytes_with_value(puVar3,0,0x2e);
        *param_1 = 1;
        param_1[4] = 2;
      }
      else {
        dispatch_tagged_event_0x22208(DAT_000078d0,1);
        fill_bytes_with_value(puVar3,0,0x2e);
        *param_1 = 1;
        param_1[4] = 5;
      }
      param_1[6] = 2;
      return param_1;
    }
    fill_bytes_with_value(puVar3,0,0x2e);
    *param_1 = 1;
    param_1[4] = 5;
    param_1[6] = 2;
    uVar2 = 3;
  }
LAB_0000782c:
  *(undefined1 *)(param_1 + 8) = uVar2;
  return param_1;
}

/* ============================================================================
 * address:  0x000078d4
 * name:     submit_work_then_initialize_fixed_record_fields
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * submit_work_then_initialize_fixed_record_fields(undefined2 *param_1)

{
  k_work_submit(DAT_000078fc);
  fill_bytes_with_value(param_1 + 1,0,0x2e);
  param_1[4] = 5;
  *param_1 = 1;
  param_1[6] = 4;
  param_1[8] = 1;
  *(undefined1 *)(param_1 + 9) = 1;
  return param_1;
}

/* ============================================================================
 * address:  0x00007994
 * name:     allocate_slot_and_build_result_record
 * size:     164 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * allocate_slot_and_build_result_record(undefined2 *param_1)

{
  uint uVar1;
  undefined4 uVar2;
  undefined1 uVar3;
  undefined1 *puVar4;
  undefined2 uVar5;
  undefined4 uVar6;
  undefined1 *puVar7;
  undefined1 *puVar8;
  undefined4 local_40;
  uint local_3c;
  undefined4 local_38;
  
  fill_bytes_with_value(&local_40,0,0x20);
  uVar1 = assign_first_unused_index_to_free_slot();
  if ((int)uVar1 < 0) {
    uVar6 = 0;
    puVar7 = (undefined1 *)0x0;
    if (uVar1 == 0xffffffe4) {
      uVar3 = 2;
    }
    else {
      uVar3 = 1;
    }
    uVar2 = 0;
    uVar5 = 2;
    local_3c = CONCAT31(local_3c._1_3_,uVar3);
    puVar4 = puVar7;
    puVar8 = puVar7;
  }
  else {
    uVar2 = read_u8_at_0x20009bff_plus_index_or_0xff(uVar1 & 0xff);
    puVar7 = DAT_00007a3c;
    uVar6 = DAT_00007a38;
    *DAT_00007a3c = (char)uVar2;
    uVar5 = 1;
    local_3c = uVar1;
    dispatch_tagged_event_0x22208(uVar6,1);
    puVar4 = (undefined1 *)0x1;
    uVar6 = DAT_00007a40;
    puVar8 = DAT_00007a44;
  }
  fill_bytes_with_value(param_1 + 1,0,0xe);
  *param_1 = 1;
  param_1[4] = 5;
  local_40 = CONCAT22(local_40._2_2_,uVar5);
  local_38 = CONCAT31(local_38._1_3_,(char)puVar4);
  param_1[6] = 9;
  *(undefined4 *)(param_1 + 8) = local_40;
  *(uint *)(param_1 + 10) = local_3c;
  *(undefined4 *)(param_1 + 0xc) = local_38;
  *(undefined4 *)(param_1 + 0xe) = uVar2;
  *(undefined1 **)(param_1 + 0x10) = puVar8;
  *(undefined1 **)(param_1 + 0x12) = puVar7;
  *(undefined4 *)(param_1 + 0x14) = uVar6;
  *(undefined1 **)(param_1 + 0x16) = puVar7;
  return param_1;
}

/* ============================================================================
 * address:  0x00009704
 * name:     write_escaped_bytes_to_ring_buffer_and_call_chunk_handler
 * size:     160 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int write_escaped_bytes_to_ring_buffer_and_call_chunk_handler(int param_1,byte *param_2,uint param_3)

{
  byte bVar1;
  byte *pbVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  int local_1c;
  code *pcVar9;
  bool bVar10;

  uVar3 = 0;
  bVar10 = false;
  do {
    uVar4 = 0;
    uVar5 = 0;
    uVar6 = 0;
    uVar7 = ring_buf_put_claim((int *)0x20000c10,&local_1c,param_3 - uVar3);
    if (uVar7 != 0) {
      pbVar2 = (byte *)local_1c;
      while ((uVar6 < uVar7) && (uVar4 < uVar7)) {
        bVar1 = param_2[uVar3 + uVar6];
        uVar6 = uVar6 + 1;
        if ((bVar1 >= 0xab) && (bVar1 <= 0xad) && !bVar10) {
          pbVar2[uVar4] = 0xac;
          uVar4 = uVar4 + 1;
          uVar5 = uVar5 + 1;
          if (uVar4 >= uVar7) {
            bVar10 = true;
            break;
          }
        }
        pbVar2[uVar4] = bVar1;
        uVar4 = uVar4 + 1;
        bVar10 = false;
      }
      ring_buf_put_finish((int *)0x20000c10,uVar4);
      uVar3 = uVar3 + (uVar4 - uVar5);
      iVar8 = *(int *)0x20007360;
      pcVar9 = *(code **)(iVar8 + 8);
      (*pcVar9)((int *)0x20000c10,uVar4,0,*(undefined4 *)(param_1 + 4));
    }
  } while (param_3 > uVar3);
  return 1;
}

/* ============================================================================
 * address:  0x000097ac
 * name:     copy_accepted_ring_buffer_bytes_waiting_for_input
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 copy_accepted_ring_buffer_bytes_waiting_for_input(int param_1,int param_2,uint param_3)

{
  undefined4 uVar1;
  byte *pbVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  int iVar6;
  int local_2c;
  uint claimed_count;
  uint state_byte;
  
  pbVar2 = DAT_00009834;
  uVar1 = DAT_00009830;
  uVar5 = 0;
  local_2c = param_2;
  while( true ) {
    claimed_count = ring_buf_get_claim(uVar1,&local_2c,param_3);
    iVar3 = claimed_count;
    if (iVar3 == 0) {
      /* r1 is the preserved local_2c pointer; the raw callee ignores it. */
      z_impl_k_sem_take(DAT_0000982c,&local_2c,0xffffffff,0xffffffff);
    }
    else {
      iVar6 = 0;
      do {
        iVar4 = advance_handshake_state_by_code(pbVar2,*(undefined1 *)(local_2c + iVar6));
        if (iVar4 != 0) {
          *(undefined1 *)(param_2 + uVar5) = *(undefined1 *)(local_2c + iVar6);
          uVar5 = uVar5 + 1;
        }
        iVar6 = iVar6 + 1;
      } while (iVar3 != iVar6);
    }
    ring_buf_get_finish(uVar1,iVar3);
    state_byte = (uint)*pbVar2;
    if (param_3 <= uVar5) break;
    if (state_byte == 4) {
LAB_00009808:
      *(undefined4 *)(param_1 + 8) = 0;
      return 0;
    }
  }
  if (state_byte != 4) {
    return 1;
  }
  goto LAB_00009808;
}

/* ============================================================================
 * address:  0x00009838
 * name:     log_ring_buffer_markers_around_field_serialization
 * size:     144 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void log_ring_buffer_markers_around_field_serialization(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  code *pcVar4;
  undefined1 local_29;
  undefined4 local_28;
  undefined4 uStack_24;
  undefined4 local_20;
  undefined4 uStack_1c;
  
  piVar1 = DAT_000098c8;
  z_impl_k_mutex_lock(DAT_000098cc,-1LL);
  if (*piVar1 != 0) {
    pcVar4 = *(code **)(*piVar1 + 4);
    uVar2 = 0;
    if (pcVar4 != (code *)0x0) {
      uVar2 = (*pcVar4)();
    }
    local_28 = DAT_000098d0;
    local_20 = 0xffffffff;
    uStack_1c = 0;
    local_29 = 0xab;
    uStack_24 = uVar2;
    ring_buf_put(DAT_000098d4,&local_29,1);
    (**(code **)(*piVar1 + 8))(DAT_000098d4,1,0,uVar2);
    iVar3 = serialize_all_fields_or_dispatch_nested_handlers(&local_28,DAT_000098d8,param_1);
    if (iVar3 == 0) {
      return;
    }
    local_29 = 0xad;
    ring_buf_put(DAT_000098d4,&local_29,1);
    (**(code **)(*piVar1 + 8))(DAT_000098d4,1,1,uVar2);
  }
  z_impl_k_mutex_unlock(DAT_000098cc);
  return;
}

/* ============================================================================
 * address:  0x000098dc
 * name:     rpc_command_processing_loop
 * size:     156 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void rpc_command_processing_loop(void)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 *puVar4;
  undefined4 local_a8;
  undefined4 uStack_a4;
  undefined4 uStack_a0;
  undefined4 local_9c;
  char local_98;
  undefined4 local_78;
  undefined4 uStack_74;
  undefined4 local_70;
  undefined4 local_6c;
  undefined4 local_68;
  undefined4 uStack_64;
  undefined4 uStack_60;
  undefined4 uStack_5c;
  undefined4 local_58;
  undefined4 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 local_48;
  undefined4 local_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 local_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  undefined4 local_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  
  uVar2 = DAT_00009988;
  puVar1 = DAT_00009978;
  do {
    do {
      local_a8 = *puVar1;
      uStack_a4 = puVar1[1];
      uStack_a0 = puVar1[2];
      local_48 = local_a8;
      local_44 = uStack_a4;
      uStack_40 = uStack_a0;
      fill_bytes_with_value(&local_9c,0,0x24);
      iVar3 = tailcall_1a4ac_with_r3_zero(&local_a8,uVar2,&local_9c);
      *DAT_0000997c = 0;
    } while (iVar3 == 0);
    no_op_return_0x17484();
    for (puVar4 = DAT_00009980; puVar4 < DAT_00009984; puVar4 = puVar4 + 3) {
      if (*(char *)(puVar4 + 2) == local_98) {
        (*(code *)*puVar4)(&local_48,puVar4,&local_9c);
        local_44 = local_9c;
        local_78 = local_48;
        uStack_74 = local_9c;
        local_70 = uStack_40;
        local_6c = uStack_3c;
        local_68 = local_38;
        uStack_64 = uStack_34;
        uStack_60 = uStack_30;
        uStack_5c = uStack_2c;
        local_58 = local_28;
        uStack_54 = uStack_24;
        uStack_50 = uStack_20;
        uStack_4c = uStack_1c;
        goto LAB_0000996c;
      }
    }
    fill_bytes_with_value((int)&local_78 + 2,0,0x2e);
    local_78 = CONCAT22(local_78._2_2_,1);
    local_70 = CONCAT22(local_70._2_2_,2);
    local_6c = CONCAT13(local_6c._3_1_,0x20002);
LAB_0000996c:
    log_ring_buffer_markers_around_field_serialization(&local_78);
  } while( true );
}

/* ============================================================================
 * address:  0x0000998c
 * name:     lock_and_evict_mismatched_cached_object
 * size:     86 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lock_and_evict_mismatched_cached_object(uint param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 *puVar1;
  undefined4 extraout_r1;
  byte *pbVar2;
  byte *pbVar3;
  uint uVar4;
  uint local_18;
  undefined4 uStack_14;
  undefined4 uStack_10;
  
  local_18 = param_1;
  uStack_14 = param_2;
  uStack_10 = param_3;
  zero_two_u32s_at_param(&local_18);
  puVar1 = DAT_000099e4;
  uVar4 = local_18 & 0xff;
  z_impl_k_mutex_lock(DAT_000099e8,-1LL);
  pbVar2 = (byte *)*puVar1;
  pbVar3 = DAT_000099ec;
  if (pbVar2 != (byte *)0x0) {
    if (*pbVar2 == uVar4) goto LAB_000099d2;
    if (*(code **)(pbVar2 + 0x10) != (code *)0x0) {
      (**(code **)(pbVar2 + 0x10))();
    }
    *puVar1 = 0;
    pbVar3 = DAT_000099ec;
  }
  for (; pbVar3 < DAT_000099f0; pbVar3 = pbVar3 + 0x14) {
    if (*pbVar3 == uVar4) {
      *puVar1 = pbVar3;
      if (*(code **)(pbVar3 + 0xc) != (code *)0x0) {
        (**(code **)(pbVar3 + 0xc))();
      }
      break;
    }
  }
LAB_000099d2:
  z_impl_k_mutex_unlock(DAT_000099e8);
  return;
}

/* ============================================================================
 * address:  0x000099f4
 * name:     scan_8byte_key_table_and_update_12byte_rows
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint scan_8byte_key_table_and_update_12byte_rows(void)

{
  uint r0 = 0;
  uint r1 = 0x0002562c;
  uint r2 = 0;
  uint r3 = 0;
  uint r4 = 0xffffffff;
  uint r5;
  uint r6 = 0x000256b4;
  uint r7 = r1;
  uint ip = 0x20001900;
  uint lr;

L_00009a08:
  if (r1 < r6) goto L_00009a28;
  if (r2 == 0) goto L_00009a20;
  r3 = 0x000256bb;
  r1 = 0x00025625;
  r3 = r3 - r7;
  r3 = r3 >> 3;
  if (r1 > r6) r3 = 0;
  r3 = r3 - 1;
  *(volatile undefined2 *)(r2 + 6) = (undefined2)r3;

L_00009a20:
  lock_and_evict_mismatched_cached_object(r0,r1,r2);
  r0 = 0;
  return r0;

L_00009a28:
  r5 = *(volatile byte *)(r1 + 4);
  r3 = 0x200018dc;
L_00009a2c:
  if (r3 < ip) goto L_00009a44;
  r3 = 0;
L_00009a32:
  if (r4 != 0xffffffff) goto L_00009a50;
  *(volatile undefined2 *)(r3 + 4) = (undefined2)r0;
  r4 = r5;
  r2 = r3;
  r0 = r0 + 1;
  r1 = r1 + 8;
  goto L_00009a08;

L_00009a3a:
  r4 = r5;
  r2 = r3;
  r0 = r0 + 1;
  r1 = r1 + 8;
  goto L_00009a08;

L_00009a44:
  lr = *(volatile byte *)(r3 + 8);
  if (lr == r5) goto L_00009a32;
  r3 = r3 + 12;
  goto L_00009a2c;

L_00009a50:
  if (r5 == r4) goto L_00009a3a;
  if (r2 == 0) goto L_00009a3a;
  r4 = (ushort)r0;
  lr = r4 - 1;
  *(volatile undefined2 *)(r2 + 6) = (undefined2)lr;
  *(volatile undefined2 *)(r3 + 4) = (undefined2)r4;
  goto L_00009a3a;
}

/* ============================================================================
 * address:  0x00009a80
 * name:     dispatch_tagged_event_0x22208
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Earlier decompilation showed this as void(void) with no visible inputs
 * (matching Ghidra's default register-propagation gap for r0/r1 when a
 * function's own body never reads an incoming argument through a named
 * local). Raw Thumb bytes build a 16-byte local record keyed by the literal
 * 0x22208 and echo both incoming arguments (param_1 at +8, param_2 at +12,
 * truncated to 16 bits) before calling the already-cataloged
 * scan_keyed_callback_entries_from_zero_index, which looks up a registered
 * handler keyed on 0x22208 and invokes it with this record's address,
 * letting the handler read back param_1/param_2. All three known call
 * sites in rpc_registry.c and the Round 189/194 keymap callers pass two
 * plain arguments, confirming this corrected two-argument ABI. */

int dispatch_tagged_event_0x22208(int param_1,ushort param_2)

{
  undefined4 local_14;
  undefined4 local_10;
  undefined4 local_c;
  undefined2 local_8;

  local_14 = 0x22208;
  local_10 = 0;
  local_c = param_1;
  local_8 = param_2;
  return scan_keyed_callback_entries_from_zero_index(&local_14);
}

/* ============================================================================
 * address:  0x00009aac
 * name:     route_event_by_cached_object_type
 * size:     118 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 route_event_by_cached_object_type(undefined4 *param_1)

{
  undefined *puVar1;
  int iVar2;
  int *piVar4;
  undefined4 *puVar3;
  undefined4 local_50;
  uint local_4c;
  undefined4 local_48;
  undefined4 local_44;
  undefined2 local_40;
  
  piVar4 = pointer_plus_8_if_word0_eq_0x20c68((int *)param_1);
  puVar1 = PTR_DAT_00009b2c;
  if (piVar4 == (int *)0x0) {
    if ((undefined *)*param_1 == PTR_DAT_00009b24) {
      fill_bytes_with_value((int)&local_48 + 2,0,0x2e);
      local_44 = param_1[2];
      local_48 = CONCAT22(local_48._2_2_,2);
      local_40 = *(undefined2 *)(param_1 + 3);
      log_ring_buffer_markers_around_field_serialization(&local_48);
    }
    else {
      local_4c = local_4c & 0xffffff00;
      local_50 = 0;
      puVar3 = (undefined4 *)PTR_DAT_00009b28;
      do {
        if (puVar1 <= puVar3) {
          return 0;
        }
        iVar2 = (*(code *)*puVar3)(param_1,&local_50);
        puVar3 = puVar3 + 1;
      } while (iVar2 < 0);
      local_44 = CONCAT22(local_44._2_2_,(short)local_4c);
      local_48 = local_50;
      dispatch_tagged_event_0x22208(local_50,local_44);
    }
  }
  else {
    lock_and_evict_mismatched_cached_object((uint)piVar4,(undefined4)piVar4,*param_1);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00009b30
 * name:     dispatch_command_by_opcode_table_scan
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * dispatch_command_by_opcode_table_scan(undefined2 *param_1,int param_2,undefined4 param_3,uint param_4)

{
  int iVar1;
  int iVar2;
  undefined1 uVar3;
  uint uVar4;
  
  iVar1 = DAT_00009ba8;
  uVar4 = (uint)*(ushort *)(param_2 + 4);
  do {
    if ((int)(uint)*(ushort *)(param_2 + 6) < (int)uVar4) {
      fill_bytes_with_value(param_1 + 1,0,0x2e);
      *param_1 = 1;
      uVar3 = 2;
      param_1[4] = 2;
      param_1[6] = 2;
LAB_00009b8c:
      *(undefined1 *)(param_1 + 7) = uVar3;
      return param_1;
    }
    if (*(byte *)(DAT_00009ba4 + uVar4 * 8) == param_4) {
      if ((*(char *)(DAT_00009ba8 + uVar4 * 8 + 6) != '\0') || (iVar2 = read_u8_at_0x2000123b(), iVar2 == 1))
      {
        (**(code **)(iVar1 + uVar4 * 8))(param_1,param_3);
        return param_1;
      }
      fill_bytes_with_value(param_1 + 1,0,0x2e);
      uVar3 = 1;
      param_1[4] = 2;
      *param_1 = 1;
      param_1[6] = 2;
      goto LAB_00009b8c;
    }
    uVar4 = uVar4 + 1;
  } while( true );
}

/* ============================================================================
 * address:  0x00009be0
 * name:     select_r0_plus_8_if_first_word_is_0x2220c_else_zero
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * select_r0_plus_8_if_first_word_is_0x2220c_else_zero(int *param_1)

{
  if (*param_1 == DAT_00009bf0) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x00009bf4
 * name:     read_u8_at_0x2000123b
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x2000123b(void)

{
  return *DAT_00009bfc;
}

/* ============================================================================
 * address:  0x00009ef0
 * name:     z_thread_entry
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* z_thread_entry: raw Thumb ends cleanly at the bl to z_impl_k_thread_abort
 * (0x9f1a) plus nop padding; the trailing "*extraout_r1 = DAT_00009f2c;
 * return 1;" below is a Ghidra noreturn/tail-call decoding artifact that
 * spills into the next function's (store_u32_0x00022210_to_output_return_1) own bytes/literal pool and
 * is not part of this function's real control flow. Zephyr v2.7.0 and
 * v3.2.0 lib/os/thread_entry.c have an identical body under
 * CONFIG_THREAD_LOCAL_STORAGE: z_tls_current = z_current_get();
 * entry(p1,p2,p3); k_thread_abort(k_current_get()); -- matching this raw
 * sequence (z_impl_z_current_get, TLS-slot store via read_u32_at_0x20007588, blx to
 * the entry pointer, then z_impl_k_thread_abort) exactly. Sole caller
 * arm_thread_context_switch_trampoline (ARM thread context-switch trampoline) invokes it as
 * entry(param_3, 0, 0, 0), consistent with initial-thread-start usage. */
undefined4 z_thread_entry(code *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 *extraout_r1;
  undefined4 extraout_r3;
  
  z_impl_z_current_get();
  iVar1 = read_u32_at_0x20007588();
  *(undefined4 *)(iVar1 + 8) = extraout_r3;
  (*param_1)(param_2,param_3,param_4);
  z_impl_k_thread_abort(*(undefined4 *)(iVar1 + 8));
  *extraout_r1 = DAT_00009f2c;
  return 1;
}

/* ============================================================================
 * address:  0x00009f24
 * name:     store_u32_0x00022210_to_output_return_1
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_u32_0x00022210_to_output_return_1(undefined4 *param_1)

{
  *param_1 = DAT_00009f2c;
  return 1;
}

/* ============================================================================
 * address:  0x00009f30
 * name:     validate_and_transition_session_state
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Control flow encountered bad instruction data */

int validate_and_transition_session_state(int param_1,int param_2)

{
  char cVar1;
  int iVar2;
  undefined4 extraout_r3;
  int iVar3;
  undefined8 uVar4;
  
  iVar3 = *(int *)(param_1 + 0x14);
  if (iVar3 == 0) {
    iVar2 = -0x58;
  }
  else {
    uVar4 = test_context_offset14_atomic_bit6(param_1,param_2);
    iVar2 = (int)((ulonglong)uVar4 >> 0x20);
    if ((int)uVar4 == 0) {
      cVar1 = *(char *)(DAT_00009fc0 + iVar2);
      if (*(char *)(iVar3 + 0x68) == cVar1) {
        iVar2 = -0x78;
      }
      else if (*(char *)(DAT_00009fc4 + iVar2) == *(char *)(iVar3 + 0x68)) {
        iVar2 = (**(code **)(iVar3 + 0x6c))(extraout_r3);
        if (iVar2 < 0) {
          if (param_2 != 2) {
            if (param_2 != 3) {
              return iVar2;
            }
            if (iVar2 != -0x86) {
                    /* WARNING: Bad instruction - Truncating control flow here */
              halt_baddata();
            }
          }
          *(char *)(iVar3 + 0x68) = cVar1;
        }
        else {
          *(char *)(iVar3 + 0x68) = cVar1;
          if (param_2 == 2) {
                    /* WARNING: Bad instruction - Truncating control flow here */
            halt_baddata();
          }
          iVar2 = 0;
        }
      }
      else {
        iVar2 = -0x86;
      }
    }
    else {
      iVar2 = -1;
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00009fc8
 * name:     release_reference_and_run_callback_or_schedule_work
 * size:     142 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int release_reference_and_run_callback_or_schedule_work
              (undefined4 *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  char *pcVar1;
  int iVar2;
  int iVar3;
  ulonglong uVar4;
  undefined8 uVar5;
  
  uVar4 = atomic_load_word_and_test_bit((uint *)(param_1 + 0x19),5);
  pcVar1 = DAT_0000a058;
  iVar2 = 0;
  if ((int)uVar4 != 0) {
    if (*DAT_0000a058 == '\0') {
      param_2 = 0;
      uVar4 = uVar4 & 0xffffffff00000000;
    }
    else {
      uVar5 = arch_is_in_isr();
      uVar4 = thunk_z_impl_k_sem_take(param_1 + 1,(int)((ulonglong)uVar5 >> 0x20),(int)uVar5 + -1,
                                 ((int)uVar5 != 0) - 1);
      if ((int)uVar4 < 0) {
        return -0x10;
      }
    }
    iVar2 = (int)uVar4;
    if (param_1[10] == 0) {
      iVar2 = -0x78;
    }
    else {
      iVar3 = param_1[10] + -1;
      param_1[10] = iVar3;
      if (iVar3 == 0) {
        if ((param_2 == 0) || (*pcVar1 == '\0')) {
          iVar2 = (*(code *)param_1[0x1b])(*param_1,0);
          if (iVar2 < 0) {
            param_1[10] = param_1[10] + 1;
          }
          else {
            *(undefined1 *)(param_1 + 0x1a) = 1;
          }
        }
        else {
          *(undefined1 *)(param_1 + 0x1a) = 2;
          k_work_schedule(param_1 + 0xc,(int)(uVar4 >> 0x20),0,0);
        }
      }
    }
    if (*pcVar1 != '\0') {
      thunk_z_impl_k_sem_give(param_1 + 1);
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001692e
 * name:     write_optional_dereferenced_name_as_length_prefixed_field
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_optional_dereferenced_name_as_length_prefixed_field(undefined4 param_1,undefined4 param_2,undefined4 *param_3)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  
  piVar3 = (int *)*param_3;
  if (*piVar3 != 0) {
    iVar1 = write_mapped_u16_field_as_varint(param_1,param_2);
    if (iVar1 == 0) {
      return 0;
    }
    iVar1 = *piVar3;
    uVar2 = string_length(iVar1);
    uVar2 = write_length_prefixed_buffer(param_1,iVar1,uVar2);
    return uVar2;
  }
  return 1;
}

/* ============================================================================
 * address:  0x00016954
 * name:     build_status_record_from_two_predicate_checks
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * build_status_record_from_two_predicate_checks(undefined2 *param_1)

{
  int iVar1;
  int iVar2;
  undefined1 uVar3;
  
  iVar1 = check_byte_sign_then_compare_against_global_value();
  iVar2 = validate_binding_flags_and_slot_pairs();
  if (iVar1 < 1) {
    if (iVar2 < 1) {
      uVar3 = 0;
    }
    else {
      uVar3 = 1;
    }
  }
  else {
    uVar3 = 1;
  }
  fill_bytes_with_value(param_1 + 1,0,0x2e);
  *param_1 = 1;
  param_1[4] = 5;
  *(undefined1 *)(param_1 + 8) = uVar3;
  param_1[6] = 3;
  return param_1;
}

/* ============================================================================
 * address:  0x00017414
 * name:     copy_32_bytes_from_r1_minus_8_to_r0_return_r0
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * copy_32_bytes_from_r1_minus_8_to_r0_return_r0(undefined4 *param_1,undefined4 *param_2)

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
 * address:  0x0001742e
 * name:     build_record_from_classified_byte_and_dispatch
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void build_record_from_classified_byte_and_dispatch(void)

{
  undefined4 local_14;
  undefined4 local_10;
  uint local_c;
  
  local_c = classify_global_byte_by_bitmask_groups();
  local_10 = 0;
  local_c = local_c & 0xff;
  local_14 = DAT_000081d4;
  scan_keyed_callback_entries_from_zero_index(&local_14);
  return;
}

/* ============================================================================
 * address:  0x0001743c
 * name:     advance_handshake_state_by_code
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 advance_handshake_state_by_code(undefined1 *param_1,int param_2)

{
  undefined1 uVar1;
  
  switch(*param_1) {
  case 0:
  case 4:
    if (param_2 != 0xab) {
      return 0;
    }
LAB_00017460:
    uVar1 = 1;
    break;
  case 1:
    if (param_2 == 0xac) {
      uVar1 = 2;
    }
    else if (param_2 == 0xad) {
      uVar1 = 4;
    }
    else {
      if (param_2 != 0xab) {
        return 1;
      }
      uVar1 = 3;
    }
    break;
  case 2:
    *param_1 = 1;
    return 1;
  case 3:
    if (param_2 == 0xab) goto LAB_00017460;
    if (param_2 != 0xad) {
      return 0;
    }
    uVar1 = 0;
    break;
  default:
    goto switchD_00017442_default;
  }
  *param_1 = uVar1;
switchD_00017442_default:
  return 0;
}

/* ============================================================================
 * address:  0x00017484
 * name:     no_op_return_0x17484
 * size:     2 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void no_op_return_0x17484(void)

{
  return;
}

/* ============================================================================
 * address:  0x00017486
 * name:     dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x17486
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x17486(undefined2 *param_1,int param_2,
                 undefined4 param_3)

{
  dispatch_command_by_opcode_table_scan(param_1,param_2,param_3,*(byte *)(param_3 + 8));
  return param_1;
}

/* ============================================================================
 * address:  0x00017494
 * name:     write_dereferenced_name_as_length_prefixed_field
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
write_dereferenced_name_as_length_prefixed_field(undefined4 param_1,undefined4 param_2,undefined4 *param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  
  piVar3 = (int *)*param_3;
  if (*piVar3 == 0) {
    uVar2 = 1;
  }
  else {
    iVar1 = write_mapped_u16_field_as_varint(param_1,param_2);
    uVar2 = 0;
    if (iVar1 != 0) {
      iVar1 = *piVar3;
      uVar2 = string_length(iVar1);
      uVar2 = write_length_prefixed_buffer(param_1,iVar1,uVar2);
      return uVar2;
    }
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000174be
 * name:     write_struct_member_name_field_as_length_prefixed_field
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_struct_member_name_field_as_length_prefixed_field(undefined4 param_1,undefined4 param_2,int *param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = *param_3;
  iVar1 = write_mapped_u16_field_as_varint(param_1,param_2);
  if (iVar1 != 0) {
    uVar4 = *(undefined4 *)(iVar3 + 4);
    uVar2 = string_length(uVar4);
    return write_length_prefixed_buffer(param_1,uVar4,uVar2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x000174e2
 * name:     dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x174e2
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x174e2(undefined2 *param_1,int param_2,
                 undefined4 param_3)

{
  dispatch_command_by_opcode_table_scan(param_1,param_2,param_3,*(byte *)(param_3 + 8));
  return param_1;
}

/* ============================================================================
 * address:  0x000174f0
 * name:     build_status_record_from_single_byte_check
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 * build_status_record_from_single_byte_check(undefined2 *param_1)

{
  undefined1 uVar1;
  
  uVar1 = read_u8_at_0x2000123b();
  fill_bytes_with_value(param_1 + 1,0,0x2e);
  *param_1 = 1;
  param_1[4] = 3;
  *(undefined1 *)(param_1 + 8) = uVar1;
  param_1[6] = 2;
  return param_1;
}

/* ============================================================================
 * address:  0x0001798a
 * name:     ring_buf_put
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int ring_buf_put(undefined4 param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int local_1c;
  
  iVar2 = 0;
  local_1c = param_2;
  do {
    iVar1 = ring_buf_put_claim(param_1,&local_1c,param_3);
    copy_bytes(local_1c,param_2,iVar1);
    param_3 = param_3 - iVar1;
    iVar2 = iVar2 + iVar1;
    param_2 = param_2 + iVar1;
    if (param_3 == 0) break;
  } while (iVar1 != 0);
  ring_buf_put_finish(param_1,iVar2);
  return iVar2;
}

/* ============================================================================
 * address:  0x000179c8
 * name:     ring_buf_get_claim
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint ring_buf_get_claim(int *param_1,int *param_2,uint param_3)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  
  iVar5 = param_1[6];
  iVar4 = param_1[4];
  uVar1 = param_1[7];
  uVar6 = iVar4 - iVar5;
  if (uVar1 <= uVar6) {
    iVar5 = iVar5 + uVar1;
    uVar6 = uVar6 - uVar1;
  }
  uVar3 = param_1[2] - iVar4;
  if (param_3 <= (uint)(param_1[2] - iVar4)) {
    uVar3 = param_3;
  }
  uVar2 = uVar1 - uVar6;
  if (uVar3 <= uVar1 - uVar6) {
    uVar2 = uVar3;
  }
  *param_2 = *param_1 + (iVar4 - iVar5);
  param_1[4] = param_1[4] + uVar2;
  return uVar2;
}

/* ============================================================================
 * address:  0x00017a00
 * name:     ring_buf_get_finish
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 ring_buf_get_finish(int param_1,uint param_2)

{
  int iVar1;
  
  if (param_2 <= (uint)(*(int *)(param_1 + 0x10) - *(int *)(param_1 + 0x14))) {
    iVar1 = param_2 + *(int *)(param_1 + 0x14);
    *(int *)(param_1 + 0x10) = iVar1;
    *(int *)(param_1 + 0x14) = iVar1;
    if (*(uint *)(param_1 + 0x1c) <= (uint)(iVar1 - *(int *)(param_1 + 0x18))) {
      *(uint *)(param_1 + 0x18) = *(int *)(param_1 + 0x18) + *(uint *)(param_1 + 0x1c);
    }
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x0001a02e
 * name:     invoke_handler_list_entries_or_fallback
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 invoke_handler_list_entries_or_fallback(undefined4 param_1,undefined4 *param_2)

{
  int iVar1;
  int *piVar2;
  undefined1 auStack_38 [44];
  
  piVar2 = (int *)*param_2;
  while( true ) {
    if (piVar2 == (int *)0x0) {
      return 1;
    }
    if (*(code **)(*piVar2 + 4) == (code *)0x0) {
      iVar1 = thunk_initialize_40_byte_record_from_flag_selected_pointers(auStack_38,piVar2);
      if (iVar1 == 0) {
        return 0;
      }
      iVar1 = serialize_field_value_including_repeated_and_nested(param_1,auStack_38);
    }
    else {
      iVar1 = (**(code **)(*piVar2 + 4))(param_1);
    }
    if (iVar1 == 0) break;
    piVar2 = (int *)piVar2[2];
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001a068
 * name:     serialize_all_fields_or_dispatch_nested_handlers
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 serialize_all_fields_or_dispatch_nested_handlers(undefined4 param_1)

{
  int iVar1;
  undefined1 auStack_30 [22];
  byte local_1a;
  undefined4 local_14;
  
  iVar1 = thunk_zero_32_bytes_store_two_words_tailcall_0x199d0(auStack_30);
  while( true ) {
    if (iVar1 == 0) {
      return 1;
    }
    if ((local_1a & 0xf) == 10) {
      iVar1 = invoke_handler_list_entries_or_fallback(param_1,local_14);
    }
    else {
      iVar1 = serialize_field_value_including_repeated_and_nested(param_1,auStack_30);
    }
    if (iVar1 == 0) break;
    iVar1 = advance_packed_cursor_and_test_index_nonzero(auStack_30);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001a0a8
 * name:     decrement_counter_if_callback_permits
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int decrement_counter_if_callback_permits(undefined4 *param_1,undefined4 param_2)

{
  int iVar1;
  
  if ((param_1[2] == 0) || (iVar1 = (*(code *)*param_1)(param_1,param_2,1), iVar1 == 0)) {
    iVar1 = 0;
  }
  else {
    param_1[2] = param_1[2] + -1;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001a0c6
 * name:     read_varint_from_byte_stream
 * size:     186 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_varint_from_byte_stream(int param_1,uint *param_2,undefined1 *param_3)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  undefined4 uStack_1c;
  
  uStack_1c = param_2;
  iVar2 = decrement_counter_if_callback_permits(param_1,(int)&uStack_1c + 3);
  if (iVar2 == 0) {
    if ((*(int *)(param_1 + 8) == 0) && (param_3 != (undefined1 *)0x0)) {
      *param_3 = 1;
    }
LAB_0001a0e6:
    iVar2 = 0;
  }
  else {
    uVar4 = (uint)uStack_1c >> 0x18;
    if ((int)uStack_1c < 0) {
      uVar5 = 7;
      uVar4 = uVar4 & 0x7f;
LAB_0001a104:
      do {
        iVar3 = decrement_counter_if_callback_permits(param_1,(int)&uStack_1c + 3);
        if (iVar3 == 0) goto LAB_0001a0e6;
        uVar1 = (uint)uStack_1c >> 0x18;
        if (uVar5 < 0x20) {
          if (uVar5 == 0x1c) {
            if ((((uint)uStack_1c & 0x70000000) != 0) && ((uVar1 & 0x78) != 0x78))
            goto LAB_0001a0e6;
            uVar4 = uVar4 | uVar1 << 0x1c;
          }
          else {
            uVar4 = uVar4 | (uVar1 & 0x7f) << (uVar5 & 0xff);
          }
        }
        else if (uVar5 < 0x3f) {
          if (((uint)uStack_1c & 0x7f000000) != 0) {
            if ((-1 < (int)uVar4) || (uVar1 != 0xff)) goto LAB_0001a0e6;
            uVar5 = uVar5 + 7;
            goto LAB_0001a104;
          }
        }
        else {
          if (((uint)uStack_1c & 0x7f000000) != 0) {
            if (((-1 < (int)uVar4) || (uVar1 != 1)) || (uVar5 != 0x3f)) goto LAB_0001a0e6;
            break;
          }
          if (uVar5 != 0x3f) goto LAB_0001a0e6;
        }
        uVar5 = uVar5 + 7;
      } while ((int)(uVar1 << 0x18) < 0);
    }
    *param_2 = uVar4;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001a196
 * name:     tailcall_0x1a0c6_with_r2_zero
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int tailcall_0x1a0c6_with_r2_zero(int param_1,uint *param_2)

{
  return read_varint_from_byte_stream(param_1,param_2,0);
}

/* ============================================================================
 * address:  0x0001a19c
 * name:     read_tag_and_shifted_value_fields
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_tag_and_shifted_value_fields(undefined4 param_1,byte *param_2,uint *param_3,undefined1 *param_4)

{
  int iVar1;
  byte *local_14;
  uint *puStack_10;
  
  *param_4 = 0;
  *param_2 = 0;
  *param_3 = 0;
  local_14 = param_2;
  puStack_10 = param_3;
  iVar1 = read_varint_from_byte_stream(param_1,&local_14,param_4);
  if (iVar1 != 0) {
    *param_3 = (uint)local_14 >> 3;
    *param_2 = (byte)local_14 & 7;
  }
  return;
}

/* ============================================================================
 * address:  0x0001a1c4
 * name:     skip_encoded_field_by_wire_type
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int skip_encoded_field_by_wire_type(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  undefined4 local_c;
  
  local_c = param_2;
  switch(param_2) {
  case 0:
    do {
      iVar2 = write_data_in_16_byte_chunks_via_callback(param_1,&local_c,1);
      if (iVar2 == 0) {
        return 0;
      }
    } while ((char)local_c < '\0');
    break;
  case 1:
    uVar3 = 8;
    goto LAB_0001a1f0;
  case 2:
    iVar1 = tailcall_0x1a0c6_with_r2_zero(param_1,&local_c);
    iVar2 = 0;
    uVar3 = local_c;
    if (iVar1 != 0) goto LAB_0001a1f0;
    break;
  default:
    iVar2 = 0;
    break;
  case 5:
    uVar3 = 4;
LAB_0001a1f0:
    iVar2 = write_data_in_16_byte_chunks_via_callback(param_1,0,uVar3);
    return iVar2;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001a214
 * name:     read_length_delimited_subbuffer
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_length_delimited_subbuffer(undefined4 *param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined4 *local_14;
  undefined4 uStack_10;
  
  local_14 = param_2;
  uStack_10 = param_3;
  iVar1 = tailcall_0x1a0c6_with_r2_zero(param_1,&local_14);
  if (iVar1 != 0) {
    uVar2 = param_1[1];
    puVar3 = (undefined4 *)param_1[2];
    *param_2 = *param_1;
    param_2[1] = uVar2;
    param_2[2] = puVar3;
    if (local_14 <= puVar3) {
      param_2[2] = local_14;
      param_1[2] = param_1[2] - (int)local_14;
      return iVar1;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001a244
 * name:     copy_tagged_field_after_consuming_payload
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 copy_tagged_field_after_consuming_payload(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  int iVar2;
  
  if ((*(int *)(param_2 + 8) == 0) ||
     (iVar2 = write_data_in_16_byte_chunks_via_callback(param_2,0,*(int *)(param_2 + 8),param_4,param_4), iVar2 != 0)) {
    uVar1 = 1;
    *(undefined4 *)(param_1 + 4) = *(undefined4 *)(param_2 + 4);
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001a264
 * name:     read_bool_field
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_bool_field(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int local_c;
  
  local_c = param_2;
  iVar1 = tailcall_0x1a0c6_with_r2_zero(param_1,&local_c);
  if (iVar1 != 0) {
    *(bool *)param_2 = local_c != 0;
  }
  return;
}

/* ============================================================================
 * address:  0x0001a27e
 * name:     read_zigzag_signed_field
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_zigzag_signed_field(undefined4 param_1,uint *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  uint uVar2;
  uint *local_c;
  
  local_c = param_2;
  iVar1 = tailcall_0x1a0c6_with_r2_zero(param_1,&local_c);
  if (iVar1 != 0) {
    uVar2 = (uint)local_c >> 1;
    if ((int)local_c << 0x1f < 0) {
      uVar2 = ~uVar2;
    }
    *param_2 = uVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x0001a2b2
 * name:     read_value_by_field_type_tag
 * size:     506 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint read_value_by_field_type_tag(undefined4 param_1,int param_2,int param_3)

{
  short sVar1;
  int iVar2;
  uint uVar3;
  undefined4 uVar4;
  undefined2 *puVar5;
  byte bVar6;
  uint local_28;
  uint local_24 [2];
  int local_1c;
  
  bVar6 = *(byte *)(param_3 + 0x16) & 0xf;
  switch(bVar6) {
  case 0:
    if (0xfd < (param_2 - 1U & 0xff)) {
      uVar3 = read_bool_field(param_1,*(undefined4 *)(param_3 + 0x1c));
      return uVar3;
    }
    break;
  case 1:
  case 2:
  case 3:
    if ((param_2 - 1U & 0xff) < 0xfe) {
      return 0;
    }
    if (bVar6 == 2) {
      iVar2 = tailcall_0x1a0c6_with_r2_zero(param_1,local_24);
      if (iVar2 == 0) {
        return 0;
      }
      sVar1 = *(short *)(param_3 + 0x12);
      if (sVar1 != 4) {
        if (sVar1 == 2) {
          **(undefined2 **)(param_3 + 0x1c) = (short)local_24[0];
          uVar3 = local_24[0] & 0xffff;
        }
        else {
          if (sVar1 != 1) {
            return 0;
          }
          **(undefined1 **)(param_3 + 0x1c) = (char)local_24[0];
          uVar3 = local_24[0] & 0xff;
        }
        goto LAB_0001a324;
      }
    }
    else {
      if (bVar6 == 3) {
        iVar2 = read_zigzag_signed_field(param_1,local_24);
        if (iVar2 == 0) {
          return 0;
        }
      }
      else {
        iVar2 = tailcall_0x1a0c6_with_r2_zero(param_1,&local_28);
        if (iVar2 == 0) {
          return 0;
        }
        local_24[0] = local_28;
      }
      sVar1 = *(short *)(param_3 + 0x12);
      if (sVar1 != 4) {
        if (sVar1 == 2) {
          uVar3 = (uint)(short)local_24[0];
          **(short **)(param_3 + 0x1c) = (short)local_24[0];
        }
        else {
          if (sVar1 != 1) {
            return 0;
          }
          uVar3 = (uint)(char)local_24[0];
          **(char **)(param_3 + 0x1c) = (char)local_24[0];
        }
        goto LAB_0001a324;
      }
    }
    **(uint **)(param_3 + 0x1c) = local_24[0];
    uVar3 = local_24[0];
LAB_0001a324:
    return (uint)(local_24[0] == uVar3);
  case 4:
    if ((param_2 == 5) || (param_2 == 0xff)) {
      uVar4 = *(undefined4 *)(param_3 + 0x1c);
      uVar3 = write_data_in_16_byte_chunks_via_callback(param_1,&stack0xfffffff4);
      if (uVar3 != 0) {
        *(undefined4 *)uVar4 = uVar4;
      }
      return uVar3;
    }
    break;
  case 6:
    if (param_2 == 2) {
      iVar2 = tailcall_0x1a0c6_with_r2_zero(param_1,local_24);
      if (iVar2 == 0) {
        return 0;
      }
      if (((local_24[0] < 0x10000) && ((*(byte *)(param_3 + 0x16) & 0xc0) != 0x80)) &&
         (local_24[0] + 2 <= (uint)*(ushort *)(param_3 + 0x12))) {
        puVar5 = *(undefined2 **)(param_3 + 0x1c) + 1;
        **(undefined2 **)(param_3 + 0x1c) = (short)local_24[0];
LAB_0001a3c6:
        uVar3 = write_data_in_16_byte_chunks_via_callback(param_1,puVar5,local_24[0]);
        return uVar3;
      }
    }
    break;
  case 7:
    if (param_2 == 2) {
      puVar5 = *(undefined2 **)(param_3 + 0x1c);
      iVar2 = tailcall_0x1a0c6_with_r2_zero(param_1,local_24);
      if (iVar2 == 0) {
        return 0;
      }
      if (((local_24[0] != 0xffffffff) && ((*(byte *)(param_3 + 0x16) & 0xc0) != 0x80)) &&
         (local_24[0] + 1 <= (uint)*(ushort *)(param_3 + 0x12))) {
        *(undefined1 *)((int)puVar5 + local_24[0]) = 0;
        goto LAB_0001a3c6;
      }
    }
    break;
  case 8:
  case 9:
    if (((param_2 == 2) && (iVar2 = read_length_delimited_subbuffer(param_1,local_24), iVar2 != 0)) &&
       (*(int *)(param_3 + 0x24) != 0)) {
      if ((((*(byte *)(param_3 + 0x16) & 0xf) != 9) ||
          (iVar2 = *(int *)(param_3 + 0x20), iVar2 == 0)) ||
         ((*(code **)(iVar2 + -8) == (code *)0x0 ||
          ((uVar3 = (**(code **)(iVar2 + -8))(local_24,param_3,iVar2 + -4), local_1c != 0 &&
           (uVar3 != 0)))))) {
        uVar3 = decode_message_fields_and_validate_required_bitmap(local_24,*(undefined4 *)(param_3 + 0x24),
                             *(undefined4 *)(param_3 + 0x1c),
                             *(byte *)(param_3 + 0x16) < 0x40 &&
                             (*(byte *)(param_3 + 0x16) & 0x30) != 0x20);
      }
      iVar2 = copy_tagged_field_after_consuming_payload(param_1,local_24);
      if (iVar2 != 0) {
        return uVar3;
      }
    }
    break;
  case 0xb:
    if (param_2 == 2) {
      uVar3 = tailcall_0x1a0c6_with_r2_zero(param_1,local_24);
      if (uVar3 == 0) {
        return 0;
      }
      if (local_24[0] < 0x10000) {
        if (local_24[0] == 0) {
          fill_bytes_with_value(*(undefined4 *)(param_3 + 0x1c));
          return uVar3;
        }
        if (local_24[0] == *(ushort *)(param_3 + 0x12)) {
          puVar5 = *(undefined2 **)(param_3 + 0x1c);
          goto LAB_0001a3c6;
        }
      }
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001a4ac
 * name:     decode_message_fields_and_validate_required_bitmap
 * size:     528 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool decode_message_fields_and_validate_required_bitmap(int param_1,undefined4 param_2,undefined4 param_3,uint param_4)

{
  short sVar1;
  undefined1 uVar2;
  undefined4 *puVar3;
  int iVar4;
  uint *puVar5;
  int iVar6;
  ushort uVar7;
  uint uVar8;
  undefined4 *puVar9;
  uint uVar10;
  undefined4 *puVar11;
  short sVar12;
  undefined4 *puVar13;
  undefined1 local_88;
  char local_87;
  short local_86;
  undefined4 *local_84;
  uint local_80 [4];
  short local_70;
  ushort local_6c;
  ushort local_68;
  short local_64;
  byte local_62;
  undefined4 *local_5c;
  short *local_58;
  undefined1 auStack_50 [4];
  int local_4c;
  ushort local_40;
  
  local_80[0] = 0;
  local_80[1] = 0;
  local_86 = 0;
  iVar4 = zero_32_bytes_store_two_words_tailcall_0x199d0(local_80 + 2);
  if (((iVar4 == 0) || ((param_4 & 1) != 0)) || (iVar4 = clear_all_fields_including_repeated_and_nested(local_80 + 2), iVar4 != 0)) {
    puVar9 = (undefined4 *)0x0;
    sVar12 = -1;
    sVar1 = 0;
    puVar13 = puVar9;
LAB_0001a554:
    do {
      if (*(int *)(param_1 + 8) == 0) {
LAB_0001a572:
        if ((sVar12 != -1) && (local_86 != sVar1)) {
          return false;
        }
        uVar8 = (uint)*(ushort *)(local_80[2] + 0x12);
        if (uVar8 == 0) {
          return true;
        }
        if (0x3f < uVar8) {
          uVar8 = 0x40;
        }
        uVar7 = 0;
        puVar5 = local_80;
        do {
          if (uVar8 >> 5 <= (uint)uVar7) {
            if ((uVar8 & 0x1f) == 0) {
              return true;
            }
            return 0xffffffffU >> (0x20 - (uVar8 & 0x1f) & 0xff) == local_80[uVar8 >> 5];
          }
          uVar10 = *puVar5;
          uVar7 = uVar7 + 1;
          puVar5 = puVar5 + 1;
        } while (uVar10 == 0xffffffff);
        return false;
      }
      iVar4 = read_tag_and_shifted_value_fields(param_1,&local_88,&local_84,&local_87);
      puVar3 = local_84;
      if (iVar4 == 0) {
        if (local_87 == '\0') {
          return false;
        }
        goto LAB_0001a572;
      }
      if (local_84 == (undefined4 *)0x0) {
        if ((param_4 & 4) == 0) {
          return false;
        }
        goto LAB_0001a572;
      }
      iVar4 = seek_cursor_to_matching_6bit_value(local_80 + 2,local_84);
      if ((iVar4 == 0) || ((local_62 & 0xf) == 10)) {
        if (puVar9 == (undefined4 *)0x0) {
          iVar4 = seek_cursor_to_entry_kind_10(local_80 + 2);
          if (iVar4 != 0) {
            puVar13 = (undefined4 *)*local_5c;
            if (puVar13 == (undefined4 *)0x0) goto LAB_0001a522;
            puVar9 = (undefined4 *)(uint)local_68;
            goto LAB_0001a538;
          }
          if (puVar13 == (undefined4 *)0x0) {
LAB_0001a522:
            puVar9 = (undefined4 *)0xffffffff;
            goto LAB_0001a538;
          }
LAB_0001a53c:
          uVar2 = local_88;
          iVar4 = *(int *)(param_1 + 8);
          for (puVar11 = puVar13; puVar11 != (undefined4 *)0x0; puVar11 = (undefined4 *)puVar11[2])
          {
            if (*(int *)(param_1 + 8) != iVar4) goto LAB_0001a554;
            if (*(code **)*puVar11 == (code *)0x0) {
              iVar6 = initialize_40_byte_record_from_flag_selected_pointers(auStack_50,puVar11);
              if (iVar6 == 0) {
                return false;
              }
              if ((puVar3 == (undefined4 *)(uint)local_40) && (local_4c != 0)) {
                *(undefined1 *)(puVar11 + 3) = 1;
                iVar6 = read_field_value_including_repeated_and_nested(param_1,uVar2,auStack_50);
                goto LAB_0001a5dc;
              }
            }
            else {
              iVar6 = (**(code **)*puVar11)(param_1,puVar11,puVar3,uVar2);
LAB_0001a5dc:
              if (iVar6 == 0) {
                return false;
              }
            }
          }
          if (*(int *)(param_1 + 8) != iVar4) goto LAB_0001a554;
        }
        else {
LAB_0001a538:
          if (puVar9 <= puVar3) goto LAB_0001a53c;
        }
        iVar4 = skip_encoded_field_by_wire_type(param_1,local_88);
      }
      else {
        if ((local_62 & 0x30) == 0x20) {
          if (local_58 == &local_64) {
            if (local_70 != sVar12) {
              if ((sVar12 != -1) && (local_86 != sVar1)) {
                return false;
              }
              local_86 = 0;
              sVar12 = local_70;
              sVar1 = local_64;
            }
            local_58 = &local_86;
          }
        }
        else if (((local_62 & 0x30) == 0) && (local_6c < 0x40)) {
          local_80[local_6c >> 5] = 1 << (local_6c & 0x1f) | local_80[local_6c >> 5];
        }
        iVar4 = read_field_value_including_repeated_and_nested(param_1,local_88,local_80 + 2);
      }
    } while (iVar4 != 0);
  }
  return false;
}

/* ============================================================================
 * address:  0x0001a6bc
 * name:     tailcall_1a4ac_with_r3_zero
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool tailcall_1a4ac_with_r3_zero(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  return decode_message_fields_and_validate_required_bitmap(param_1,param_2,param_3,0);
}

/* ============================================================================
 * address:  0x0001a6c2
 * name:     findPll0PreDiv
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint findPll0PreDiv(void)

{
  uint uVar1;
  
  if (-1 < _DAT_40000580 << 0xc) {
    uVar1 = _DAT_40000588 & 0xff;
    if (uVar1 == 0) {
      uVar1 = 1;
    }
    return uVar1;
  }
  return 1;
}

/* ============================================================================
 * address:  0x0001a6e0
 * name:     CLOCK_SetClkDiv
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* CLOCK_SetClkDiv: NXP MCUXpresso SDK clock divider setter -- exact 52B byte match, same report */
void CLOCK_SetClkDiv(int param_1,uint param_2,int param_3)

{
  int iVar1;
  
  iVar1 = param_1 * 4;
  if (param_1 - 8U < 8) {
    param_2 = (param_2 & 0xff) << 8 | 0xff;
  }
  else {
    if (param_3 != 0) {
      *(undefined4 *)(iVar1 + 0x40000300) = 0x20000000;
    }
    if (param_2 == 0) {
      *(undefined4 *)(iVar1 + 0x40000300) = 0x40000000;
      return;
    }
    param_2 = param_2 - 1;
  }
  *(uint *)(iVar1 + 0x40000300) = param_2;
  return;
}

