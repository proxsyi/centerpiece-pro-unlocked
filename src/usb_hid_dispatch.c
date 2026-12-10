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
 *     original symbols; FUN_xxxxxxxx names are Ghidra defaults. The names
 *     "dispatch_command9", "usb_normal_mode_receive_validate", and
 *     "tailcall_callback_with_fixed_constants" were assigned manually
 *     based on offline instruction evidence.
 *   - No device interaction, flashing, reset, recovery, or firmware
 *     execution occurred in producing this file.
 */

/* Module semantics (established by prior static analysis research):
 *   - command9 bounded dispatcher (TBH table @0x4384) + case handlers + normal-mode 0xf0/0x10 consumer @0x4a6c
 *
 * Update (2026-11-27, this pass): the original generic full-image
 * auto-analysis pass did not recognize 0x4370-0x4a9e as a function at all
 * (only the small trampoline tailcall_callback_with_fixed_constants below). The 38-case switch target
 * list had already been independently computed and verified byte-for-byte
 * against the pinned image in
 * research/cpro-dispatch-map-20261127/{README.md,dispatch.json} (sibling
 * Cpro project). This pass re-derived the same 38 targets directly from the
 * image inside a Ghidra script (reading raw bytes at the table base
 * 0x4384), added them to the scratch project as COMPUTED_JUMP references
 * on the `tbh [pc,r0]` instruction at 0x4380, then disassembled and
 * decompiled the result. The computed targets matched the prior
 * independently-verified list exactly. This produces real,
 * instruction-backed C for the dispatcher and its receive/validate wrapper
 * below -- it is NOT a semantic/callee closure claim; see
 * docs/KNOWN-UNKNOWNS.md section 4 for what remains open (most of the 38
 * cases still bottom out in opaque callee functions).
 *
 * One correction made during seeding: the dispatcher's case-0/early-return
 * paths end in an unconditional tail branch ("pop {...,lr}; b.w 0x15c5c")
 * into what the prior generic pass had never recognized as its own function
 * either. Seeding it naively let the new dispatcher function's body swallow
 * 0x15c5c, and the decompiler then (incorrectly, as a side effect of that)
 * reported the case-6 IRQ-disable tail block at 0x57b4 as an unreachable
 * block. Carving 0x15c5c out as its own function FIRST (see
 * response_builder.c) before creating the dispatcher fixed both: the
 * dispatcher's body now exactly matches the four address ranges already
 * recorded in the sibling Cpro project's
 * research/firmware-command9-static-20261127/trace-4370.txt
 * ([0x4370,0x4383] [0x43d0,0x46ef] [0x4710,0x4a59] [0x57b4,0x57fd]), and
 * case 6's full IRQ-disable/busy-loop body decompiles cleanly with no
 * "unreachable block" warning. The decompiler still displays the shared
 * response-envelope logic at label LAB_000043d2 as textually inlined
 * (a tail-call-folding display choice) even though build_command9_response_envelope remains a
 * separate, independently decompiled Function in the Ghidra project (see
 * response_builder.c) -- both renderings are consistent with each other.
 *
 * This file groups every Ghidra-recognized function (3 found) whose entry
 * point falls inside the address ranges above.
 */

/* ============================================================================
 * address:  0x00004370
 * name:     dispatch_command9
 * size:     1736 bytes
 * thunk:    false
 * status:   ok
 * note:     command9 (0xf0) bounded (0..0x25) switch dispatcher; TBH jump
 *           table at 0x4384 seeded manually this pass (see module note
 *           above and research/cpro-dispatch-map-20261127/ in the sibling
 *           Cpro project for the independently-verified 38 case targets).
 *           Decompiler warning retained verbatim below: type propagation
 *           did not fully settle, so prefer the raw instructions/jump
 *           table over this pseudocode for anything load-bearing, exactly
 *           as already flagged in docs/KNOWN-UNKNOWNS.md section 11.
 * ======================================================================== */

/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void dispatch_command9(undefined4 param_1,undefined **param_2,undefined **param_3)

{
  byte bVar1;
  bool bVar2;
  undefined2 uVar3;
  dword dVar4;
  dword dVar5;
  byte bVar6;
  undefined1 uVar7;
  int iVar8;
  undefined4 uVar9;
  undefined1 uVar10;

  undefined4 *puVar11;
  byte *pbVar12;
  undefined4 *puVar13;
  byte *pbVar15;
  byte *pbVar16;
  undefined1 *puVar17;
  uint uVar18;
  uint uVar19;
  undefined **ppuVar20;
  undefined8 uVar21;
  longlong lVar22;
  byte bStack_b5;
  byte bStack_b4;
  undefined1 uStack_b3;
  undefined1 uStack_b2;
  undefined1 uStack_b1;
  undefined1 uStack_b0;
  undefined1 uStack_af;
  undefined1 uStack_ae;
  undefined1 uStack_ad;
  undefined1 uStack_ac;
  undefined1 uStack_ab;
  undefined1 uStack_aa;
  undefined1 uStack_a9;
  undefined1 uStack_a8;
  undefined1 uStack_a7;
  undefined1 uStack_a6;
  undefined1 uStack_a5;
  undefined1 uStack_a4;
  undefined1 auStack_a0 [2];
  undefined4 auStack_9e [21];
  undefined1 uStack_48;
  char cStack_47;
  undefined1 uStack_46;
  undefined1 uStack_45;
  undefined1 auStack_44 [32];
  undefined4 *puVar14;

  dVar5 = DWORD_0000470c;
  dVar4 = DWORD_00004700;
  switch(param_1) {
  case 0:
    uStack_45 = 0;
    goto LAB_000043d2;
  case 1:
    func_0x00003184();
    param_3 = (undefined **)0x0;
    uStack_45 = 1;
    param_2 = (undefined **)0x0;
    goto LAB_000043d2;
  case 2:
    func_0x00003670();
    param_3 = (undefined **)0x0;
    uStack_45 = 2;
    param_2 = (undefined **)0x0;
    goto LAB_000043d2;
  case 3:
    iVar8 = return_global_word_after_call_0x14f54_if_zero();
    if (iVar8 == 0) {
      return;
    }
    kscan_adc_init();
    write_c_string_and_lf_via_callback(DWORD_000046f0);
    param_3 = (undefined **)0x0;
    uStack_45 = 3;
    param_2 = (undefined **)0x0;
    goto LAB_000043d2;
  case 4:
    if ((param_3 == (undefined **)0x1) && (*(byte *)param_2 != 1)) {
      clear_second_pending_flag_and_release_paired_slots();
    }
    else {
      process_pending_slot_transition_and_sleep();
    }
    param_3 = (undefined **)0x0;
    uStack_45 = 4;
    param_2 = (undefined **)0x0;
    goto LAB_000043d2;
  case 5:
    build_command9_response_envelope(5,0);
    tailcall_z_impl_k_sleep(1000,0);
    DataSynchronizationBarrier(0xf);
    *(dword *)(DWORD_000046f4 + 0xc) = DWORD_000046f8 | *(uint *)(DWORD_000046f4 + 0xc) & 0x700;
    DataSynchronizationBarrier(0xf);
    do {
                    /* WARNING: Do nothing block with infinite loop */
    } while( true );
  case 6:
    build_command9_response_envelope(6,0);
    tailcall_z_impl_k_sleep(1000,0);
    uVar9 = 0;
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      uVar9 = getBasePriority();
    }
    bVar2 = (bool)isCurrentModePrivileged();
    if ((bVar2) && (uVar18 = getBasePriority(), uVar18 == 0 || 0x20 < uVar18)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    disableIRQinterrupts();
    set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(0);
    z_impl_k_sleep(1000,0);
    *(uint *)(_DAT_00005800 + 0x84) = *(uint *)(_DAT_00005800 + 0x84) & 0xfff0ffff | 0xa0000;
    iVar8 = 0;
    do {
      if (99 < iVar8) {
        func_0x0000576c();
      }
      iVar8 = iVar8 + 1;
    } while( true );
  case 7:
    bVar6 = *(byte *)param_2;
    if (0x43 < bVar6) {
      return;
    }
    if (*(int *)DWORD_000046fc == 0) {
      return;
    }
    auStack_a0[0] = bVar6 + 1;
    iVar8 = (uint)bVar6 * 0x14 + *(int *)DWORD_000046fc;
    puVar11 = (undefined4 *)((int)auStack_a0 + 1);
    puVar13 = (undefined4 *)(iVar8 + 4);
    do {
      puVar14 = puVar13 + 1;
      *puVar11 = *puVar13;
      puVar11 = puVar11 + 1;
      puVar13 = puVar14;
    } while (puVar14 != (undefined4 *)(iVar8 + 0x18));
    iVar8 = 0x15;
    uVar9 = 7;
    pbVar12 = auStack_a0;
    break;
  case 8:
    bVar6 = *(byte *)param_2;
    bVar1 = *(byte *)((int)param_2 + 1);
    uVar18 = (uint)bVar1;
    if (0x43 < bVar6) {
      return;
    }
    if (0x28 < uVar18) {
      return;
    }
    fill_bytes_with_value(auStack_9e,0,0x74);
    auStack_a0[1] = bVar1;
    auStack_a0[0] = bVar6 + 1;
    copy_bytes(auStack_9e,
                 DWORD_00004704 + ((uint)*(byte *)(DWORD_00004700 + bVar6) * 0x29 + uVar18) * 2,
                 (0x29 - uVar18) * 2);
    uVar9 = 8;
    iVar8 = (0x2a - uVar18) * 2;
    pbVar12 = auStack_a0;
    break;
  case 9:
    auStack_a0[0] = *(byte *)param_2;
    if (0x43 < auStack_a0[0]) {
      return;
    }
    uVar18 = (uint)*(byte *)((int)param_2 + 1);
    pbVar12 = auStack_a0;
    if (0x3a < uVar18) {
      uVar18 = 0x3b;
    }
    pbVar15 = (byte *)(auStack_a0[0] + DWORD_00004700);
    pbVar16 = pbVar12;
    for (uVar19 = 0; uVar19 != uVar18; uVar19 = uVar19 + 1) {
      pbVar16 = pbVar16 + 1;
      *pbVar16 = *(byte *)(DWORD_00004708 + (uint)*pbVar15 * 0x10 + 0xe);
      pbVar15 = pbVar15 + 1;
    }
    uVar9 = 9;
    iVar8 = uVar19 + 1;
    break;
  case 10:
    if (0x43 < *(byte *)param_2) {
      return;
    }
    if (param_3 == (undefined **)0x0) {
      return;
    }
    puVar17 = (undefined1 *)(*(byte *)param_2 + DWORD_00004700);
    ppuVar20 = param_2;
    while ((ppuVar20 = (undefined **)((int)ppuVar20 + 1),
           (undefined **)((int)param_2 + (int)param_3) != ppuVar20 &&
           ((undefined **)((int)param_2 + 0x45) != ppuVar20))) {
      format_variadic_args_via_format_string(dVar5,(int)puVar17 - dVar4,*(byte *)ppuVar20);
      uVar18 = (uint)*(byte *)ppuVar20;
      if (uVar18 == 0) {
        uVar18 = 1;
      }
      if (0x26 < uVar18) {
        uVar18 = 0x27;
      }
      uVar19 = uVar18 - 3;
      if ((int)uVar19 < 1) {
        uVar19 = 1;
      }
      func_0x00003510(*puVar17,uVar18,uVar19 & 0xff);
      puVar17 = puVar17 + 1;
    }
    dispatch_record_storage_operation(2);
    uStack_45 = 9;
    goto LAB_000043d2;
  case 0xb:
    if (param_3 == (undefined **)0x0) {
      param_3 = (undefined **)0x1;
    }
    auStack_a0[1] =
         dispatch_command11_cal(*(byte *)param_2,(byte *)((int)param_2 + 1),(byte *)((int)param_3 + -1));
    iVar8 = 2;
    uVar9 = 0xb;
    auStack_a0[0] = *(byte *)param_2;
    pbVar12 = auStack_a0;
    break;
  case 0xc:
    bVar6 = *(byte *)param_2;
    if (0x43 < bVar6) {
      return;
    }
    iVar8 = func_0x00003c28();
    if (iVar8 == 0) {
      return;
    }
    auStack_a0[0] = bVar6 + 1;
    iVar8 = (uint)bVar6 * 0x14 + iVar8;
    puVar11 = (undefined4 *)((int)auStack_a0 + 1);
    puVar13 = (undefined4 *)(iVar8 + 4);
    do {
      puVar14 = puVar13 + 1;
      *puVar11 = *puVar13;
      puVar11 = puVar11 + 1;
      puVar13 = puVar14;
    } while (puVar14 != (undefined4 *)(iVar8 + 0x18));
    iVar8 = 0x15;
    uVar9 = 0xc;
    pbVar12 = auStack_a0;
    break;
  case 0xd:
    if (param_3 < (undefined **)0x2) {
      return;
    }
    if (0x43 < *(byte *)param_2) {
      return;
    }
    pbVar12 = (byte *)0x0;
    puVar17 = (undefined1 *)(*(byte *)param_2 + DWORD_00004700);
    do {
      pbVar12 = pbVar12 + 1;
      func_0x00005154(*puVar17,*(byte *)((int)param_2 + (int)pbVar12) != 0);
      if ((byte *)((int)param_3 + -1) <= pbVar12) break;
      puVar17 = puVar17 + 1;
    } while (pbVar12 != (byte *)0x44);
    dispatch_record_storage_operation(3);
    uStack_45 = 0x10;
    goto LAB_000043d2;
  case 0xe:
    if (param_3 < (undefined **)0x2) {
      return;
    }
    if (0x43 < *(byte *)param_2) {
      return;
    }
    pbVar12 = (byte *)0x0;
    puVar17 = (undefined1 *)(*(byte *)param_2 + DWORD_00004700);
    do {
      pbVar12 = pbVar12 + 1;
      func_0x00005194(*puVar17,*(byte *)((int)param_2 + (int)pbVar12));
      if ((byte *)((int)param_3 + -1) <= pbVar12) break;
      puVar17 = puVar17 + 1;
    } while (pbVar12 != (byte *)0x44);
    dispatch_record_storage_operation(3);
    uStack_45 = 0x11;
    goto LAB_000043d2;
  case 0xf:
    if (param_3 == (undefined **)0x1) {
      record_scaled_sys_clock_ticks_and_flag(*(byte *)param_2 != 0);
    }
    bVar6 = func_0x00006d54();
    param_3 = (undefined **)0x1;
    *(byte *)param_2 = bVar6;
    uStack_45 = 0xf;
    goto LAB_000043d2;
  case 0x10:
    auStack_a0[0] = *(byte *)param_2;
    if (0x43 < auStack_a0[0]) {
      return;
    }
    uVar18 = (uint)*(byte *)((int)param_2 + 1);
    pbVar12 = auStack_a0;
    if (0x3a < uVar18) {
      uVar18 = 0x3b;
    }
    puVar17 = (undefined1 *)(DWORD_00004700 + auStack_a0[0]);
    pbVar16 = pbVar12;
    for (uVar19 = 0; uVar18 != uVar19; uVar19 = uVar19 + 1) {
      bVar6 = func_0x00005140(*puVar17);
      pbVar16 = pbVar16 + 1;
      *pbVar16 = bVar6;
      puVar17 = puVar17 + 1;
    }
    uVar9 = 0x10;
    iVar8 = uVar18 + 1;
    break;
  case 0x11:
    auStack_a0[0] = *(byte *)param_2;
    if (0x43 < auStack_a0[0]) {
      return;
    }
    uVar18 = (uint)*(byte *)((int)param_2 + 1);
    pbVar12 = auStack_a0;
    if (0x3a < uVar18) {
      uVar18 = 0x3b;
    }
    puVar17 = (undefined1 *)(DWORD_00004700 + auStack_a0[0]);
    pbVar16 = pbVar12;
    for (uVar19 = 0; uVar19 != uVar18; uVar19 = uVar19 + 1) {
      bVar6 = func_0x00005184(*puVar17);
      pbVar16 = pbVar16 + 1;
      *pbVar16 = bVar6;
      puVar17 = puVar17 + 1;
    }
    uVar9 = 0x11;
    iVar8 = uVar19 + 1;
    break;
  case 0x12:
    func_0x00015dc4();
    param_3 = (undefined **)0x1;
    uStack_45 = 0x12;
    goto LAB_000043d2;
  case 0x13:
    if (param_3 == (undefined **)0x1) {
      bVar6 = *(byte *)param_2;
      set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(0);
      tailcall_z_impl_k_sleep(1000,0);
      set_gpio_dt_spec_0x20510_and_cache_state(bVar6 != 0);
      tailcall_z_impl_k_sleep(5000,0);
      set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(1);
      tailcall_z_impl_k_sleep(20000,0);
      set_gpio_dt_spec_0x20510_and_cache_state(0);
    }
    param_3 = (undefined **)0x0;
    uStack_45 = 0x13;
    param_2 = (undefined **)0x0;
    goto LAB_000043d2;
  case 0x14:
    param_3 = (undefined **)((int)&HardFault + 1);
    uStack_45 = 0x14;
    param_2 = (undefined **)DWORD_00004a5c;
    goto LAB_000043d2;
  case 0x15:
    iVar8 = 1;
    uVar9 = 0x15;
    auStack_a0[0] = 4;
    pbVar12 = auStack_a0;
    break;
  case 0x16:
    uVar7 = read_u8_at_0x200094fb();
    auStack_a0[0] = uVar7;
    func_0x00005518(uVar7,(int)auStack_a0 + 1,0x3b);
    iVar8 = string_length((int)auStack_a0 + 1);
    pbVar12 = auStack_a0;
    iVar8 = iVar8 + 1;
    uVar9 = 0x16;
    break;
  case 0x17:
    if (param_3 == (undefined **)0x0) {
      return;
    }
    bVar6 = *(byte *)param_2;
    iVar8 = func_0x0000536c(bVar6);
    if (iVar8 != 0) {
      bVar6 = 0xff;
    }
    iVar8 = 1;
    uVar9 = 0x17;
    auStack_a0[0] = bVar6;
    pbVar12 = auStack_a0;
    break;
  case 0x18:
    if (param_3 == (undefined **)0x0) {
      return;
    }
    auStack_a0[0] = *(byte *)param_2;
    if (3 < auStack_a0[0]) {
      return;
    }
    func_0x00005518(auStack_a0[0],(int)auStack_a0 + 1,0x3b);
    iVar8 = string_length((int)auStack_a0 + 1);
    pbVar12 = auStack_a0;
    iVar8 = iVar8 + 1;
    uVar9 = 0x18;
    break;
  case 0x19:
    if (param_3 < (undefined **)0x2) {
      return;
    }
    bVar6 = *(byte *)param_2;
    if (3 < bVar6) {
      return;
    }
    pbVar12 = (byte *)((int)param_3 + -1);
    if ((byte *)((int)&Reserved1 + 2) < pbVar12) {
      pbVar12 = (byte *)((int)&Reserved1 + 3);
    }
    copy_bytes(auStack_a0,(byte *)((int)param_2 + 1),pbVar12);
    auStack_a0[(int)pbVar12] = 0;
    iVar8 = func_0x00005544(bVar6,auStack_a0);
    if (iVar8 != 0) {
      bVar6 = 0xff;
    }
    iVar8 = 1;
    uVar9 = 0x19;
    pbVar12 = &bStack_b4;
    bStack_b4 = bVar6;
    break;
  case 0x1a:
    if (param_3 < (undefined **)0x2) {
      return;
    }
    uVar3 = *(undefined2 *)param_2;
    iVar8 = func_0x0000538c(*(byte *)param_2,*(byte *)((int)param_2 + 1));
    auStack_a0 = (undefined1  [2])uVar3;
    if (iVar8 != 0) {
      auStack_a0 = (undefined1  [2])0xffff;
    }
    iVar8 = 2;
    uVar9 = 0x1a;
    pbVar12 = auStack_a0;
    break;
  case 0x1b:
    if (param_3 == (undefined **)0x0) {
      return;
    }
    bVar6 = *(byte *)param_2;
    iVar8 = func_0x00005454(bVar6);
    if (iVar8 != 0) {
      bVar6 = 0xff;
    }
    iVar8 = 1;
    uVar9 = 0x1b;
    auStack_a0[0] = bVar6;
    pbVar12 = auStack_a0;
    break;
  case 0x1c:
    if (param_3 == (undefined **)0x0) {
LAB_00004892:
      auStack_a0[0] = func_0x00006590();
    }
    else {
      if (param_3 != (undefined **)0x1) {
        return;
      }
      bVar6 = *(byte *)param_2;
      if (99 < bVar6) {
        bVar6 = 100;
      }
      iVar8 = check_deadline_then_clamp_and_invoke_callback_or_fail(bVar6);
      if (iVar8 == 0) goto LAB_00004892;
      auStack_a0[0] = 0xff;
    }
    iVar8 = 1;
    uVar9 = 0x1c;
    pbVar12 = auStack_a0;
    break;
  case 0x1d:
    uVar21 = thunk_sys_clock_tick_get();
    lVar22 = __aeabi_uldivmod((int)uVar21,(int)((ulonglong)uVar21 >> 0x20),10,0);
    uStack_45 = 0x1d;
    *(longlong *)DWORD_00004a60 = lVar22 + 5000;
    param_3 = (undefined **)0x0;
    param_2 = param_3;
LAB_000043d2:
    if ((undefined **)((int)&PendSV + 3) < param_3) {
      param_3 = &SysTick;
    }
    uStack_48 = 4;
    uStack_46 = 0xf1;
    cStack_47 = (char)param_3 + '\x02';
    if (param_2 != (undefined **)0x0) {
      copy_bytes(auStack_44);
    }
    report_queue_submit(&uStack_48);
    return;
  case 0x1e:
    uVar7 = func_0x000055d4();
    auStack_a0[0] = uVar7;
    goto LAB_000048e8;
  case 0x1f:
    if (param_3 == (undefined **)0x0) {
      return;
    }
    bVar6 = *(byte *)param_2;
    func_0x000055e0(bVar6 != 0);
    auStack_a0[0] = bVar6 != 0;
LAB_000048e8:
    iVar8 = 1;
    uVar9 = 0x1e;
    pbVar12 = auStack_a0;
    break;
  case 0x20:
    func_0x00005608(&bStack_b5,&bStack_b4);
    uVar9 = 0x20;
    if (bStack_b5 < 0x48) {
      auStack_a0[0] = *(undefined1 *)(DWORD_00004a64 + bStack_b5);
    }
    else {
      auStack_a0[0] = 0xff;
    }
    pbVar12 = auStack_a0;
    if (bStack_b4 < 0x48) {
      auStack_a0[1] = *(undefined1 *)(DWORD_00004a64 + bStack_b4);
    }
    else {
      auStack_a0[1] = 0xff;
    }
    iVar8 = 2;
    break;
  case 0x21:
    if (param_3 < (undefined **)0x2) {
      return;
    }
    uVar19 = (uint)*(byte *)param_2;
    uVar3 = *(undefined2 *)param_2;
    uVar18 = (uint)*(byte *)((int)param_2 + 1);
    if (uVar19 == 0xff) {
      uVar7 = 0x48;
LAB_00004968:
      if (uVar18 == 0xff) {
        uVar10 = 0x48;
      }
      else {
        if (0x43 < uVar18) goto LAB_00004954;
        uVar10 = *(undefined1 *)(DWORD_00004a68 + uVar18);
      }
      iVar8 = func_0x00005624(uVar7,uVar10);
      auStack_a0 = (undefined1  [2])uVar3;
      if (iVar8 < 0) goto LAB_00004954;
    }
    else {
      if (uVar19 < 0x44) {
        uVar7 = *(undefined1 *)(DWORD_00004a68 + uVar19);
        goto LAB_00004968;
      }
LAB_00004954:
      auStack_a0 = (undefined1  [2])0xffff;
    }
    iVar8 = 2;
    uVar9 = 0x21;
    pbVar12 = auStack_a0;
    break;
  case 0x22:
    uVar7 = read_u8_at_0x20001217();
    iVar8 = 1;
    auStack_a0[0] = uVar7;
    pbVar12 = auStack_a0;
    uVar9 = 0x22;
    break;
  case 0x23:
    if (param_3 != (undefined **)0x0) {
      if (param_3 != (undefined **)0x1) {
        return;
      }
      set_gpio_pin_23_and_cache_state(*(byte *)param_2 != 0);
    }
    auStack_a0[0] = read_byte_from_0x200098e9();
    iVar8 = 1;
    pbVar12 = auStack_a0;
    uVar9 = 0x23;
    break;
  case 0x24:
    uVar7 = func_0x000064d8();
    iVar8 = 1;
    auStack_a0[0] = uVar7;
    pbVar12 = auStack_a0;
    uVar9 = 0x24;
    break;
  case 0x25:
    iVar8 = func_0x000040cc(auStack_a0);
    if (iVar8 == 0) {
      bStack_b4 = auStack_a0[0];
      pbVar12 = &bStack_b4;
      uStack_b3 = (undefined1)(undefined2)auStack_9e[0];
      uStack_b2 = (undefined1)((ushort)(undefined2)auStack_9e[0] >> 8);
      uStack_b1 = (undefined1)auStack_9e[0]._2_2_;
      uStack_b0 = (undefined1)((ushort)auStack_9e[0]._2_2_ >> 8);
      uStack_af = (undefined1)auStack_9e._6_4_;
      uStack_ae = SUB41(auStack_9e._6_4_,1);
      uStack_ac = SUB41(auStack_9e._6_4_,3);
      uStack_ad = SUB41(auStack_9e._6_4_,2);
      uStack_ab = (undefined1)auStack_9e._10_4_;
      uStack_aa = SUB41(auStack_9e._10_4_,1);
      uStack_a8 = SUB41(auStack_9e._10_4_,3);
      uStack_a9 = SUB41(auStack_9e._10_4_,2);
      uStack_a7 = (undefined1)auStack_9e._14_4_;
      uStack_a6 = SUB41(auStack_9e._14_4_,1);
      uStack_a5 = SUB41(auStack_9e._14_4_,2);
      uStack_a4 = SUB41(auStack_9e._14_4_,3);
      iVar8 = 0x11;
    }
    else {
      iVar8 = 0;
      pbVar12 = (byte *)0x0;
    }
    uVar9 = 0x25;
    break;
  default:
    goto LAB_000044ac;
  }
  build_command9_response_envelope(uVar9,pbVar12,iVar8);
LAB_000044ac:
  return;
}

/* ============================================================================
 * address:  0x00004a6c
 * name:     usb_normal_mode_receive_validate
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * note:     the normal-mode (non-bootloader) HID output-report consumer.
 *           Validates report ID 3 (`*DWORD_00004ac4 == 0x40 && report[0]
 *           == 3`) and a length byte in [2,0x3e], then dispatches either
 *           to the RPC/ring path (report[2]==0x10, calls ring_buf_put) or
 *           to dispatch_command9 above (report[2]==0xf0 i.e. -0x10 signed,
 *           passing report[3] as the command9 selector and report+4 as the
 *           payload). It then always falls through into usb_dc_ep_read_continue's
 *           indirect-callback tail (tail-call-folded into this pseudocode
 *           below; usb_dc_ep_read_continue is unaffected by this pass -- see
 *           docs/KNOWN-UNKNOWNS.md section 3 for its still-unresolved
 *           `blx r6` callback target). This function was not previously a
 *           Ghidra-recognized function at all; it is seeded/created in
 *           this pass the same way as dispatch_command9 above.
 * ======================================================================== */

undefined4
usb_normal_mode_receive_validate
          (undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  dword dVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  undefined4 unaff_r4;
  undefined4 unaff_r5;

  dVar2 = DWORD_00004ac8;
  if ((*(int *)DWORD_00004ac4 != 0x40) || (*(char *)DWORD_00004ac8 != '\x03')) {
    return param_1;
  }
  bVar1 = *(byte *)(DWORD_00004ac8 + 1);
  uVar4 = bVar1 - 2;
  if (0x3c < uVar4) {
    return param_1;
  }
  if (*(char *)(DWORD_00004ac8 + 2) == '\x10') {
    uVar3 = func_0x00009bac();
    iVar6 = ring_buf_put(uVar3,dVar2 + 3,bVar1 - 3);
    if (iVar6 != 0) {
      func_0x00009bb4();
    }
  }
  else if (*(char *)(DWORD_00004ac8 + 2) == -0x10) {
    dispatch_command9(*(undefined1 *)(DWORD_00004ac8 + 3),DWORD_00004ac8 + 4,uVar4,0xf0,param_4);
  }
  iVar6 = DAT_0000d914;
  bVar1 = *(byte *)(*(int *)(*(int *)(*(int *)DWORD_00004acc + 4) + 0x20) + 0xc);
  uVar4 = (uint)(byte)(bVar1 * '\x02' - ((char)bVar1 >> 7));
  if ((uVar4 < 0xc) && (-1 < (int)((uint)bVar1 << 0x18))) {
    iVar5 = *(int *)(DAT_0000d914 + 0xb4) + uVar4 * 0x18;
    if ((int)((uint)*(byte *)(iVar5 + 0x16) << 0x1e) < 0) {
      return 0xfffffff0;
    }
    if (bVar1 == 0) {
      if (*(char *)(DAT_0000d914 + 0xb9) == '\0') {
        return 0;
      }
      if (*(char *)(DAT_0000d914 + 0xb9) == '\x01') {
        *(undefined1 *)(DAT_0000d914 + 0xb9) = 0;
      }
    }
    iVar5 = (**(code **)(*(int *)(iVar6 + 0xc) + 0xc))
                      (*(undefined4 *)(iVar6 + 8),bVar1,*(undefined4 *)(iVar5 + 0xc),
                       *(undefined2 *)(iVar5 + 0x14),unaff_r4,unaff_r5);
    if (iVar5 == 0) {
      iVar6 = *(int *)(iVar6 + 0xb4) + uVar4 * 0x18;
      *(byte *)(iVar6 + 0x16) = *(byte *)(iVar6 + 0x16) | 2;
      return 0;
    }
    return 0xfffffffb;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00004afc
 * name:     tailcall_callback_with_fixed_constants
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_callback_with_fixed_constants(
    undefined4 (*callback)(undefined4,undefined4,uint))

{
  return callback(0x20001213,0x22d91,1);
}
