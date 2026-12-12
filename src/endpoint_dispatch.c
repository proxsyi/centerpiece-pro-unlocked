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
 *   - alternative receive-copy caller 0x18832
 *   - shared endpoint-event dispatcher 0xd298 (TBB table @0xd2c0), general event path 0xd394, receive-copy helper 0xd7e0, endpoint validation/indirect-callback 0xd8a4
 *
 * This file groups every Ghidra-recognized function (19 found) whose entry
 * point falls inside the address ranges above, plus the manually bounded
 * candidate phase-table callback at 0xd998. If a documented dispatch
 * region looks sparse here, that means generic full auto-analysis did not
 * recognize the whole documented span as a discrete function -- e.g. a
 * jump-table-driven dispatcher whose case table was classified as data,
 * or code reachable only via an indirect/computed branch. This matches
 * caveats already on record in the cited research reports (some regions
 * required manual seeding with custom Ghidra scripts to disassemble at
 * all). Other unrecognized bytes still exist in firmware/*.bin and in the
 * neighboring module_*.c file for this address window; the 0xd998 entry is
 * a separately documented raw-byte reconstruction, not a Ghidra decompile.
 */

/* ============================================================================
 * address:  0x0000d298
 * name:     usb_mcux_thread_main
 * size:     408 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_mcux_thread_main(void)

{
  byte bVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 uVar4;
  byte bVar5;
  uint uVar6;
  int iVar7;
  code *pcVar8;
  int iVar9;
  undefined4 local_2c;
  undefined1 local_28;
  undefined4 local_24;
  undefined4 uStack_20;
  uint local_1c;
  
  iVar3 = DAT_0000d43c;
  uVar2 = DAT_0000d438;
LAB_0000d2a0:
  do {
    z_impl_k_msgq_get(uVar2,&local_24,0xffffffff,0xffffffff);
    switch(local_1c & 0xff) {
    case 0x10:
      *(undefined1 *)(iVar3 + 0xa4) = 0;
      (**(code **)(*(int *)(iVar3 + 0xc) + 0x14))(*(undefined4 *)(iVar3 + 8),0xe,0);
      iVar9 = 0;
      do {
        iVar7 = *(int *)(iVar3 + 0xb4) + iVar9;
        *(byte *)(iVar7 + 0x16) = *(byte *)(iVar7 + 0x16) & 0xfd;
        iVar7 = *(int *)(iVar3 + 0xb4) + iVar9;
        iVar9 = iVar9 + 0x18;
        *(byte *)(iVar7 + 0x16) = *(byte *)(iVar7 + 0x16) & 0xfe;
      } while (iVar9 != 0x120);
      *(undefined2 *)(*(int *)(iVar3 + 0xb4) + 0x14) = 0x40;
      local_2c = 0x40;
      local_28 = 0;
      (**(code **)(*(int *)(iVar3 + 0xc) + 0x14))(*(undefined4 *)(iVar3 + 8),2,&local_2c);
      uVar4 = *(undefined4 *)(iVar3 + 8);
      *(byte *)(*(int *)(iVar3 + 0xb4) + 0x16) = *(byte *)(*(int *)(iVar3 + 0xb4) + 0x16) & 0xfd;
      *(byte *)(*(int *)(iVar3 + 0xb4) + 0x16) = *(byte *)(*(int *)(iVar3 + 0xb4) + 0x16) | 1;
      local_2c._0_3_ = CONCAT12(0x80,(undefined2)local_2c);
      *(undefined2 *)(*(int *)(iVar3 + 0xb4) + 0x2c) = 0x40;
      (**(code **)(*(int *)(iVar3 + 0xc) + 0x14))(uVar4,2,&local_2c);
      uVar4 = 1;
      *(byte *)(*(int *)(iVar3 + 0xb4) + 0x2e) = *(byte *)(*(int *)(iVar3 + 0xb4) + 0x2e) & 0xfd;
      *(byte *)(*(int *)(iVar3 + 0xb4) + 0x2e) = *(byte *)(*(int *)(iVar3 + 0xb4) + 0x2e) | 1;
      pcVar8 = *(code **)(iVar3 + 0xb0);
      break;
    case 0x11:
      uVar4 = 5;
      pcVar8 = *(code **)(iVar3 + 0xb0);
      break;
    case 0x12:
      uVar4 = 6;
      pcVar8 = *(code **)(iVar3 + 0xb0);
      break;
    default:
      goto switchD_0000d2bc_caseD_13;
    case 0x15:
      uVar4 = 0;
      pcVar8 = *(code **)(iVar3 + 0xb0);
    }
    (*pcVar8)(uVar4,0);
  } while( true );
switchD_0000d2bc_caseD_13:
  uVar6 = (local_1c >> 7 & 1) + (local_1c & 0xff) * 2 & 0xff;
  if (0xb < uVar6) {
    return;
  }
  iVar9 = *(int *)(iVar3 + 0xb4) + uVar6 * 0x18;
  *(undefined4 *)(*(int *)(iVar3 + 0xb4) + uVar6 * 0x18) = local_24;
  *(undefined4 *)(iVar9 + 4) = uStack_20;
  *(uint *)(iVar9 + 8) = local_1c;
  iVar7 = *(int *)(iVar3 + 0xb4) + uVar6 * 0x18;
  bVar1 = *(byte *)(iVar7 + 8);
  bVar5 = bVar1 * '\x02' - ((char)bVar1 >> 7);
  iVar9 = *(int *)(iVar3 + 0xb4) + (uint)bVar5 * 0x18;
  *(byte *)(iVar9 + 0x16) = *(byte *)(iVar9 + 0x16) & 0xfd;
  if (*(int *)(iVar7 + 4) != -1) {
    if (*(char *)(iVar7 + 9) == '\0') {
      if ((int)((uint)bVar1 << 0x18) < 0) {
        if ((*(char *)(iVar3 + 0xa4) != '\0') && (bVar5 == 1)) {
          iVar9 = (**(code **)(*(int *)(iVar3 + 0xc) + 0x14))
                            (*(undefined4 *)(iVar3 + 8),8,DAT_0000d440);
          if (iVar9 != 0) goto LAB_0000d2a0;
          *(undefined1 *)(iVar3 + 0xa4) = 0;
        }
        uVar4 = 2;
      }
      else {
        uVar4 = 1;
      }
    }
    else {
      uVar4 = 0;
    }
    pcVar8 = *(code **)(*(int *)(iVar3 + 0xb4) + (uint)bVar5 * 0x18 + 0x10);
    if (pcVar8 != (code *)0x0) {
      (*pcVar8)(bVar1,uVar4);
    }
  }
  goto LAB_0000d2a0;
}

/* ============================================================================
 * address:  0x0000d444
 * name:     usb_dc_attach
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_attach(void)

{
  int iVar1;
  int iVar3;
  
  iVar1 = DAT_0000d494;
  *(undefined4 *)(DAT_0000d494 + 0xb4) = DAT_0000d498;
  if (*(char *)(iVar1 + 0xb8) == '\0') {
    *(undefined4 *)(iVar1 + 0xc) = DAT_0000d49c;
    iVar3 = initialize_usb_device_context_for_mode_4_or_6(6,iVar1,iVar1 + 8);
    if (iVar3 != 0) {
      return 0xfffffffb;
    }
    write_irq_priority_from_value_plus_one_by_signed_index(0x2f,2);
    arm_irq_enable(0x2f);
    *(undefined1 *)(iVar1 + 0xb8) = 1;
    (**(code **)(*(int *)(iVar1 + 0xc) + 0x14))(*(undefined4 *)(iVar1 + 8),0,0);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000d4a0
 * name:     usb_dc_set_address
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_set_address(undefined1 param_1)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar2 = DAT_0000d4c4;
  piVar1 = (int *)(DAT_0000d4c4 + 0xc);
  *(undefined1 *)(DAT_0000d4c4 + 0xa4) = param_1;
  iVar2 = (**(code **)(*piVar1 + 0x14))(*(undefined4 *)(iVar2 + 8),0x14,iVar2 + 0xa4);
  if (iVar2 == 0) {
    uVar3 = 0;
  }
  else {
    uVar3 = 0xffffffea;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x0000d4c8
 * name:     usb_dc_ep_configure
 * size:     222 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_configure(byte *param_1,undefined3 param_2,undefined4 param_3,uint param_4)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  undefined4 uVar4;
  byte bVar5;
  code *pcVar6;
  int iVar7;
  int iVar8;
  undefined2 local_20;
  byte local_1e;
  byte local_1d;
  uint local_1c;
  
  iVar2 = DAT_0000d5a8;
  bVar1 = *param_1;
  bVar5 = bVar1 * '\x02' - ((char)bVar1 >> 7);
  iVar8 = (uint)bVar5 * 0x18;
  iVar7 = *(int *)(DAT_0000d5a8 + 0xb4) + (uint)bVar5 * 0x18;
  local_1c = param_4 & 0xffffff00;
  _local_20 = CONCAT13(param_1[4],CONCAT12(bVar1,*(undefined2 *)(param_1 + 2)));
  if (bVar5 < 0xc) {
    bVar5 = *(byte *)(iVar7 + 0x16);
    if ((bVar5 & 1) == 0) {
      pcVar6 = *(code **)(*(int *)(DAT_0000d5a8 + 0xc) + 0x14);
      (*pcVar6)(*(undefined4 *)(DAT_0000d5a8 + 8),3,&stack0xffffffdf,pcVar6,param_1,
                CONCAT13(bVar1,param_2));
      if (-1 < (char)*param_1) {
        if (*(int *)(iVar7 + 0xc) != 0) {
          k_heap_free(DAT_0000d5ac);
          *(uint *)(iVar7 + 0xc) = bVar5 & 1;
        }
        iVar3 = k_heap_alloc(DAT_0000d5ac,*(undefined2 *)(param_1 + 2),0,0);
        *(int *)(iVar7 + 0xc) = iVar3;
        if (iVar3 == 0) {
          return 0xfffffff4;
        }
        fill_bytes_with_value(iVar3,0,*(undefined2 *)(param_1 + 2));
      }
      *(undefined2 *)(*(int *)(iVar2 + 0xb4) + iVar8 + 0x14) = *(undefined2 *)(param_1 + 2);
      iVar7 = (**(code **)(*(int *)(iVar2 + 0xc) + 0x14))(*(undefined4 *)(iVar2 + 8),2,&local_20);
      if (iVar7 != 0) {
        return 0xfffffffb;
      }
      if (((*param_1 & 0x7f) == 0) && (-1 < (int)((uint)*param_1 << 0x18))) {
        iVar7 = *(int *)(iVar2 + 0xb4) + iVar8;
        *(byte *)(iVar7 + 0x16) = *(byte *)(iVar7 + 0x16) | 2;
      }
      iVar8 = *(int *)(iVar2 + 0xb4) + iVar8;
      *(byte *)(iVar8 + 0x16) = *(byte *)(iVar8 + 0x16) | 1;
    }
    uVar4 = 0;
  }
  else {
    uVar4 = 0xffffffea;
  }
  return uVar4;
}

/* ============================================================================
 * address:  0x0000d5b0
 * name:     usb_dc_ep_set_stall
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_set_stall(uint param_1,undefined3 param_2)

{
  int iVar1;
  undefined4 uVar2;
  
  if (((param_1 >> 7) + param_1 * 2 & 0xff) < 0xc) {
    iVar1 = (**(code **)(*(int *)(DAT_0000d5e8 + 0xc) + 0x14))
                      (*(undefined4 *)(DAT_0000d5e8 + 8),4,&stack0xfffffff7,DAT_0000d5e8,param_1,
                       CONCAT13((char)param_1,param_2));
    if (iVar1 == 0) {
      uVar2 = 0;
    }
    else {
      uVar2 = 0xfffffffb;
    }
  }
  else {
    uVar2 = 0xffffffea;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000d6ac
 * name:     usb_dc_ep_enable
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_enable(uint param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = DAT_0000d71c;
  uVar2 = (param_1 >> 7) + param_1 * 2 & 0xff;
  if (uVar2 != 0) {
    if (0xb < uVar2) {
      return 0xffffffea;
    }
    iVar1 = *(int *)(DAT_0000d71c + 0xb4) + uVar2 * 0x18;
    if ((int)((uint)*(byte *)(iVar1 + 0x16) << 0x1e) < 0) {
      return 0xffffff88;
    }
    if (((param_1 & 0x7f) == 0) || ((int)(param_1 << 0x18) < 0)) {
      *(byte *)(iVar1 + 0x16) = *(byte *)(iVar1 + 0x16) | 2;
    }
    else {
      iVar1 = (**(code **)(*(int *)(DAT_0000d71c + 0xc) + 0xc))
                        (*(undefined4 *)(DAT_0000d71c + 8),param_1,*(undefined4 *)(iVar1 + 0xc),
                         *(undefined2 *)(iVar1 + 0x14));
      if (iVar1 != 0) {
        return 0xfffffffb;
      }
      iVar3 = *(int *)(iVar3 + 0xb4) + uVar2 * 0x18;
      *(byte *)(iVar3 + 0x16) = *(byte *)(iVar3 + 0x16) | 2;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000d720
 * name:     usb_dc_ep_disable
 * size:     86 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_disable(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  code *pcVar4;
  uint uVar5;
  
  iVar3 = DAT_0000d778;
  uVar5 = (param_1 >> 7) + param_1 * 2 & 0xff;
  if (uVar5 < 0xc) {
    if ((*(int *)(DAT_0000d778 + 8) == 0) ||
       (pcVar4 = *(code **)(*(int *)(DAT_0000d778 + 0xc) + 0x10),
       iVar2 = (*pcVar4)(*(int *)(DAT_0000d778 + 8),param_1,param_3,pcVar4,param_4), iVar2 == 0)) {
      uVar1 = 0;
      iVar2 = *(int *)(iVar3 + 0xb4) + uVar5 * 0x18;
      *(byte *)(iVar2 + 0x16) = *(byte *)(iVar2 + 0x16) & 0xfe;
      iVar3 = *(int *)(iVar3 + 0xb4) + uVar5 * 0x18;
      *(byte *)(iVar3 + 0x16) = *(byte *)(iVar3 + 0x16) & 0xfd;
    }
    else {
      uVar1 = 0xfffffffb;
    }
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000d77c
 * name:     usb_dc_ep_write
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_write(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 *param_4)

{
  int iVar1;
  undefined4 uVar2;
  
  if ((((param_1 >> 7) + param_1 * 2 & 0xff) < 0xc) && ((int)(param_1 << 0x18) < 0)) {
    iVar1 = (**(code **)(*(int *)(DAT_0000d7bc + 0xc) + 8))
                      (*(undefined4 *)(DAT_0000d7bc + 8),param_1,param_2,param_3,param_4);
    if (iVar1 == 0) {
      if (param_4 != (undefined4 *)0x0) {
        *param_4 = param_3;
      }
      uVar2 = 0;
    }
    else {
      uVar2 = 0xfffffffb;
    }
  }
  else {
    uVar2 = 0xffffffea;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000d7e0
 * name:     usb_dc_ep_read_wait
 * size:     192 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_read_wait(uint param_1,int param_2,uint param_3,uint *param_4)

{
  int iVar1;
  undefined1 uVar2;
  undefined4 *puVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  
  iVar1 = DAT_0000d8a0;
  uVar4 = (param_1 >> 7) + param_1 * 2;
  uVar5 = uVar4 & 0xff;
  iVar6 = *(int *)(DAT_0000d8a0 + 0xb4) + uVar5 * 0x18;
  uVar7 = *(byte *)(iVar6 + 0x16) & 2;
  if ((*(byte *)(iVar6 + 0x16) & 2) != 0) {
    return 0xfffffff0;
  }
  if (0xb < (uVar4 & 0xff)) {
    return 0xffffffea;
  }
  if ((param_1 & 0x80) != 0) {
    return 0xffffffea;
  }
  if (param_2 == 0) {
    if (param_3 != 0) {
      return 0xffffffea;
    }
    if (*(uint *)(iVar6 + 4) != 0xffffffff) {
      if (param_4 == (uint *)0x0) {
        return 0;
      }
      *param_4 = *(uint *)(iVar6 + 4);
      return 0;
    }
LAB_0000d826:
    if (param_4 != (uint *)0x0) {
      *param_4 = 0;
    }
    return 0xffffffea;
  }
  iVar8 = *(int *)(*(int *)(DAT_0000d8a0 + 0xb4) + uVar5 * 0x18);
  uVar4 = *(uint *)(iVar6 + 4);
  if (uVar4 == 0xffffffff) goto LAB_0000d826;
  if (param_3 <= uVar4) {
    uVar4 = param_3;
  }
  for (; uVar4 != uVar7; uVar7 = uVar7 + 1) {
    *(undefined1 *)(param_2 + uVar7) = *(undefined1 *)(iVar8 + uVar7);
  }
  if (param_4 != (uint *)0x0) {
    *param_4 = uVar7;
  }
  if (param_1 != 0) {
    return 0;
  }
  puVar3 = *(undefined4 **)(iVar1 + 0xb4);
  if (*(char *)((int)puVar3 + 9) == '\0') {
    if (*(char *)(iVar1 + 0xb9) == '\0') {
      return 0;
    }
    if ((uVar7 < param_3) && (*(ushort *)(puVar3 + 5) <= uVar7)) {
      return 0;
    }
  }
  else if (*(short *)((char *)*puVar3 + 6) != 0) {
    if (*(char *)*puVar3 < '\0') {
      uVar2 = 1;
    }
    else {
      uVar2 = 2;
    }
    goto LAB_0000d866;
  }
  uVar2 = 0;
LAB_0000d866:
  *(undefined1 *)(iVar1 + 0xb9) = uVar2;
  return 0;
}

/* ============================================================================
 * address:  0x0000d8a4
 * name:     usb_dc_ep_read_continue
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_read_continue(uint param_1)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = DAT_0000d914;
  uVar2 = (param_1 >> 7) + param_1 * 2 & 0xff;
  if ((0xb < uVar2) || ((int)(param_1 << 0x18) < 0)) {
    return 0xffffffea;
  }
  iVar1 = *(int *)(DAT_0000d914 + 0xb4) + uVar2 * 0x18;
  if ((int)((uint)*(byte *)(iVar1 + 0x16) << 0x1e) < 0) {
    return 0xfffffff0;
  }
  if (param_1 == 0) {
    if (*(char *)(DAT_0000d914 + 0xb9) == '\0') {
      return 0;
    }
    if (*(char *)(DAT_0000d914 + 0xb9) == '\x01') {
      *(undefined1 *)(DAT_0000d914 + 0xb9) = 0;
    }
  }
  iVar1 = (**(code **)(*(int *)(iVar3 + 0xc) + 0xc))
                    (*(undefined4 *)(iVar3 + 8),param_1,*(undefined4 *)(iVar1 + 0xc),
                     *(undefined2 *)(iVar1 + 0x14));
  if (iVar1 == 0) {
    iVar3 = *(int *)(iVar3 + 0xb4) + uVar2 * 0x18;
    *(byte *)(iVar3 + 0x16) = *(byte *)(iVar3 + 0x16) | 2;
    return 0;
  }
  return 0xfffffffb;
}

/* ============================================================================
 * address:  0x0000d918
 * name:     usb_dc_ep_set_callback
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_set_callback(uint param_1,undefined4 param_2)

{
  uint uVar1;
  
  uVar1 = (param_1 >> 7) + param_1 * 2 & 0xff;
  if ((uVar1 < 0xc) && (*(char *)(DAT_0000d948 + 0xb8) != '\0')) {
    *(undefined4 *)(*(int *)(DAT_0000d948 + 0xb4) + uVar1 * 0x18 + 0x10) = param_2;
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x0000d94c
 * name:     usb_dc_set_status_callback
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_dc_set_status_callback(undefined4 param_1)

{
  *(undefined4 *)(DAT_0000d954 + 0xb0) = param_1;
  return;
}

/* ============================================================================
 * address:  0x0000d958
 * name:     usb_dc_ep_mps
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint usb_dc_ep_mps(uint param_1)

{
  uint uVar1;
  
  uVar1 = (param_1 >> 7) + param_1 * 2 & 0xff;
  if (uVar1 < 0xc) {
    uVar1 = (uint)*(ushort *)(*(int *)(DAT_0000d980 + 0xb4) + uVar1 * 0x18 + 0x14);
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0000d984
 * name:     USB_DeviceNotificationTrigger
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 USB_DeviceNotificationTrigger(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  z_impl_k_msgq_put(DAT_0000d994,param_2,0,0,param_4);
  return 0;
}

/* ============================================================================
 * address:  0x0000d998
 * name:     initialize_dma_driver_state_arrays_and_return_zero
 * size:     74 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static phase-1 callback: the table record at 0x1e008 passes the
 * object at 0x1e218 through the dispatcher at 0x139a4. The function fills two
 * config-sized buffers with 0xff, calls DMA_Init on the configured peripheral
 * base, calls the fixed SYSCON write helper, and returns zero. Conditional
 * branches at 0xd9a6 and 0xd9b0 reach loop blocks through 0xd9e0, so the bounded
 * code span is [0xd998,0xd9e2), despite a return path at 0xd9c6. The NOP at
 * 0xd9e2 is not reached by these local paths; its ownership is unassigned.
 * The literal at 0xd9e4 is outside the bounded code span. */

undefined4 initialize_dma_driver_state_arrays_and_return_zero(int param_1)

{
  byte bVar1;
  undefined1 *puVar2;
  undefined4 *puVar3;
  undefined4 *config;
  uint uVar5;

  config = *(undefined4 **)(param_1 + 4);
  puVar3 = *(undefined4 **)(param_1 + 16);
  uVar5 = 0;
  bVar1 = *(byte *)((int)config + 0xd);
  /* Both raw BGT checks are signed, but their operands stay 0..255: each
   * bound is LDRB, and each counter starts at zero and exits by index 255. */
  while ((uint)bVar1 > uVar5) {
    puVar2 = (undefined1 *)puVar3[1];
    puVar2[uVar5 * 2] = 0xff;
    puVar2[uVar5 * 2 + 1] = 0xff;
    uVar5 = uVar5 + 1;
    bVar1 = *(byte *)((int)config + 0xd);
  }
  uVar5 = 0;
  bVar1 = *(byte *)((int)config + 0xc);
  while ((uint)bVar1 > uVar5) {
    puVar2 = (undefined1 *)puVar3[2];
    puVar2[uVar5] = 0xff;
    uVar5 = uVar5 + 1;
    bVar1 = *(byte *)((int)config + 0xc);
  }
  *(byte *)((int)puVar3 + 0xc) = 0;
  config = *(undefined4 **)(param_1 + 4);
  DMA_Init((uint *)*config);
  /* Raw caller loads 0x40006000 into r0; the callee ignores it. */
  write_word_0x800_to_0x40000220();
  return 0;
}

/* ============================================================================
 * address:  0x0000d9e8
 * name:     DMA_SetChannelXferConfig
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint DMA_SetChannelXferConfig(int param_1,int param_2,uint param_3,uint param_4,byte param_5,uint param_6)

{
  uint uVar1;
  uint uVar2;
  uint unaff_r5;
  uint uVar3;
  bool bVar4;
  
  if (param_3 != 4) {
    unaff_r5 = (param_3 - 1) * 0x100;
  }
  uVar2 = (uint)param_5;
  if (param_3 != 4) {
    uVar3 = unaff_r5 & 0x300;
  }
  else {
    uVar3 = 0x200;
  }
  if (param_4 == 4) {
    uVar1 = 0x3000;
  }
  else {
    uVar1 = (param_4 & 3) << 0xc;
  }
  bVar4 = uVar2 == 4;
  if (bVar4) {
    uVar2 = 0xc000;
  }
  if (!bVar4) {
    uVar2 = uVar2 << 0xe;
  }
  if (!bVar4) {
    uVar2 = uVar2 & 0xffff;
  }
  return DAT_0000da48 & (param_6 / param_3 - 1) * 0x10000 | param_2 << 4 | uVar2 | param_1 << 1 |
         uVar3 | uVar1 | 1;
}

/* ============================================================================
 * address:  0x0001880c
 * name:     usb_dc_ep_check_cap
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 usb_dc_ep_check_cap(byte *param_1)

{
  byte bVar1;
  undefined4 uVar2;
  
  bVar1 = *param_1;
  if ((param_1[4] == 0) && ((bVar1 & 0x7f) != 0)) {
    return 0xffffffff;
  }
  uVar2 = 0xffffffff;
  if ((byte)(bVar1 * '\x02' - ((char)bVar1 >> 7)) < 0xc) {
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00018832
 * name:     usb_dc_ep_read
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usb_dc_ep_read(undefined4 param_1,int param_2,int param_3,uint *param_4)

{
  int iVar1;
  
  iVar1 = usb_dc_ep_read_wait(param_1,param_2,param_3,param_4);
  if ((iVar1 == 0) && ((param_2 != 0 || (param_3 != 0)))) {
    usb_dc_ep_read_continue(param_1);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00018850
 * name:     configure_lpadc_trigger_for_lowest_active_channel
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_lpadc_trigger_for_lowest_active_channel(int param_1)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  int iVar4;
  byte bVar5;
  int *piVar6;
  int local_20 [5];
  
  *(undefined4 *)(param_1 + 0xa8) = *(undefined4 *)(param_1 + 0x78);
  *(undefined4 *)(param_1 + 0xa4) = *(undefined4 *)(param_1 + 0xa0);
  piVar6 = *(int **)(*(int *)(param_1 + -8) + 4);
  iVar4 = *(int *)(*(int *)(*(int *)(param_1 + -8) + 0x10) + 0xb0);
  bVar1 = (byte)iVar4;
  bVar2 = (byte)((uint)iVar4 >> 8);
  bVar3 = (byte)((uint)iVar4 >> 0x10);
  bVar5 = (byte)((uint)iVar4 >> 0x18);
  bVar5 = (byte)LZCOUNT((uint)(byte)((((((((bVar1 & 1) << 1 | bVar1 >> 1 & 1) << 1 | bVar1 >> 2 & 1)
                                         << 1 | bVar1 >> 3 & 1) << 1 | bVar1 >> 4 & 1) << 1 |
                                      bVar1 >> 5 & 1) << 1 | bVar1 >> 6 & 1) << 1 | bVar1 >> 7) <<
                        0x18 | (uint)(byte)((((((((bVar2 & 1) << 1 | bVar2 >> 1 & 1) << 1 |
                                                bVar2 >> 2 & 1) << 1 | bVar2 >> 3 & 1) << 1 |
                                              bVar2 >> 4 & 1) << 1 | bVar2 >> 5 & 1) << 1 |
                                            bVar2 >> 6 & 1) << 1 | bVar2 >> 7) << 0x10 |
                        (uint)(byte)((((((((bVar3 & 1) << 1 | bVar3 >> 1 & 1) << 1 | bVar3 >> 2 & 1)
                                         << 1 | bVar3 >> 3 & 1) << 1 | bVar3 >> 4 & 1) << 1 |
                                      bVar3 >> 5 & 1) << 1 | bVar3 >> 6 & 1) << 1 | bVar3 >> 7) << 8
                        | (uint)(byte)((((((((bVar5 & 1) << 1 | bVar5 >> 1 & 1) << 1 |
                                           bVar5 >> 2 & 1) << 1 | bVar5 >> 3 & 1) << 1 |
                                         bVar5 >> 4 & 1) << 1 | bVar5 >> 5 & 1) << 1 |
                                       bVar5 >> 6 & 1) << 1 | bVar5 >> 7));
  if (iVar4 == 0) {
    bVar5 = 0xff;
  }
  LPADC_GetDefaultConvTriggerConfig(local_20);
  local_20[0] = bVar5 + 1;
  LPADC_SetConvTriggerConfig(*piVar6,0,local_20);
  *(undefined4 *)(*piVar6 + 0x34) = 1;
  return;
}

/* ============================================================================
 * address:  0x0001889e
 * name:     parse_and_initialize_endpoint_descriptor
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 parse_and_initialize_endpoint_descriptor(int param_1,char *param_2)

{
  byte bVar1;
  undefined1 uVar2;
  int iVar3;
  uint uVar4;
  
  uVar4 = (byte)param_2[4] & 0x1f;
  iVar3 = *(int *)(param_1 + 0x10);
  if (0xe < uVar4) {
    return 0xffffffea;
  }
  if (*(short *)(param_2 + 2) != 0) {
    return 0xffffffea;
  }
  bVar1 = param_2[5];
  zero_36_bytes_at_pointer_return_pointer_plus_1(uVar4 * 0x24 + 0xb4 + iVar3);
  if ((int)((uint)(byte)param_2[4] << 0x1a) < 0) {
    if (((param_2[5] ^ param_2[6]) & 0x1fU) != 0) {
      return 0xffffff7a;
    }
    uVar2 = 2;
  }
  else {
    if ((bVar1 & 0x20) == 0) goto LAB_000188ec;
    uVar2 = 1;
  }
  *(undefined1 *)(uVar4 * 0x24 + iVar3 + 0xb4) = uVar2;
LAB_000188ec:
  if ((*param_2 == '\b') && (param_2[1] == '\x05')) {
    *(uint *)(uVar4 * 0x24 + iVar3 + 0xb8) = bVar1 & 0x1f;
    return 0;
  }
  return 0xffffffea;
}

