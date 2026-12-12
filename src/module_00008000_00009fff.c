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
 * (bucket 0x00008000-0x00009fff). */

/* ============================================================================
 * address:  0x00008038
 * name:     lookup_valid_entry_word_by_name
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 lookup_valid_entry_word_by_name(int param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  puVar1 = DAT_00008070;
  puVar3 = DAT_0000806c;
  if (param_1 != 0) {
    for (; puVar3 < puVar1; puVar3 = puVar3 + 2) {
      iVar2 = storage_device_pointer_valid(*puVar3);
      if ((iVar2 != 0) && (iVar2 = compare_strings(*(undefined4 *)*puVar3,param_1), iVar2 == 0)) {
        return *(undefined2 *)(puVar3 + 1);
      }
    }
  }
  return 0xffff;
}

/* ============================================================================
 * address:  0x00008074
 * name:     lookup_valid_entry_word_by_u16_key
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lookup_valid_entry_word_by_u16_key(uint param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  puVar1 = DAT_000080a0;
  puVar3 = DAT_0000809c;
  while( true ) {
    if (puVar1 <= puVar3) {
      return 0;
    }
    iVar2 = storage_device_pointer_valid(*puVar3);
    if ((iVar2 != 0) && (*(ushort *)(puVar3 + 1) == param_1)) break;
    puVar3 = puVar3 + 2;
  }
  return *(undefined4 *)*puVar3;
}

/* ============================================================================
 * address:  0x000080a4
 * name:     scan_keyed_callback_entries_from_index
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int scan_keyed_callback_entries_from_index(int *param_1,uint param_2)
{
  int iVar1;
  int *piVar3;
  uint uVar2;
  uint uVar4;

  uVar4 = ((uint)(DAT_000080e8 - (int)DAT_000080e4) >> 3) & 0xffU;
  uVar2 = param_2;
  piVar3 = (int *)(DAT_000080e4 + param_2 * 8);
  do {
    if (uVar4 <= uVar2) {
      return 0;
    }
    if (*piVar3 == *param_1) {
      *(byte *)(param_1 + 1) = (byte)uVar2;
      iVar1 = (**(code **)piVar3[1])(param_1);
      if (iVar1 != 0) {
        if ((uint)(iVar1 - 1) < 2) {
          return 0;
        }
        return iVar1;
      }
    }
    uVar2 = uVar2 + 1;
    piVar3 = piVar3 + 2;
  } while (true);
}

/* ============================================================================
 * address:  0x000080ec
 * name:     find_key_pair_then_scan_callback_entries_from_one_based_index
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int find_key_pair_then_scan_callback_entries_from_one_based_index(int *param_1,int param_2)
{
  uint uVar2;
  int *piVar3;

  uVar2 = 0;
  piVar3 = DAT_00008124;
  while (true) {
    if ((int)((DAT_00008128 - (int)DAT_00008124 & 0x7ffU) >> 3) <= (int)uVar2) {
      return -0x16;
    }
    uVar2 = uVar2 + 1;
    if ((*piVar3 == *param_1) && (piVar3[1] == param_2)) {
      return scan_keyed_callback_entries_from_index(param_1,uVar2 & 0xff);
    }
    piVar3 = piVar3 + 2;
  }
}

/* ============================================================================
 * address:  0x0000812c
 * name:     find_key_pair_then_scan_callback_entries_from_zero_based_index
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int find_key_pair_then_scan_callback_entries_from_zero_based_index(int *param_1,int param_2)

{
  uint uVar2;
  int *piVar3;

  uVar2 = 0;
  piVar3 = DAT_00008164;
  while( true ) {
    if ((int)((DAT_00008168 - (int)DAT_00008164 & 0x7ffU) >> 3) <= (int)uVar2) {
      return -0x16;
    }
    if ((*piVar3 == *param_1) && (piVar3[1] == param_2)) break;
    uVar2 = uVar2 + 1;
    piVar3 = piVar3 + 2;
  }
  return scan_keyed_callback_entries_from_index(param_1,uVar2 & 0xff);
}

/* ============================================================================
 * address:  0x0000816c
 * name:     build_tagged_record_and_dispatch_to_0x16c38_variant_b
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void build_tagged_record_and_dispatch_to_0x16c38_variant_b(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  undefined4 local_40;
  undefined4 local_3c;
  undefined4 local_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  undefined4 local_28;
  undefined4 uStack_24;
  
  local_3c = 0;
  local_40 = DAT_000081a0;
  local_28 = param_5;
  uStack_24 = param_6;
  local_38 = param_1;
  uStack_34 = param_2;
  uStack_30 = param_3;
  uStack_2c = param_4;
  scan_keyed_callback_entries_from_zero_index(&local_40);
  return;
}

/* ============================================================================
 * address:  0x000081a4
 * name:     advance_if_first_word_matches
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * advance_if_first_word_matches(int *param_1)

{
  if (*param_1 == DAT_000081b4) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x0000827c
 * name:     update_indexed_counter_and_bitfields
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool update_indexed_counter_and_bitfields(uint param_1)

{
  byte bVar1;
  byte bVar2;
  uint uVar3;
  
  *(int *)(DAT_000082b4 + param_1 * 4) = *(int *)(DAT_000082b4 + param_1 * 4) + 1;
  uVar3 = 1 << (param_1 & 0xff) & 0xffU | (uint)*DAT_000082b8;
  bVar1 = *DAT_000082bc;
  *DAT_000082b8 = (byte)uVar3;
  bVar2 = *(byte *)(DAT_000082c4 + 1);
  uVar3 = uVar3 & ~(uint)bVar1 | (uint)*DAT_000082c0;
  *(char *)(DAT_000082c4 + 1) = (char)uVar3;
  return uVar3 != bVar2;
}

/* ============================================================================
 * address:  0x000082c8
 * name:     decrement_indexed_count_and_update_status
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 decrement_indexed_count_and_update_status(uint param_1)

{
  byte bVar1;
  byte *pbVar2;
  byte bVar3;
  undefined4 uVar4;
  int iVar5;
  
  iVar5 = *(int *)(DAT_00008310 + param_1 * 4);
  if (iVar5 < 1) {
    uVar4 = 0xffffffea;
  }
  else {
    iVar5 = iVar5 + -1;
    *(int *)(DAT_00008310 + param_1 * 4) = iVar5;
    pbVar2 = DAT_00008314;
    if (iVar5 == 0) {
      *DAT_00008314 = *DAT_00008314 & ~(byte)(1 << (param_1 & 0xff));
    }
    bVar1 = *(byte *)(DAT_0000831c + 1);
    bVar3 = *pbVar2 & ~*DAT_00008318 | *DAT_00008320;
    *(byte *)(DAT_0000831c + 1) = bVar3;
    uVar4 = 0;
    if (bVar3 != bVar1) {
      uVar4 = 1;
    }
  }
  return uVar4;
}

/* ============================================================================
 * address:  0x0000847c
 * name:     set_bitfield_bit_and_increment_count_or_dispatch_indexed
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: this entry's real logic had previously been inlined
 * (under the wrong, oversized extent) into the dispatcher at 0x16cea. See
 * docs/ROUND174-TAIL-CALL-DISPATCHER-SPLIT.md. */

undefined4 set_bitfield_bit_and_increment_count_or_dispatch_indexed(uint param_1)

{
  undefined4 uVar1;
  int iVar2;

  if (7 < param_1 - 0xe0) {
    if (param_1 < 0x68) {
      iVar2 = DAT_000084b0 + (uint)(ushort)((ushort)param_1 >> 3);
      *(byte *)(iVar2 + 3) = (byte)(1 << (param_1 & 7)) | *(byte *)(iVar2 + 3);
      *DAT_000084b4 = *DAT_000084b4 + '\x01';
    }
    return 0;
  }
  uVar1 = update_indexed_counter_and_bitfields(param_1 + 0x20 & 0xff);
  return uVar1;
}

/* ============================================================================
 * address:  0x000084b8
 * name:     clear_bitfield_bit_and_decrement_count_or_dispatch_indexed
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: real logic for the "clear/remove" counterpart of
 * set_bitfield_bit_and_increment_count_or_dispatch_indexed; previously
 * inlined under the dispatcher at 0x16d08. */

undefined4 clear_bitfield_bit_and_decrement_count_or_dispatch_indexed(uint param_1)

{
  undefined4 uVar1;
  int iVar3;

  if (7 < param_1 - 0xe0) {
    if (param_1 < 0x68) {
      iVar3 = DAT_000084f0 + (param_1 >> 3 & 0x1fff);
      *(byte *)(iVar3 + 3) = *(byte *)(iVar3 + 3) & ~(byte)(1 << (param_1 & 7));
      *DAT_000084f4 = *DAT_000084f4 + -1;
    }
    return 0;
  }
  uVar1 = decrement_indexed_count_and_update_status(param_1 + 0x20 & 0xff);
  return uVar1;
}

/* ============================================================================
 * address:  0x000084f8
 * name:     test_bitfield_bit_or_tailcall_0x8324
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: real logic for the "test" counterpart; previously
 * inlined under the dispatcher at 0x16d26. The in-range branch is itself a
 * tail call into test_bit_in_flag_byte_pointed_by_0x8338 (catalogued in
 * Round 175; was an open lead when this function was split in Round 174;
 * its logic was also previously misattributed to the 0x16d26 dispatcher). */

bool test_bitfield_bit_or_tailcall_0x8324(uint param_1)

{
  if (7 < param_1 - 0xe0) {
    if (0x67 < param_1) {
      return false;
    }
    return ((uint)*(byte *)(DAT_0000852c + (param_1 >> 3 & 0x1fff) + 3) & 1 << (param_1 & 7)) != 0;
  }
  return test_bit_in_flag_byte_pointed_by_0x8338(param_1);
}

/* ============================================================================
 * address:  0x00008540
 * name:     register_value_in_6slot_table_0x8570
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: previously inlined under the dispatcher at 0x16cea. */

undefined4 register_value_in_6slot_table_0x8570(uint param_1)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  int iVar4;

  iVar2 = DAT_00008570;
  if (param_1 < 0x1000) {
    iVar4 = 0;
    do {
      iVar3 = iVar2 + iVar4 * 2;
      if ((*(short *)(iVar3 + 1) == 0) &&
         (*(ushort *)(iVar3 + 1) = (ushort)param_1, param_1 != 0)) break;
      iVar4 = iVar4 + 1;
    } while (iVar4 != 6);
    uVar1 = 0;
  }
  else {
    uVar1 = 0xffffff7a;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00008574
 * name:     clear_matching_slot_in_6slot_table_0x8598
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: previously inlined under the dispatcher at 0x16d08. */

undefined4 clear_matching_slot_in_6slot_table_0x8598(uint param_1)

{
  int iVar2;
  int iVar3;
  int iVar4;

  iVar3 = DAT_00008598;
  iVar4 = 0;
  do {
    iVar2 = iVar3 + iVar4 * 2;
    iVar4 = iVar4 + 1;
    if ((uint)*(ushort *)(iVar2 + 1) == param_1) {
      *(undefined1 *)(iVar2 + 1) = 0;
      *(undefined1 *)(iVar2 + 2) = 0;
    }
  } while (iVar4 != 6);
  return 0;
}

/* ============================================================================
 * address:  0x000085ac
 * name:     test_6slot_table_for_matching_value_0x85cc
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued: previously inlined under the dispatcher at 0x16d26. */

bool test_6slot_table_for_matching_value_0x85cc(uint param_1)

{
  int iVar1;

  iVar1 = 0;
  do {
    if ((uint)*(ushort *)(DAT_000085cc + iVar1 * 2 + 1) == param_1) {
      return true;
    }
    iVar1 = iVar1 + 1;
  } while (iVar1 != 6);
  return false;
}

/* ============================================================================
 * address:  0x00008324
 * name:     test_bit_in_flag_byte_pointed_by_0x8338
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Newly catalogued (Round 175): sole known caller is the in-range tail
 * call from test_bitfield_bit_or_tailcall_0x8324 at 0x84f8, which
 * pre-computes (param+0x20)&0xff before branching here, so this function
 * receives that value directly as its own parameter and does not repeat
 * the +0x20 arithmetic. */

bool test_bit_in_flag_byte_pointed_by_0x8338(uint param_1)

{
  byte bVar1;
  uint uVar2;

  uVar2 = 1 << param_1;
  bVar1 = *(byte *)DAT_00008338;
  return (uVar2 & bVar1) == (byte)uVar2;
}

/* ============================================================================
 * address:  0x0000833c
 * name:     expand_scan_code_masks_to_indices
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 * expand_scan_code_masks_to_indices(void)

{
  byte bVar1;
  int iVar2;
  undefined1 *puVar3;
  uint uVar4;
  byte *pbVar5;
  char cVar6;
  uint uVar7;
  uint uVar8;
  
  puVar3 = DAT_000083b4;
  iVar2 = DAT_000083b0;
  uVar8 = (uint)*DAT_000083ac;
  if (uVar8 < 7) {
    *DAT_000083b4 = *(undefined1 *)(DAT_000083b0 + 1);
    cVar6 = '\0';
    *(undefined4 *)(puVar3 + 2) = 0;
    *(undefined2 *)(puVar3 + 6) = 0;
    if (uVar8 != 0) {
      uVar7 = 0;
      pbVar5 = (byte *)(iVar2 + 2);
      do {
        pbVar5 = pbVar5 + 1;
        bVar1 = *pbVar5;
        if (bVar1 != 0) {
          uVar4 = 0;
          do {
            if ((int)((uint)(bVar1 >> (uVar4 & 0xff)) << 0x1f) < 0) {
              puVar3[uVar7 + 2] = cVar6 + (char)uVar4;
              uVar7 = uVar7 + 1;
            }
            uVar4 = uVar4 + 1;
          } while (uVar4 != 8);
        }
      } while ((cVar6 != '`') && (cVar6 = cVar6 + '\b', uVar7 != uVar8));
    }
  }
  else {
    *DAT_000083b4 = *(undefined1 *)(DAT_000083b0 + 1);
    puVar3[2] = 1;
    puVar3[3] = 1;
    puVar3[4] = 1;
    puVar3[5] = 1;
    puVar3[6] = 1;
    puVar3[7] = 1;
  }
  return DAT_000083b4;
}

/* ============================================================================
 * address:  0x000083b8
 * name:     store_input_and_merge_masked_byte
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool store_input_and_merge_masked_byte(uint param_1)

{
  byte bVar1;
  int iVar2;
  
  iVar2 = DAT_000083e0;
  *DAT_000083dc = (char)param_1;
  bVar1 = *(byte *)(iVar2 + 1);
  param_1 = param_1 | (uint)*DAT_000083e8 & ~(uint)*DAT_000083e4;
  *(char *)(iVar2 + 1) = (char)param_1;
  return param_1 != bVar1;
}

/* ============================================================================
 * address:  0x000083ec
 * name:     clear_fixed_byte_and_remove_mask_bits
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool clear_fixed_byte_and_remove_mask_bits(void)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  
  *DAT_0000840c = 0;
  bVar1 = *DAT_00008410;
  bVar2 = *(byte *)(DAT_00008414 + 1);
  bVar3 = *DAT_00008418;
  *(byte *)(DAT_00008414 + 1) = bVar3 & ~bVar1;
  return (bVar3 & ~bVar1) != bVar2;
}

/* ============================================================================
 * address:  0x00008530
 * name:     zero_15_bytes_at_0x20001229
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void zero_15_bytes_at_0x20001229(void)

{
  fill_bytes_with_value(DAT_0000853c,0,0xf);
  return;
}

/* ============================================================================
 * address:  0x0000859c
 * name:     clear_three_word_global_state
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_three_word_global_state(void)

{
  undefined4 *puVar1;
  
  puVar1 = DAT_000085a8;
  *DAT_000085a8 = 0;
  puVar1[1] = 0;
  puVar1[2] = 0;
  return;
}

/* ============================================================================
 * address:  0x000085d0
 * name:     return_address_0x20001228
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_address_0x20001228(void)

{
  return DAT_000085d4;
}

/* ============================================================================
 * address:  0x000085d8
 * name:     return_address_0x2000121b
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_address_0x2000121b(void)

{
  return DAT_000085dc;
}

/* ============================================================================
 * address:  0x00008620
 * name:     write_field_by_type_via_device_dispatch
 * size:     184 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_field_by_type_via_device_dispatch(undefined4 *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 local_2c;
  undefined4 local_28;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  undefined4 local_18;
  undefined4 local_14;
  undefined4 local_10;
  undefined4 uStack_c;
  
  iVar2 = param_1[7];
  if ((*(char *)(iVar2 + 0x17) == '\0') || (*(byte *)(param_1 + 6) != 3)) {
    if (*(byte *)(param_1 + 6) - 2 < 2) {
      if (*(char *)(iVar2 + 0x15) == '\0') {
        local_18 = param_1[4];
        local_14 = param_1[5];
        local_24 = 0;
        local_20 = 0;
        local_2c = *(undefined4 *)(param_1[7] + 4);
        local_1c = *param_1;
        local_28 = param_1[1];
        find_device_write_via_callback_or_dispatch_lookup(&local_2c,local_14,0,local_1c,local_18,local_14,1);
        return;
      }
    }
    else {
      if ((*(char *)(iVar2 + 0x15) != '\0') && (*(char *)(iVar2 + 0x16) == '\0')) {
        pack_nested_field_and_dispatch_write_flag0(param_1);
      }
      puVar1 = DAT_00008698;
      local_10 = param_1[4];
      uStack_c = param_1[5];
      local_1c = 0;
      local_18 = 0;
      local_14 = *param_1;
      local_24 = *(undefined4 *)(param_1[7] + 8);
      local_20 = param_1[2];
      DAT_00008698[2] = local_10;
      puVar1[3] = uStack_c;
      *puVar1 = local_14;
      find_device_write_via_callback_or_dispatch_lookup(&local_24,uStack_c,0,local_14,local_10,uStack_c,1);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00008b40
 * name:     scan_and_cancel_matching_callback_entries
 * size:     350 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int scan_and_cancel_matching_callback_entries(void)

{
  ushort uVar1;
  ushort uVar2;
  ushort uVar3;
  undefined4 uVar4;
  ushort *puVar5;
  uint uVar6;
  uint extraout_r1;
  uint extraout_r1_00;
  uint extraout_r1_01;
  uint extraout_r1_02;
  uint extraout_r1_03;
  int iVar7;
  uint uVar8;
  int *piVar9;
  int iVar10;
  int *piVar11;
  int *piVar12;
  int iVar13;
  uint uVar14;
  uint uVar15;
  int *piVar16;
  int iVar17;
  undefined8 uVar18;
  undefined1 auStack_98 [32];
  int aiStack_78 [10];
  int local_50 [11];
  
  uVar18 = return_offset8_if_tag_equals_0x2193c_else_zero();
  uVar6 = (uint)((ulonglong)uVar18 >> 0x20);
  puVar5 = (ushort *)uVar18;
  iVar7 = 0;
  if (puVar5 != (ushort *)0x0) {
    uVar2 = puVar5[4];
    uVar14 = *(uint *)(puVar5 + 2);
    uVar3 = puVar5[5];
    uVar1 = *puVar5;
    uVar15 = (uint)uVar1;
    uVar8 = *(uint *)(puVar5 + 8);
    iVar17 = *(int *)(puVar5 + 10);
    piVar9 = local_50;
    piVar11 = aiStack_78;
    piVar16 = DAT_00008ca4;
    do {
      iVar7 = *piVar16;
      piVar12 = piVar11 + 1;
      *piVar11 = 0;
      *piVar9 = 0;
      if (iVar7 != -1) {
        iVar7 = piVar16[2];
        uVar18 = compare_strings(*(undefined4 *)(iVar7 + 8),DAT_00008ca0);
        uVar6 = (uint)((ulonglong)uVar18 >> 0x20);
        if (((((int)uVar18 != 0) || (uVar6 = piVar16[1], (uVar6 & 0xffff) != uVar14)) ||
            ((uVar6 & 0xffffff) >> 0x10 != uVar15)) || ((uint)(byte)uVar2 != uVar6 >> 0x18)) {
          if ((char)uVar3 == '\0') {
            if ((((char)piVar16[3] != '\0') && (*(byte *)(piVar16 + 0x12) == uVar15)) &&
               (piVar16[0x13] == uVar14)) {
              cancel_and_mark_byte_0d_on_minus_0x77(piVar16);
              *piVar9 = (int)piVar16;
              uVar6 = extraout_r1_03;
            }
          }
          else if ((((*(char *)(iVar7 + 6) == '\0') || (7 < uVar14 - 0xe0)) ||
                   ((uVar15 & 0xff) != 7)) &&
                  (((char)piVar16[0x12] == '\0' && (piVar16[0x13] == 0)))) {
            cancel_and_mark_byte_0d_on_minus_0x77(piVar16);
            uVar6 = piVar16[4];
            iVar7 = piVar16[5];
            if (uVar6 != 0 || iVar7 != 0) {
              if ((int)((iVar7 - iVar17) - (uint)(uVar6 < uVar8)) < 0 !=
                  (SBORROW4(iVar7,iVar17) != SBORROW4(iVar7 - iVar17,(uint)(uVar6 < uVar8)))) {
                call_17008_or_set_result_minus1_if_flag(piVar16);
                uVar6 = extraout_r1;
                goto LAB_00008bfa;
              }
            }
            iVar7 = piVar16[2];
            if (*(char *)(iVar7 + 5) != '\0') {
              *piVar11 = (int)piVar16;
            }
            uVar6 = (uint)*(byte *)(piVar16 + 3);
            if ((uVar6 != 0) && (*(char *)(iVar7 + 4) != '\0')) {
              *piVar9 = (int)piVar16;
            }
            *(char *)(piVar16 + 0x12) = (char)uVar1;
            piVar16[0x13] = uVar14;
          }
        }
      }
LAB_00008bfa:
      piVar16 = piVar16 + 0x14;
      piVar9 = piVar9 + 1;
      piVar11 = piVar12;
    } while (piVar12 != local_50);
    iVar7 = 0;
    piVar9 = aiStack_78;
    do {
      if (*piVar9 != 0) {
        pack_field_and_dispatch_write_flag1(*piVar9,uVar6,uVar8,iVar17);
        uVar6 = extraout_r1_00;
      }
      uVar4 = DAT_00008ca8;
      iVar7 = iVar7 + 1;
      piVar9 = piVar9 + 1;
    } while (iVar7 != 10);
    iVar10 = 0;
    iVar7 = 0;
    do {
      iVar13 = local_50[iVar10];
      if (iVar13 != 0) {
        if (iVar7 == 0) {
          copy_32_bytes_from_r1_minus_8_to_r0_return_r0(auStack_98,puVar5);
          find_key_pair_then_scan_callback_entries_from_one_based_index(auStack_98,uVar4);
          uVar6 = extraout_r1_01;
        }
        invalidate_and_pack_field_then_dispatch_write_flag0(iVar13,uVar6,uVar8,iVar17);
        iVar7 = 1;
        uVar6 = extraout_r1_02;
      }
      iVar10 = iVar10 + 1;
    } while (iVar10 != 10);
    iVar7 = iVar7 << 1;
  }
  return iVar7;
}

/* ============================================================================
 * address:  0x00008e28
 * name:     pointer_plus_8_if_word0_eq_0x20c68
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * pointer_plus_8_if_word0_eq_0x20c68(int *param_1)

{
  if (*param_1 == DAT_00008e38) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x00008e3c
 * name:     initialize_keymap_state_bytes
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_keymap_state_bytes(void)
{
  *(byte *)0x20009bff = 0;
  *(byte *)0x20009b87 = 0;
  *(byte *)0x20009b88 = 1;
  *(byte *)0x20009c00 = 1;
  *(byte *)0x20009c01 = 0xff;
  *(byte *)0x20009c02 = 0xff;
}

/* ============================================================================
 * address:  0x00008e5c
 * name:     copy_keymap_template_3264_bytes
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void copy_keymap_template_3264_bytes(void)
{
  copy_bytes(0x2000658c,(undefined1 *)0x20020c74,0xcc0);
}

/* The raw helper at 0x95e4 is defined below; this prototype reflects its four register inputs. */
undefined4 prepare_keyed_callback_context_and_scan_zero_index(uint,uint,undefined4,undefined4);
int copy_bytes(int,undefined1 *,int);

/* ============================================================================
 * address:  0x00008e74
 * name:     update_indexed_flag_and_dispatch_if_changed
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 update_indexed_flag_and_dispatch_if_changed(uint param_1,uint param_2)
{
  uint *puVar1;
  uint uVar2;
  uint uVar3;
  undefined8 uVar4;

  if (param_1 > 3) {
    return -22;
  }
  if ((param_1 == 0) && (param_2 == 0)) {
    return 0;
  }
  puVar1 = (uint *)0x2000735c;
  uVar2 = *puVar1;
  if (param_2 == 0) {
    uVar3 = uVar2 & ~(1U << param_1);
  }
  else {
    uVar3 = uVar2 | (1U << param_1);
  }
  *puVar1 = uVar3;
  if (uVar2 == uVar3) {
    return 0;
  }
  uVar4 = thunk_sys_clock_tick_get();
  uVar4 = __aeabi_uldivmod((int)uVar4,(int)((ulonglong)uVar4 >> 32),10,0);
  return prepare_keyed_callback_context_and_scan_zero_index(
      param_1,param_2,(undefined4)uVar4,(undefined4)((ulonglong)uVar4 >> 32));
}

/* ============================================================================
 * address:  0x00008edc
 * name:     parse_l_subpath_and_set_record_bit
 * size:     92 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 parse_l_subpath_and_set_record_bit(char *param_1,undefined4 param_2,
                                              undefined4 param_3,undefined4 param_4,
                                              undefined4 param_5)
{
  undefined4 local_14;
  uint uVar1;
  uint uVar2;
  byte *pbVar3;

  if (!settings_name_steq(param_1,(int)"l",&local_14) || (local_14 == 0)) {
    return 0;
  }
  uVar1 = parse_radix_integer_with_end_pointer((byte *)local_14,&local_14,10);
  pbVar3 = (byte *)local_14;
  if (*pbVar3 != '/') {
    return -22;
  }
  uVar2 = parse_radix_integer_with_end_pointer(pbVar3 + 1,&local_14,10);
  pbVar3 = (byte *)local_14;
  if (*pbVar3 != '\0') {
    return -22;
  }
  pbVar3 = (byte *)param_5 + (byte)uVar1 * 9 + ((byte)uVar2 >> 3);
  *pbVar3 = *pbVar3 | (byte)(1U << (uVar2 & 7));
  return 0;
}

/* ============================================================================
 * address:  0x00008f3c
 * name:     handle_settings_set_for_subtree
 * size:     268 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int handle_settings_set_for_subtree(undefined4 param_1,uint param_2,code *param_3,undefined4 param_4)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  undefined4 uVar5;
  int iVar6;
  int local_2c;
  char *local_28;
  undefined2 local_24;
  undefined2 uStack_22;
  undefined2 uStack_20;
  undefined2 local_1e;
  undefined2 uStack_1c;
  
  iVar2 = settings_name_steq(param_1,DAT_00009048,&local_2c);
  if ((iVar2 == 0) || (local_2c == 0)) {
    iVar2 = settings_name_steq(param_1,DAT_00009050,&local_2c);
    if ((iVar2 == 0) || (local_2c == 0)) {
      iVar2 = settings_name_steq(param_1,DAT_00009058,&local_2c);
      if ((iVar2 != 0) && (local_2c == 0)) {
        if (3 < param_2) {
          param_2 = 4;
        }
        iVar2 = (*param_3)(param_4,DAT_0000905c,param_2);
        if (iVar2 < 1) {
          return iVar2;
        }
        copy_bytes(DAT_00009060,DAT_0000905c,param_2);
      }
    }
    else {
      uVar4 = parse_radix_integer_with_end_pointer(local_2c,&local_28,10);
      if (*local_28 != '/') {
        return -0x16;
      }
      bVar1 = parse_radix_integer_with_end_pointer(local_28 + 1,&local_28,10);
      if (*local_28 != '\0') {
        return -0x16;
      }
      if (10 < param_2) {
        return -0x16;
      }
      if (3 < (uVar4 & 0xff)) {
        return -0x16;
      }
      if (0x43 < bVar1) {
        return -0x16;
      }
      local_24 = 0;
      uStack_22 = 0;
      uStack_20 = 0;
      local_1e = 0;
      uStack_1c = 0;
      iVar2 = (*param_3)(param_4,&local_24,param_2);
      if (iVar2 < 1) {
        return iVar2;
      }
      uVar5 = lookup_valid_entry_word_by_u16_key(local_24);
      iVar2 = DAT_00009054;
      iVar6 = (uint)bVar1 * 0xc + (uVar4 & 0xff) * 0x330;
      iVar3 = DAT_00009054 + iVar6;
      *(uint *)(iVar3 + 4) = CONCAT22(uStack_20,uStack_22);
      *(uint *)(iVar3 + 8) = CONCAT22(uStack_1c,local_1e);
      *(undefined4 *)(iVar2 + iVar6) = uVar5;
    }
  }
  else {
    bVar1 = parse_radix_integer_with_end_pointer(local_2c,&local_24,10);
    if (*(char *)CONCAT22(uStack_22,local_24) != '\0') {
      return -0x16;
    }
    iVar2 = (uint)bVar1 * 0x14 + DAT_0000904c;
    if (0x12 < param_2) {
      param_2 = 0x13;
    }
    iVar3 = (*param_3)(param_4,iVar2,param_2);
    if (iVar3 < 1) {
      return iVar3;
    }
    *(undefined1 *)(iVar2 + iVar3) = 0;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00009064
 * name:     find_byte_in_four_entry_table_or_ff
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint find_byte_in_four_entry_table_or_ff(uint param_1)

{
  byte *pbVar1;
  uint uVar2;
  
  uVar2 = 0;
  pbVar1 = DAT_00009080;
  do {
    if (*pbVar1 == param_1) {
      return uVar2 & 0xff;
    }
    uVar2 = uVar2 + 1;
    pbVar1 = pbVar1 + 1;
  } while (uVar2 != 4);
  return 0xff;
}

/* ============================================================================
 * address:  0x00009084
 * name:     read_u8_at_0x20009bff_plus_index_or_0xff
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x20009bff_plus_index_or_0xff(uint param_1)

{
  undefined1 uVar1;
  
  if (param_1 < 4) {
    uVar1 = *(undefined1 *)(DAT_00009090 + param_1);
  }
  else {
    uVar1 = 0xff;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00009094
 * name:     test_0x2000735c_mask_bit_or_zero_index
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool test_0x2000735c_mask_bit_or_zero_index(uint param_1)

{
  return test_mask_bit_or_zero_index(param_1,*DAT_0000909c);
}

/* ============================================================================
 * address:  0x000090a0
 * name:     find_highest_eligible_slot
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int find_highest_eligible_slot(void)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  bool bVar5;
  
  iVar2 = find_byte_in_four_entry_table_or_ff(0);
  iVar3 = DAT_000090d4;
  iVar4 = 3;
  while( true ) {
    if (iVar4 < iVar2) {
      return iVar2;
    }
    cVar1 = *(char *)(iVar3 + iVar4);
    if ((cVar1 != -1) &&
        (bVar5 = test_0x2000735c_mask_bit_or_zero_index((byte)cVar1), bVar5)) break;
    iVar4 = iVar4 + -1;
  }
  iVar3 = find_byte_in_four_entry_table_or_ff((byte)cVar1);
  return iVar3;
}

/* ============================================================================
 * address:  0x000090d8
 * name:     get_table_entry_pointer_for_index_0_to_3
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int get_table_entry_pointer_for_index_0_to_3(uint param_1)

{
  int iVar1;
  
  if (param_1 < 4) {
    iVar1 = DAT_000090ec + param_1 * 0x14;
  }
  else {
    iVar1 = 0;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000090f0
 * name:     get_indexed_table_entry_address_12b_stride
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int get_indexed_table_entry_address_12b_stride(uint param_1,uint param_2,undefined4 param_3)

{
  int iVar1;
  uint uVar2;
  uint local_14;
  undefined4 uStack_10;
  
  if ((((param_2 < 0x44) && (param_1 < 4)) &&
      (local_14 = param_2, uStack_10 = param_3, iVar1 = store_u32_0x20006428_to_output_return_0x44(&local_14), -1 < iVar1)) &&
     (((int)param_2 < iVar1 && (uVar2 = *(uint *)(local_14 + param_2 * 4), uVar2 < 0x44)))) {
    iVar1 = uVar2 * 0xc + param_1 * 0x330 + DAT_00009130;
  }
  else {
    iVar1 = 0;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00009134
 * name:     update_binding_record_and_mark_dirty
 * size:     128 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int update_binding_record_and_mark_dirty(uint param_1,uint param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

{
  int iVar1;
  undefined4 *puVar2;
  uint uVar3;
  uint uVar4;
  uint local_1c;
  undefined4 local_8;
  undefined4 uStack_4;
  
  if ((param_2 < 0x44) && (param_1 < 4)) {
    uVar4 = param_1;
    local_1c = param_2;
    local_8 = param_3;
    uStack_4 = param_4;
    iVar1 = store_u32_0x20006428_to_output_return_0x44(&local_1c);
    if (iVar1 < 0) {
      return iVar1;
    }
    if (((int)param_2 < iVar1) && (uVar3 = *(uint *)(local_1c + param_2 * 4), uVar3 < 0x44)) {
      puVar2 = (undefined4 *)(param_1 * 0x330 + uVar3 * 0xc + DAT_000091b4);
      iVar1 = compare_byte_ranges(puVar2,&local_8,0xc,DAT_000091b4,uVar4);
      if (iVar1 != 0) {
        iVar1 = (short)param_1 * 9 + (uVar3 >> 3);
        *(byte *)(DAT_000091b8 + iVar1) = (byte)(1 << (uVar3 & 7)) | *(byte *)(DAT_000091b8 + iVar1)
        ;
        *puVar2 = local_8;
        puVar2[1] = uStack_4;
        puVar2[2] = param_5;
      }
      return 0;
    }
  }
  return -0x16;
}

/* ============================================================================
 * address:  0x000091fc
 * name:     assign_first_unused_index_to_free_slot
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int assign_first_unused_index_to_free_slot(void)

{
  int iVar1;
  byte *pbVar2;
  byte bVar3;
  uint uVar4;
  
  uVar4 = 0;
  iVar1 = 0;
  pbVar2 = DAT_00009248;
  do {
    if (*pbVar2 == 0xff) {
      if ((uVar4 & 1) == 0) {
        bVar3 = 0;
LAB_0000922e:
        DAT_00009248[iVar1] = bVar3;
        return iVar1;
      }
      if (-1 < (int)(uVar4 << 0x1e)) {
        bVar3 = 1;
        goto LAB_0000922e;
      }
      if (-1 < (int)(uVar4 << 0x1d)) {
        bVar3 = 2;
        goto LAB_0000922e;
      }
      if (-1 < (int)(uVar4 << 0x1c)) {
        bVar3 = 3;
        goto LAB_0000922e;
      }
    }
    else {
      uVar4 = uVar4 | 1 << (uint)*pbVar2;
    }
    iVar1 = iVar1 + 1;
    pbVar2 = pbVar2 + 1;
    if (iVar1 == 4) {
      return -0x1c;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x00009308
 * name:     validate_binding_flags_and_slot_pairs
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 validate_binding_flags_and_slot_pairs(void)

{
  byte bVar1;
  int iVar2;
  byte *pbVar3;
  uint uVar4;
  char *pcVar5;
  char *pcVar6;
  
  iVar2 = 0;
  pbVar3 = DAT_00009350;
  pcVar5 = DAT_00009354;
  pcVar6 = DAT_00009358;
  while( true ) {
    bVar1 = *pbVar3;
    uVar4 = bVar1 & 1;
    while( true ) {
      if ((bVar1 & 1) != 0) {
        return 1;
      }
      uVar4 = uVar4 + 1;
      if (uVar4 == 0x44) break;
      bVar1 = pbVar3[(int)uVar4 >> 3] >> (uVar4 & 7);
    }
    if (*pcVar5 != *pcVar6) break;
    iVar2 = iVar2 + 1;
    pbVar3 = pbVar3 + 9;
    pcVar5 = pcVar5 + 1;
    pcVar6 = pcVar6 + 1;
    if (iVar2 == 4) {
      return 0;
    }
  }
  return 1;
}

/* ============================================================================
 * address:  0x0000935c
 * name:     keymap_flush_dirty_bindings
 * size:     242 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void keymap_flush_dirty_bindings(void)

{
  undefined4 *puVar1;
  uint *puVar2;
  int iVar3;
  int iVar4;
  undefined4 *puVar5;
  int iVar6;
  undefined4 *puVar7;
  byte *pbVar8;
  undefined4 uVar9;
  uint uVar10;
  undefined2 local_48;
  int local_46;
  int local_42;
  undefined1 auStack_3c [24];
  
  iVar4 = 0;
  iVar6 = DAT_00009454;
  puVar7 = DAT_00009450;
  do {
    uVar10 = 0;
    puVar5 = puVar7;
    do {
      pbVar8 = (byte *)(iVar6 + ((int)uVar10 >> 3));
      if ((int)((uint)(*(byte *)(iVar6 + ((int)uVar10 >> 3)) >> (uVar10 & 7)) << 0x1f) < 0) {
        local_48 = lookup_valid_entry_word_by_name(*puVar5);
        local_46 = puVar5[1];
        local_42 = puVar5[2];
        if (local_42 == 0) {
          if (local_46 == 0) {
            uVar9 = 2;
          }
          else {
            uVar9 = 6;
          }
        }
        else {
          uVar9 = 10;
        }
        format_into_buffer_and_terminate_at_count(auStack_3c,DAT_00009458,iVar4,uVar10);
        iVar3 = storage_kv_write_dispatch(auStack_3c,&local_48,uVar9);
        if (iVar3 < 0) {
          return;
        }
        *pbVar8 = *pbVar8 & ~(byte)(1 << (uVar10 & 7));
      }
      puVar1 = DAT_0000945c;
      uVar10 = uVar10 + 1;
      puVar5 = puVar5 + 3;
    } while (uVar10 != 0x44);
    iVar4 = iVar4 + 1;
    puVar7 = puVar7 + 0xcc;
    iVar6 = iVar6 + 9;
    if (iVar4 == 4) {
      iVar4 = storage_kv_write_dispatch(DAT_00009460,DAT_0000945c,4);
      puVar2 = DAT_0000946c;
      iVar6 = DAT_00009468;
      if (-1 < iVar4) {
        uVar10 = 0;
        *DAT_00009464 = *puVar1;
        do {
          if ((int)((*puVar2 >> (uVar10 & 0xff)) << 0x1f) < 0) {
            format_into_buffer_and_terminate_at_count(auStack_3c,DAT_00009470,uVar10);
            uVar9 = string_length(iVar6);
            iVar4 = storage_kv_write_dispatch(auStack_3c,iVar6,uVar9);
            if (iVar4 < 0) {
              return;
            }
          }
          uVar10 = uVar10 + 1;
          iVar6 = iVar6 + 0x14;
        } while (uVar10 != 4);
        *puVar2 = 0;
      }
      return;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x00009474
 * name:     clear_keymap_layer_records_after_lookup
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int clear_keymap_layer_records_after_lookup(void)
{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;

  initialize_keymap_state_bytes();
  copy_keymap_template_3264_bytes();
  iVar1 = settings_load_source_callbacks_then_commit("keymap");
  if (-1 < iVar1) {
    *(undefined4 *)0x20006588 = 0;
    puVar3 = (undefined4 *)0x20009b8b;
    iVar2 = 0;
    do {
      puVar3[0] = 0;
      puVar3[1] = 0;
      *(byte *)(puVar3 + 2) = 0;
      iVar2 = iVar2 + 1;
      puVar3 = (undefined4 *)((int)puVar3 + 9);
    } while (iVar2 != 4);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000094b0
 * name:     flush_dirty_keymap_entries_if_changed_then_reset_template
 * size:     152 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int flush_dirty_keymap_entries_if_changed_then_reset_template(void)
{
  char local_buffer[76];
  int layer;
  int entry;
  int offset;
  byte *dirty_map;

  tailcall_storage_kv_write_dispatch_with_r1_r2_zero("keymap/layer_order");
  dispatch_settings_sources_with_argument_record("keymap",parse_l_subpath_and_set_record_bit,
                                                 local_buffer + 36);
  dirty_map = (byte *)(local_buffer + 36);
  for (layer = 0; layer < 4; layer = layer + 1) {
    format_into_buffer_and_terminate_at_count((int)local_buffer,"keymap/l_n/%d",layer,0);
    tailcall_storage_kv_write_dispatch_with_r1_r2_zero(local_buffer);
    for (entry = 0; entry < 68; entry = entry + 1) {
      offset = layer * 816 + entry * 12;
      if (compare_byte_ranges((byte *)(0x2000658c + offset),
                              (int)(0x20020c74 + offset),10) != 0 &&
          (dirty_map[layer * 9 + (entry >> 3)] & (1U << (entry & 7))) != 0) {
        format_into_buffer_and_terminate_at_count((int)(local_buffer + 16),
                                                  "keymap/l/%d/%d",layer,entry);
        tailcall_storage_kv_write_dispatch_with_r1_r2_zero(local_buffer + 16);
      }
    }
  }
  initialize_keymap_state_bytes();
  copy_keymap_template_3264_bytes();
  return 0;
}

/* ============================================================================
 * address:  0x00009564
 * name:     select_and_apply_key_binding
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int select_and_apply_key_binding(undefined4 param_1,int param_2,int param_3,undefined4 param_4,undefined8 param_5)

{
  char cVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  
  if (param_3 != 0) {
    *(undefined4 *)(DAT_000095dc + param_2 * 4) = *DAT_000095d8;
  }
  iVar3 = DAT_000095e0;
  iVar2 = DAT_000095dc;
  iVar5 = 3;
  while( true ) {
    iVar4 = find_byte_in_four_entry_table_or_ff(0);
    if (iVar5 < iVar4) {
      return -0x86;
    }
    cVar1 = *(char *)(iVar3 + iVar5);
    if (((cVar1 != -1) &&
        (iVar4 = test_mask_bit_or_zero_index(cVar1,*(undefined4 *)(iVar2 + param_2 * 4)), iVar4 != 0)) &&
       (iVar4 = lookup_by_word_and_byte_then_dispatch(param_1,cVar1,param_2,param_3,param_5), iVar4 < 1)) break;
    iVar5 = iVar5 + -1;
  }
  return iVar4;
}

/* ============================================================================
 * address:  0x000095e4
 * name:     prepare_keyed_callback_context_and_scan_zero_index
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int prepare_keyed_callback_context_and_scan_zero_index(uint param_1,uint param_2,
                                                        undefined4 param_3,undefined4 param_4)
{
  int local_context[6];

  local_context[0] = 0x20001934;
  local_context[1] = 0;
  local_context[2] = param_1;
  local_context[3] = param_2;
  local_context[4] = param_3;
  local_context[5] = param_4;
  return scan_keyed_callback_entries_from_zero_index(local_context);
}

/* ============================================================================
 * address:  0x00009610
 * name:     select_r0_plus_8_if_first_word_is_0x21934_else_zero
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * select_r0_plus_8_if_first_word_is_0x21934_else_zero(int *param_1)

{
  if (*param_1 == DAT_00009620) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x00009624
 * name:     build_tagged_record_and_dispatch_to_0x16c38_variant_a
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void build_tagged_record_and_dispatch_to_0x16c38_variant_a(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,undefined4 param_6)

{
  undefined4 local_40;
  undefined4 local_3c;
  undefined4 local_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  undefined4 local_28;
  undefined4 uStack_24;
  
  local_3c = 0;
  local_40 = DAT_00009658;
  local_28 = param_5;
  uStack_24 = param_6;
  local_38 = param_1;
  uStack_34 = param_2;
  uStack_30 = param_3;
  uStack_2c = param_4;
  scan_keyed_callback_entries_from_zero_index(&local_40);
  return;
}

/* ============================================================================
 * address:  0x0000965c
 * name:     return_offset8_if_tag_equals_0x2193c_else_zero
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw-verified behavior: compares the word at *param_1 against the fixed
 * literal 0x2193c; on match returns param_1+8 (param_1+2 as an int*),
 * otherwise returns NULL. One caller, apply_tagged_record_updates_and_
 * notify_selector at 0x172ac (catalogued in Round 176; was an open lead
 * at Round 172 — see docs/ROUND176-APPLY-TAGGED-RECORD-UPDATES.md),
 * treats a non-null result as a pointer to a multi-field record. The
 * 0x2193c value itself is not independently confirmed as a type tag
 * versus a coincidental constant; only the compare-and-offset behavior
 * is asserted here. */

int * return_offset8_if_tag_equals_0x2193c_else_zero(int *param_1)

{
  if (*param_1 == DAT_0000966c) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

extern void store_byte_to_0x20001219(undefined4);
extern int k_work_submit(undefined4);
extern int usb_enable(int,uint);

/* ============================================================================
 * address:  0x00009670
 * name:     usb_enable_with_96bc_callback_pointer_normalize_nonzero_to_minus22
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int usb_enable_with_96bc_callback_pointer_normalize_nonzero_to_minus22(undefined4 param_1,uint param_2)

{
  int iVar1;

  (void)param_1;
  iVar1 = usb_enable(0x96bd,param_2);
  if (iVar1 != 0) {
    return -0x16;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00009688
 * name:     read_u8_at_0x2000123a
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x2000123a(void)

{
  return *DAT_00009690;
}

/* ============================================================================
 * address:  0x00009694
 * name:     classify_global_byte_by_bitmask_groups
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint classify_global_byte_by_bitmask_groups(void)

{
  uint uVar1;
  uint uVar2;
  
  uVar1 = 1;
  if (*DAT_000096b8 < 0xc) {
    uVar2 = 1 << (uint)*DAT_000096b8;
    if ((uVar2 & 0x668) == 0) {
      return (uVar2 & 0x810) == 0;
    }
    uVar1 = 2;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000096bc
 * name:     update_usb_event_state_and_submit_work
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int update_usb_event_state_and_submit_work(undefined4 param_1)

{
  uint uVar1;
  byte bVar2;

  if (param_1 == 10) {
    return 10;
  }
  if (param_1 == 1) {
    store_byte_to_0x20001219(param_1);
  }
  *(byte *)0x2000123a = (byte)param_1;
  uVar1 = classify_global_byte_by_bitmask_groups();
  if (uVar1 == 2) {
    bVar2 = *(byte *)0x20009c03;
    if (param_1 == 3) {
      bVar2 = bVar2 | 1;
    }
  }
  else {
    bVar2 = 0;
  }
  *(byte *)0x20009c03 = bVar2;
  return k_work_submit(0x20000c00);
}

