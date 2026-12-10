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
 * (bucket 0x0000e000-0x0000ffff). */

/* ============================================================================
 * address:  0x0000e010
 * name:     byte_swap_words_and_copy_clamped_to_16
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint byte_swap_words_and_copy_clamped_to_16(int param_1,uint param_2)

{
  uint uVar1;
  uint *puVar2;
  uint *puVar3;
  uint *puVar4;
  uint auStack_28 [5];
  
  puVar4 = auStack_28;
  uVar1 = 0;
  puVar2 = DAT_0000e064;
  if (param_1 != 0) {
    do {
      puVar3 = puVar2 + 1;
      *puVar4 = *puVar2 << 0x18 | *puVar2 >> 0x18 | *puVar2 >> 8 & 0xff00 | (*puVar2 & 0xff00) << 8;
      puVar2 = puVar3;
      puVar4 = puVar4 + 1;
    } while (puVar3 != DAT_0000e068);
    uVar1 = param_2;
    if (0xf < param_2) {
      uVar1 = 0x10;
    }
    copy_bytes(param_1,auStack_28);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000e06c
 * name:     store_r1_through_context_offset_0x10_or_minus22_on_zero
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int store_r1_through_context_offset_0x10_or_minus22_on_zero(int param_1,unsigned int param_2)

{
  int iVar1;

  iVar1 = *(int *)(param_1 + 0x10);
  if (param_2 == 0) {
    return -22;
  }
  *(unsigned int *)(iVar1 + 4) = param_2;
  return 0;
}

/* ============================================================================
 * address:  0x0000e07c
 * name:     return_zero_or_minus134_if_unsigned_r1_gt_1
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int return_zero_or_minus134_if_unsigned_r1_gt_1(int param_1,unsigned int param_2)

{
  if (param_2 > 1) {
    return -134;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000e088
 * name:     zero_two_fixed_ranges_0x480_bytes_each
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

unsigned int zero_two_fixed_ranges_0x480_bytes_each(void)

{
  extern void fill_bytes_with_value(unsigned char *param_1,unsigned char param_2,int param_3);
  fill_bytes_with_value((unsigned char *)0x2000f459,0,0x480);
  fill_bytes_with_value((unsigned char *)0x20007455,0,0x480);
  return 0;
}

/* ============================================================================
 * address:  0x0000e0b0
 * name:     process_encoder_edge_transition_and_post_event
 * size:     460 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void process_encoder_edge_transition_and_post_event(uint param_1,undefined4 param_2,uint param_3,uint param_4)

{
  byte bVar1;
  byte *pbVar2;
  char *pcVar3;
  byte *pbVar4;
  char *pcVar5;
  uint uVar6;
  uint uVar7;
  uint local_24;
  uint local_20;
  uint local_1c;
  
  pbVar4 = DAT_0000e29c;
  pbVar2 = DAT_0000e27c;
  uVar6 = (uint)*DAT_0000e27c;
  uVar7 = (uint)*DAT_0000e29c;
  local_24 = param_1;
  local_20 = param_2;
  if (uVar6 == param_4) {
    *DAT_0000e294 = (char)param_3;
    pcVar3 = DAT_0000e290;
    pcVar5 = DAT_0000e284;
    if (param_3 != 0) {
      if (*DAT_0000e290 != '\0') {
        uVar6 = (uint)((ulonglong)DAT_0000e298 * (ulonglong)uVar7 >> 0x20);
        local_1c = 1;
        local_24 = uVar6 >> 1;
        local_20 = uVar7 + (uVar6 >> 1) * -9 & 0xff;
        z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
        k_work_submit(DAT_0000e28c);
        *pcVar3 = '\0';
      }
      local_1c = 0;
      local_24 = param_1;
      local_20 = param_2;
      z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
      k_work_submit(DAT_0000e28c);
      *DAT_0000e284 = '\x01';
      return;
    }
    if (*DAT_0000e284 != '\0') {
      local_1c = 1;
      z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
      k_work_submit(DAT_0000e28c);
      *pcVar5 = '\0';
    }
    if (*DAT_0000e280 == '\0') {
      return;
    }
    if (*DAT_0000e290 != '\0') {
      return;
    }
    bVar1 = *pbVar4;
    pcVar5 = DAT_0000e290;
  }
  else {
    if (uVar7 != param_4) {
      local_1c = param_3 ^ 1;
      z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
      k_work_submit(DAT_0000e28c);
      return;
    }
    *DAT_0000e280 = (char)param_3;
    pcVar3 = DAT_0000e290;
    pcVar5 = DAT_0000e284;
    if (param_3 != 0) {
      if (*DAT_0000e284 != '\0') {
        uVar7 = (uint)((ulonglong)DAT_0000e298 * (ulonglong)uVar6 >> 0x20);
        local_1c = 1;
        local_24 = uVar7 >> 1;
        local_20 = uVar6 + (uVar7 >> 1) * -9 & 0xff;
        z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
        k_work_submit(DAT_0000e28c);
        *pcVar5 = '\0';
      }
      local_1c = 0;
      local_24 = param_1;
      local_20 = param_2;
      z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
      k_work_submit(DAT_0000e28c);
      *DAT_0000e290 = '\x01';
      return;
    }
    if (*DAT_0000e290 != '\0') {
      local_1c = 1;
      z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
      k_work_submit(DAT_0000e28c);
      *pcVar3 = '\0';
    }
    if (*DAT_0000e294 == '\0') {
      return;
    }
    if (*DAT_0000e284 != '\0') {
      return;
    }
    bVar1 = *pbVar2;
    pcVar5 = DAT_0000e284;
  }
  local_1c = 0;
  uVar6 = (uint)((ulonglong)DAT_0000e298 * (ulonglong)(uint)bVar1 >> 0x20);
  local_24 = uVar6 >> 1;
  local_20 = (uint)bVar1 + (uVar6 >> 1) * -9 & 0xff;
  z_impl_k_msgq_put(DAT_0000e288,&local_24,0,0);
  k_work_submit(DAT_0000e28c);
  *pcVar5 = '\x01';
  return;
}

/* ============================================================================
 * address:  0x0000e9dc
 * name:     binary_search_bucket_and_forward_scaled_event
 * size:     178 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void binary_search_bucket_and_forward_scaled_event(void)

{
  short sVar1;
  char cVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  int iVar8;
  
  uVar6 = (uint)*DAT_0000ea90;
  sVar1 = (short)*DAT_0000ea94;
  iVar7 = DAT_0000ea98 + uVar6 * 0x50;
  if (sVar1 < *(short *)(DAT_0000ea98 + uVar6 * 0x50)) {
    uVar5 = 0;
  }
  else if (sVar1 < *(short *)(iVar7 + 0x4e)) {
    iVar8 = 0x27;
    uVar5 = 0;
    do {
      uVar4 = iVar8 + uVar5;
      iVar3 = (int)uVar4 >> 1;
      if (sVar1 < *(short *)(iVar7 + iVar3 * 2)) {
        iVar8 = iVar3 + -1;
      }
      else {
        if (iVar3 == 0x27) goto LAB_0000ea86;
        uVar5 = iVar3 + 1;
        if (sVar1 < *(short *)((uVar4 & 0xfffffffe) + iVar7 + 2)) {
          uVar5 = uVar5 & 0xff;
          goto LAB_0000ea3c;
        }
      }
    } while ((int)uVar5 <= iVar8);
    uVar5 = uVar5 & 0xff;
  }
  else {
LAB_0000ea86:
    uVar5 = 0x28;
  }
LAB_0000ea3c:
  uVar4 = (*DAT_0000ea94 * 0xce4 & 0x7fffffffU) >> 0xf;
  iVar7 = DAT_0000eaa4 + uVar6 * 0x10;
  cVar2 = *(char *)(DAT_0000ea9c + uVar6) + '\x01';
  if (*(char *)(iVar7 + 0xf) != '\0') {
    forward_arguments_with_selector_3(cVar2,*DAT_0000eaa0,uVar5,uVar4,*(undefined1 *)(iVar7 + 0xc),
                 *(undefined1 *)(iVar7 + 0xd));
    return;
  }
  uVar6 = *(byte *)(iVar7 + 0xe) - 3;
  if ((int)uVar6 < 1) {
    uVar6 = 1;
  }
  forward_arguments_with_selector_3(cVar2,*DAT_0000eaa0,uVar5,uVar4,(uint)*(byte *)(iVar7 + 0xe),uVar6 & 0xff);
  return;
}

/* ============================================================================
 * address:  0x0000eaa8
 * name:     atomic_store_u32_1_to_0x20007820_retry_until_success
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void atomic_store_u32_1_to_0x20007820_retry_until_success(void)

{
  uint uVar1;

  do {
    uVar1 = __ldaex((uint *)0x20007820);
    (void)uVar1;
    uVar1 = __stlex(1, (uint *)0x20007820);
  } while (uVar1 != 0);
  return;
}

/* ============================================================================
 * address:  0x0000eac0
 * name:     atomic_store_u32_0_to_0x20007820_retry_until_success
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void atomic_store_u32_0_to_0x20007820_retry_until_success(void)

{
  uint uVar1;

  do {
    uVar1 = __ldaex((uint *)0x20007820);
    (void)uVar1;
    uVar1 = __stlex(0, (uint *)0x20007820);
  } while (uVar1 != 0);
  return;
}

/* ============================================================================
 * address:  0x0000ead8
 * name:     test_u32_0x20007820_nonzero
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint test_u32_0x20007820_nonzero(void)

{
  /* The raw LDA is an acquire load; this value-level model keeps its test. */
  return *(volatile uint *)0x20007820 != 0;
}

/* ============================================================================
 * address:  0x0000eaec
 * name:     scan_72_records_offset_0xc_return_first_nonzero_or_zero
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 scan_72_records_offset_0xc_return_first_nonzero_or_zero(void)

{
  char *pcVar1;
  int iVar2;
  char cVar3;

  iVar2 = DAT_0000eb04;
  do {
    pcVar1 = (char *)(iVar2 + 0xc);
    iVar2 = iVar2 + 0x10;
    cVar3 = *pcVar1;
    if (cVar3 != '\0') {
      return cVar3;
    }
  } while (iVar2 != DAT_0000eb04 + 0x480);
  return cVar3;
}

/* ============================================================================
 * address:  0x0000eb08
 * name:     read_u32_at_0x2000781c
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_at_0x2000781c(void)

{
  return *DAT_0000eb10;
}

/* ============================================================================
 * address:  0x0000eb14
 * name:     kscan_adc_init
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 kscan_adc_init(undefined4 param_1)

{
  if (*(char *)(DAT_0000eb34 + 8) != '\0') {
    return param_1;
  }
  *(undefined2 *)(DAT_0000eb34 + 8) = 1;
  configure_and_start_dma_channel_transfer(0x48);
  configure_lpadc_commands_and_enable_trigger();
  return configure_sctimer_channels_for_kscan_adc();
}

/* ============================================================================
 * address:  0x0000eb38
 * name:     clear_second_pending_flag_and_release_paired_slots
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_second_pending_flag_and_release_paired_slots(void)

{
  int iVar1;
  
  iVar1 = DAT_0000eb54;
  if ((*(char *)(DAT_0000eb54 + 8) != '\0') && (*(char *)(DAT_0000eb54 + 9) != '\0')) {
    set_or_clear_pair_of_8_byte_slots_from_0x60(1);
    *(undefined1 *)(iVar1 + 9) = 0;
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000eb58
 * name:     process_pending_slot_transition_and_sleep
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void process_pending_slot_transition_and_sleep(void)

{
  int iVar1;
  
  iVar1 = DAT_0000eb80;
  if (((*(char *)(DAT_0000eb80 + 8) != '\0') && (*(char *)(DAT_0000eb80 + 9) == '\0')) &&
     (*DAT_0000eb84 != 0)) {
    set_or_clear_pair_of_8_byte_slots_from_0x60();
    *(undefined1 *)(iVar1 + 9) = 1;
    z_impl_k_sleep(3,0);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0000eb88
 * name:     is_pending_slot_transition_armed
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool is_pending_slot_transition_armed(void)

{
  if ((*(char *)(DAT_0000eba4 + 8) != '\0') && (*(char *)(DAT_0000eba4 + 9) == '\0')) {
    return *DAT_0000eba8 != 0;
  }
  return false;
}

/* ============================================================================
 * address:  0x0000ec80
 * name:     elapsed
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Removing unreachable block (ram,0x0000ecc0) */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int elapsed(void)

{
  int *piVar1;
  uint uVar2;
  uint uVar3;
  
  piVar1 = DAT_0000ecc8;
  uVar2 = *DAT_0000ecc4;
  uVar3 = uVar2;
  if (_DAT_e000e018 == 0) {
    if ((_DAT_e000e010 & 0x10000) == 0) goto LAB_0000ec9e;
  }
  else {
    uVar3 = _DAT_e000e018;
    if (_DAT_e000e018 == 0) {
      uVar3 = uVar2;
    }
    if (((_DAT_e000e010 & 0x10000) == 0) && (uVar3 <= _DAT_e000e018)) goto LAB_0000ec9e;
  }
  *DAT_0000ecc8 = *DAT_0000ecc8 + uVar2;
LAB_0000ec9e:
  return (uVar2 + *piVar1) - uVar3;
}

/* ============================================================================
 * address:  0x0000ed04
 * name:     sys_clock_isr
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void sys_clock_isr(void)

{
  uint *puVar1;
  uint *puVar2;
  uint *puVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  
  elapsed();
  puVar3 = DAT_0000ed50;
  puVar2 = DAT_0000ed4c;
  uVar4 = *DAT_0000ed4c;
  uVar6 = *DAT_0000ed50;
  puVar1 = DAT_0000ed50 + 1;
  uVar5 = uVar4 + uVar6;
  *DAT_0000ed50 = uVar5;
  puVar3[1] = *puVar1 + (uint)CARRY4(uVar4,uVar6);
  *puVar2 = 0;
  puVar2 = DAT_0000ed54;
  uVar6 = *DAT_0000ed54;
  puVar1 = DAT_0000ed54 + 1;
  uVar4 = ((uVar5 - uVar6) / 15000) * 15000;
  *DAT_0000ed54 = uVar4 + uVar6;
  puVar2[1] = *puVar1 + (uint)CARRY4(uVar4,uVar6);
  sys_clock_announce();
  if (*(int *)(DAT_0000bbf4 + 0x18) != *(int *)(DAT_0000bbf4 + 8)) {
    *DAT_0000bbf8 = 0x10000000;
  }
  return;
}

/* ============================================================================
 * address:  0x0000ed58
 * name:     sys_clock_set_timeout
 * size:     232 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void sys_clock_set_timeout(int param_1,int param_2)

{
  uint *puVar1;
  uint *puVar2;
  uint *puVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  uint uVar8;
  undefined4 uVar9;
  uint uVar10;
  bool bVar11;
  
  puVar3 = DAT_0000ee50;
  if (param_2 == 0) {
    uVar10 = *DAT_0000ee50;
    if (param_1 != -1) goto LAB_0000ed82;
    param_1 = 0x45d;
  }
  else {
    if (param_1 == -1) {
      _DAT_e000e010 = _DAT_e000e010 & 0xfffffffe;
      *DAT_0000ee50 = 0xff000000;
      return;
    }
    uVar10 = *DAT_0000ee50;
LAB_0000ed82:
    if (param_1 < 2) {
      param_1 = 0;
      goto LAB_0000eda2;
    }
  }
  if (0x45d < param_1) {
    param_1 = 0x45e;
  }
  param_1 = param_1 + -1;
LAB_0000eda2:
  uVar9 = 0;
  bVar11 = (bool)isCurrentModePrivileged();
  if (bVar11) {
    uVar9 = getBasePriority();
  }
  bVar11 = (bool)isCurrentModePrivileged();
  if ((bVar11) && (uVar8 = getBasePriority(), uVar8 == 0 || 0x20 < uVar8)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  uVar4 = elapsed();
  uVar8 = _DAT_e000e018;
  puVar2 = DAT_0000ee40;
  uVar6 = *DAT_0000ee40;
  puVar1 = DAT_0000ee40 + 1;
  uVar5 = uVar4 + uVar6;
  *DAT_0000ee40 = uVar5;
  puVar2[1] = *puVar1 + (uint)CARRY4(uVar4,uVar6);
  *DAT_0000ee44 = 0;
  iVar7 = uVar5 - *DAT_0000ee48;
  if (iVar7 < 0) {
    uVar4 = 0x400;
  }
  else {
    uVar4 = ((uint)(&LAB_00003a96_1 + param_1 * 15000 + iVar7) / 15000) * 15000 +
            (*DAT_0000ee48 - uVar5);
    if (uVar4 < 0x400) {
      uVar4 = 0x400;
    }
    if (DAT_0000ee4c <= uVar4) {
      uVar4 = DAT_0000ee4c;
    }
  }
  *puVar3 = uVar4;
  uVar5 = _DAT_e000e018;
  _DAT_e000e014 = uVar4 - 1;
  bVar11 = uVar8 < _DAT_e000e018;
  _DAT_e000e018 = 0;
  uVar8 = uVar8 - uVar5;
  if (bVar11) {
    uVar8 = uVar8 + uVar10;
  }
  uVar10 = *puVar2;
  *puVar2 = uVar8 + uVar10;
  puVar2[1] = puVar2[1] + (uint)CARRY4(uVar8,uVar10);
  bVar11 = (bool)isCurrentModePrivileged();
  if (bVar11) {
    setBasePriority(uVar9);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0000ee90
 * name:     is_tagged_value_empty_or_zero
 * size:     202 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool is_tagged_value_empty_or_zero(int *param_1)

{
  byte bVar1;
  char cVar2;
  byte bVar3;
  uint uVar4;
  int iVar5;
  ushort *puVar6;
  char *pcVar7;
  undefined1 auStack_30 [44];
  
  bVar1 = *(byte *)((int)param_1 + 0x16);
  if (0x3f < bVar1) {
    if ((bVar1 & 0xc0) == 0x80) {
      uVar4 = param_1[7];
    }
    else {
      if ((bVar1 & 0xc0) != 0x40) {
        return false;
      }
      if (((bVar1 & 0xf) == 10) || (uVar4 = *(uint *)(*param_1 + 0xc), uVar4 == DAT_0000ef5c)) {
        uVar4 = *(uint *)param_1[7];
      }
    }
    goto LAB_0000eeba;
  }
  bVar3 = bVar1 & 0x30;
  if ((bVar1 & 0x30) == 0) {
    return (bool)bVar3;
  }
  if ((bVar3 == 0x20) || (bVar3 == 0x30)) {
    puVar6 = (ushort *)param_1[8];
  }
  else {
    if ((bVar3 == 0x10) && ((byte *)param_1[8] != (byte *)0x0)) {
      uVar4 = (uint)*(byte *)param_1[8];
      goto LAB_0000eeba;
    }
    if (*(int *)(*param_1 + 8) != 0) {
      return false;
    }
    bVar3 = bVar1 & 0xf;
    if (bVar3 < 6) {
      pcVar7 = (char *)param_1[7];
      do {
        if (pcVar7 == (char *)param_1[7] + *(ushort *)((int)param_1 + 0x12)) {
          return true;
        }
        cVar2 = *pcVar7;
        pcVar7 = pcVar7 + 1;
      } while (cVar2 == '\0');
      return false;
    }
    if (bVar3 != 6) {
      if (bVar3 == 7) {
        uVar4 = (uint)*(byte *)param_1[7];
      }
      else {
        if (bVar3 != 0xb) {
          if ((bVar1 & 0xe) != 8) {
            return false;
          }
          iVar5 = zero_32_bytes_store_two_words_tailcall_0x199d0(auStack_30,param_1[9],param_1[7]);
          while( true ) {
            if (iVar5 == 0) {
              return true;
            }
            iVar5 = is_tagged_value_empty_or_zero(auStack_30);
            if (iVar5 == 0) break;
            iVar5 = advance_packed_cursor_and_test_index_nonzero(auStack_30);
          }
          return false;
        }
        uVar4 = (uint)*(ushort *)((int)param_1 + 0x12);
      }
      goto LAB_0000eeba;
    }
    puVar6 = (ushort *)param_1[7];
  }
  uVar4 = (uint)*puVar6;
LAB_0000eeba:
  return uVar4 == 0;
}

/* ============================================================================
 * address:  0x0000ef60
 * name:     write_value_by_field_type_tag
 * size:     236 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_value_by_field_type_tag(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  int iVar2;
  undefined4 uVar3;
  ushort *puVar4;
  ushort *puVar5;
  ushort *puVar6;
  
  if (*(int *)(param_2 + 0x1c) == 0) {
    return 1;
  }
  iVar2 = write_mapped_u16_field_as_varint(param_1,param_2);
  if (iVar2 == 0) {
    return 0;
  }
  bVar1 = *(byte *)(param_2 + 0x16);
  switch(bVar1 & 0xf) {
  case 0:
    uVar3 = write_u32_varint_to_output_context(param_1,**(char **)(param_2 + 0x1c) != '\0');
    return uVar3;
  case 1:
  case 2:
  case 3:
    uVar3 = write_width_selected_integer_as_varint(param_1,param_2);
    return uVar3;
  case 4:
  case 5:
    if (*(short *)(param_2 + 0x12) == 4) {
      uVar3 = write_four_bytes_from_pointer(param_1,*(undefined4 *)(param_2 + 0x1c));
      return uVar3;
    }
    break;
  case 6:
    puVar6 = *(ushort **)(param_2 + 0x1c);
    puVar4 = (ushort *)0x0;
    puVar5 = puVar4;
    if (puVar6 != (ushort *)0x0) {
      if ((bVar1 < 0x40) && ((ushort *)(*(ushort *)(param_2 + 0x12) - 2) < (ushort *)(uint)*puVar6))
      {
        return 0;
      }
      puVar4 = puVar6 + 1;
      puVar5 = (ushort *)(uint)*puVar6;
    }
    goto LAB_0000f002;
  case 7:
    puVar4 = *(ushort **)(param_2 + 0x1c);
    if ((bVar1 & 0xc0) == 0x80) {
      puVar6 = (ushort *)0xffffffff;
    }
    else {
      if (*(ushort *)(param_2 + 0x12) == 0) {
        return 0;
      }
      puVar6 = (ushort *)(*(ushort *)(param_2 + 0x12) - 1);
    }
    puVar5 = (ushort *)0x0;
    if (puVar4 != (ushort *)0x0) {
      for (puVar5 = (ushort *)0x0; puVar5 != puVar6; puVar5 = (ushort *)((int)puVar5 + 1)) {
        if (*(char *)((int)puVar4 + (int)puVar5) == '\0') goto LAB_0000f002;
      }
      if (*(char *)((int)puVar4 + (int)puVar5) != '\0') {
        return 0;
      }
    }
    goto LAB_0000f002;
  case 8:
  case 9:
    if ((*(int *)(param_2 + 0x24) != 0) &&
       (((((bVar1 & 0xf) != 9 || (iVar2 = *(int *)(param_2 + 0x20), iVar2 == 0)) ||
         (*(code **)(iVar2 + -8) == (code *)0x0)) ||
        (iVar2 = (**(code **)(iVar2 + -8))(param_1,param_2,iVar2 + -4), iVar2 != 0)))) {
      uVar3 = write_length_prefixed_nested_message(param_1,*(undefined4 *)(param_2 + 0x24),*(undefined4 *)(param_2 + 0x1c),
                           param_4);
      return uVar3;
    }
    break;
  case 0xb:
    puVar4 = *(ushort **)(param_2 + 0x1c);
    puVar5 = (ushort *)(uint)*(ushort *)(param_2 + 0x12);
LAB_0000f002:
    uVar3 = write_length_prefixed_buffer(param_1,puVar4,puVar5);
    return uVar3;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000f07c
 * name:     write_data_in_16_byte_chunks_via_callback
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_data_in_16_byte_chunks_via_callback(int *param_1,int param_2,uint param_3)

{
  undefined4 uVar1;
  int iVar2;
  undefined1 auStack_20 [20];
  
  if (param_3 != 0) {
    if ((param_2 == 0) && (*param_1 != DAT_0000f0dc)) {
      while( true ) {
        if (param_3 < 0x11) {
          uVar1 = write_data_in_16_byte_chunks_via_callback(param_1,auStack_20,param_3);
          return uVar1;
        }
        iVar2 = write_data_in_16_byte_chunks_via_callback(param_1,auStack_20,0x10);
        if (iVar2 == 0) break;
        param_3 = param_3 - 0x10;
      }
      return 0;
    }
    if (((uint)param_1[2] < param_3) ||
       (iVar2 = (*(code *)*param_1)(param_1,param_2,param_3), iVar2 == 0)) {
      return 0;
    }
    if ((uint)param_1[2] < param_3) {
      iVar2 = 0;
    }
    else {
      iVar2 = param_1[2] - param_3;
    }
    param_1[2] = iVar2;
  }
  return 1;
}

/* ============================================================================
 * address:  0x0000f0e0
 * name:     read_field_value_including_repeated_and_nested
 * size:     440 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_field_value_including_repeated_and_nested(undefined4 param_1,int param_2,int *param_3)

{
  byte bVar1;
  ushort uVar2;
  char cVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  byte bVar7;
  ushort *puVar8;
  char *pcVar9;
  char acStack_4c [12];
  undefined4 local_40;
  char *local_3c;
  uint local_38;
  
  bVar1 = *(byte *)((int)param_3 + 0x16);
  if ((bVar1 & 0xc0) == 0) {
    bVar7 = bVar1 & 0x30;
    if (bVar7 != 0x20) {
      if (bVar7 < 0x21) {
        if ((bVar1 & 0x30) != 0) {
          if (bVar7 != 0x10) {
            return 0;
          }
          if ((undefined1 *)param_3[8] != (undefined1 *)0x0) {
            *(undefined1 *)param_3[8] = 1;
          }
        }
      }
      else {
        if (bVar7 != 0x30) {
          return 0;
        }
        if (((bVar1 & 0xe) == 8) && (*(short *)param_3[8] != (short)param_3[4])) {
          fill_bytes_with_value(param_3[7],bVar1 & 0xc0,*(undefined2 *)((int)param_3 + 0x12));
          iVar6 = param_3[9];
          if ((((*(int *)(iVar6 + 8) != 0) ||
               ((*(int *)(iVar6 + 0xc) != 0 || (**(int **)(iVar6 + 4) != 0)))) &&
              (iVar6 = zero_32_bytes_store_two_words_tailcall_0x199d0(&local_40,iVar6,param_3[7]), iVar6 != 0)) &&
             (iVar6 = clear_all_fields_including_repeated_and_nested(&local_40), iVar6 == 0)) {
            return 0;
          }
        }
        *(short *)param_3[8] = (short)param_3[4];
      }
LAB_0000f11a:
      iVar6 = read_value_by_field_type_tag(param_1,param_2,param_3);
      return iVar6;
    }
    puVar8 = (ushort *)param_3[8];
    param_3[7] = (uint)*puVar8 * (uint)*(ushort *)((int)param_3 + 0x12) + param_3[6];
    if ((param_2 == 2) && ((bVar1 & 0xf) < 6)) {
      iVar6 = read_length_delimited_subbuffer(param_1,&local_40);
      if (iVar6 != 0) {
        while( true ) {
          if ((local_38 == 0) || (*(ushort *)(param_3 + 5) <= *puVar8)) goto LAB_0000f1a4;
          iVar5 = read_value_by_field_type_tag(&local_40,0xff,param_3);
          if (iVar5 == 0) break;
          *puVar8 = *puVar8 + 1;
          param_3[7] = param_3[7] + (uint)*(ushort *)((int)param_3 + 0x12);
        }
        iVar6 = 0;
LAB_0000f1a4:
        if ((local_38 == 0) && (iVar5 = copy_tagged_field_after_consuming_payload(param_1,&local_40), iVar5 != 0)) {
          return iVar6;
        }
      }
    }
    else {
      uVar2 = *puVar8;
      *puVar8 = uVar2 + 1;
      if (uVar2 < *(ushort *)(param_3 + 5)) goto LAB_0000f11a;
    }
  }
  else {
    if ((bVar1 & 0xc0) != 0x40) {
      return 0;
    }
    if (*(int *)(*param_3 + 0xc) == 0) {
      iVar6 = skip_encoded_field_by_wire_type();
      return iVar6;
    }
    if (param_2 == 2) {
      iVar6 = read_length_delimited_subbuffer(param_1,&local_40);
      if (iVar6 == 0) {
        return 0;
      }
      do {
        uVar4 = local_38;
        iVar6 = (**(code **)(*param_3 + 0xc))(&local_40,0,param_3);
        if (iVar6 == 0) {
          return 0;
        }
      } while ((local_38 != 0) && (local_38 < uVar4));
      iVar6 = copy_tagged_field_after_consuming_payload(param_1,&local_40);
      return iVar6;
    }
    if (param_2 == 1) {
      iVar6 = write_data_in_16_byte_chunks_via_callback(param_1,acStack_4c,8);
      local_38 = 8;
    }
    else {
      if (param_2 != 5) {
        if (param_2 != 0) {
          return 0;
        }
        local_38 = 0;
        pcVar9 = acStack_4c;
        do {
          local_38 = local_38 + 1;
          if (local_38 == 0xb) {
            return 0;
          }
          iVar6 = write_data_in_16_byte_chunks_via_callback(param_1,pcVar9,1);
          if (iVar6 == 0) {
            return 0;
          }
          cVar3 = *pcVar9;
          pcVar9 = pcVar9 + 1;
        } while (cVar3 < '\0');
        goto LAB_0000f262;
      }
      iVar6 = write_data_in_16_byte_chunks_via_callback(param_1,acStack_4c);
      local_38 = 4;
    }
    if (iVar6 != 0) {
LAB_0000f262:
      local_40 = DAT_0000f298;
      local_3c = acStack_4c;
      iVar6 = (**(code **)(*param_3 + 0xc))(&local_40,0,param_3);
      return iVar6;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000f29c
 * name:     clear_all_fields_including_repeated_and_nested
 * size:     280 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 clear_all_fields_including_repeated_and_nested(int *param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  undefined1 local_4a;
  undefined1 uStack_49;
  uint local_48;
  undefined4 local_44;
  int iStack_40;
  undefined4 local_3c;
  undefined1 auStack_38 [40];
  
  local_3c = 0;
  local_44 = 0;
  iStack_40 = 0;
  local_48 = 0;
  local_4a = 0;
  if (*(int *)(*param_1 + 8) != 0) {
    local_44 = DAT_0000f3b4;
    local_3c = 0xffffffff;
    iStack_40 = *(int *)(*param_1 + 8);
    iVar3 = read_tag_and_shifted_value_fields(&local_44,&local_4a,&local_48,&uStack_49);
    if (iVar3 == 0) {
      return 0;
    }
  }
  do {
    uVar2 = (uint)*(byte *)((int)param_1 + 0x16);
    if ((uVar2 & 0xf) == 10) {
      for (iVar3 = *(int *)param_1[7]; iVar3 != 0; iVar3 = *(int *)(iVar3 + 8)) {
        iVar1 = initialize_40_byte_record_from_flag_selected_pointers(auStack_38,iVar3);
        if (iVar1 != 0) {
          *(undefined1 *)(iVar3 + 0xc) = 0;
          iVar1 = clear_all_fields_including_repeated_and_nested(auStack_38);
          if (iVar1 == 0) {
            return 0;
          }
        }
      }
    }
    else if (uVar2 < 0x40) {
      if ((uVar2 & 0x30) == 0x10) {
        if ((undefined1 *)param_1[8] != (undefined1 *)0x0) {
          *(undefined1 *)param_1[8] = 0;
        }
      }
      else if ((int)(uVar2 << 0x1a) < 0) goto LAB_0000f390;
      if (((*(byte *)((int)param_1 + 0x16) & 0xe) == 8) &&
         (((iVar3 = param_1[9], *(int *)(iVar3 + 8) != 0 || (*(int *)(iVar3 + 0xc) != 0)) ||
          (**(int **)(iVar3 + 4) != 0)))) {
        iVar3 = zero_32_bytes_store_two_words_tailcall_0x199d0(auStack_38,iVar3,param_1[7]);
        if ((iVar3 != 0) && (iVar3 = clear_all_fields_including_repeated_and_nested(auStack_38), iVar3 == 0)) {
          return 0;
        }
      }
      else {
        fill_bytes_with_value(param_1[7],0,*(undefined2 *)((int)param_1 + 0x12));
      }
    }
    else if (((uVar2 & 0xc0) == 0x80) && (*(undefined4 *)param_1[6] = 0, (int)(uVar2 << 0x1a) < 0))
    {
LAB_0000f390:
      *(undefined2 *)param_1[8] = 0;
    }
    if ((local_48 != 0) && (local_48 == *(ushort *)(param_1 + 4))) {
      iVar3 = read_field_value_including_repeated_and_nested(&local_44,local_4a,param_1);
      if (iVar3 == 0) {
        return 0;
      }
      iVar3 = read_tag_and_shifted_value_fields(&local_44,&local_4a,&local_48,&uStack_49);
      if (iVar3 == 0) {
        return 0;
      }
      if ((undefined1 *)param_1[8] != (undefined1 *)0x0) {
        *(undefined1 *)param_1[8] = 0;
      }
    }
    iVar3 = advance_packed_cursor_and_test_index_nonzero(param_1);
    if (iVar3 == 0) {
      return 1;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x0000f3b8
 * name:     CLOCK_AttachClk
 * size:     112 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void CLOCK_AttachClk(uint param_1)

{
  uint uVar1;
  
  if ((param_1 & 0x7fffffff) != 0) {
    if ((param_1 & 0xfff) != 0) {
      uVar1 = ((param_1 & 0xfff) >> 8) - 1;
      if ((param_1 & 0xff) == 0x3f) {
        *(uint *)(DAT_0000f428 + 0x98) = uVar1 & 1 | *(uint *)(DAT_0000f428 + 0x98) & 0xfffffffe;
      }
      else {
        *(uint *)((param_1 & 0xff) * 4 + 0x40000260) = uVar1 & 0xff;
      }
    }
    param_1 = param_1 >> 0xc;
    if ((param_1 != 0) && ((param_1 & 0xfff) != 0)) {
      uVar1 = ((param_1 & 0xfff) >> 8) - 1;
      if ((param_1 & 0xff) == 0x3f) {
        *(uint *)(DAT_0000f428 + 0x98) = *(uint *)(DAT_0000f428 + 0x98) & 0xfffffffe | uVar1 & 1;
        return;
      }
      *(uint *)((param_1 & 0xff) * 4 + 0x40000260) = uVar1 & 0xff;
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0000f42c
 * name:     CLOCK_SetupFROClocking
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_SetupFROClocking(int param_1)

{
  uint uVar1;
  
  if ((param_1 == DAT_0000f490) || (param_1 == DAT_0000f498)) {
    uVar1 = *(uint *)(DAT_0000f494 + 0x10) | 0x4000;
  }
  else {
    if (param_1 != DAT_0000f49c) {
      return 1;
    }
    uVar1 = *(uint *)(DAT_0000f494 + 0x10) | 0x40000000;
  }
  _DAT_400200c8 = 0x20;
  _DAT_40000228 = 0x8000000;
  _DAT_40000148 = 0x8000000;
  *(uint *)(DAT_0000f494 + 0x10) = uVar1;
  return 0;
}

/* ============================================================================
 * address:  0x0000f4a0
 * name:     CLOCK_SetFLASHAccessCyclesForFreq
 * size:     220 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CLOCK_SetFLASHAccessCyclesForFreq(uint param_1)

{
  undefined4 *puVar1;
  uint uVar2;
  uint uVar3;
  
  puVar1 = DAT_0000f5a8;
  uVar3 = _DAT_40000400 & 0x20;
  if (DAT_0000f57c < param_1) {
    if (DAT_0000f580 < param_1) {
      if (DAT_0000f584 < param_1) {
        if (DAT_0000f588 < param_1) {
          if (DAT_0000f58c < param_1) {
            if (DAT_0000f590 < param_1) {
              if (DAT_0000f594 < param_1) {
                if (DAT_0000f598 < param_1) {
                  if (DAT_0000f598 + 12000000 < param_1) {
                    if (DAT_0000f59c < param_1) {
                      if (DAT_0000f5a0 < param_1) {
                        if (DAT_0000f5a4 < param_1) {
                          uVar2 = 0xc;
                        }
                        else {
                          uVar2 = 0xb;
                        }
                      }
                      else {
                        uVar2 = 10;
                      }
                    }
                    else {
                      uVar2 = 9;
                    }
                  }
                  else {
                    uVar2 = 8;
                  }
                }
                else {
                  uVar2 = 7;
                }
              }
              else {
                uVar2 = 6;
              }
            }
            else {
              uVar2 = 5;
            }
          }
          else {
            uVar2 = 4;
          }
        }
        else {
          uVar2 = 3;
        }
      }
      else {
        uVar2 = 2;
      }
    }
    else {
      uVar2 = 1;
    }
  }
  else {
    uVar2 = 0;
  }
  _DAT_40000400 = _DAT_40000400 & 0xffffffdf;
  DAT_0000f5a8[0x3fa] = 0x1f;
  puVar1[0x20] = puVar1[0x20] & 0xfffffff0 | uVar2;
  *puVar1 = 2;
  do {
  } while (-1 < (int)(puVar1[0x3f8] << 0x1d));
  _DAT_40000400 = _DAT_40000400 & 0xffff0fff | uVar2 << 0xc | uVar3;
  return;
}

/* ============================================================================
 * address:  0x0000f5ac
 * name:     CLOCK_SetupExtClocking
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_SetupExtClocking(uint param_1)

{
  int iVar1;
  
  iVar1 = DAT_0000f5e4;
  if (param_1 <= DAT_0000f5e0) {
    *(undefined4 *)(DAT_0000f5e4 + 200) = 0x100;
    *(undefined4 *)(iVar1 + 200) = 0x100000;
    _DAT_40000a18 = _DAT_40000a18 | 0x20;
    *DAT_0000f5e8 = param_1;
    return 0;
  }
  return 1;
}

/* ============================================================================
 * address:  0x0000f604
 * name:     CLOCK_GetFro1MFreq
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

/* CLOCK_GetFro1MFreq: NXP MCUXpresso SDK fsl_clock.c -- exact 24B byte match, same report */
undefined4 CLOCK_GetFro1MFreq(void)

{
  undefined4 uVar1;
  
  uVar1 = 0;
  if ((_DAT_40000a18 & 0x40) != 0) {
    uVar1 = DAT_0000f618;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000f61c
 * name:     CLOCK_GetExtClkFreq
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 CLOCK_GetExtClkFreq(void)

{
  undefined4 uVar1;
  
  uVar1 = 0;
  if ((*(uint *)(DAT_0000f62c + 0x20) & 0x1000000) != 0) {
    uVar1 = *DAT_0000f630;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000f634
 * name:     CLOCK_GetFroHfFreq
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* CLOCK_GetFroHfFreq: NXP MCUXpresso SDK fsl_clock.c -- exact 24B byte match, same report */
undefined4 CLOCK_GetFroHfFreq(void)

{
  undefined4 uVar1;
  
  uVar1 = 0;
  if ((*(uint *)(DAT_0000f644 + 0x10) & 0x40000000) != 0) {
    uVar1 = DAT_0000f648;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000f680
 * name:     CLOCK_GetOsc32KFreq
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int CLOCK_GetOsc32KFreq(void)

{
  if ((-1 < *(int *)(DAT_0000f6b0 + 0xb8) << 0x19) && (-1 < *(int *)(DAT_0000f6b0 + 0x98) << 0x1f))
  {
    return 0x8000;
  }
  if (-1 < *(int *)(DAT_0000f6b0 + 0xb8) << 0x18) {
    return (*(uint *)(DAT_0000f6b0 + 0x98) & 1) << 0xf;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000f6b4
 * name:     CLOCK_GetCoreSysClkFreq
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_GetCoreSysClkFreq(void)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  
  switch(_DAT_40000284) {
  case 0:
    if (_DAT_40000280 == 0) {
      uVar1 = 0;
      if ((*(uint *)(DAT_0000f5fc + 0x10) & 0x4000) != 0) {
        uVar1 = DAT_0000f600;
      }
      return uVar1;
    }
    if (_DAT_40000280 == 1) {
      uVar1 = CLOCK_GetExtClkFreq();
      return uVar1;
    }
    if (_DAT_40000280 == 2) {
      uVar1 = CLOCK_GetFro1MFreq();
      return uVar1;
    }
    uVar1 = _DAT_40000284;
    if (_DAT_40000280 == 3) {
      uVar1 = CLOCK_GetFroHfFreq();
      return uVar1;
    }
    break;
  case 1:
    puVar2 = DAT_0000f708;
    goto LAB_0000f6f8;
  case 2:
    puVar2 = DAT_0000f70c;
LAB_0000f6f8:
    return *puVar2;
  case 3:
    uVar1 = CLOCK_GetOsc32KFreq();
    return uVar1;
  default:
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000f76c
 * name:     CLOCK_GetFlexCommInputClock
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint CLOCK_GetFlexCommInputClock(int param_1)

{
  uint uVar1;
  uint uVar2;
  int extraout_r2;
  
  switch(*(undefined4 *)((param_1 + 0xac) * 4 + 0x40000000)) {
  case 0:
    uVar2 = CLOCK_GetCoreSysClkFreq();
    return uVar2;
  case 1:
    uVar1 = *DAT_0000f7d4;
    uVar2 = _DAT_400003c4;
    break;
  case 2:
    uVar2 = 0;
    if ((*(uint *)(DAT_0000f5fc + 0x10) & 0x4000) != 0) {
      uVar2 = DAT_0000f600;
    }
    return uVar2;
  case 3:
    uVar1 = CLOCK_GetFroHfFreq();
    uVar2 = *(uint *)(extraout_r2 + 0x388);
    break;
  case 4:
    uVar2 = CLOCK_GetFro1MFreq();
    return uVar2;
  case 5:
    return *DAT_0000f7d8;
  case 6:
    uVar2 = CLOCK_GetOsc32KFreq();
    return uVar2;
  default:
    return 0;
  }
  return uVar1 / ((uVar2 & 0xff) + 1);
}

/* ============================================================================
 * address:  0x0000f7dc
 * name:     CLOCK_GetHsLspiClkFreq
 * size:     102 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint CLOCK_GetHsLspiClkFreq(void)

{
  uint uVar1;
  uint uVar2;
  int extraout_r2;
  
  switch(_DAT_400002d0) {
  case 0:
    uVar2 = CLOCK_GetCoreSysClkFreq();
    return uVar2;
  case 1:
    uVar1 = *DAT_0000f83c;
    uVar2 = _DAT_400003c4;
    break;
  case 2:
    uVar2 = 0;
    if ((*(uint *)(DAT_0000f5fc + 0x10) & 0x4000) != 0) {
      uVar2 = DAT_0000f600;
    }
    return uVar2;
  case 3:
    uVar1 = CLOCK_GetFroHfFreq();
    uVar2 = *(uint *)(extraout_r2 + 0x388);
    break;
  case 4:
    uVar2 = CLOCK_GetFro1MFreq();
    return uVar2;
  default:
    return 0;
  case 6:
    uVar2 = CLOCK_GetOsc32KFreq();
    return uVar2;
  }
  return uVar1 / ((uVar2 & 0xff) + 1);
}

/* ============================================================================
 * address:  0x0000f840
 * name:     CLOCK_GetCTimerClkFreq
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 CLOCK_GetCTimerClkFreq(int param_1)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  
  switch(*(undefined4 *)(param_1 * 4 + 0x4000026c)) {
  case 0:
    uVar1 = CLOCK_GetCoreSysClkFreq();
    return uVar1;
  case 1:
    puVar2 = DAT_0000f87c;
    break;
  default:
    return 0;
  case 3:
    uVar1 = CLOCK_GetFroHfFreq();
    return uVar1;
  case 4:
    uVar1 = CLOCK_GetFro1MFreq();
    return uVar1;
  case 5:
    puVar2 = DAT_0000f880;
    break;
  case 6:
    uVar1 = CLOCK_GetOsc32KFreq(param_1 * 4 + 0x40000268);
    return uVar1;
  }
  return *puVar2;
}

/* ============================================================================
 * address:  0x0000f884
 * name:     CLOCK_GetFreq
 * size:     220 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

uint CLOCK_GetFreq(undefined4 param_1)

{
  uint uVar1;
  uint *puVar2;
  
  switch(param_1) {
  case 0:
    uVar1 = CLOCK_GetCoreSysClkFreq();
    return uVar1;
  case 1:
    uVar1 = CLOCK_GetCoreSysClkFreq();
    return uVar1 / ((_DAT_40000380 & 0xff) + 1);
  case 2:
    switch(_DAT_40000288) {
    case 0:
      uVar1 = CLOCK_GetCoreSysClkFreq();
      break;
    case 1:
      puVar2 = DAT_0000f764;
      goto LAB_0000f73e;
    case 2:
      uVar1 = CLOCK_GetExtClkFreq();
      break;
    case 3:
      uVar1 = CLOCK_GetFroHfFreq();
      break;
    case 4:
      uVar1 = CLOCK_GetFro1MFreq();
      break;
    case 5:
      puVar2 = DAT_0000f768;
LAB_0000f73e:
      uVar1 = *puVar2;
      break;
    case 6:
      uVar1 = CLOCK_GetOsc32KFreq();
      break;
    default:
      uVar1 = 0;
    }
    return uVar1 / ((_DAT_40000384 & 0xff) + 1);
  case 3:
    uVar1 = CLOCK_GetFroHfFreq();
    return uVar1;
  case 4:
    puVar2 = DAT_0000f8f0;
    break;
  case 5:
    if (_DAT_400002e0 == 0) {
      uVar1 = CLOCK_GetFroHfFreq();
    }
    else if (_DAT_400002e0 == 1) {
      uVar1 = *DAT_0000f67c;
    }
    else {
      uVar1 = 0;
    }
    return uVar1 / ((_DAT_400003ac & 0xff) + 1);
  case 6:
    uVar1 = 0;
    if ((*(uint *)(DAT_0000f5fc + 0x10) & 0x4000) != 0) {
      uVar1 = DAT_0000f600;
    }
    return uVar1;
  case 7:
    uVar1 = CLOCK_GetExtClkFreq();
    return uVar1;
  case 8:
    puVar2 = DAT_0000f8f4;
    break;
  case 9:
    puVar2 = DAT_0000f8f8;
    break;
  default:
    return 0;
  }
  return *puVar2;
}

/* ============================================================================
 * address:  0x0000f8fc
 * name:     CLOCK_GetPLL0InClockRate
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_GetPLL0InClockRate(void)

{
  undefined4 uVar1;
  
  switch(_DAT_40000290 & 7) {
  case 0:
    return DAT_0000f928;
  case 1:
    uVar1 = CLOCK_GetExtClkFreq();
    return uVar1;
  case 2:
    uVar1 = CLOCK_GetFro1MFreq();
    return uVar1;
  case 3:
    uVar1 = CLOCK_GetOsc32KFreq();
    return uVar1;
  default:
    return 0;
  }
}

/* ============================================================================
 * address:  0x0000f92c
 * name:     CLOCK_SetPLL0Freq
 * size:     198 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_SetPLL0Freq(undefined4 *param_1)

{
  int iVar1;
  undefined4 uVar2;
  uint uVar3;
  uint uVar4;
  undefined8 uVar5;
  
  iVar1 = DAT_0000f9f4;
  *(undefined4 *)(DAT_0000f9f4 + 0xc0) = 0x200;
  *(undefined4 *)(iVar1 + 0xc0) = 0x800000;
  _DAT_40000580 = *param_1;
  _DAT_40000588 = param_1[1] | 0x100;
  _DAT_4000058c = param_1[2] | 0x20;
  _DAT_40000590 = param_1[4];
  _DAT_40000594 = param_1[5] | 0x4000002;
  *(undefined4 *)(iVar1 + 200) = 0x200;
  *(undefined4 *)(iVar1 + 200) = 0x800000;
  if ((int)(param_1[7] << 0x1e) < 0) {
    if ((int)(_DAT_40000594 << 3) < 0) {
      uVar2 = CLOCK_GetPLL0InClockRate();
      uVar5 = findPll0PreDiv(uVar2,uVar2);
      uVar2 = DAT_0000fa00;
      uVar3 = (uint)((ulonglong)uVar5 >> 0x20) / (uint)uVar5;
      uVar4 = DAT_0000f9f8 / uVar3 + 500;
      if (uVar3 <= DAT_0000f9fc) {
        for (uVar3 = 0; (-1 < _DAT_40000584 << 0x1f && (uVar3 < uVar4)); uVar3 = uVar3 + 100) {
          SDK_DelayAtLeastUs(100,uVar2);
        }
        goto LAB_0000f9d6;
      }
    }
    else {
      uVar4 = 6000;
    }
    SDK_DelayAtLeastUs(uVar4,DAT_0000fa00);
  }
LAB_0000f9d6:
  *DAT_0000fa04 = param_1[6];
  return 0;
}

/* ============================================================================
 * address:  0x0000fa08
 * name:     CLOCK_EnableUsbhs0PhyPllClock
 * size:     220 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 CLOCK_EnableUsbhs0PhyPllClock(undefined4 param_1,uint param_2)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int local_4;
  
  iVar2 = DAT_0000faf4;
  *(undefined4 *)(DAT_0000faf4 + 200) = 0x100;
  *(undefined4 *)(iVar2 + 200) = 0x100000;
  *(undefined4 *)(iVar2 + 200) = 0x40;
  *(undefined4 *)(iVar2 + 200) = 0x80;
  *(undefined4 *)(iVar2 + 200) = 0x1000;
  *(undefined4 *)(iVar2 + 200) = 0x40000;
  local_4 = DAT_0000faf8;
  do {
    bVar1 = local_4 != 0;
    local_4 = local_4 + -1;
  } while (bVar1);
  _DAT_40000228 = 0x80;
  uVar4 = DAT_0000fafc / param_2 & 0xffff;
  if (uVar4 < 0x1f) {
    if (uVar4 < 0xf) {
      _DAT_40000228 = 0x80;
      _DAT_40038038 = 0x80000000;
      return 0;
    }
    uVar3 = 0;
    switch(uVar4) {
    case 0xf:
      break;
    case 0x10:
      uVar3 = 0x400000;
      break;
    default:
      _DAT_40000228 = 0x80;
      _DAT_40038038 = 0x80000000;
      return 0;
    case 0x14:
      uVar3 = 0x800000;
      break;
    case 0x18:
      uVar3 = 0x1000000;
      break;
    case 0x19:
      uVar3 = 0x1400000;
      break;
    case 0x1e:
      uVar3 = 0x1800000;
    }
  }
  else {
    if (uVar4 != 0x28) {
      _DAT_40000228 = 0x80;
      _DAT_40038038 = 0x80000000;
      return 0;
    }
    uVar3 = 0x1c00000;
  }
  _DAT_400380a8 = 0x10000;
  _DAT_400380a4 = 0x40;
  _DAT_400380a0 = _DAT_400380a0 & 0xfe3fffff | uVar3;
  _DAT_40038038 = 0x40000000;
  return 1;
}

/* ============================================================================
 * address:  0x0000fb00
 * name:     CLOCK_EnableUsbhs0DeviceClock
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

/* CLOCK_EnableUsbhs0DeviceClock: NXP MCUXpresso SDK -- exact 48B byte match, same report */
undefined4 CLOCK_EnableUsbhs0DeviceClock(void)

{
  _DAT_40000228 = 0x20;
  _DAT_40000a18 = _DAT_40000a18 | 0x20;
  *(uint *)(DAT_0000fb2c + 0x20) = *(uint *)(DAT_0000fb2c + 0x20) | 0x800000;
  return 1;
}

/* ============================================================================
 * address:  0x0000fc60
 * name:     select_measured_clock_channel_and_relay_to_trim_selector
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 177: closes the Round 166 open lead. Raw bytes show 0xfc60 has 3
 * external bl callers, but immediately tail-calls (b.w) into 0xfbd0, which
 * itself tail-calls (b.w) into 0xfb30 -- a 3-function sibling-call chain
 * that the prior decompile had merged under this address's claimed
 * (wrong) 390-byte extent, overlapping SDK_DelayAtLeastUs,
 * GetOsc32KFreq and SystemCoreClockUpdate. The merged pseudocode itself
 * was already behaviorally correct; it is split here verbatim at the two
 * real tail-call boundaries rather than re-derived. */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void select_measured_clock_channel_and_relay_to_trim_selector(uint param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int iVar5;
  uint uVar6;
  int iVar8;
  bool bVar9;

  uVar4 = _DAT_0009fcec;
  uVar3 = _DAT_0009fce4;
  uVar2 = _DAT_0009fcdc;
  if (DAT_0000fcc4 < param_1) {
    if (DAT_0000fccc < param_1) {
      bVar9 = (int)(_DAT_0009fcd8 << 0x1f) < 0;
      uVar6 = _DAT_0009fcd8;
      iVar1 = _DAT_0009fcd8 << 0x1f;
      if (bVar9) {
        uVar6 = _DAT_0009fcd8 >> 1;
        iVar1 = DAT_0000fcc8;
      }
      if (bVar9) {
        *(uint *)(iVar1 + 0x10) = uVar6;
      }
      iVar5 = 2;
      if (bVar9) {
        *(undefined4 *)(iVar1 + 0x14) = uVar2;
      }
    }
    else {
      bVar9 = (int)(_DAT_0009fce8 << 0x1f) < 0;
      uVar6 = _DAT_0009fce8;
      iVar1 = 0x9f000;
      if (bVar9) {
        uVar6 = _DAT_0009fce8 >> 1;
        iVar1 = DAT_0000fcc8;
      }
      if (bVar9) {
        *(uint *)(iVar1 + 0x10) = uVar6;
      }
      iVar5 = 1;
      if (bVar9) {
        *(undefined4 *)(iVar1 + 0x14) = uVar4;
      }
    }
  }
  else {
    iVar5 = 0;
    iVar8 = _DAT_0009fce0 << 0x1f;
    uVar6 = _DAT_0009fce0;
    iVar1 = iVar8;
    if (iVar8 < 0) {
      uVar6 = _DAT_0009fce0 >> 1;
      iVar1 = DAT_0000fcc8;
    }
    if (iVar8 < 0) {
      *(uint *)(iVar1 + 0x10) = uVar6;
      *(undefined4 *)(iVar1 + 0x14) = uVar3;
    }
  }
  select_trim_mode_by_measured_clock_thresholds(iVar5);
  return;
}

/* ============================================================================
 * address:  0x0000fbd0
 * name:     select_trim_mode_by_measured_clock_thresholds
 * size:     136 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 177: real tail-call target of select_measured_clock_channel_and_
 * relay_to_trim_selector; itself tail-calls
 * write_pll_trim_fields_for_bucketed_threshold. Split verbatim from the
 * same previously-correct merged pseudocode as above. */

void select_trim_mode_by_measured_clock_thresholds(int param_1)

{
  uint uVar6;
  uint uVar7;

  if ((_DAT_0009fd30 & 1) == 0) {
    if (((_DAT_0009fd40 & 1) != 0) && (_DAT_0009fd40 >> 1 <= DAT_0000fc58)) goto LAB_0000fc08;
LAB_0000fbea:
    if (param_1 == 1) {
      uVar6 = 0x44c;
      goto LAB_0000fbf6;
    }
    if (param_1 != 2) goto LAB_0000fc3a;
  }
  else {
    uVar6 = _DAT_0009fd30 >> 1;
    if ((_DAT_0009fd40 & 1) == 0) {
      if (DAT_0000fc58 < uVar6) goto LAB_0000fbea;
    }
    else {
      uVar7 = _DAT_0009fd40 >> 1;
      if (uVar6 <= _DAT_0009fd40 >> 1) {
        uVar7 = uVar6;
      }
      if (DAT_0000fc58 < uVar7) {
        if (uVar7 <= DAT_0000fc5c) goto LAB_0000fbea;
        if (param_1 == 1) {
          uVar6 = 0x401;
          goto LAB_0000fbf6;
        }
        if (param_1 == 2) {
          uVar6 = 0x41a;
          goto LAB_0000fbf6;
        }
LAB_0000fc3a:
        uVar6 = 1000;
        goto LAB_0000fbf6;
      }
    }
LAB_0000fc08:
    if (param_1 != 1) {
      if (param_1 == 2) {
        uVar6 = 0x4b0;
      }
      else {
        uVar6 = 0x433;
      }
      goto LAB_0000fbf6;
    }
  }
  uVar6 = 0x47e;
LAB_0000fbf6:
  write_pll_trim_fields_for_bucketed_threshold(uVar6);
  return;
}

/* ============================================================================
 * address:  0x0000fb30
 * name:     write_pll_trim_fields_for_bucketed_threshold
 * size:     156 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 177: real tail-call target of
 * select_trim_mode_by_measured_clock_thresholds; no external callers.
 * Split verbatim from the same previously-correct merged pseudocode. */

void write_pll_trim_fields_for_bucketed_threshold(uint uVar6)

{
  int iVar1;
  int iVar5;
  int iVar8;

  if (uVar6 == 1000) {
    iVar8 = 2;
    iVar5 = 0x13;
    uVar6 = 0xe;
  }
  else if (uVar6 < 0x402) {
    iVar8 = 3;
    iVar5 = 0x16;
    uVar6 = 0x11;
  }
  else if (uVar6 < 0x41b) {
    iVar8 = 4;
    iVar5 = 0x19;
    uVar6 = 0x14;
  }
  else if (uVar6 < 0x434) {
    iVar8 = 5;
    iVar5 = 0x1b;
    uVar6 = 0x16;
  }
  else if (uVar6 < 0x44d) {
    iVar8 = 6;
    iVar5 = 0x1d;
    uVar6 = 0x18;
  }
  else if (uVar6 < 0x466) {
    iVar8 = 7;
    iVar5 = 0x1e;
    uVar6 = 0x1b;
  }
  else {
    if (uVar6 < 0x47f) {
      iVar8 = 8;
    }
    else if (uVar6 < 0x498) {
      iVar8 = 9;
    }
    else {
      iVar8 = 10;
    }
    iVar5 = 0x1f;
    uVar6 = 0x1e;
  }
  iVar1 = DAT_0000fbcc;
  *(uint *)(DAT_0000fbcc + 0x1c) = *(uint *)(DAT_0000fbcc + 0x1c) & 0xffff83e0 | uVar6 | iVar5 << 10
  ;
  *(uint *)(iVar1 + 0x10) = *(uint *)(iVar1 + 0x10) & 0xffe1ffff | iVar8 << 0x11;
  return;
}

/* ============================================================================
 * address:  0x0000fcd0
 * name:     SDK_DelayAtLeastUs
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void SDK_DelayAtLeastUs(uint param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  if (param_1 != 0) {
    iVar1 = __aeabi_uldivmod((int)((ulonglong)param_1 * (ulonglong)param_2),
                         (int)((ulonglong)param_1 * (ulonglong)param_2 >> 0x20),DAT_0000fcec,0,
                         param_4);
    do {
      iVar1 = iVar1 + -1;
    } while (iVar1 != 0);
  }
  return;
}

/* ============================================================================
 * address:  0x0000fcf0
 * name:     GetOsc32KFreq
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int GetOsc32KFreq(void)

{
  if ((-1 < *(int *)(DAT_0000fd20 + 0xb8) << 0x19) && (-1 < *(int *)(DAT_0000fd20 + 0x98) << 0x1f))
  {
    return 0x8000;
  }
  if (-1 < *(int *)(DAT_0000fd20 + 0xb8) << 0x18) {
    return (*(uint *)(DAT_0000fd20 + 0x98) & 1) << 0xf;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000fd24
 * name:     SystemCoreClockUpdate
 * size:     610 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void SystemCoreClockUpdate(void)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  bool bVar5;
  uint in_fpscr;
  float fVar6;
  float fVar7;
  union { float value; uint bits; } fVar7_arg;
  longlong lVar8;
  ulonglong uVar9;
  
  uVar4 = _DAT_40000284 & 7;
  switch(uVar4) {
  case 0:
    uVar4 = _DAT_40000280 & 7;
    if (uVar4 == 1) {
      uVar1 = *(uint *)(DAT_0000ff98 + 0x20) & 0x1000000;
      bVar5 = uVar1 == 0;
      uVar4 = DAT_0000ffa4;
    }
    else if (uVar4 == 2) {
      uVar1 = _DAT_40000a18 & 0x40;
      bVar5 = uVar1 == 0;
      uVar4 = DAT_0000ffa8;
    }
    else if (uVar4 == 0) {
      uVar1 = *(uint *)(DAT_0000ff98 + 0x10) & 0x4000;
      bVar5 = uVar1 == 0;
      uVar4 = DAT_0000ff9c;
    }
    else {
      uVar1 = *(uint *)(DAT_0000ff98 + 0x10) & 0x40000000;
      bVar5 = uVar1 == 0;
      uVar4 = DAT_0000ffac;
    }
    if (!bVar5) {
      uVar1 = uVar4;
    }
    break;
  case 1:
    switch(_DAT_40000290 & 7) {
    case 0:
      uVar1 = *(uint *)(DAT_0000ff98 + 0x10) & 0x4000;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ff9c;
      break;
    case 1:
      uVar1 = *(uint *)(DAT_0000ff98 + 0x20) & 0x1000000;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ffa4;
      break;
    case 2:
      uVar1 = _DAT_40000a18 & 0x40;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ffa8;
      break;
    case 3:
      uVar1 = GetOsc32KFreq();
      goto LAB_0000fdc4;
    default:
      uVar1 = 0;
      goto LAB_0000fdc4;
    }
    if (!bVar5) {
      uVar1 = uVar3;
    }
LAB_0000fdc4:
    if (((-1 < _DAT_40000580 << 0x10) && (_DAT_40000580 << 10 < 0)) &&
       ((-1 < *(int *)(DAT_0000ffb0 + 0xb8) << 0x16 && (-1 < *(int *)(DAT_0000ffb0 + 0xb8) << 8))))
    {
      uVar3 = uVar4;
      if ((-1 < _DAT_40000580 << 0xc) && (uVar3 = _DAT_40000588 & 0xff, (_DAT_40000588 & 0xff) == 0)
         ) {
        uVar3 = 1;
      }
      uVar2 = uVar4;
      if (-1 < _DAT_40000580 << 0xb) {
        uVar2 = _DAT_4000058c & 0x1f;
        if (-1 < _DAT_40000580 << 0xf) {
          uVar2 = uVar2 << 1;
        }
        if (uVar2 == 0) {
          uVar2 = 2;
        }
      }
      if ((int)(_DAT_40000594 << 3) < 0) {
        fVar7 = (float)VectorSignedToFloat((_DAT_40000594 & 0x3ffffff) >> 10,
                                           (byte)(in_fpscr >> 0x16) & 3);
      }
      else {
        fVar7 = (float)VectorSignedFixedToFloat(_DAT_40000590 & 0x1ffffff,0x20,0x19);
        fVar6 = (float)VectorSignedToFloat((_DAT_40000594 & 1) << 7 | _DAT_40000590 >> 0x19,
                                           (byte)(in_fpscr >> 0x16) & 3);
        fVar7 = fVar7 + fVar6;
      }
      fVar7_arg.value = fVar7;
      lVar8 = float_bits_to_u64_trunc_saturating(fVar7_arg.bits);
      if (lVar8 == 0) {
        fVar7 = 1.0;
      }
      fVar7_arg.value = fVar7;
      uVar9 = float_bits_to_u64_trunc_saturating(fVar7_arg.bits);
      lVar8 = (uVar9 & 0xffffffff) * (ulonglong)(uVar1 / uVar3);
      lVar8 = CONCAT44((uVar1 / uVar3) * (int)(uVar9 >> 0x20) + (int)((ulonglong)lVar8 >> 0x20),
                       (int)lVar8);
LAB_0000fe66:
      uVar1 = __aeabi_uldivmod((int)lVar8,(int)((ulonglong)lVar8 >> 0x20),uVar2,0);
    }
    break;
  case 2:
    switch(_DAT_40000294 & 7) {
    case 0:
      uVar1 = *(uint *)(DAT_0000ff98 + 0x10) & 0x4000;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ff9c;
      break;
    case 1:
      uVar1 = *(uint *)(DAT_0000ff98 + 0x20) & 0x1000000;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ffa4;
      break;
    case 2:
      uVar1 = _DAT_40000a18 & 0x40;
      bVar5 = uVar1 == 0;
      uVar3 = DAT_0000ffa8;
      break;
    case 3:
      uVar1 = GetOsc32KFreq();
      goto LAB_0000fee6;
    default:
      uVar1 = 0;
      goto LAB_0000fee6;
    }
    if (!bVar5) {
      uVar1 = uVar3;
    }
LAB_0000fee6:
    if (((_DAT_40000560 << 0x10 < 0) || (-1 < _DAT_40000560 << 10)) ||
       (*(int *)(DAT_0000ffb0 + 0xb8) << 0x15 < 0)) break;
    if (_DAT_40000560 << 0xc < 0) {
      uVar3 = 1;
    }
    else {
      uVar3 = _DAT_40000568 & 0xff;
      if (uVar3 == 0) {
        uVar3 = 1;
      }
    }
    if (_DAT_40000560 << 0xb < 0) {
      uVar2 = 1;
    }
    else {
      uVar2 = _DAT_40000570 & 0x1f;
      if (-1 < _DAT_40000560 << 0xf) {
        uVar2 = uVar2 << 1;
      }
      if (uVar2 == 0) {
        uVar2 = uVar4;
      }
    }
    uVar4 = _DAT_4000056c & 0xffff;
    if (uVar4 == 0) {
      uVar4 = 1;
    }
    lVar8 = (ulonglong)uVar4 * ((ulonglong)uVar1 / (ulonglong)uVar3);
    goto LAB_0000fe66;
  case 3:
    uVar1 = GetOsc32KFreq();
    break;
  default:
    uVar1 = 0;
  }
  *DAT_0000ffa0 = uVar1 / ((_DAT_40000380 & 0xff) + 1);
  return;
}

/* ============================================================================
 * address:  0x0000ffb4
 * name:     SystemInit
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void SystemInit(void)

{
  int iVar1;
  
  iVar1 = DAT_0000fffc;
  *(uint *)(DAT_0000fffc + 0x88) = *(uint *)(DAT_0000fffc + 0x88) | 0xf00000;
  *(uint *)(iVar1 + 0x88) = *(uint *)(iVar1 + 0x88) | 0xf;
  *(uint *)(iVar1 + 0x8c) = *(uint *)(iVar1 + 0x8c) | 0xc03;
  *(undefined4 *)(iVar1 + 8) = DAT_00010000;
  _DAT_40000308 = 0;
  _DAT_40000220 = 0x78;
  /* raw r0 is ignored by this caller; use a neutral input placeholder */
  (void)pass_through_r0(0U);
  return;
}

