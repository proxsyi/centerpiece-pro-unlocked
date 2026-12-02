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
 * name:     FUN_00008038
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined2 FUN_00008038(int param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  puVar1 = DAT_00008070;
  puVar3 = DAT_0000806c;
  if (param_1 != 0) {
    for (; puVar3 < puVar1; puVar3 = puVar3 + 2) {
      iVar2 = storage_device_pointer_valid(*puVar3);
      if ((iVar2 != 0) && (iVar2 = FUN_00000da2(*(undefined4 *)*puVar3,param_1), iVar2 == 0)) {
        return *(undefined2 *)(puVar3 + 1);
      }
    }
  }
  return 0xffff;
}

/* ============================================================================
 * address:  0x00008074
 * name:     FUN_00008074
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00008074(uint param_1)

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
 * address:  0x000080ec
 * name:     FUN_000080ec
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000080ec(int *param_1,int param_2)

{
  int iVar1;
  uint uVar2;
  int *piVar3;
  uint uVar4;
  
  uVar2 = 0;
  piVar3 = DAT_00008124;
  while( true ) {
    if ((int)((DAT_00008128 - (int)DAT_00008124 & 0x7ffU) >> 3) <= (int)uVar2) {
      return -0x16;
    }
    uVar2 = uVar2 + 1;
    if ((*piVar3 == *param_1) && (piVar3[1] == param_2)) break;
    piVar3 = piVar3 + 2;
  }
  uVar2 = uVar2 & 0xff;
  uVar4 = DAT_000080e8 - DAT_000080e4;
  piVar3 = (int *)(DAT_000080e4 + uVar2 * 8);
  do {
    if ((int)((uVar4 & 0x7ff) >> 3) <= (int)uVar2) {
      return 0;
    }
    if (*piVar3 == *param_1) {
      *(char *)(param_1 + 1) = (char)uVar2;
      iVar1 = (**(code **)piVar3[1])(param_1);
      if (iVar1 != 0) {
        if (iVar1 - 1U < 2) {
          return 0;
        }
        return iVar1;
      }
    }
    uVar2 = uVar2 + 1;
    piVar3 = piVar3 + 2;
  } while( true );
}

/* ============================================================================
 * address:  0x0000812c
 * name:     FUN_0000812c
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0000812c(int *param_1,int param_2)

{
  int iVar1;
  uint uVar2;
  int *piVar3;
  uint uVar4;
  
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
  uVar2 = uVar2 & 0xff;
  uVar4 = DAT_000080e8 - DAT_000080e4;
  piVar3 = (int *)(DAT_000080e4 + uVar2 * 8);
  do {
    if ((int)((uVar4 & 0x7ff) >> 3) <= (int)uVar2) {
      return 0;
    }
    if (*piVar3 == *param_1) {
      *(char *)(param_1 + 1) = (char)uVar2;
      iVar1 = (**(code **)piVar3[1])(param_1);
      if (iVar1 != 0) {
        if (iVar1 - 1U < 2) {
          return 0;
        }
        return iVar1;
      }
    }
    uVar2 = uVar2 + 1;
    piVar3 = piVar3 + 2;
  } while( true );
}

/* ============================================================================
 * address:  0x0000816c
 * name:     FUN_0000816c
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0000816c(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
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
  FUN_00016c38(&local_40);
  return;
}

/* ============================================================================
 * address:  0x000081a4
 * name:     FUN_000081a4
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * FUN_000081a4(int *param_1)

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
 * name:     FUN_0000827c
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool FUN_0000827c(uint param_1)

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
 * name:     FUN_000082c8
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000082c8(uint param_1)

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
 * address:  0x0000833c
 * name:     FUN_0000833c
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 * FUN_0000833c(void)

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
 * name:     FUN_000083b8
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool FUN_000083b8(uint param_1)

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
 * name:     FUN_000083ec
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool FUN_000083ec(void)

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
 * name:     FUN_00008530
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00008530(void)

{
  FUN_0001ded6(DAT_0000853c,0,0xf);
  return;
}

/* ============================================================================
 * address:  0x0000859c
 * name:     FUN_0000859c
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0000859c(void)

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
 * name:     FUN_000085d0
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000085d0(void)

{
  return DAT_000085d4;
}

/* ============================================================================
 * address:  0x000085d8
 * name:     FUN_000085d8
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000085d8(void)

{
  return DAT_000085dc;
}

/* ============================================================================
 * address:  0x00008620
 * name:     FUN_00008620
 * size:     184 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00008620(undefined4 *param_1)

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
        FUN_00016aa4(&local_2c,local_14,0,local_1c,local_18,local_14,1);
        return;
      }
    }
    else {
      if ((*(char *)(iVar2 + 0x15) != '\0') && (*(char *)(iVar2 + 0x16) == '\0')) {
        FUN_00016ebe(param_1);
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
      FUN_00016aa4(&local_24,uStack_c,0,local_14,local_10,uStack_c,1);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00008b40
 * name:     FUN_00008b40
 * size:     350 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00008b40(void)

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
  
  uVar18 = FUN_0000965c();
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
        uVar18 = FUN_00000da2(*(undefined4 *)(iVar7 + 8),DAT_00008ca0);
        uVar6 = (uint)((ulonglong)uVar18 >> 0x20);
        if (((((int)uVar18 != 0) || (uVar6 = piVar16[1], (uVar6 & 0xffff) != uVar14)) ||
            ((uVar6 & 0xffffff) >> 0x10 != uVar15)) || ((uint)(byte)uVar2 != uVar6 >> 0x18)) {
          if ((char)uVar3 == '\0') {
            if ((((char)piVar16[3] != '\0') && (*(byte *)(piVar16 + 0x12) == uVar15)) &&
               (piVar16[0x13] == uVar14)) {
              FUN_000170e4(piVar16);
              *piVar9 = (int)piVar16;
              uVar6 = extraout_r1_03;
            }
          }
          else if ((((*(char *)(iVar7 + 6) == '\0') || (7 < uVar14 - 0xe0)) ||
                   ((uVar15 & 0xff) != 7)) &&
                  (((char)piVar16[0x12] == '\0' && (piVar16[0x13] == 0)))) {
            FUN_000170e4(piVar16);
            uVar6 = piVar16[4];
            iVar7 = piVar16[5];
            if (uVar6 != 0 || iVar7 != 0) {
              if ((int)((iVar7 - iVar17) - (uint)(uVar6 < uVar8)) < 0 !=
                  (SBORROW4(iVar7,iVar17) != SBORROW4(iVar7 - iVar17,(uint)(uVar6 < uVar8)))) {
                FUN_000170b0(piVar16);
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
        FUN_000170f8(*piVar9,uVar6,uVar8,iVar17);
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
          FUN_00017414(auStack_98,puVar5);
          FUN_000080ec(auStack_98,uVar4);
          uVar6 = extraout_r1_01;
        }
        FUN_00017008(iVar13,uVar6,uVar8,iVar17);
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
 * name:     FUN_00008e28
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * FUN_00008e28(int *param_1)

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
 * address:  0x00008f3c
 * name:     FUN_00008f3c
 * size:     268 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00008f3c(undefined4 param_1,uint param_2,code *param_3,undefined4 param_4)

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
  
  iVar2 = FUN_00017e32(param_1,DAT_00009048,&local_2c);
  if ((iVar2 == 0) || (local_2c == 0)) {
    iVar2 = FUN_00017e32(param_1,DAT_00009050,&local_2c);
    if ((iVar2 == 0) || (local_2c == 0)) {
      iVar2 = FUN_00017e32(param_1,DAT_00009058,&local_2c);
      if ((iVar2 != 0) && (local_2c == 0)) {
        if (3 < param_2) {
          param_2 = 4;
        }
        iVar2 = (*param_3)(param_4,DAT_0000905c,param_2);
        if (iVar2 < 1) {
          return iVar2;
        }
        FUN_0001de88(DAT_00009060,DAT_0000905c,param_2);
      }
    }
    else {
      uVar4 = FUN_0001507c(local_2c,&local_28,10);
      if (*local_28 != '/') {
        return -0x16;
      }
      bVar1 = FUN_0001507c(local_28 + 1,&local_28,10);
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
      uVar5 = FUN_00008074(local_24);
      iVar2 = DAT_00009054;
      iVar6 = (uint)bVar1 * 0xc + (uVar4 & 0xff) * 0x330;
      iVar3 = DAT_00009054 + iVar6;
      *(uint *)(iVar3 + 4) = CONCAT22(uStack_20,uStack_22);
      *(uint *)(iVar3 + 8) = CONCAT22(uStack_1c,local_1e);
      *(undefined4 *)(iVar2 + iVar6) = uVar5;
    }
  }
  else {
    bVar1 = FUN_0001507c(local_2c,&local_24,10);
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
 * name:     FUN_00009064
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_00009064(uint param_1)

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
 * name:     FUN_00009084
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 FUN_00009084(uint param_1)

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
 * name:     FUN_00009094
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00009094(undefined4 param_1)

{
  FUN_00017350(param_1,*DAT_0000909c);
  return;
}

/* ============================================================================
 * address:  0x000090a0
 * name:     FUN_000090a0
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000090a0(void)

{
  char cVar1;
  int iVar2;
  int iVar3;
  undefined4 extraout_r2;
  undefined4 in_r3;
  int iVar4;
  undefined8 uVar5;
  
  iVar2 = FUN_00009064(0);
  iVar3 = DAT_000090d4;
  iVar4 = 3;
  while( true ) {
    if (iVar4 < iVar2) {
      return iVar2;
    }
    cVar1 = *(char *)(iVar3 + iVar4);
    if ((cVar1 != -1) && (uVar5 = FUN_00009094(cVar1), (int)uVar5 != 0)) break;
    iVar4 = iVar4 + -1;
  }
  iVar3 = FUN_00009064(cVar1,(int)((ulonglong)uVar5 >> 0x20),extraout_r2,in_r3);
  return iVar3;
}

/* ============================================================================
 * address:  0x000090d8
 * name:     FUN_000090d8
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000090d8(uint param_1)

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
 * name:     FUN_000090f0
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000090f0(uint param_1,uint param_2,undefined4 param_3)

{
  int iVar1;
  uint uVar2;
  uint local_14;
  undefined4 uStack_10;
  
  if ((((param_2 < 0x44) && (param_1 < 4)) &&
      (local_14 = param_2, uStack_10 = param_3, iVar1 = FUN_00007520(&local_14), -1 < iVar1)) &&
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
 * name:     FUN_00009134
 * size:     128 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00009134(uint param_1,uint param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5)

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
    iVar1 = FUN_00007520(&local_1c);
    if (iVar1 < 0) {
      return iVar1;
    }
    if (((int)param_2 < iVar1) && (uVar3 = *(uint *)(local_1c + param_2 * 4), uVar3 < 0x44)) {
      puVar2 = (undefined4 *)(param_1 * 0x330 + uVar3 * 0xc + DAT_000091b4);
      iVar1 = FUN_0001dce6(puVar2,&local_8,0xc,DAT_000091b4,uVar4);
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
 * name:     FUN_000091fc
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000091fc(void)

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
 * name:     FUN_00009308
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00009308(void)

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
        local_48 = FUN_00008038(*puVar5);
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
        FUN_00014fec(auStack_3c,DAT_00009458,iVar4,uVar10);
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
            FUN_00014fec(auStack_3c,DAT_00009470,uVar10);
            uVar9 = FUN_00000db6(iVar6);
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
 * address:  0x00009564
 * name:     FUN_00009564
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00009564(undefined4 param_1,int param_2,int param_3,undefined4 param_4,undefined8 param_5)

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
    iVar4 = FUN_00009064(0);
    if (iVar5 < iVar4) {
      return -0x86;
    }
    cVar1 = *(char *)(iVar3 + iVar5);
    if (((cVar1 != -1) &&
        (iVar4 = FUN_00017350(cVar1,*(undefined4 *)(iVar2 + param_2 * 4)), iVar4 != 0)) &&
       (iVar4 = FUN_000173b4(param_1,cVar1,param_2,param_3,param_5), iVar4 < 1)) break;
    iVar5 = iVar5 + -1;
  }
  return iVar4;
}

/* ============================================================================
 * address:  0x00009610
 * name:     FUN_00009610
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * FUN_00009610(int *param_1)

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
 * name:     FUN_00009624
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00009624(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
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
  FUN_00016c38(&local_40);
  return;
}

/* ============================================================================
 * address:  0x0000965c
 * name:     FUN_0000965c
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int * FUN_0000965c(int *param_1)

{
  if (*param_1 == DAT_0000966c) {
    param_1 = param_1 + 2;
  }
  else {
    param_1 = (int *)0x0;
  }
  return param_1;
}

/* ============================================================================
 * address:  0x00009688
 * name:     FUN_00009688
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 FUN_00009688(void)

{
  return *DAT_00009690;
}

/* ============================================================================
 * address:  0x00009694
 * name:     FUN_00009694
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool FUN_00009694(void)

{
  undefined1 uVar1;
  uint uVar2;
  
  uVar1 = 1;
  if (*DAT_000096b8 < 0xc) {
    uVar2 = 1 << (uint)*DAT_000096b8;
    if ((uVar2 & 0x668) == 0) {
      return (uVar2 & 0x810) == 0;
    }
    uVar1 = 2;
  }
  return (bool)uVar1;
}

