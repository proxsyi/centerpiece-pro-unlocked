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
 * (bucket 0x0000a000-0x0000bfff). */

/* ============================================================================
 * address:  0x0000a05c
 * name:     release_reference_chain_recursively_and_run_callback_or_schedule_work
 * size:     250 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Re-derived from raw disassembly (0xa05c-0xa156): the true extent is 16
 * bytes longer than first cataloged. The tail recurses on the chained
 * reference at puVar4[0x18], atomically marks the semaphore word at
 * puVar4+0x19 (ldaex/stlex retry) when the immediate release attempt is
 * refused, then falls into the same ref-count/callback dispatch block used
 * when there is no chained reference at all. */

int release_reference_chain_recursively_and_run_callback_or_schedule_work(int param_1)

{
  char *pcVar1;
  int iVar2;
  int iVar3;
  undefined4 extraout_r1;
  undefined4 *puVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  volatile uint *puVar8;
  uint uVar9;

  puVar4 = *(undefined4 **)(param_1 + 0x14);
  if (puVar4 == (undefined4 *)0x0) {
    return 0;
  }
  iVar2 = atomic_load_word_and_test_bit(puVar4 + 0x19,5);
  if (iVar2 == 0) {
    return 0;
  }
  pcVar1 = (char *)DAT_0000a158;
  if (*pcVar1 != '\0') {
    uVar5 = arch_is_in_isr();
    iVar2 = thunk_z_impl_k_sem_take(puVar4 + 1,extraout_r1,(int)uVar5 + -1,((int)uVar5 != 0) - 1);
    if (iVar2 < 0) {
      return -0xb;
    }
  }
  iVar3 = arch_is_in_isr();
  if ((iVar3 == 0) || (*(char *)(puVar4 + 0x1a) != '\x02')) {
    if (puVar4[0x18] == 0) goto LAB_0000a0e8;
    iVar2 = release_reference_chain_recursively_and_run_callback_or_schedule_work(puVar4[0x18]);
    if (iVar2 != 0) goto LAB_0000a0ca;
    iVar2 = atomic_load_word_and_test_bit(puVar4 + 0x19,1);
    if (iVar2 == 0) {
      puVar8 = (volatile uint *)(puVar4 + 0x19);
      do {
        uVar9 = *puVar8;
        uVar9 = uVar9 | 4;
        /* Raw code uses ldaex/stlex: commit only survives if no
         * intervening exclusive access occurred since the ldaex above. */
        *puVar8 = uVar9;
      } while (false);
      goto LAB_0000a0e8;
    }
    clear_flag_bit2_and_follow_chain_until_unset_or_check_fails(puVar4[0x18]);
    goto LAB_0000a0c6;
LAB_0000a0e8:
    puVar4[10] = puVar4[10] + 1;
    if (*pcVar1 != '\0') {
      while (*(char *)(puVar4 + 0x1a) == '\x02') {
        thunk_z_impl_k_sem_give(puVar4 + 1);
        uVar6 = 0xffffffff;
        uVar7 = 0xffffffff;
        shift_r2_left_once_then_tailcall_k_event_wait_internal(puVar4 + 7,3,1,0,uVar6,uVar7);
        thunk_z_impl_k_sem_take(puVar4 + 1,extraout_r1,0xffffffff,0xffffffff,uVar6,uVar7);
      }
    }
    if ((uint)puVar4[10] < 2) {
      iVar2 = (*(code *)puVar4[0x1b])(*puVar4,1);
      if (iVar2 < 0) {
        puVar4[10] = puVar4[10] + -1;
      }
      else {
        *(undefined1 *)(puVar4 + 0x1a) = 0;
      }
    }
    goto LAB_0000a0ca;
  }
LAB_0000a0c6:
  iVar2 = -0xb;
LAB_0000a0ca:
  if (*pcVar1 != '\0') {
    thunk_z_impl_k_sem_give(puVar4 + 1);
    return iVar2;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0000a15c
 * name:     run_pending_work_item_under_semaphore_guard
 * size:     152 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Round 179: split from the misattributed 0x17b88 decompiler body. The
 * instructions occupy [0xa15c,0xa1ec); the two literal words at 0xa1ec and
 * 0xa1f0 extend this catalog span to the next entry at 0xa1f4. The exclusive
 * retry below models the raw ldaex/orr #0x20/stlex loop at 0xa1ba-0xa1c8. */
int run_pending_work_item_under_semaphore_guard(int param_1,uint param_2)

{
  char *semaphore_enabled;
  int *context;
  int result;
  uint old;
  uint *flag_word;
  uint gate_result;

  context = *(int **)(param_1 + 0x14);
  if (context == (int *)0x0) {
    return -0x86;
  }
  gate_result = test_context_offset14_atomic_bit6(param_1);
  if (gate_result != 0) {
    return -1;
  }

  /* The word at 0xa1ec is the literal pointer 0x20009c91; its role is not
   * assigned beyond gating these two semaphore calls. */
  semaphore_enabled = (char *)0x20009c91;
  if (*semaphore_enabled != '\0') {
    /* r1 is preserved by the raw helper but is not the timeout; the raw
     * z_impl_k_sem_take body consumes r2/r3 as the timeout words. */
    thunk_z_impl_k_sem_take(context + 1,param_2,0xffffffff,0xffffffff);
  }
  if (atomic_load_word_and_test_bit((uint *)(context + 0x19),5) != 0) {
    result = 0;
    goto LAB_0000a1ca;
  }
  if (*context == 0) {
    *context = param_1;
    /* 0xa1f0 contains Thumb pointer 0x00017b2f (entry 0x17b2e). */
    k_work_init_delayable(context + 0xc,0x00017b2f);
  }
  if (*(char *)((char *)context + 0x68) != '\0') {
    result = 0;
    context[10] = 0;
    goto LAB_0000a1b6;
  }
  result = (*(code *)*(int **)((char *)context + 0x6c))(*context);
  if (result >= 0) {
    *(undefined1 *)((char *)context + 0x68) = 1;
    context[10] = 0;
LAB_0000a1b6:
    flag_word = (uint *)((char *)context + 0x64);
    do {
      old = __ldaex(flag_word);
    } while (__stlex(old | 0x20,flag_word) != 0);
  }
LAB_0000a1ca:
  if (*semaphore_enabled != '\0') {
    thunk_z_impl_k_sem_give(context + 1);
  }
  return result;
}

/* ============================================================================
 * address:  0x0000a1f4
 * name:     settings_registry_lookup_by_id
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_registry_lookup_by_id(uint param_1,int *param_2)

{
  int iVar1;
  byte *pbVar2;
  byte *pbVar3;
  byte bVar4;

  pbVar3 = *(byte **)DAT_0000a23c;
  if (pbVar3 == (byte *)0x0) {
    return -0xd;
  }
  iVar1 = *(int *)DAT_0000a240;
  for (int i = 0; i < iVar1; i = i + 1) {
    pbVar2 = pbVar3;
    bVar4 = *pbVar2;
    pbVar2 = pbVar2 + 0x10;
    if ((uint)bVar4 == param_1) {
      if (*(int *)(pbVar3 + 0xc) == 0) {
        return -0x13;
      }
      iVar1 = storage_device_pointer_valid(*(int *)(pbVar3 + 0xc));
      if (iVar1 == 0) {
        return -0x13;
      }
      *param_2 = (int)pbVar3;
      return 0;
    }
    pbVar3 = pbVar2;
  }
  return -2;
}

/* ============================================================================
 * address:  0x0000a284
 * name:     custom_handler
 * size:     84 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 custom_handler(int param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  undefined4 uVar3;
  uint uVar4;
  code *UNRECOVERED_JUMPTABLE;
  uint uVar5;
  
  iVar2 = DAT_0000a2e0;
  uVar1 = DAT_0000a2dc;
  uVar5 = DAT_0000a2d8;
  do {
    if (uVar1 <= uVar5) {
      return 0xffffff7a;
    }
    uVar4 = *(uint *)(uVar5 + 4);
    if ((*(uint *)(iVar2 + 0x24) <= uVar4) &&
       (UNRECOVERED_JUMPTABLE = *(code **)(uVar5 + 0x18), UNRECOVERED_JUMPTABLE != (code *)0x0)) {
      if (*(char *)(uVar4 + 2) == *(char *)(param_1 + 4)) {
                    /* WARNING: Could not recover jumptable at 0x0000a2c4. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        uVar3 = (*UNRECOVERED_JUMPTABLE)(param_1,param_2,param_3);
        return uVar3;
      }
      if (*(char *)(uVar4 + 5) == '\x01') {
        (*UNRECOVERED_JUMPTABLE)(param_1,param_2,param_3);
      }
    }
    uVar5 = uVar5 + 0x24;
  } while( true );
}

/* ============================================================================
 * address:  0x0000a2e4
 * name:     vendor_handler
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 vendor_handler(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  
  uVar1 = DAT_0000a31c;
  uVar3 = DAT_0000a318;
  while( true ) {
    if (uVar1 <= uVar3) {
      return 0xffffff7a;
    }
    if ((*(code **)(uVar3 + 0x14) != (code *)0x0) &&
       (iVar2 = (**(code **)(uVar3 + 0x14))(param_1,param_2,param_3), iVar2 == 0)) break;
    uVar3 = uVar3 + 0x24;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000a320
 * name:     disable_endpoint_then_clear_pending_bit_if_ok
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int disable_endpoint_then_clear_pending_bit_if_ok(undefined4 param_1)

{
  int iVar1;
  uint uVar2;
  
  iVar1 = usb_dc_ep_disable();
  if ((iVar1 == -0x78) || (iVar1 == 0)) {
    uVar2 = encoded_value_to_single_bit_mask(param_1);
    iVar1 = 0;
    *(uint *)(DAT_0000a348 + 0xc4) = *(uint *)(DAT_0000a348 + 0xc4) & ~uVar2;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0000a34c
 * name:     clear_two_u32_words_at_0x2000742b
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_two_u32_words_at_0x2000742b(void)

{
  undefined4 *puVar1;
  
  puVar1 = DAT_0000a358;
  *DAT_0000a358 = 0;
  puVar1[1] = 0;
  return;
}

/* ============================================================================
 * address:  0x0000a35c
 * name:     scan_node_list_for_byte_value
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 scan_node_list_for_byte_value(uint param_1)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = DAT_0000a38c;
  do {
    if (DAT_0000a390 <= uVar2) {
      return 0;
    }
    uVar1 = 0;
    while ((uVar1 & 0xff) < (uint)*(byte *)(uVar2 + 0x1c)) {
      uVar1 = uVar1 + 1;
      if (*(byte *)(*(int *)(uVar2 + 0x20) + -4 + uVar1 * 8) == param_1) {
        return 1;
      }
    }
    uVar2 = uVar2 + 0x24;
  } while( true );
}

/* ============================================================================
 * address:  0x0000a394
 * name:     dispatch_vtable_slot_by_byte_bits5_6
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint dispatch_vtable_slot_by_byte_bits5_6(void)

{
  uint uVar1;
  undefined4 in_r3;
  code *pcVar2;
  
  pcVar2 = *(code **)(DAT_0000a3bc + (((*DAT_0000a3bc & 0x7f) >> 5) + 10) * 4);
  if (pcVar2 == (code *)0x0) {
    uVar1 = 0;
  }
  else {
    uVar1 = (*pcVar2)(DAT_0000a3bc,DAT_0000a3bc + 0x10,DAT_0000a3bc + 8,pcVar2,in_r3);
    uVar1 = ~uVar1 >> 0x1f;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000a824
 * name:     usb_data_to_host
 * size:     90 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_data_to_host(undefined4 param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int local_c;
  
  iVar1 = DAT_0000a880;
  if (*(char *)(DAT_0000a880 + 0x14) == '\0') {
    local_c = *(int *)(DAT_0000a880 + 0xc);
    usb_write(0x80,*(undefined4 *)(DAT_0000a880 + 8),local_c,&local_c,param_1);
    *(int *)(iVar1 + 8) = *(int *)(iVar1 + 8) + local_c;
    iVar2 = *(int *)(iVar1 + 0xc) - local_c;
    *(int *)(iVar1 + 0xc) = iVar2;
    if ((((iVar2 == 0) && (local_c != 0)) &&
        (iVar2 = *(int *)(iVar1 + 0x10), iVar2 < (int)(uint)*(ushort *)(iVar1 + 6))) &&
       (iVar2 == (uint)*(byte *)(iVar1 + 200) * (iVar2 / (int)(uint)*(byte *)(iVar1 + 200)))) {
      *(undefined1 *)(iVar1 + 0x14) = 1;
    }
    return;
  }
  *(undefined1 *)(DAT_0000a880 + 0x14) = 0;
  local_c = param_2;
  usb_dc_ep_write(0x80,0,0);
  return;
}

/* ============================================================================
 * address:  0x0000a978
 * name:     write_5_words_at_0x20007370_from_r0_and_literals_return_zero
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_5_words_at_0x20007370_from_r0_and_literals_return_zero(undefined4 param_1)

{
  int iVar1;
  undefined *puVar2;
  
  puVar2 = PTR_DAT_0000a994;
  iVar1 = DAT_0000a990;
  *(undefined4 *)(DAT_0000a990 + 0x24) = param_1;
  *(undefined **)(iVar1 + 0x28) = puVar2;
  *(undefined **)(iVar1 + 0x2c) = PTR_LAB_0000a244_1_0000a998;
  *(undefined **)(iVar1 + 0x30) = PTR_FUN_0000a2e4_1_0000a99c;
  *(undefined **)(iVar1 + 0x18) = PTR_FUN_0000a284_1_0000a9a0;
  return 0;
}

/* ============================================================================
 * address:  0x0000a9a4
 * name:     rebuild_usb_descriptor_endpoint_table
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 rebuild_usb_descriptor_endpoint_table(void)

{
  int iVar1;
  undefined4 uVar2;
  
  if (*(char *)(DAT_0000a9c8 + 0xb8) == '\0') {
    iVar1 = walk_usb_descriptors_and_assign_endpoint_addresses();
    if (iVar1 == 0) {
      uVar2 = 0xffffffff;
    }
    else {
      write_5_words_at_0x20007370_from_r0_and_literals_return_zero(iVar1);
      uVar2 = 0;
    }
  }
  else {
    uVar2 = 0xffffff88;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000a9cc
 * name:     usb_enable
 * size:     266 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int usb_enable(int param_1,uint param_2)

{
  char cVar1;
  int iVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  byte bVar8;
  int iVar9;
  int local_20;
  uint local_1c;
  
  iVar2 = DAT_0000aad8;
  iVar9 = *(int *)(DAT_0000aad8 + 0x24);
  local_20 = param_1;
  local_1c = param_2;
  z_impl_k_mutex_lock(DAT_0000aadc,-1LL);
  uVar3 = DAT_0000aae0;
  if (*(char *)(iVar2 + 0xb8) == '\0') {
    *(int *)(iVar2 + 0x20) = param_1;
    *(undefined4 *)(iVar2 + 0x1c) = uVar3;
    usb_dc_set_status_callback();
    iVar5 = usb_dc_attach();
    if ((-1 < iVar5) && (iVar5 = usb_transfer_init(), -1 < iVar5)) {
      if ((*(char *)(iVar9 + 1) == '\x01') && (cVar1 = *(char *)(iVar9 + 7), cVar1 != '\0')) {
        *(char *)(iVar2 + 200) = cVar1;
        local_1c = local_1c & 0xffffff00;
        local_20 = (uint)(uint3)(CONCAT12(cVar1,(undefined2)local_20) >> 8) << 8;
        iVar5 = usb_dc_ep_configure(&local_20);
        if (-1 < iVar5) {
          local_20 = CONCAT31(local_20._1_3_,0x80);
          iVar5 = usb_dc_ep_configure(&local_20);
          if (((-1 < iVar5) && (iVar5 = usb_dc_ep_set_callback(0,DAT_0000aae4), -1 < iVar5)) &&
             (iVar5 = usb_dc_ep_set_callback(0x80,DAT_0000aae4), uVar4 = DAT_0000aaec, uVar7 = DAT_0000aae8,
             -1 < iVar5)) {
            for (; uVar7 < uVar4; uVar7 = uVar7 + 0x24) {
              bVar8 = 0;
              iVar9 = *(int *)(uVar7 + 0x20);
              while (uVar6 = (uint)bVar8, uVar6 < *(byte *)(uVar7 + 0x1c)) {
                iVar5 = usb_dc_ep_set_callback(*(undefined1 *)(iVar9 + uVar6 * 8 + 4),
                                     *(undefined4 *)(iVar9 + uVar6 * 8));
                bVar8 = bVar8 + 1;
                if (iVar5 != 0) {
                  iVar5 = -1;
                  goto LAB_0000aa92;
                }
              }
            }
            iVar5 = usb_dc_ep_enable(0);
            if (-1 < iVar5) {
              *(uint *)(iVar2 + 0xc4) = *(uint *)(iVar2 + 0xc4) | 1;
              iVar5 = usb_dc_ep_enable(0x80);
              if (-1 < iVar5) {
                iVar5 = 0;
                *(uint *)(iVar2 + 0xc4) = *(uint *)(iVar2 + 0xc4) | 0x10000;
                *(undefined1 *)(iVar2 + 0xb8) = 1;
              }
            }
          }
        }
      }
      else {
        iVar5 = -0x16;
      }
    }
  }
  else {
    iVar5 = -0x78;
  }
LAB_0000aa92:
  z_impl_k_mutex_unlock(DAT_0000aadc);
  return iVar5;
}

/* ============================================================================
 * address:  0x0000aaf0
 * name:     generate_permuted_key_from_swapped_table
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 * generate_permuted_key_from_swapped_table(void)

{
  undefined1 uVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined1 *puVar5;
  undefined4 *puVar6;
  byte *pbVar7;
  undefined4 *puVar8;
  byte abStack_3d [9];
  undefined1 local_34 [16];
  undefined4 local_24 [2];
  undefined1 auStack_1c [16];
  
  puVar6 = local_24;
  puVar8 = DAT_0000ab70;
  do {
    uVar2 = *puVar8;
    uVar4 = puVar8[1];
    puVar8 = puVar8 + 2;
    *puVar6 = uVar2;
    puVar6[1] = uVar4;
    puVar6 = puVar6 + 2;
  } while (puVar8 != DAT_0000ab70 + 4);
  *(undefined1 *)puVar6 = *(undefined1 *)puVar8;
  fill_bytes_with_value(local_34,0,0x10);
  fill_bytes_with_value(DAT_0000ab74,0,0x12);
  iVar3 = byte_swap_words_and_copy_clamped_to_16(local_34,0x10);
  if (0 < iVar3) {
    if (iVar3 < 8) {
      iVar3 = 8;
    }
    pbVar7 = abStack_3d + iVar3;
    iVar3 = 0;
    puVar5 = DAT_0000ab74;
    do {
      pbVar7 = pbVar7 + 1;
      uVar1 = *(undefined1 *)((int)local_24 + (*pbVar7 & 0xf));
      iVar3 = iVar3 + 1;
      *puVar5 = *(undefined1 *)((int)local_24 + (uint)(*pbVar7 >> 4));
      puVar5[1] = uVar1;
      puVar5 = puVar5 + 2;
    } while (iVar3 != 8);
  }
  return DAT_0000ab74;
}

/* ============================================================================
 * address:  0x0000ab78
 * name:     walk_usb_descriptors_and_assign_endpoint_addresses
 * size:     444 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

byte * walk_usb_descriptors_and_assign_endpoint_addresses(void)

{
  int iVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  int iVar5;
  uint uVar6;
  byte *pbVar7;
  byte *pbVar8;
  byte *pbVar9;
  uint uVar10;
  char cVar11;
  uint uVar12;
  byte bVar13;
  byte *pbVar14;
  uint uVar15;
  byte local_30 [2];
  undefined2 local_2e;
  byte local_2c;
  undefined4 *puVar4;
  
  pbVar9 = DAT_0000ad3c;
  do {
    cVar11 = '\0';
    uVar15 = 0x10001;
    bVar13 = 0;
    uVar10 = 0;
    pbVar14 = (byte *)0x0;
    for (; *pbVar9 != 0; pbVar9 = pbVar9 + *pbVar9) {
      switch(pbVar9[1]) {
      case 0:
      case 3:
        if (cVar11 == '\x03') {
          puVar2 = (undefined4 *)generate_permuted_key_from_swapped_table();
          if ((puVar2 != (undefined4 *)0x0) && (iVar5 = string_length(), iVar5 == 0x10)) {
            puVar3 = puVar2;
            pbVar7 = pbVar9 + 2;
            do {
              puVar4 = puVar3 + 1;
              *(undefined4 *)pbVar7 = *puVar3;
              puVar3 = puVar4;
              pbVar7 = pbVar7 + 4;
            } while (puVar4 != puVar2 + 4);
          }
LAB_0000acee:
          pbVar7 = pbVar9 + *pbVar9;
          pbVar8 = pbVar9 + (*pbVar9 >> 1);
          while (-1 < (int)(pbVar7 + (-3 - (int)pbVar9))) {
            pbVar7[-1] = 0;
            pbVar7 = pbVar7 + -2;
            *pbVar7 = *pbVar8;
            pbVar8 = pbVar8 + -1;
          }
        }
        else {
          if (cVar11 != '\0') goto LAB_0000acee;
          if (pbVar14 == (byte *)0x0) {
            return (byte *)0x0;
          }
          pbVar14[2] = (byte)((int)pbVar9 - (int)pbVar14);
          pbVar14[3] = (byte)((uint)((int)pbVar9 - (int)pbVar14) >> 8);
          pbVar14[4] = bVar13;
        }
        cVar11 = cVar11 + '\x01';
        break;
      case 1:
        local_30[0] = 0;
        local_2e = 0x40;
        local_2c = 0;
        iVar5 = usb_dc_ep_check_cap(local_30);
        if (iVar5 != 0) {
          local_2e = 8;
          iVar5 = usb_dc_ep_check_cap(local_30);
          if (iVar5 != 0) {
            local_2e = 0;
          }
        }
        pbVar9[7] = (byte)local_2e;
        break;
      case 2:
        pbVar14 = pbVar9;
        break;
      case 4:
        if (pbVar9[3] == 0) {
          uVar6 = DAT_0000ad48;
          if (pbVar9[2] == 0) {
            while( true ) {
              if (DAT_0000ad44 <= uVar6) {
                return (byte *)0x0;
              }
              if (pbVar9 == *(byte **)(uVar6 + 4)) break;
              uVar6 = uVar6 + 0x24;
            }
            uVar10 = uVar6;
            if (*(code **)(uVar6 + 8) != (code *)0x0) {
              (**(code **)(uVar6 + 8))(pbVar9,bVar13);
            }
          }
          bVar13 = bVar13 + 1;
        }
        break;
      case 5:
        if (uVar10 != 0) {
          for (uVar6 = 0; uVar6 < *(byte *)(uVar10 + 0x1c); uVar6 = uVar6 + 1) {
            iVar5 = *(int *)(uVar10 + 0x20) + uVar6 * 8;
            if (pbVar9[2] == *(byte *)(iVar5 + 4)) {
              uVar12 = 1;
              do {
                local_2c = pbVar9[3] & 3;
                local_2e = *(undefined2 *)(pbVar9 + 4);
                local_30[0] = (byte)uVar12;
                if ((char)pbVar9[2] < '\0') {
                  if ((1 << (uVar12 + 0x10 & 0xff) & uVar15) == 0) {
                    local_30[0] = local_30[0] | 0x80;
LAB_0000ac78:
                    iVar1 = usb_dc_ep_check_cap(local_30);
                    if (iVar1 == 0) {
                      pbVar9[2] = local_30[0];
                      *(byte *)(iVar5 + 4) = local_30[0];
                      if ((local_30[0] & 0x80) != 0) {
                        uVar12 = (uVar12 & 0xff) + 0x10;
                      }
                      uVar15 = uVar15 | 1 << (uVar12 & 0xff);
                      goto switchD_0000aba6_default;
                    }
                  }
                }
                else if ((1 << (uVar12 & 0xff) & uVar15) == 0) goto LAB_0000ac78;
                uVar12 = uVar12 + 1;
              } while (uVar12 != 0x10);
            }
          }
        }
        return (byte *)0x0;
      }
switchD_0000aba6_default:
    }
    pbVar9 = pbVar9 + 2;
    if (pbVar9 == DAT_0000ad40) {
      return DAT_0000ad3c;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x0000ad4c
 * name:     find_transfer_slot_by_endpoint_nonzero_status
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

byte * find_transfer_slot_by_endpoint_nonzero_status(uint param_1)

{
  int iVar1;
  byte *pbVar2;
  
  iVar1 = 0;
  pbVar2 = DAT_0000ad74;
  while ((*pbVar2 != param_1 || (*(int *)(pbVar2 + 4) == 0))) {
    iVar1 = iVar1 + 1;
    pbVar2 = pbVar2 + 0x48;
    if (iVar1 == 4) {
      return (byte *)0x0;
    }
  }
  return DAT_0000ad74 + iVar1 * 0x48;
}

/* ============================================================================
 * address:  0x0000ad78
 * name:     usb_transfer_work
 * size:     256 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_transfer_work(int param_1,uint param_2)

{
  undefined1 uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  code *pcVar6;
  undefined4 uVar7;
  uint local_1c;
  
  uVar1 = *(undefined1 *)(param_1 + -0x34);
  local_1c = param_2;
  if (*(int *)(param_1 + -0x30) != -0x10) goto LAB_0000adac;
  iVar4 = *(int *)(param_1 + -0x28);
  if ((int)(*(uint *)(param_1 + 0x10) << 0x1e) < 0) {
    if (iVar4 == 0) {
      if ((*(uint *)(param_1 + 0x10) & 4) == 0) {
        usb_write(uVar1,0,0);
      }
      goto LAB_0000ada6;
    }
    iVar4 = usb_write(uVar1,*(undefined4 *)(param_1 + -0x2c),iVar4,&local_1c);
    if (iVar4 == 0) {
      *(uint *)(param_1 + -0x2c) = *(int *)(param_1 + -0x2c) + local_1c;
      *(uint *)(param_1 + -0x28) = *(int *)(param_1 + -0x28) - local_1c;
      *(uint *)(param_1 + -0x24) = *(int *)(param_1 + -0x24) + local_1c;
      goto LAB_0000adac;
    }
LAB_0000ade0:
    uVar5 = 0xffffffea;
  }
  else {
    iVar4 = usb_dc_ep_read_wait(uVar1,*(undefined4 *)(param_1 + -0x2c),iVar4,&local_1c,param_1);
    uVar2 = local_1c;
    if (iVar4 != 0) goto LAB_0000ade0;
    *(uint *)(param_1 + -0x2c) = *(int *)(param_1 + -0x2c) + local_1c;
    *(uint *)(param_1 + -0x28) = *(int *)(param_1 + -0x28) - local_1c;
    *(uint *)(param_1 + -0x24) = *(int *)(param_1 + -0x24) + local_1c;
    if (((local_1c != 0) && (uVar3 = usb_dc_ep_mps(uVar1), uVar2 == (uVar2 / uVar3) * uVar3)) &&
       (*(int *)(param_1 + -0x28) != 0)) {
      usb_dc_ep_read_continue(uVar1);
      goto LAB_0000adac;
    }
LAB_0000ada6:
    uVar5 = 0;
  }
  *(undefined4 *)(param_1 + -0x30) = uVar5;
LAB_0000adac:
  if (*(int *)(param_1 + -0x30) != -0x10) {
    uVar5 = *(undefined4 *)(param_1 + -0x24);
    pcVar6 = *(code **)(param_1 + -0x20);
    uVar7 = *(undefined4 *)(param_1 + -0x1c);
    iVar4 = arch_is_in_isr();
    if (iVar4 == 0) {
      *(undefined4 *)(param_1 + -0x20) = 0;
      z_impl_k_sem_give(param_1 + -0x18);
      if (pcVar6 != (code *)0x0) {
        (*pcVar6)(uVar1,uVar5,uVar7);
      }
    }
    else {
      k_work_submit_to_queue(DAT_0000ae78,param_1);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0000ae7c
 * name:     route_endpoint_transfer_or_drain_unmatched_reads
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void route_endpoint_transfer_or_drain_unmatched_reads(int param_1,uint param_2)

{
  int iVar1;
  int iVar2;
  byte local_5;
  uint local_4;

  if (param_2 - 1 < 2) {
    iVar1 = find_transfer_slot_by_endpoint_nonzero_status(param_1);
    if (iVar1 != 0) {
      iVar2 = arch_is_in_isr();
      if ((iVar2 == 0) || (param_2 == 1)) {
        usb_transfer_work(iVar1 + 0x34,0);
        return;
      }
      k_work_submit_to_queue(DAT_0000aed4,iVar1 + 0x34);
      return;
    }
    if (param_2 == 1) {
      do {
        local_4 = 1;
        usb_dc_ep_read_wait(param_1,&local_5,1,&local_4);
      } while (local_4 != 0);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0000aed8
 * name:     usb_transfer
 * size:     216 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
usb_transfer(undefined4 param_1,undefined4 param_2,uint param_3,uint param_4,undefined4 param_5,
            undefined4 param_6)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  uint uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  
  uVar7 = param_3;
  iVar4 = lookup_result_field_4_equals_minus_16();
  if (iVar4 == 0) {
    uVar9 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar9 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    iVar4 = 0;
    iVar6 = DAT_0000afb0;
    do {
      iVar5 = z_impl_k_sem_take(iVar6,iVar6,0,0,param_2,iVar6,uVar7);
      iVar3 = DAT_0000afb8;
      if (iVar5 == 0) {
        iVar5 = DAT_0000afb8 + iVar4 * 0x48;
        if (*(int *)(iVar5 + 4) == -0x10) {
          z_impl_k_sem_give(iVar6);
          uVar8 = 0xfffffff0;
        }
        else {
          *(char *)(DAT_0000afb8 + iVar4 * 0x48) = (char)param_1;
          *(undefined4 *)(iVar5 + 0x14) = param_5;
          *(undefined4 *)(iVar5 + 0x10) = 0;
          *(undefined4 *)(iVar5 + 0x18) = param_6;
          *(undefined4 *)(iVar5 + 8) = param_2;
          *(uint *)(iVar5 + 0xc) = param_3;
          *(uint *)(iVar5 + 0x44) = param_4;
          *(undefined4 *)(iVar5 + 4) = 0xfffffff0;
          iVar6 = usb_dc_ep_mps(param_1);
          if ((iVar6 != 0) && (uVar7 = usb_dc_ep_mps(param_1), param_3 != (param_3 / uVar7) * uVar7))
          {
            *(uint *)(iVar5 + 0x44) = *(uint *)(iVar5 + 0x44) | 4;
          }
          if ((param_4 & 2) == 0) {
            uVar8 = usb_dc_ep_read_continue(param_1);
          }
          else {
            k_work_submit_to_queue(DAT_0000afb4,iVar4 * 0x48 + iVar3 + 0x34);
            uVar8 = 0;
          }
        }
        goto LAB_0000af3a;
      }
      iVar4 = iVar4 + 1;
      iVar6 = iVar6 + 0x48;
    } while (iVar4 != 4);
    uVar8 = 0xfffffff4;
LAB_0000af3a:
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar9);
    }
    InstructionSynchronizationBarrier(0xf);
  }
  else {
    uVar8 = 0xfffffff0;
  }
  return uVar8;
}

/* ============================================================================
 * address:  0x0000afbc
 * name:     mark_matching_transfer_minus_140_and_submit_work
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void mark_matching_transfer_minus_140_and_submit_work(int param_1)

{
  int iVar1;
  undefined4 uVar2;

  uVar2 = getBasePriority();
  setBasePriority(0x20);
  iVar1 = find_transfer_slot_by_endpoint_nonzero_status(param_1);
  if ((iVar1 != 0) && (*(int *)(iVar1 + 4) == -0x10)) {
    *(int *)(iVar1 + 4) = -140;
    k_work_submit_to_queue(DAT_0000aff4,iVar1 + 0x34);
  }
  setBasePriority(uVar2);
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0000aff8
 * name:     usb_cancel_transfers
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_cancel_transfers(void)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  
  iVar5 = 4;
  iVar4 = DAT_0000b038;
  do {
    uVar3 = DAT_0000b03c;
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
    if (*(int *)(iVar4 + 4) == -0x10) {
      *(undefined4 *)(iVar4 + 4) = 0xffffff74;
      k_work_submit_to_queue(uVar3,iVar4 + 0x34);
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    iVar5 = iVar5 + -1;
    iVar4 = iVar4 + 0x48;
  } while (iVar5 != 0);
  return;
}

/* ============================================================================
 * address:  0x0000b040
 * name:     usb_transfer_init
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_transfer_init(void)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  uVar1 = DAT_0000b070;
  iVar3 = 0;
  iVar2 = DAT_0000b06c;
  do {
    k_work_init(iVar2,uVar1);
    iVar3 = iVar3 + 1;
    z_impl_k_sem_init(iVar2 + -0x18,1);
    iVar2 = iVar2 + 0x48;
  } while (iVar3 != 4);
  return 0;
}

/* ============================================================================
 * address:  0x0000b074
 * name:     set_byte_minus_7_on_usb_endpoint_lookup_result
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_byte_minus_7_on_usb_endpoint_lookup_result(undefined4 param_1)

{
  byte *pbVar1;

  pbVar1 = (byte *)usb_get_dev_data_by_ep(DAT_0000b088,param_1);
  if (pbVar1 != (byte *)0x0) {
    pbVar1[-7] = 1;
  }
  return;
}

/* ============================================================================
 * address:  0x0000b08c
 * name:     set_context_byte_75_and_submit_work_if_ready
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_context_byte_75_and_submit_work_if_ready(int *param_1)

{
  int *piVar1;

  piVar1 = (int *)param_1[4];
  *(undefined1 *)((int)piVar1 + 0x4b) = 1;
  if ((*piVar1 != 0) && (*(byte *)((int)piVar1 + 0x49) != 0)) {
    k_work_submit_to_queue(DAT_0000b0a8,(int)piVar1 + 8);
  }
  return;
}

/* ============================================================================
 * address:  0x0000b0ac
 * name:     set_context_byte_74_and_submit_work_if_ready
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_context_byte_74_and_submit_work_if_ready(int *param_1)

{
  int *piVar1;

  piVar1 = (int *)param_1[4];
  *(undefined1 *)((int)piVar1 + 0x4a) = 1;
  if ((*piVar1 != 0) && (*(byte *)((int)piVar1 + 0x48) != 0)) {
    k_work_submit_to_queue(DAT_0000b0c8,(int)piVar1 + 8);
  }
  return;
}

/* ============================================================================
 * address:  0x0000b0cc
 * name:     clear_context_byte_72_put_forwarded_bytes_and_schedule_work
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 clear_context_byte_72_put_forwarded_bytes_and_schedule_work(int *param_1)

{
  int *piVar1;
  undefined4 uVar2;

  piVar1 = (int *)param_1[4];
  if ((*(char *)((int)piVar1 + 0x25e) == '\0') || (*(char *)((int)piVar1 + 0x25f) != '\0')) {
    return 0;
  }
  *(undefined1 *)((int)piVar1 + 0x48) = 0;
  uVar2 = ring_buf_put(*(undefined4 *)((int)piVar1 + 0x250));
  k_work_schedule_for_queue(DAT_0000b100,(int)piVar1 + 24,0,0);
  return uVar2;
}

/* ============================================================================
 * address:  0x0000b104
 * name:     buffer_context_byte_and_schedule_work_if_needed
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void buffer_context_byte_and_schedule_work_if_needed(int *param_1,undefined1 param_2)

{
  int *piVar1;
  undefined1 local_9;
  int iVar2;

  piVar1 = (int *)param_1[4];
  local_9 = param_2;
  if ((*(char *)((int)piVar1 + 0x25e) == '\0') || (*(char *)((int)piVar1 + 0x25f) != '\0')) {
    return;
  }
  *(undefined1 *)((int)piVar1 + 0x48) = 0;
  iVar2 = ring_buf_put(*(undefined4 *)((int)piVar1 + 0x250),&local_9,1);
  if (iVar2 == 0) {
    iVar2 = ring_buf_get(*(undefined4 *)((int)piVar1 + 0x250),1);
    if (iVar2 == 0) {
      return;
    }
    iVar2 = ring_buf_put(*(undefined4 *)((int)piVar1 + 0x250),&local_9,1);
    if (iVar2 == 0) {
      return;
    }
  }
  k_work_schedule_for_queue(DAT_0000b164,(int)piVar1 + 24,10,0);
  return;
}

/* ============================================================================
 * address:  0x0000b168
 * name:     claim_context_ring_buffer_and_submit_transfer
 * size:     92 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* The two stack-passed arguments to usb_transfer (a literal-pool callback
 * pointer and param_1-24) could not be named further from raw bytes alone. */

int claim_context_ring_buffer_and_submit_transfer(int param_1)

{
  byte bVar1;
  undefined1 uVar2;
  int iVar3;
  int iVar4;
  uint uVar5;
  undefined4 local_14;
  undefined4 local_10;
  int local_c;

  iVar3 = *(int *)(*(int *)(param_1 + 0x24c) + 4);
  bVar1 = *(byte *)(*(int *)(iVar3 + 0x20) + 20);
  uVar2 = lookup_result_field_4_equals_minus_16(bVar1);
  if (uVar2 != 0) {
    return uVar2;
  }
  iVar4 = ring_buf_get_claim(*(undefined4 *)(param_1 + 0x238),&local_14,0x400);
  if (iVar4 == 0) {
    return 0;
  }
  uVar5 = (uint)iVar4 & 0x1ff;
  *(undefined1 *)(param_1 + 0x30) = uVar2;
  if (uVar5 == 0) {
    iVar4 = iVar4 - 1;
  }
  local_c = param_1 - 24;
  local_10 = DAT_0000b1c4;
  usb_transfer(bVar1,local_14,iVar4,2,local_10,local_c);
  ring_buf_get_finish(*(undefined4 *)(param_1 + 0x238),iVar4);
  return 0;
}

/* ============================================================================
 * address:  0x0000b1c8
 * name:     cdc_acm_class_handle_req
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 cdc_acm_class_handle_req(char *param_1,undefined4 *param_2,int *param_3)

{
  char cVar1;
  int iVar2;
  undefined4 *puVar3;
  
  iVar2 = usb_get_dev_data_by_iface(DAT_0000b228,param_1[4]);
  if (iVar2 == 0) {
    return 0xffffffed;
  }
  cVar1 = param_1[1];
  if (*param_1 < '\0') {
    if (cVar1 != '!') {
      return 0xffffff7a;
    }
    *param_3 = iVar2 + -0x10;
    *param_2 = 7;
  }
  else if (cVar1 == ' ') {
    puVar3 = (undefined4 *)*param_3;
    *(undefined4 *)(iVar2 + -0x10) = *puVar3;
    *(undefined2 *)(iVar2 + -0xc) = *(undefined2 *)(puVar3 + 1);
    *(undefined1 *)(iVar2 + -10) = *(undefined1 *)((int)puVar3 + 6);
  }
  else {
    if (cVar1 != '\"') {
      return 0xffffff7a;
    }
    *(char *)(iVar2 + -9) = (char)*(undefined2 *)(param_1 + 2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000b22c
 * name:     initialize_cdc_context_fields_and_clear_512_bytes
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_cdc_context_fields_and_clear_512_bytes(undefined4 *param_1)

{
  undefined4 *puVar1;

  puVar1 = (undefined4 *)DAT_0000b264;
  *(undefined2 *)((int)param_1 + 0x48) = 0;
  *(undefined1 *)((int)param_1 + 0x25c) = 0;
  *(undefined4 *)((int)param_1 + 0x254) = *puVar1;
  *(undefined2 *)((int)param_1 + 0x258) = *(undefined2 *)((int)puVar1 + 4);
  *(undefined1 *)((int)param_1 + 0x25a) = *(undefined1 *)((int)puVar1 + 6);
  *(undefined1 *)((int)param_1 + 0x25b) = 0;
  *(undefined2 *)((int)param_1 + 0x25e) = 0;
  *(undefined1 *)((int)param_1 + 0x260) = 0;
  fill_bytes_with_value((undefined1 *)((int)param_1 + 0x4c),0,0x200);
  return;
}

/* ============================================================================
 * address:  0x0000b268
 * name:     set_context_byte_72_and_submit_or_schedule_work
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_context_byte_72_and_submit_or_schedule_work
          (undefined4 param_1,undefined4 param_2,int *param_3)

{
  int *piVar1;

  *(undefined1 *)((int)param_3 + 0x48) = 1;
  if ((*param_3 != 0) && (*(byte *)((int)param_3 + 0x4a) != 0)) {
    k_work_submit_to_queue(DAT_0000b2a8,(int)param_3 + 8);
  }
  piVar1 = *(int **)((int)param_3 + 0x250);
  if (piVar1[2] != piVar1[4]) {
    k_work_schedule_for_queue(DAT_0000b2a8,(int)param_3 + 24,0,0);
  }
  return;
}

/* ============================================================================
 * address:  0x0000b2ac
 * name:     initialize_context_work_items_and_link_state
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int initialize_context_work_items_and_link_state(int param_1)

{
  int *piVar1;
  int *piVar2;

  piVar1 = *(int **)(param_1 + 0x10);
  piVar1[0x9a] = 0;
  piVar2 = (int *)DAT_0000b2e8;
  piVar1[0x99] = param_1;
  if (piVar2[1] == 0) {
    piVar2[0] = (int)(piVar1 + 0x9a);
    piVar2[1] = (int)(piVar1 + 0x9a);
  }
  else {
    *(int *)piVar2[1] = (int)(piVar1 + 0x9a);
    piVar2[1] = (int)(piVar1 + 0x9a);
  }
  k_work_init((void *)((int)piVar1 + 8),(void *)DAT_0000b2ec);
  k_work_init_delayable((int)piVar1 + 24,DAT_0000b2f0);
  return 0;
}

/* ============================================================================
 * address:  0x0000b2f4
 * name:     cdc_acm_read_cb
 * size:     102 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void cdc_acm_read_cb(undefined4 param_1,int param_2,int *param_3,undefined4 param_4)

{
  int iVar1;
  
  if (0 < param_2) {
    ring_buf_put(param_3[0x93],param_3 + 0x13,param_2,param_4,param_1,param_2);
    *(undefined1 *)((int)param_3 + 0x49) = 1;
    if ((*param_3 != 0) && (*(char *)((int)param_3 + 0x4b) != '\0')) {
      k_work_submit_to_queue(DAT_0000b35c,param_3 + 2);
    }
    iVar1 = param_3[0x93];
    if ((uint)(*(int *)(iVar1 + 0x1c) - (*(int *)(iVar1 + 4) - *(int *)(iVar1 + 0x14))) < 0x200) {
      *(undefined1 *)(param_3 + 0x98) = 1;
      return;
    }
  }
  usb_transfer(param_1,param_3 + 0x13,0x200,1,DAT_0000b360,param_3);
  return;
}

/* ============================================================================
 * address:  0x0000b364
 * name:     cdc_acm_do_cb
 * size:     178 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void cdc_acm_do_cb(undefined4 param_1,undefined4 param_2)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  undefined1 uVar4;
  
  piVar3 = (int *)usb_get_dev_data_by_cfg(DAT_0000b3e4,param_1);
  piVar1 = DAT_0000b264;
  if (piVar3 == (int *)0x0) {
    return;
  }
  switch(param_2) {
  case 1:
  case 4:
    *(undefined2 *)(piVar3 + -0x87) = 0;
    iVar2 = *piVar1;
    *(undefined1 *)(piVar3 + -2) = 0;
    piVar3[-4] = iVar2;
    uVar4 = *(undefined1 *)((int)piVar1 + 6);
    *(short *)(piVar3 + -3) = (short)piVar1[1];
    *(undefined1 *)((int)piVar3 + -10) = uVar4;
    *(undefined1 *)((int)piVar3 + -9) = 0;
    *(undefined2 *)((int)piVar3 + -6) = 0;
    *(undefined1 *)(piVar3 + -1) = 0;
    fill_bytes_with_value(piVar3 + -0x86,0,0x200);
    return;
  default:
    goto switchD_0000b382_caseD_2;
  case 3:
    if (*(char *)((int)piVar3 + -6) == '\0') {
      cdc_acm_read_cb(*(undefined1 *)(*(int *)(*(int *)(*piVar3 + 4) + 0x20) + 0xc),0,piVar3 + -0x99);
      *(undefined1 *)((int)piVar3 + -6) = 1;
    }
    if ((char)piVar3[-0x87] != '\0') {
      return;
    }
    *(undefined1 *)(piVar3 + -0x87) = 1;
    if (piVar3[-0x99] == 0) {
      return;
    }
    if (*(char *)((int)piVar3 + -0x21a) == '\0') {
      return;
    }
    k_work_submit_to_queue(DAT_0000b3e8,piVar3 + -0x97);
    return;
  case 5:
    uVar4 = 1;
    break;
  case 6:
    if (*(char *)((int)piVar3 + -5) == '\0') {
      return;
    }
    uVar4 = 0;
  }
  *(undefined1 *)((int)piVar3 + -5) = uVar4;
switchD_0000b382_caseD_2:
  return;
}

/* ============================================================================
 * address:  0x0000b420
 * name:     tailcall_to_0x1401c_with_0x20001538
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void tailcall_to_0x1401c_with_0x20001538(void)

{
  z_impl_k_mutex_unlock(DAT_0000b428);
  return;
}

/* ============================================================================
 * address:  0x0000b42c
 * name:     storage_kv_write_dispatch
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_kv_write_dispatch(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *DAT_0000b46c;
  if (iVar2 == 0) {
    uVar1 = 0xfffffffe;
  }
  else {
    z_impl_k_mutex_lock(DAT_0000b470,-1LL);
    uVar1 = (**(code **)(*(int *)(iVar2 + 4) + 8))(iVar2,param_1,param_2,param_3);
    tailcall_to_0x1401c_with_0x20001538();
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000b474
 * name:     settings_src_register
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void settings_src_register(undefined4 *param_1)

{
  undefined4 *puVar1;
  
  *param_1 = 0;
  puVar1 = DAT_0000b48c;
  if ((undefined4 *)DAT_0000b48c[1] == (undefined4 *)0x0) {
    *DAT_0000b48c = param_1;
    puVar1[1] = param_1;
    return;
  }
  *(undefined4 *)DAT_0000b48c[1] = param_1;
  puVar1[1] = param_1;
  return;
}

/* ============================================================================
 * address:  0x0000b490
 * name:     storage_backend_register_global
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void storage_backend_register_global(undefined4 param_1)

{
  *DAT_0000b498 = param_1;
  return;
}

/* ============================================================================
 * address:  0x0000b49c
 * name:     settings_load_source_callbacks_then_commit
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_load_source_callbacks_then_commit(int param_1)

{
  int iVar1;
  int *piVar2;
  undefined4 *puVar3;
  code *pcVar4;
  int local_c;

  local_c = param_1;
  z_impl_k_mutex_lock(DAT_0000b4e4,-1LL);
  piVar2 = *(int **)DAT_0000b4e8;
  if (piVar2 == (int *)0x0) {
    iVar1 = settings_commit_subtree(param_1);
  }
  else {
    do {
      puVar3 = *(undefined4 **)(piVar2 + 1);
      pcVar4 = (code *)*puVar3;
      iVar1 = (*pcVar4)(piVar2,&local_c);
      if (iVar1 < 0) break;
      piVar2 = (int *)*piVar2;
    } while (piVar2 != (int *)0x0);
  }
  tailcall_to_0x1401c_with_0x20001538();
  return iVar1;
}

/* ============================================================================
 * address:  0x0000b4ec
 * name:     dispatch_settings_sources_with_argument_record
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_settings_sources_with_argument_record
              (undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int *piVar1;
  undefined4 *puVar2;
  code *pcVar3;
  undefined4 local_c;
  undefined4 uStack_8;
  undefined4 uStack_4;

  local_c = param_1;
  uStack_8 = param_2;
  uStack_4 = param_3;
  z_impl_k_mutex_lock(DAT_0000b520,-1LL);
  piVar1 = *(int **)DAT_0000b524;
  while (piVar1 != (int *)0x0) {
    puVar2 = *(undefined4 **)(piVar1 + 1);
    pcVar3 = (code *)*puVar2;
    (*pcVar3)(piVar1,&local_c);
    piVar1 = (int *)*piVar1;
  }
  tailcall_to_0x1401c_with_0x20001538();
  return 0;
}

/* ============================================================================
 * address:  0x0000b528
 * name:     settings_save_subtree
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_save_subtree(void)

{
  uint uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  int iVar4;
  code *pcVar5;
  int *piVar6;
  uint uVar7;
  int iVar8;
  int iVar9;
  
  iVar9 = *DAT_0000b594;
  if (iVar9 == 0) {
    iVar8 = -2;
  }
  else {
    pcVar5 = *(code **)(*(int *)(iVar9 + 4) + 4);
    if (pcVar5 != (code *)0x0) {
      (*pcVar5)(iVar9);
    }
    uVar2 = DAT_0000b5a4;
    uVar1 = DAT_0000b59c;
    iVar8 = 0;
    for (uVar7 = DAT_0000b598; uVar3 = DAT_0000b5a4, uVar7 < uVar1; uVar7 = uVar7 + 0x14) {
      if ((*(code **)(uVar7 + 0x10) == (code *)0x0) ||
         (iVar4 = (**(code **)(uVar7 + 0x10))(uVar2), iVar8 != 0)) {
        iVar4 = iVar8;
      }
      iVar8 = iVar4;
    }
    for (piVar6 = (int *)*DAT_0000b5a0; piVar6 != (int *)0x0; piVar6 = (int *)*piVar6) {
      if (((code *)piVar6[-1] != (code *)0x0) && (iVar4 = (*(code *)piVar6[-1])(uVar3), iVar8 == 0))
      {
        iVar8 = iVar4;
      }
    }
    pcVar5 = *(code **)(*(int *)(iVar9 + 4) + 0xc);
    if (pcVar5 != (code *)0x0) {
      (*pcVar5)(iVar9);
    }
  }
  return iVar8;
}

/* ============================================================================
 * address:  0x0000b5b8
 * name:     settings_init
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void settings_init(void)

{
  undefined4 *puVar1;
  
  puVar1 = DAT_0000b5c4;
  *DAT_0000b5c4 = 0;
  puVar1[1] = 0;
  puVar1 = DAT_0000b5b4;
  *DAT_0000b5b4 = 0;
  puVar1[1] = 0;
  return;
}

/* ============================================================================
 * address:  0x0000b5c8
 * name:     settings_parse_and_lookup
 * size:     138 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * settings_parse_and_lookup(undefined4 param_1,int *param_2,undefined4 param_3)

{
  undefined4 *puVar1;
  int iVar2;
  int *extraout_r3;
  int *extraout_r3_00;
  int *piVar3;
  undefined4 *puVar4;
  int *piVar5;
  undefined4 *puVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  int *local_24;
  undefined4 uStack_20;
  
  if (param_2 != (int *)0x0) {
    *param_2 = 0;
  }
  puVar1 = DAT_0000b65c;
  puVar6 = (undefined4 *)0x0;
  uVar8 = param_1;
  local_24 = param_2;
  uStack_20 = param_3;
  for (puVar4 = DAT_0000b654; puVar4 < puVar1; puVar4 = puVar4 + 5) {
    uVar7 = *puVar4;
    iVar2 = settings_name_steq(param_1,uVar7,&local_24);
    if ((iVar2 != 0) &&
       (((puVar6 == (undefined4 *)0x0 || (iVar2 = settings_name_steq(uVar7,*puVar6,0), iVar2 != 0)) &&
        (puVar6 = puVar4, param_2 != (int *)0x0)))) {
      *param_2 = (int)local_24;
    }
  }
  piVar3 = DAT_0000b658;
  for (piVar5 = (int *)*DAT_0000b658; piVar5 != (int *)0x0; piVar5 = (int *)*piVar5) {
    uVar7 = piVar5[-5];
    iVar2 = settings_name_steq(param_1,uVar7,&local_24,piVar3,uVar8);
    piVar3 = extraout_r3;
    if (((iVar2 != 0) &&
        ((piVar3 = extraout_r3, puVar6 == (undefined4 *)0x0 ||
         (iVar2 = settings_name_steq(uVar7,*puVar6,0), piVar3 = extraout_r3_00, iVar2 != 0)))) &&
       (puVar6 = piVar5 + -5, param_2 != (int *)0x0)) {
      *param_2 = (int)local_24;
      piVar3 = local_24;
    }
  }
  return puVar6;
}

/* ============================================================================
 * address:  0x0000b660
 * name:     settings_commit_subtree
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_commit_subtree(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  int iVar2;
  int *piVar3;
  int *extraout_r3;
  int *extraout_r3_00;
  undefined4 *puVar4;
  int *piVar5;
  int iVar6;
  
  puVar1 = DAT_0000b6c8;
  iVar6 = 0;
  for (puVar4 = DAT_0000b6c4; puVar4 < puVar1; puVar4 = puVar4 + 5) {
    if ((((param_1 != 0) && (iVar2 = settings_name_steq(*puVar4,param_1,0), iVar2 == 0)) ||
        ((code *)puVar4[3] == (code *)0x0)) || (iVar2 = (*(code *)puVar4[3])(), iVar6 != 0)) {
      iVar2 = iVar6;
    }
    iVar6 = iVar2;
  }
  piVar3 = DAT_0000b6cc;
  for (piVar5 = (int *)*DAT_0000b6cc; piVar5 != (int *)0x0; piVar5 = (int *)*piVar5) {
    if ((param_1 == 0) ||
       (iVar2 = settings_name_steq(piVar5[-5],param_1,0,piVar3,param_4), piVar3 = extraout_r3, iVar2 != 0)
       ) {
      piVar3 = (int *)0x0;
      if (((code *)piVar5[-2] != (code *)0x0) &&
         (iVar2 = (*(code *)piVar5[-2])(), piVar3 = extraout_r3_00, iVar6 == 0)) {
        iVar6 = iVar2;
      }
    }
  }
  return iVar6;
}

/* ============================================================================
 * address:  0x0000b6d0
 * name:     settings_subsys_init
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_subsys_init(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  char *pcVar1;
  int iVar2;
  
  pcVar1 = DAT_0000b704;
  z_impl_k_mutex_lock(DAT_0000b708,-1LL);
  if (*pcVar1 == '\0') {
    settings_init();
    iVar2 = register_storage_backend_and_ensure_path_directories();
    if (iVar2 != 0) goto LAB_0000b6f8;
    *pcVar1 = '\x01';
  }
  iVar2 = 0;
LAB_0000b6f8:
  z_impl_k_mutex_unlock(DAT_0000b708);
  return iVar2;
}

/* ============================================================================
 * address:  0x0000b70c
 * name:     settings_line_raw_read_until
 * size:     182 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint settings_line_raw_read_until(int param_1,int param_2,uint param_3,int *param_4,undefined1 *param_5,
                 undefined4 param_6)

{
  byte bVar1;
  undefined4 *puVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  undefined1 *puVar8;
  uint uVar9;
  uint local_4c;
  undefined1 auStack_48 [36];
  
  puVar2 = DAT_0000b7c4;
  bVar1 = *(byte *)(DAT_0000b7c4 + 3);
  uVar9 = param_3;
  if (param_3 == 0) {
    uVar9 = 0xffffffea;
  }
  else {
    do {
      local_4c = 0x20;
      iVar7 = (uint)bVar1 * (param_1 / (int)(uint)bVar1);
      iVar4 = (*(code *)*puVar2)(param_6,iVar7,auStack_48,&local_4c);
      uVar3 = local_4c;
      if (iVar4 != 0) {
        return 0xfffffffb;
      }
      iVar7 = param_1 - iVar7;
      uVar5 = local_4c - iVar7;
      if (uVar9 <= uVar5) {
        uVar5 = uVar9;
      }
      puVar8 = auStack_48 + iVar7;
      if (param_5 == (undefined1 *)0x0) {
        uVar6 = 0;
      }
      else {
        iVar4 = bounded_memchr(puVar8,*param_5);
        if (iVar4 == 0) {
          uVar6 = 0;
        }
        else {
          uVar6 = 1;
          uVar5 = iVar4 - (int)puVar8;
        }
      }
      copy_bytes(param_2,puVar8,uVar5);
      uVar9 = uVar9 - uVar5;
      if ((uVar3 < 0x20) || (uVar6 != 0)) break;
      param_2 = param_2 + uVar5;
      param_1 = param_1 + uVar5;
    } while (uVar9 != 0);
    *param_4 = param_3 - uVar9;
    uVar9 = 0;
    if (param_5 != (undefined1 *)0x0) {
      uVar9 = uVar6 ^ 1;
    }
  }
  return uVar9;
}

/* ============================================================================
 * address:  0x0000b7c8
 * name:     settings_line_write
 * size:     306 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 settings_line_write(int param_1,int param_2,uint param_3,int param_4,undefined4 param_5)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  int local_4c;
  undefined2 local_48;
  undefined1 auStack_46 [34];
  
  uVar3 = string_length();
  iVar2 = DAT_0000b8fc;
  uVar8 = (uint)*(byte *)(DAT_0000b8fc + 0xc);
  local_48 = settings_line_len_calc(param_1,param_3);
  uVar4 = 2 - uVar8 * (2 / uVar8) & 0xff;
  uVar5 = 0;
  if (uVar4 != 0) {
    uVar5 = uVar8 - uVar4;
    if (uVar3 <= uVar5) {
      uVar5 = uVar3;
    }
    wait_for_sufficient_range_then_copy_bytes(auStack_46,param_1,uVar5,0x1e);
    param_1 = param_1 + uVar5;
    uVar3 = uVar3 - uVar5;
  }
  if ((uVar5 + 2 == uVar8 * ((uVar5 + 2) / uVar8)) &&
     (iVar6 = (**(code **)(iVar2 + 4))(param_5,param_4,&local_48), iVar6 != 0)) {
    return 0xfffffffb;
  }
  iVar6 = uVar3 - uVar8 * (uVar3 / uVar8);
  iVar7 = uVar3 - iVar6;
  (**(code **)(iVar2 + 4))(param_5,param_4,param_1,iVar7);
  param_4 = param_4 + iVar7;
  if (iVar6 != 0) {
    wait_for_sufficient_range_then_copy_bytes(&local_48,param_1 + iVar7,iVar6,0x20);
  }
  auStack_46[iVar6 + -2] = 0x3d;
  uVar5 = iVar6 + 1;
  local_4c = param_2;
  do {
    if (uVar5 < 0x20) {
      if (param_3 == 0) {
        iVar6 = uVar5 - uVar8 * (uVar5 / uVar8);
        if (iVar6 != 0) {
          iVar6 = uVar8 - iVar6;
          fill_bytes_with_value(auStack_46 + (uVar5 - 2),0,iVar6);
          uVar5 = uVar5 + iVar6;
        }
        bVar1 = true;
        goto LAB_0000b8d4;
      }
    }
    else {
      bVar1 = false;
LAB_0000b8d4:
      do {
        iVar6 = (**(code **)(iVar2 + 4))(param_5,param_4,&local_48,uVar5);
        if (iVar6 != 0) {
          return 0xfffffffb;
        }
        if (bVar1) {
          return 0;
        }
        param_4 = param_4 + uVar5;
        bVar1 = true;
        uVar5 = 0;
      } while (param_3 == 0);
      uVar5 = 0;
    }
    uVar3 = 0x20 - uVar5;
    if (param_3 <= 0x20 - uVar5) {
      uVar3 = param_3;
    }
    copy_bytes(auStack_46 + (uVar5 - 2),local_4c,uVar3);
    param_3 = param_3 - uVar3;
    local_4c = local_4c + uVar3;
    uVar5 = uVar5 + uVar3;
  } while( true );
}

/* ============================================================================
 * address:  0x0000b900
 * name:     settings_line_val_get_len
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_line_val_get_len(int param_1,undefined4 param_2)

{
  int iVar1;
  
  iVar1 = (**(code **)(DAT_0000b910 + 8))(param_2);
  return iVar1 - param_1;
}

/* ============================================================================
 * address:  0x0000b914
 * name:     settings_line_entry_copy
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int settings_line_entry_copy(undefined4 param_1,int param_2,undefined4 param_3,int param_4,uint param_5)

{
  undefined4 *puVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint local_34;
  undefined1 auStack_30 [16];
  
  puVar1 = DAT_0000b978;
  iVar2 = -0x16;
  while( true ) {
    if (param_5 == 0) {
      return iVar2;
    }
    local_34 = param_5;
    if (0xf < param_5) {
      local_34 = 0x10;
    }
    iVar2 = (*(code *)*puVar1)(param_3,param_4,auStack_30,&local_34);
    if (iVar2 != 0) break;
    uVar3 = (uint)*(byte *)(puVar1 + 3);
    iVar2 = local_34 - uVar3 * (local_34 / uVar3);
    uVar4 = local_34;
    if (iVar2 != 0) {
      uVar4 = (local_34 + uVar3) - iVar2;
    }
    iVar2 = (*(code *)puVar1[1])(param_1,param_2,auStack_30,uVar4);
    if (iVar2 != 0) {
      return iVar2;
    }
    param_4 = param_4 + local_34;
    param_2 = param_2 + local_34;
    param_5 = param_5 - local_34;
    iVar2 = 0;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0000b97c
 * name:     write_r0_r1_r2_r3_low_byte_to_0x20007578_return_r0
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

unsigned int write_r0_r1_r2_r3_low_byte_to_0x20007578_return_r0(unsigned int param_1,unsigned int param_2,unsigned int param_3,unsigned int param_4)

{
  unsigned int *puVar1;

  puVar1 = (unsigned int *)0x20007578;
  puVar1[0] = param_1;
  puVar1[1] = param_2;
  puVar1[2] = param_3;
  *(unsigned char *)(puVar1 + 3) = (unsigned char)param_4;
  return param_1;
}

/* ============================================================================
 * address:  0x0000b990
 * name:     settings_line_load_cb
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void settings_line_load_cb(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 local_18;
  undefined4 uStack_14;
  
  local_18 = param_2;
  uStack_14 = param_3;
  uVar1 = settings_line_val_get_len(param_3);
  settings_call_set_handler(param_1,uVar1,DAT_0000b9b4,&local_18,param_4);
  return;
}

/* ============================================================================
 * address:  0x0000b9b8
 * name:     classify_address_region_by_fixed_offsets
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 classify_address_region_by_fixed_offsets(int param_1)

{
  undefined4 uVar1;
  
  if (param_1 == DAT_0000b9f4) {
    return 0;
  }
  if (param_1 == DAT_0000b9f4 + 0x1000) {
    return 1;
  }
  if (param_1 == DAT_0000b9f4 + 0x20000) {
    return 2;
  }
  if (param_1 == DAT_0000b9f4 + 0x21000) {
    return 3;
  }
  if (param_1 == DAT_0000b9f4 + 0x22000) {
    uVar1 = 4;
  }
  else {
    uVar1 = 5;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000ba14
 * name:     enable_clock_reset_peripheral_and_configure_descriptor_by_region
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void enable_clock_reset_peripheral_and_configure_descriptor_by_region(int param_1)

{
  ushort uVar1;
  byte *pbVar2;
  undefined8 uVar3;
  
  uVar3 = classify_address_region_by_fixed_offsets();
  pbVar2 = (byte *)((ulonglong)uVar3 >> 0x20);
  uVar1 = *(ushort *)(DAT_0000ba5c + (int)uVar3 * 2);
  *(int *)(((uVar1 >> 8) + 0x88) * 4 + 0x40000000) = 1 << (sbyte)uVar1;
  RESET_PeripheralReset(*(undefined4 *)(DAT_0000ba60 + (int)uVar3 * 4));
  *(uint *)(param_1 + 0x70) = (pbVar2[1] & 3) << 2 | *pbVar2 & 3;
  *(undefined4 *)(param_1 + 0xc) = *(undefined4 *)(pbVar2 + 4);
  return;
}

/* ============================================================================
 * address:  0x0000bad0
 * name:     pack_channel_config_bits_and_enable_irq_if_region_valid
 * size:     146 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void pack_channel_config_bits_and_enable_irq_if_region_valid(uint *param_1,uint param_2,uint *param_3)

{
  int iVar1;
  uint uVar2;
  
  uVar2 = param_2 * 3;
  param_1[5] = (uint)(byte)param_3[1] << (uVar2 + 1 & 0xff) |
               (uint)*(byte *)((int)param_3 + 5) << (uVar2 + 2 & 0xff) |
               (uint)(byte)param_3[2] << (uVar2 & 0xff) | param_1[5] & ~(7 << (uVar2 & 0xff));
  uVar2 = 1 << (param_2 & 0xff);
  param_1[0xf] = ((uint)*(byte *)((int)param_3 + 6) << (param_2 * 2 + 4 & 0xff) |
                 param_1[0xf] & ~(0x30 << (param_2 * 2 & 0xff))) & ~uVar2 |
                 (uint)*(byte *)((int)param_3 + 7) << (param_2 & 0xff);
  param_1[param_2 + 6] = *param_3;
  *param_1 = uVar2;
  if ((char)param_3[2] != '\0') {
    iVar1 = classify_address_region_by_fixed_offsets();
    uVar2 = (uint)*(char *)(DAT_0000bb4c + iVar1);
    if (-1 < (int)uVar2) {
      *(int *)(DAT_0000ba10 + (uVar2 >> 5) * 4) = 1 << (uVar2 & 0x1f);
    }
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000bb50
 * name:     store_word_pair_at_index_stride_8
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_word_pair_at_index_stride_8(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = DAT_0000bb60;
  *(undefined4 *)(DAT_0000bb60 + param_1 * 8) = param_3;
  *(undefined4 *)(iVar1 + param_1 * 8 + 4) = param_2;
  return;
}

/* ============================================================================
 * address:  0x0000bb64
 * name:     invoke_callback_then_pend_context_switch_if_counters_differ
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invoke_callback_then_pend_context_switch_if_counters_differ(void)

{
  (*(code *)*DAT_0000bb74)();
  if (*(int *)(DAT_0000bbf4 + 0x18) != *(int *)(DAT_0000bbf4 + 8)) {
    *DAT_0000bbf8 = 0x10000000;
  }
  return;
}

/* ============================================================================
 * address:  0x0000bb80
 * name:     copy_header_into_aligned_buffer_offset_and_zero_remainder
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int copy_header_into_aligned_buffer_offset_and_zero_remainder(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  iVar1 = DAT_0000bbdc;
  iVar3 = DAT_0000bbcc * (((DAT_0000bbd0 + DAT_0000bbcc) - 1) / DAT_0000bbcc);
  iVar2 = DAT_0000bbd4 * (((DAT_0000bbdc + DAT_0000bbd4) - 1) / DAT_0000bbd4) + iVar3;
  param_2 = param_2 - iVar2;
  copy_bytes(param_2,DAT_0000bbd8);
  fill_bytes_with_value(param_2 + iVar3,0,iVar1);
  *(int *)(param_1 + 0x84) = param_2 + -8;
  return iVar2 + 8;
}

/* ============================================================================
 * address:  0x0000bbfc
 * name:     decode_priority_group_bit_position
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 decode_priority_group_bit_position(void)

{
  undefined4 uVar1;
  
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x2000000) == 0) {
    uVar1 = 0x1d;
  }
  else {
    uVar1 = 0x1e;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x1000000) != 0) {
    uVar1 = 0x1f;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x100000) != 0) {
    uVar1 = 0x20;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x80000) != 0) {
    uVar1 = 0x21;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x40000) != 0) {
    uVar1 = 0x22;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x20000) != 0) {
    uVar1 = 0x23;
  }
  if ((*(uint *)(DAT_0000bc54 + 0x28) & 0x10000) != 0) {
    uVar1 = 0x24;
  }
  *(uint *)(DAT_0000bc54 + 0x28) = ~((uint)~(*(int *)(DAT_0000bc54 + 0x28) << 0x10) >> 0x10);
  return uVar1;
}

/* ============================================================================
 * address:  0x0000bc58
 * name:     decode_priority_group_bit_position_variant_b
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 decode_priority_group_bit_position_variant_b(int param_1,undefined1 *param_2)

{
  undefined4 uVar1;
  
  if ((*(uint *)(DAT_0000bcbc + 0x28) & 0x1000) == 0) {
    uVar1 = 0x16;
  }
  else {
    uVar1 = 0x17;
  }
  if ((*(uint *)(DAT_0000bcbc + 0x28) & 0x800) != 0) {
    uVar1 = 0x18;
  }
  if (*(int *)(DAT_0000bcbc + 0x28) << 0x16 < 0) {
    if ((*(int *)(DAT_0000bcbc + 0x28) << 0x10 < 0) && (param_1 != 0)) {
      *(uint *)(DAT_0000bcbc + 0x28) = *(uint *)(DAT_0000bcbc + 0x28) & 0xffff7fff;
    }
    uVar1 = 0x19;
  }
  if ((*(uint *)(DAT_0000bcbc + 0x28) & 0x400) != 0) {
    uVar1 = 0x1a;
  }
  if (*(int *)(DAT_0000bcbc + 0x28) << 0x17 < 0) {
    uVar1 = 0x1b;
  }
  else if ((*(uint *)(DAT_0000bcbc + 0x28) & 0x2000) != 0) {
    uVar1 = 0x1c;
  }
  *(uint *)(DAT_0000bcbc + 0x28) = *(uint *)(DAT_0000bcbc + 0x28) | 0xff00;
  *param_2 = 0;
  return uVar1;
}

/* ============================================================================
 * address:  0x0000bcc0
 * name:     decode_connection_status_flags_to_event_code
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 decode_connection_status_flags_to_event_code(int param_1,undefined1 *param_2)

{
  int iVar1;
  undefined4 uVar2;
  
  if ((*(uint *)(DAT_0000bd34 + 0x28) & 0x10) == 0) {
    uVar2 = 0x10;
  }
  else {
    uVar2 = 0x11;
  }
  if ((*(uint *)(DAT_0000bd34 + 0x28) & 8) != 0) {
    uVar2 = 0x12;
  }
  if (*(int *)(DAT_0000bd34 + 0x28) << 0x1e < 0) {
    if ((*(int *)(DAT_0000bd34 + 0x28) << 0x18 < 0) && (param_1 != 0)) {
      *(uint *)(DAT_0000bd34 + 0x28) = *(uint *)(DAT_0000bd34 + 0x28) & 0xffffff7f;
    }
    uVar2 = 0x13;
  }
  iVar1 = DAT_0000bd34;
  if ((*(uint *)(DAT_0000bd34 + 0x28) & 1) != 0) {
    uVar2 = 0x14;
  }
  if ((*(uint *)(DAT_0000bd34 + 0x28) & 0x20) != 0) {
    uVar2 = 0x15;
  }
  if (*(int *)(DAT_0000bd34 + 0x28) << 0x1a < 0) {
    *(uint *)(DAT_0000bd34 + 0x24) = *(uint *)(DAT_0000bd34 + 0x24) & 0xffffdfff;
  }
  *(uint *)(iVar1 + 0x28) = *(uint *)(iVar1 + 0x28) | 0xff;
  *param_2 = 0;
  return uVar2;
}

/* ============================================================================
 * address:  0x0000bd38
 * name:     decode_usb_fault_and_dispatch_or_halt
 * size:     272 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void decode_usb_fault_and_dispatch_or_halt(undefined4 *param_1,undefined4 *param_2,uint param_3)

{
  short sVar1;
  bool bVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  undefined4 *puVar6;
  undefined4 *puVar7;
  char local_79;
  undefined1 auStack_78 [28];
  uint local_5c;
  
  iVar3 = DAT_0000be4c;
  puVar6 = (undefined4 *)0x0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(0);
  }
  InstructionSynchronizationBarrier(0xf);
  puVar7 = puVar6;
  if ((((param_3 & 0xff000000) == 0xff000000) && ((param_3 & 0xc) != 8)) &&
     (puVar7 = param_2, -1 < (int)(param_3 << 0x1c))) {
    puVar6 = (undefined4 *)0x1;
    puVar7 = param_1;
  }
  local_79 = '\0';
  switch(*(uint *)(DAT_0000be4c + 4) & 0x1ff) {
  case 3:
    if (((-1 < *(int *)(DAT_0000be4c + 0x2c) << 0x1e) && (-1 < *(int *)(DAT_0000be4c + 0x2c))) &&
       (*(int *)(DAT_0000be4c + 0x2c) << 1 < 0)) {
      iVar4 = puVar7[6];
      *(uint *)(DAT_0000be4c + 0x14) = *(uint *)(DAT_0000be4c + 0x14) | 0x100;
      DataSynchronizationBarrier(0xf);
      InstructionSynchronizationBarrier(0xf);
      sVar1 = *(short *)(iVar4 + -2);
      *(uint *)(iVar3 + 0x14) = *(uint *)(iVar3 + 0x14) & 0xfffffeff;
      DataSynchronizationBarrier(0xf);
      InstructionSynchronizationBarrier(0xf);
      if (sVar1 == -0x20fe) {
        uVar5 = *puVar7;
        break;
      }
      if ((*(uint *)(iVar3 + 0x28) & 0xff) != 0) {
        uVar5 = 1;
        goto LAB_0000be04;
      }
      if ((*(uint *)(iVar3 + 0x28) & 0xff00) != 0) {
        uVar5 = 1;
        goto LAB_0000be1e;
      }
      if (0xffff < *(uint *)(iVar3 + 0x28)) goto switchD_0000bd76_caseD_6;
    }
  default:
    uVar5 = 0;
    break;
  case 4:
    uVar5 = 0;
LAB_0000be04:
    uVar5 = decode_connection_status_flags_to_event_code(uVar5,&local_79);
    break;
  case 5:
    uVar5 = 0;
LAB_0000be1e:
    uVar5 = decode_priority_group_bit_position_variant_b(uVar5,&local_79);
    break;
  case 6:
switchD_0000bd76_caseD_6:
    uVar5 = decode_priority_group_bit_position();
  }
  if (local_79 == '\0') {
    copy_bytes(auStack_78,puVar7,0x68);
    if (puVar6 == (undefined4 *)0x0) {
      local_5c = local_5c & 0xfffffe00;
    }
    else if ((local_5c & 0x1ff) == 0) {
      local_5c = ~(~(local_5c >> 9) << 9);
    }
    thunk_handle_fatal_error_halt_and_abort_thread(uVar5,auStack_78);
  }
  return;
}

/* ============================================================================
 * address:  0x0000be50
 * name:     z_arm_fault_init
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_arm_fault_init(void)

{
  *(uint *)(DAT_0000be5c + 0x14) = *(uint *)(DAT_0000be5c + 0x14) | 0x10;
  return;
}

/* ============================================================================
 * address:  0x0000be60
 * name:     z_arm_hard_fault
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_arm_hard_fault(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  
  uVar1 = getMainStackPointer();
  uVar2 = getProcessStackPointer();
  decode_usb_fault_and_dispatch_or_halt(uVar1,uVar2);
  return uVar1;
}

/* ============================================================================
 * address:  0x0000be74
 * name:     z_arm_interrupt_init
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_arm_interrupt_init(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  
  iVar1 = DAT_0000be88;
  iVar3 = 0;
  do {
    iVar2 = iVar1 + iVar3;
    iVar3 = iVar3 + 1;
    *(undefined1 *)(iVar2 + 0x300) = 0x20;
  } while (iVar3 != 0x3c);
  return;
}

/* ============================================================================
 * address:  0x0000bf0c
 * name:     arch_swap
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int arch_swap(int param_1)

{
  int iVar1;
  int iVar2;

  iVar1 = *(int *)(DAT_0000bf38 + 8);
  iVar2 = *(int *)DAT_0000bf3c;
  *(int *)(iVar1 + 0x88) = param_1;
  *(int *)(iVar1 + 0x8c) = iVar2;
  *(uint *)(DAT_0000bf40 + 4) = *(uint *)(DAT_0000bf40 + 4) | 0x10000000;
  setBasePriority(0);
  InstructionSynchronizationBarrier(0xf);
  iVar1 = *(int *)(DAT_0000bf38 + 8);
  return *(int *)(iVar1 + 0x8c);
}

/* ============================================================================
 * address:  0x0000bf44
 * name:     z_arm_pendsv
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* ARM Cortex-M PendSV context-switch trampoline. The register-list
 * save/restore (stmia/ldmia r4-r9,sl,fp,ip and the conditional
 * vstmia/vldmia s16-s31 FPU block) has no direct C expression and is
 * described in comments rather than translated line-for-line. */

void z_arm_pendsv(void)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;

  iVar1 = *(int *)(DAT_0000bfd0 + 8);
  *(undefined1 *)(iVar1 + 0xd1) = (undefined1)in_lr;
  /* stmia.w [iVar1+0x30], {r4,r5,r6,r7,r8,r9,sl,fp,ip} -- save PSP and
   * callee-saved registers into the outgoing thread's stack-save area. */
  if ((in_lr & 0x10) == 0) {
    /* vstmia [iVar1+0x90], {s16-s31} -- save FP callee-saved registers. */
  }
  setBasePriority(0x20);
  InstructionSynchronizationBarrier(0xf);
  iVar1 = *(int *)(DAT_0000bfd0 + 0x18);
  *(int *)(DAT_0000bfd0 + 8) = iVar1;
  *(undefined4 *)DAT_0000bfd4 = 0x8000000;
  uVar2 = *(uint *)(iVar1 + 0x84);
  *(uint *)DAT_0000bfd8 = uVar2;
  in_lr = *(char *)(iVar1 + 0xd1);
  uVar3 = *(undefined4 *)(iVar1 + 0x88);
  *(undefined4 *)(iVar1 + 0x88) = 0;
  setBasePriority(uVar3);
  if ((in_lr & 0x10) == 0) {
    /* vmsr fpscr,#0 -- clear FPSCR for the incoming thread. */
  }
  else {
    /* vldmia [iVar1+0x90], {s16-s31} -- restore FP callee-saved registers. */
  }
  /* bic CONTROL,#4; msr CONTROL; isb -- switch to the incoming thread's
   * FP/stack mode. */
  InstructionSynchronizationBarrier(0xf);
  /* ldmia.w [iVar1+0x30], {r4,r5,r6,r7,r8,r9,sl,fp,ip}; msr PSP,ip --
   * restore callee-saved registers and the incoming thread's PSP. */
  return;
}

/* ============================================================================
 * address:  0x0000bfdc
 * name:     z_arm_svc
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* SVC exception trampoline. The raw beq.n at 0xbff2 branches to the same
 * address as its own fallthrough, so the apparent SVC #2 special case
 * (bVar1 == 2) has no observable distinct handling here -- see the open
 * SVC #2 ABI question recorded in docs/ROUND169. */

undefined4 z_arm_svc(void)

{
  int iVar1;
  byte bVar1;

  if ((in_lr & 4) == 0) {
    iVar1 = getMainStackPointer();
  }
  else {
    iVar1 = getProcessStackPointer();
  }
  bVar1 = *(byte *)(*(int *)(iVar1 + 24) - 2);
  tailcall_helper_with_stack_word0_and_stack_pointer((undefined4 *)iVar1);
  /* The raw epilogue restores the saved incoming r0 (iVar1) and LR. */
  return iVar1;
}

/* ============================================================================
 * address:  0x0000bffc
 * name:     write_irq_priority_byte_by_signed_index
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Negative indices address a small lookup table at DAT_0000c020;
 * non-negative indices write directly into the NVIC IPR byte array at
 * 0xe000e100 (after being rebased by -0x20000000 to drop the alias
 * window and masked to 0xff), matching Zephyr's z_arm_irq_priority_set
 * shape for system-exception vs. external-IRQ priority bytes. */

void write_irq_priority_byte_by_signed_index(int param_1,byte param_2)

{
  byte bVar1;

  bVar1 = (byte)(param_2 << 5);
  if (param_1 < 0) {
    *(byte *)(DAT_0000c020 + (param_1 & 0xf)) = bVar1;
  }
  else {
    *(byte *)(param_1 + -0x1fffdf00) = bVar1;
  }
  return;
}

/* ============================================================================
 * address:  0x0000be8c
 * name:     z_arm_reset
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Cortex-M reset entry point: masks interrupts, sets up the initial Process
 * Stack Pointer, switches the active stack pointer from MSP to PSP, and
 * hands off to the next-stage init at 0xc040 (never returns). The initial
 * PSP value (0x2000d718 + 0x800 = 0x2000df18) and the handoff target are
 * literal-pool constants baked into this function's own byte range. */

void z_arm_reset(void)

{
  undefined4 uVar1;

  call_system_init_then_set_dat_40000308_to_0x4000000();
  setBasePriority(0x20);
  setProcessStackPointer(0x2000df18);
  /* mrs r0, CONTROL; orrs r0, #2; msr CONTROL, r0 -- select PSP as the
   * active stack pointer (no named CONTROL-register helper in this
   * codebase; see the same pattern documented as a comment in
   * z_arm_pendsv). */
  InstructionSynchronizationBarrier(0xf);
  uVar1 = z_arm_prep_c();
  return;
}

/* ============================================================================
 * address:  0x0000bebc
 * name:     NVIC_SystemReset
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Standard CMSIS NVIC_SystemReset(): preserves the current SCB->AIRCR
 * PRIGROUP field, writes the VECTKEY + SYSRESETREQ bits to request a
 * system reset, then spins forever waiting for the reset to take effect. */

void NVIC_SystemReset(void)

{
  DataSynchronizationBarrier(0xf);
  *(uint *)(DAT_0000bed8 + 0xc) = DAT_0000bedc | *(uint *)(DAT_0000bed8 + 0xc) & 0x700;
  DataSynchronizationBarrier(0xf);
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}

/* ============================================================================
 * address:  0x0000bee0
 * name:     z_impl_k_thread_abort
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int z_impl_k_thread_abort(int param_1)

{
  byte bVar1;
  bool bVar2;
  int iVar3;
  uint uVar4;
  undefined4 uVar5;
  
  iVar3 = DAT_0000bf08;
  if (*(int *)(DAT_0000bf04 + 8) == param_1) {
    uVar4 = 0;
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      uVar4 = getCurrentExceptionNumber();
      uVar4 = uVar4 & 0x1ff;
    }
    if (uVar4 != 0) {
      *(uint *)(DAT_0000bf08 + 4) = *(uint *)(DAT_0000bf08 + 4) | 0x10000000;
      *(uint *)(iVar3 + 0x24) = *(uint *)(iVar3 + 0x24) & 0xffff7fff;
    }
  }
  uVar5 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar5 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar4 = getBasePriority(), uVar4 == 0 || 0x20 < uVar4)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if ((int)((uint)*(byte *)(param_1 + 0xc) << 0x1f) < 0) {
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(0);
    }
    iVar3 = 4;
    software_interrupt(2);
  }
  else {
    bVar1 = *(byte *)(param_1 + 0xd);
    iVar3 = param_1;
    if (-1 < (int)((uint)bVar1 << 0x1c)) {
      if ((char)bVar1 < '\0') {
        *(byte *)(param_1 + 0xd) = bVar1 & 0x5f | 8;
        sys_dlist_remove();
      }
      else {
        *(byte *)(param_1 + 0xd) = bVar1 & 0xdf | 8;
      }
      if (*(int *)(param_1 + 8) != 0) {
        unpend_thread_no_timeout(param_1);
      }
      z_abort_timeout(param_1 + 0x18);
      while ((iVar3 = *(int *)(param_1 + 0x58), iVar3 != param_1 + 0x58 && (iVar3 != 0))) {
        unpend_thread_no_timeout(iVar3);
        z_abort_timeout(iVar3 + 0x18);
        *(undefined4 *)(iVar3 + 0x8c) = 0;
        ready_thread(iVar3);
      }
      update_cache(1);
      iVar3 = clear_bit1_on_matching_thread_with_priv_guard(param_1);
      if (*(int *)(_DAT_000149b0 + 8) == param_1) {
        uVar4 = 0;
        bVar2 = (bool)isCurrentModePrivileged();
        if (bVar2) {
          uVar4 = getCurrentExceptionNumber();
          uVar4 = uVar4 & 0x1ff;
        }
        if (uVar4 == 0) {
          iVar3 = arch_swap(uVar5);
        }
      }
    }
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
  }
  return iVar3;
}

