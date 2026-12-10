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
 *   - command-response builder and queue router 0x15c5c
 *   - f1 marker / queue routing (0x4324 region)
 *   - response payload copy into stack frame 0x1de88
 *
 * Update (2026-11-27, this pass): build_command9_response_envelope below was carved out as its
 * own function during dispatcher-seeding work on usb_hid_dispatch.c. It
 * had not previously been recognized as a function at all (it is reached
 * from dispatch_command9 at 0x4370 via an unconditional tail branch, not a
 * normal call). It turns out to be exactly the small response-envelope
 * builder its address-range label above already said it was: it clamps
 * the payload length to 0x3c, writes a fixed 4-byte HID output-report
 * header (report ID 4, marker 0xf1, length+2, echoed command byte), copies
 * an optional payload via copy_bytes, and hands the assembled buffer to
 * report_queue_submit (the generic report sender, also in this file). This is
 * disassembly/decompilation result only -- it does not change what is
 * already known about who calls dispatch_command9 or what every case does
 * with its opaque callees; see docs/KNOWN-UNKNOWNS.md section 4.
 *
 * This file groups every Ghidra-recognized function (12 found) whose entry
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
 * address:  0x00004324
 * name:     report_queue_submit
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void report_queue_submit(int param_1)

{
  undefined4 uVar1;
  
  uVar1 = DAT_0000433c;
  if (3 < *(byte *)(param_1 + 2)) {
    uVar1 = DAT_00004340;
  }
  z_impl_k_msgq_put(uVar1,param_1,0,0);
  return;
}

/* ============================================================================
 * address:  0x00004344
 * name:     readiness_bit_if_scaled_counter_below_limit
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

unsigned int readiness_bit_if_scaled_counter_below_limit(void)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  bool bVar4;
  undefined8 uVar5;
  
  uVar5 = thunk_sys_clock_tick_get();
  uVar2 = *DAT_0000436c;
  uVar3 = DAT_0000436c[1];
  uVar5 = __aeabi_uldivmod((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),10,0);
  iVar1 = (int)((ulonglong)uVar5 >> 0x20);
  bVar4 = (uint)uVar5 < uVar2;
  if ((int)((iVar1 - uVar3) - (uint)bVar4) < 0 ==
      (SBORROW4(iVar1,uVar3) != SBORROW4(iVar1 - uVar3,(uint)bVar4))) {
    uVar2 = 0;
  }
  else {
    uVar2 = is_pending_slot_transition_armed();
  }
  return uVar2 & 1;
}

/* ============================================================================
 * address:  0x00015c12
 * name:     average_adjacent_u16_pairs_41_into_40
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void average_adjacent_u16_pairs_41_into_40(ushort *param_1,int param_2)

{
  ushort uVar1;
  undefined2 *puVar2;
  ushort *puVar3;
  
  puVar2 = (undefined2 *)(param_2 + -2);
  puVar3 = param_1 + 0x28;
  do {
    uVar1 = *param_1;
    param_1 = param_1 + 1;
    puVar2 = puVar2 + 1;
    *puVar2 = (short)((int)((uint)*param_1 + (uint)uVar1) >> 1);
  } while (puVar3 != param_1);
  return;
}

/* ============================================================================
 * address:  0x00015c32
 * name:     run_calibration_self_test_and_smooth_curve
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 run_calibration_self_test_and_smooth_curve(void)

{
  undefined4 uVar1;
  undefined1 auStack_90 [136];
  
  uVar1 = average_calibration_samples_and_build_fault_record(auStack_90);
  smooth_and_rescale_calibration_curve_row(auStack_90);
  return uVar1;
}

/* ============================================================================
 * address:  0x00015c4a
 * name:     boot_clock_pll150m_then_update_core_clock
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void boot_clock_pll150m_then_update_core_clock(void)

{
  BOARD_BootClockPLL150M();
  SystemCoreClockUpdate();
  return;
}

/* ============================================================================
 * address:  0x00015c58
 * name:     tailcall_z_impl_k_sleep
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * note:     unconditional tail branch to z_impl_k_sleep at 0x148b0;
 *           forwards r0/r1 and propagates its r0 return.
 * ======================================================================== */

undefined4 tailcall_z_impl_k_sleep(int param_1,int param_2)

{
  return z_impl_k_sleep(param_1,param_2);
}

/* ============================================================================
 * address:  0x00015c5c
 * name:     build_command9_response_envelope
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * note:     command9/dispatch_command9's shared response-envelope builder
 *           (see usb_hid_dispatch.c). Not previously a Ghidra-recognized
 *           function; carved out this pass because dispatch_command9
 *           reaches it only via an unconditional tail branch
 *           ("pop {...,lr}; b.w 0x15c5c"), not a normal call.
 * ======================================================================== */

void build_command9_response_envelope(undefined1 param_1,int param_2,uint param_3)

{
  undefined1 uStack_48;
  char cStack_47;
  undefined1 uStack_46;
  undefined1 uStack_45;
  undefined1 auStack_44 [64];

  if (0x3b < param_3) {
    param_3 = 0x3c;
  }
  uStack_48 = 4;
  uStack_46 = 0xf1;
  cStack_47 = (char)param_3 + '\x02';
  uStack_45 = param_1;
  if (param_2 != 0) {
    copy_bytes(auStack_44);
  }
  report_queue_submit(&uStack_48);
  return;
}

/* ============================================================================
 * address:  0x00015c90
 * name:     build_tagged_report_record_and_submit
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void build_tagged_report_record_and_submit(int param_1,undefined1 param_2,undefined1 param_3,undefined1 param_4,
                 undefined2 param_5,undefined1 param_6,undefined1 param_7)

{
  undefined1 local_50;
  undefined1 local_4f;
  undefined1 local_4e;
  undefined1 local_4d;
  undefined1 local_4c;
  undefined1 local_4b;
  undefined2 local_4a;
  undefined1 local_48;
  undefined1 local_47;
  
  local_50 = 4;
  local_4e = (undefined1)param_1;
  if (param_1 == 3) {
    local_4f = 8;
    local_48 = param_6;
    local_47 = param_7;
  }
  else {
    local_4f = 6;
  }
  local_4a = param_5;
  local_4d = param_2;
  local_4c = param_3;
  local_4b = param_4;
  report_queue_submit(&local_50);
  return;
}

/* ============================================================================
 * address:  0x00015cf2
 * name:     submit_report_record_type2_with_args
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void submit_report_record_type2_with_args(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  build_tagged_report_record_and_submit(2,param_1,param_2,param_3,param_4,0,0,param_4);
  return;
}

/* ============================================================================
 * address:  0x0001de88
 * name:     copy_bytes
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int copy_bytes(int param_1,undefined1 *param_2,int param_3)

{
  undefined1 *puVar1;
  undefined1 *puVar2;
  undefined1 *puVar3;
  
  puVar2 = param_2 + param_3;
  puVar3 = (undefined1 *)(param_1 + -1);
  if (param_2 != puVar2) {
    do {
      puVar1 = param_2 + 1;
      puVar3 = puVar3 + 1;
      *puVar3 = *param_2;
      param_2 = puVar1;
    } while (puVar1 != puVar2);
    return param_1;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x0001dea2
 * name:     move_bytes_with_overlap_safety_return_destination
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * note:     copies backward only when destination lies inside the source
 *           range from above; otherwise copies forward and returns r0.
 * ======================================================================== */

undefined4 move_bytes_with_overlap_safety_return_destination(uint dest,uint src,uint length)

{
  uint offset;
  uint src_end;

  src_end = src + length;
  if ((dest > src) && (src_end > dest)) {
    offset = length;
    while (offset != 0) {
      offset = offset - 1;
      *(undefined1 *)(dest + offset) = *(undefined1 *)(src + offset);
    }
  }
  else {
    offset = 0;
    while (offset != length) {
      *(undefined1 *)(dest + offset) = *(undefined1 *)(src + offset);
      offset = offset + 1;
    }
  }
  return dest;
}

/* ============================================================================
 * address:  0x0001ded6
 * name:     fill_bytes_with_value
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void fill_bytes_with_value(undefined1 *param_1,undefined1 param_2,int param_3)

{
  undefined1 *puVar1;
  
  puVar1 = param_1 + param_3;
  for (; param_1 != puVar1; param_1 = param_1 + 1) {
    *param_1 = param_2;
  }
  return;
}

/* ============================================================================
 * address:  0x0001dee6
 * name:     bounded_strlen
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int bounded_strlen(char *param_1,int param_2)

{
  char *pcVar1;
  char *pcVar2;
  
  pcVar1 = param_1;
  do {
    pcVar2 = pcVar1;
    if (pcVar2 == param_1 + param_2) break;
    pcVar1 = pcVar2 + 1;
  } while (*pcVar2 != '\0');
  return (int)pcVar2 - (int)param_1;
}

/* ============================================================================
 * address:  0x0001defe
 * name:     atomic_decrement_resource_count_or_initialize
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int atomic_decrement_resource_count_or_initialize(ushort *param_1)

{
  ushort uVar1;
  bool bVar2;
  uint uVar3;
  byte bVar4;
  
  if ((int)((uint)(byte)param_1[1] << 0x1f) < 0) {
    do {
      ExclusiveAccess(param_1);
      uVar1 = *param_1;
      bVar2 = (bool)hasExclusiveAccess(param_1);
    } while (!bVar2);
    *param_1 = 0;
    if (uVar1 == 0) {
      uVar3 = (**(code **)(param_1 + 4))();
      if ((int)uVar3 < 0) {
        if (uVar3 == 0xffffffff) {
          bVar4 = 4;
        }
        else {
          bVar4 = 8;
        }
        *(byte *)(param_1 + 1) = (byte)param_1[1] | bVar4;
        goto LAB_0001df38;
      }
    }
    else {
      uVar3 = uVar1 - 1;
    }
    uVar3 = uVar3 & 0xff;
  }
  else {
LAB_0001df38:
    uVar3 = 0xffffffff;
  }
  return (int)uVar3;
}

