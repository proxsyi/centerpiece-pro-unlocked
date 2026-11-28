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
 * This file groups every Ghidra-recognized function (11 found) whose entry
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
 * name:     FUN_00004324
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00004324(int param_1)

{
  undefined4 uVar1;
  
  uVar1 = DAT_0000433c;
  if (3 < *(byte *)(param_1 + 2)) {
    uVar1 = DAT_00004340;
  }
  FUN_00013dc4(uVar1,param_1,0,0);
  return;
}

/* ============================================================================
 * address:  0x00004344
 * name:     FUN_00004344
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_00004344(void)

{
  int iVar1;
  undefined4 in_r3;
  uint uVar2;
  uint uVar3;
  bool bVar4;
  undefined8 uVar5;
  
  uVar5 = thunk_FUN_00014c58();
  uVar2 = *DAT_0000436c;
  uVar3 = DAT_0000436c[1];
  uVar5 = FUN_00000a6c((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),10,0,in_r3);
  iVar1 = (int)((ulonglong)uVar5 >> 0x20);
  bVar4 = (uint)uVar5 < uVar2;
  if ((int)((iVar1 - uVar3) - (uint)bVar4) < 0 ==
      (SBORROW4(iVar1,uVar3) != SBORROW4(iVar1 - uVar3,(uint)bVar4))) {
    uVar2 = 0;
  }
  else {
    uVar2 = FUN_0000eb88();
  }
  return uVar2 & 1;
}

/* ============================================================================
 * address:  0x00015c12
 * name:     FUN_00015c12
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00015c12(ushort *param_1,int param_2)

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
 * name:     FUN_00015c32
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00015c32(void)

{
  undefined4 uVar1;
  undefined1 auStack_90 [136];
  
  uVar1 = FUN_00003f0c(auStack_90);
  FUN_00003e74(auStack_90);
  return uVar1;
}

/* ============================================================================
 * address:  0x00015c4a
 * name:     FUN_00015c4a
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00015c4a(void)

{
  FUN_0000413c();
  FUN_0000fd24();
  return;
}

/* ============================================================================
 * address:  0x00015c90
 * name:     FUN_00015c90
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00015c90(int param_1,undefined1 param_2,undefined1 param_3,undefined1 param_4,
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
  FUN_00004324(&local_50);
  return;
}

/* ============================================================================
 * address:  0x00015cf2
 * name:     FUN_00015cf2
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00015cf2(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  FUN_00015c90(2,param_1,param_2,param_3,param_4,0,0,param_4);
  return;
}

/* ============================================================================
 * address:  0x0001de88
 * name:     FUN_0001de88
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001de88(int param_1,undefined1 *param_2,int param_3)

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
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x0001ded6
 * name:     FUN_0001ded6
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001ded6(undefined1 *param_1,undefined1 param_2,int param_3)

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
 * name:     FUN_0001dee6
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0001dee6(char *param_1,int param_2)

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
 * name:     FUN_0001defe
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_0001defe(ushort *param_1)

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
  return uVar3;
}

