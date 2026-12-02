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
 * (bucket 0x00006000-0x00007fff). */

/* ============================================================================
 * address:  0x00006098
 * name:     FUN_00006098
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00006098(void)

{
  _DAT_40000220 = 0x2000;
  _DAT_4000104c = _DAT_4000104c & DAT_000060dc | 0x104;
  _DAT_400010fc = _DAT_400010fc & DAT_000060dc | 0x104;
  _DAT_40001090 = _DAT_40001090 & DAT_000060dc | 0x104;
  _DAT_40001068 = _DAT_40001068 & DAT_000060dc | 0x104;
  return;
}

/* ============================================================================
 * address:  0x000063cc
 * name:     FUN_000063cc
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000063cc(int param_1)

{
  int iVar1;
  int iVar2;
  
  iVar1 = DAT_00006400;
  iVar2 = *DAT_000063fc;
  if (param_1 != 0) {
    *(undefined4 *)(DAT_00006400 + (*DAT_000063f8 + 0x60) * 8) = *DAT_00006404;
    *(undefined4 *)(iVar1 + (iVar2 + 0x60) * 8) = *DAT_00006408;
    return;
  }
  *(undefined4 *)(DAT_00006400 + (*DAT_000063f8 + 0x60) * 8) = 0;
  *(undefined4 *)(iVar1 + (iVar2 + 0x60) * 8) = 0;
  return;
}

/* ============================================================================
 * address:  0x0000640c
 * name:     FUN_0000640c
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0000640c(void)

{
  byte *pbVar1;
  int iVar2;
  
  iVar2 = DAT_0000c588;
  pbVar1 = (byte *)(DAT_0000c588 + 2);
  *(undefined4 *)(DAT_0000c588 + 8) = DAT_00006414;
  *(byte *)(iVar2 + 2) = *pbVar1 | 1;
  return;
}

/* ============================================================================
 * address:  0x000064e4
 * name:     FUN_000064e4
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000064e4(undefined4 param_1)

{
  FUN_00016004(DAT_000064f8,0xd,param_1);
  *DAT_000064fc = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x0000650c
 * name:     FUN_0000650c
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0000650c(uint param_1)

{
  undefined4 uVar1;
  code *pcVar2;
  
  if (param_1 < 3) {
    param_1 = 3;
  }
  if (99 < param_1) {
    param_1 = 100;
  }
  *DAT_00006530 = (char)param_1;
  pcVar2 = *(code **)(*(int *)(DAT_00006534 + 8) + 0x10);
  if (pcVar2 != (code *)0x0) {
    uVar1 = (*pcVar2)(DAT_00006534,0);
    return uVar1;
  }
  return 0xffffffa8;
}

/* ============================================================================
 * address:  0x00006560
 * name:     FUN_00006560
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00006560(undefined4 param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 extraout_r2;
  bool bVar3;
  undefined8 uVar4;
  
  uVar4 = thunk_FUN_00014c58();
  iVar2 = (int)((ulonglong)uVar4 >> 0x20);
  bVar3 = (uint)uVar4 <= DAT_0000658c;
  if ((uint)bVar3 <= (uint)-iVar2) {
    FUN_000055b4(param_1,iVar2,extraout_r2,-(uint)!bVar3 - iVar2);
    uVar1 = FUN_0000650c(param_1);
    return uVar1;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x000065c0
 * name:     FUN_000065c0
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000065c0(undefined4 param_1)

{
  FUN_00016004(DAT_000065d4,0x17,param_1);
  *DAT_000065d8 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x000065e8
 * name:     FUN_000065e8
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000065e8(void)

{
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  
  FUN_00016024(DAT_000065fc);
  FUN_00016024(DAT_00006600,extraout_r1,extraout_r2,in_r3);
  return;
}

/* ============================================================================
 * address:  0x00006604
 * name:     FUN_00006604
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char FUN_00006604(void)

{
  int iVar1;
  uint uVar2;
  char cVar3;
  char cVar4;
  
  FUN_00007068(7);
  iVar1 = DAT_00006668;
  cVar3 = '\x05';
  do {
    cVar4 = cVar3 + '\x05';
    FUN_0000650c(cVar4);
    FUN_000148b0(200,0);
    if (-1 < *(int *)(iVar1 + 0xd0) << 0x1c) {
      *DAT_0000666c = cVar3;
      FUN_0000650c(cVar3);
      cVar4 = cVar3;
      break;
    }
    cVar3 = cVar4;
  } while (cVar4 != 'd');
  FUN_00007084(cVar4);
  uVar2 = FUN_000070a8();
  if (uVar2 < 2) {
    cVar3 = '\0';
  }
  else if (uVar2 == 2) {
    cVar3 = 'U';
  }
  else {
    cVar3 = 'd';
  }
  *DAT_0000666c = cVar3;
  FUN_00007068(1);
  return cVar4;
}

/* ============================================================================
 * address:  0x00006670
 * name:     FUN_00006670
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00006670(void)

{
  undefined4 uVar1;
  uint uVar2;
  int iVar3;
  undefined4 extraout_r1;
  
  FUN_000065c0(0);
  FUN_000064e4(0);
  FUN_000065e8();
  FUN_0000650c(3);
  FUN_000065c0(1);
  FUN_000064e4(1);
  uVar1 = FUN_00006604();
  *DAT_000066e4 = (char)uVar1;
  uVar2 = FUN_000070a8();
  if (uVar2 < 2) {
    FUN_000065c0(0);
    FUN_000064e4(0);
  }
  iVar3 = storage_device_pointer_valid(DAT_000066e8);
  if (iVar3 == 0) {
    uVar1 = 0xffffffed;
  }
  else {
    FUN_0001d93a(DAT_000066f0,DAT_000066ec,0);
    z_impl_k_timer_start(DAT_000066f0,extraout_r1,DAT_000066f4,0,0,0);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000066f8
 * name:     FUN_000066f8
 * size:     488 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000066f8(byte *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int *piVar5;
  int iVar6;
  byte bVar7;
  uint uVar8;
  byte *pbVar9;
  uint uVar10;
  int iVar11;
  
  uVar4 = DAT_0000692c;
  uVar3 = DAT_00006928;
  uVar2 = DAT_000068e4;
  pbVar9 = DAT_000068e0;
  if ((param_2 != 1) || (bVar1 = *param_1, 3 < bVar1)) {
    return;
  }
  uVar10 = 0;
  *DAT_000068e0 = bVar1;
  pbVar9[1] = 0x44;
  do {
    piVar5 = (int *)FUN_000090f0(bVar1,uVar10 & 0xff);
    if ((piVar5 == (int *)0x0) || (iVar11 = *piVar5, iVar11 == 0)) {
LAB_000068d6:
      pbVar9[2] = 0;
LAB_0000677e:
      bVar7 = 0;
    }
    else {
      iVar6 = FUN_00000da2(iVar11,uVar2);
      if (iVar6 == 0) {
        uVar8 = piVar5[1];
        bVar7 = (byte)(uVar8 >> 8);
        if (uVar8 >> 0x10 != 7) {
          if (uVar8 >> 0x10 != 0xc) {
            pbVar9[2] = 0;
            goto LAB_0000677e;
          }
          bVar7 = bVar7 | 3;
        }
        pbVar9[2] = bVar7;
        bVar7 = (byte)uVar8;
      }
      else {
        iVar6 = FUN_00000da2(iVar11,uVar3);
        if (iVar6 == 0) {
          bVar7 = 0x29;
          pbVar9[2] = 0;
        }
        else {
          iVar6 = FUN_00000da2(iVar11,uVar4);
          if (iVar6 == 0) {
            bVar7 = 1;
          }
          else {
            iVar6 = FUN_00000da2(iVar11,DAT_000068e8);
            if (iVar6 != 0) {
              iVar6 = FUN_00000da2(iVar11,DAT_000068ec);
              if (iVar6 == 0) {
                pbVar9[2] = 0xff;
                bVar7 = 1;
              }
              else {
                iVar6 = FUN_00000da2(iVar11,DAT_000068f0);
                if (iVar6 == 0) {
                  pbVar9[2] = 0xff;
                  bVar7 = 2;
                }
                else {
                  iVar6 = FUN_00000da2(iVar11,DAT_000068f4);
                  if (iVar6 == 0) {
                    pbVar9[2] = 0xff;
                    bVar7 = 3;
                  }
                  else {
                    iVar6 = FUN_00000da2(iVar11,DAT_000068f8);
                    if (iVar6 == 0) {
                      pbVar9[2] = 0xff;
                      bVar7 = 5;
                    }
                    else {
                      iVar6 = FUN_00000da2(iVar11,DAT_000068fc);
                      if (iVar6 == 0) {
                        pbVar9[2] = 0xff;
                        bVar7 = 6;
                      }
                      else {
                        iVar6 = FUN_00000da2(iVar11,DAT_00006900);
                        if (iVar6 == 0) {
                          pbVar9[2] = 0xff;
                          bVar7 = 7;
                        }
                        else {
                          iVar6 = FUN_00000da2(iVar11,DAT_00006904);
                          if (iVar6 == 0) {
                            pbVar9[2] = 0xff;
                            bVar7 = 9;
                          }
                          else {
                            iVar6 = FUN_00000da2(iVar11,DAT_00006908);
                            if (iVar6 == 0) {
                              pbVar9[2] = 0xff;
                              bVar7 = 10;
                            }
                            else {
                              iVar6 = FUN_00000da2(iVar11,DAT_0000690c);
                              if (iVar6 == 0) {
                                pbVar9[2] = 0xff;
                                bVar7 = 0xb;
                              }
                              else {
                                iVar6 = FUN_00000da2(iVar11,DAT_00006910);
                                if (iVar6 == 0) {
                                  pbVar9[2] = 0xff;
                                  bVar7 = 0xc;
                                }
                                else {
                                  iVar6 = FUN_00000da2(iVar11,DAT_00006914);
                                  if (iVar6 == 0) {
                                    pbVar9[2] = 0xff;
                                    bVar7 = 0xd;
                                  }
                                  else {
                                    iVar6 = FUN_00000da2(iVar11,DAT_00006918);
                                    if (iVar6 == 0) {
                                      pbVar9[2] = 0xff;
                                      bVar7 = 0xe;
                                    }
                                    else {
                                      iVar6 = FUN_00000da2(iVar11,DAT_0000691c);
                                      if (iVar6 == 0) {
                                        pbVar9[2] = 0xff;
                                        bVar7 = 0xf;
                                      }
                                      else {
                                        iVar6 = FUN_00000da2(iVar11,DAT_00006920);
                                        if (iVar6 == 0) {
                                          pbVar9[2] = 0xff;
                                          bVar7 = (byte)piVar5[1] & 0xf | 0x10;
                                        }
                                        else {
                                          iVar11 = FUN_00000da2(iVar11,DAT_00006924);
                                          if (iVar11 != 0) goto LAB_000068d6;
                                          pbVar9[2] = 0xff;
                                          bVar7 = (byte)piVar5[1] & 0xf | 0x20;
                                        }
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
              goto LAB_00006756;
            }
            bVar7 = 2;
          }
          pbVar9[2] = bVar7;
          bVar7 = *(byte *)(piVar5 + 1);
        }
      }
    }
LAB_00006756:
    uVar10 = uVar10 + 1;
    pbVar9[3] = bVar7;
    pbVar9 = pbVar9 + 2;
    if (uVar10 == 0x44) {
      FUN_00006c3c(0x1a,DAT_000068e0,0x8a,param_4);
      return;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x00006930
 * name:     FUN_00006930
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006930(byte *param_1,int param_2)

{
  byte bVar1;
  undefined2 *puVar2;
  int iVar3;
  
  puVar2 = DAT_00006960;
  if ((param_2 != 0) && (bVar1 = *param_1, param_2 == (short)(ushort)bVar1 * 3 + 1)) {
    for (iVar3 = 0; iVar3 < (int)(uint)bVar1; iVar3 = iVar3 + 1) {
      if (iVar3 == 0) {
        *puVar2 = CONCAT11(param_1[2],param_1[3]);
      }
      param_1 = param_1 + 3;
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0000698c
 * name:     FUN_0000698c
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0000698c(undefined4 param_1)

{
  FUN_000161d4(DAT_000069a0,param_1);
  *DAT_000069a4 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x000069b4
 * name:     FUN_000069b4
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000069b4(int param_1)

{
  undefined8 uVar1;
  
  FUN_000161d4(DAT_000069dc,param_1);
  *DAT_000069e0 = (char)param_1;
  if (param_1 != 0) {
    uVar1 = thunk_FUN_00014c58();
    uVar1 = FUN_00000a6c((int)uVar1,(int)((ulonglong)uVar1 >> 0x20),10,0);
    *DAT_000069e4 = uVar1;
  }
  return;
}

/* ============================================================================
 * address:  0x000069f4
 * name:     FUN_000069f4
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 FUN_000069f4(void)

{
  return *DAT_000069fc;
}

/* ============================================================================
 * address:  0x00006a00
 * name:     FUN_00006a00
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006a00(undefined4 param_1)

{
  FUN_000161d4(DAT_00006a14,param_1);
  *DAT_00006a18 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x00006a1c
 * name:     FUN_00006a1c
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006a1c(void)

{
  int iVar1;
  int iVar2;
  code *pcVar3;
  
  FUN_000161fc(DAT_00006aa8,0x20000);
  FUN_000069b4(0);
  FUN_000161fc(DAT_00006aac,0x20000);
  FUN_000161d4(DAT_00006aac,1);
  FUN_000161fc(DAT_00006ab0,0x20000);
  FUN_0000698c(0);
  FUN_000161fc(DAT_00006ab4,0x20000);
  FUN_00006a00(0);
  FUN_000161fc(DAT_00006ab8,0x10000);
  iVar2 = *(int *)(DAT_00006abc + 8);
  pcVar3 = *(code **)(iVar2 + 0x18);
  if (pcVar3 != (code *)0x0) {
    (*pcVar3)(DAT_00006abc,8,0x1400000,0x4000000);
  }
  iVar1 = DAT_00006ac0;
  *(undefined4 *)(DAT_00006ac0 + 4) = DAT_00006ac4;
  *(undefined4 *)(iVar1 + 8) = 0x100;
  pcVar3 = *(code **)(iVar2 + 0x1c);
  if (pcVar3 != (code *)0x0) {
    (*pcVar3)(DAT_00006abc,iVar1,1);
  }
  FUN_0001d508(DAT_00006acc,DAT_00006ac8);
  k_work_init_delayable(DAT_00006ad4,DAT_00006ad0);
  return;
}

/* ============================================================================
 * address:  0x00006ae4
 * name:     FUN_00006ae4
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00006ae4(uint param_1)

{
  undefined4 uVar1;
  
  if (param_1 < 7) {
    *DAT_00006afc = param_1;
    FUN_000162d4();
    uVar1 = 0;
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00006b48
 * name:     FUN_00006b48
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006b48(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined1 *puVar3;
  code *pcVar4;
  int iVar5;
  undefined1 auStack_58 [68];
  
  pcVar4 = *(code **)(*(int *)(param_1 + 8) + 0x44);
  if (pcVar4 != (code *)0x0) {
    (*pcVar4)();
  }
  pcVar4 = *(code **)(*(int *)(param_1 + 8) + 0x40);
  if (((pcVar4 == (code *)0x0) || (iVar2 = (*pcVar4)(param_1), iVar2 != 0)) &&
     ((pcVar4 = *(code **)(*(int *)(param_1 + 8) + 0x34), uVar1 = DAT_00006bb4,
      pcVar4 == (code *)0x0 || (iVar2 = (*pcVar4)(param_1), uVar1 = DAT_00006bb4, iVar2 != 0)))) {
    while ((pcVar4 = *(code **)(*(int *)(param_1 + 8) + 0x18), pcVar4 != (code *)0x0 &&
           (iVar2 = (*pcVar4)(param_1,auStack_58,0x40), 0 < iVar2))) {
      iVar5 = 0;
      do {
        puVar3 = auStack_58 + iVar5;
        iVar5 = iVar5 + 1;
        z_impl_k_msgq_put(uVar1,puVar3,0,0);
      } while (iVar5 != iVar2);
    }
    cancel_async_locked(DAT_00006bb8);
    FUN_000141e8(DAT_00006bb8);
  }
  return;
}

/* ============================================================================
 * address:  0x00006bbc
 * name:     FUN_00006bbc
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00006bbc(void)

{
  int iVar1;
  code *pcVar2;
  
  FUN_00016480(DAT_00006c04,DAT_00006c00,0x100);
  FUN_0001d508(DAT_00006c0c,DAT_00006c08);
  iVar1 = DAT_00006c10;
  FUN_00016294(DAT_00006c10);
  FUN_0001628a(iVar1);
  if ((*(int *)(iVar1 + 8) != 0) &&
     (pcVar2 = *(code **)(*(int *)(iVar1 + 8) + 0x48), pcVar2 != (code *)0x0)) {
    (*pcVar2)(iVar1,DAT_00006c14,0);
  }
  pcVar2 = *(code **)(*(int *)(iVar1 + 8) + 0x28);
  if (pcVar2 != (code *)0x0) {
    (*pcVar2)(DAT_00006c10);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00006c18
 * name:     FUN_00006c18
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00006c18(undefined1 *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  code *pcVar1;
  undefined1 *puVar2;
  int iVar4;
  undefined1 *puVar3;
  
  iVar4 = *(int *)(DAT_00006c38 + 8);
  puVar3 = param_1;
  do {
    puVar2 = puVar3 + 1;
    pcVar1 = *(code **)(iVar4 + 4);
    (*pcVar1)(DAT_00006c38,*puVar3,param_3,pcVar1,param_4);
    puVar3 = puVar2;
    param_3 = extraout_r2;
  } while (puVar2 != param_1 + param_2);
  return param_2;
}

/* ============================================================================
 * address:  0x00006c3c
 * name:     FUN_00006c3c
 * size:     130 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006c3c(undefined4 param_1,undefined1 *param_2,uint param_3)

{
  uint uVar1;
  undefined1 *puVar2;
  undefined1 *puVar3;
  undefined4 local_14;
  
  if ((*DAT_00006cc0 != '\0') && (param_3 < 0xfd)) {
    local_14 = 0;
    FUN_000163c8(DAT_00006cc4,&local_14,param_3,0,param_1);
    FUN_000163d4(DAT_00006cc4,&local_14,param_1);
    uVar1 = FUN_00016196(0xffff,param_1);
    if ((param_3 != 0) && (param_2 != (undefined1 *)0x0)) {
      FUN_000163e6(DAT_00006cc4,&local_14,param_2,param_3);
      puVar2 = param_2;
      do {
        puVar3 = puVar2 + 1;
        uVar1 = FUN_00016196(uVar1,*puVar2);
        puVar2 = puVar3;
      } while (param_2 + param_3 != puVar3);
    }
    FUN_000163d4(DAT_00006cc4,&local_14,uVar1 & 0xff);
    FUN_000163d4(DAT_00006cc4,&local_14,(uVar1 & 0xffff) >> 8);
    FUN_00016406(DAT_00006cc4,&local_14);
    FUN_00006c18(DAT_00006cc4,local_14);
  }
  return;
}

/* ============================================================================
 * address:  0x00006cc8
 * name:     FUN_00006cc8
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006cc8(undefined1 param_1)

{
  *DAT_00006cd0 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00006cd4
 * name:     FUN_00006cd4
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006cd4(void)

{
  undefined8 uVar1;
  
  uVar1 = FUN_0001629e();
  *DAT_00006ce4 = uVar1;
  return;
}

/* ============================================================================
 * address:  0x00006ce8
 * name:     FUN_00006ce8
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006ce8(void)

{
  int *piVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  
  if (*DAT_00006d30 != '\0') {
    lVar3 = FUN_0001629e();
    lVar4 = FUN_000069f4();
    if ((int)(uint)((uint)(lVar3 - lVar4) < 60000) <= (int)((ulonglong)(lVar3 - lVar4) >> 0x20)) {
      iVar2 = FUN_0001629e();
      piVar1 = DAT_00006d34;
      if (5000 < iVar2 - *DAT_00006d34) {
        FUN_000064e4(1);
        uVar5 = FUN_0001629e();
        *(undefined8 *)piVar1 = uVar5;
      }
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00006d38
 * name:     FUN_00006d38
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00006d38(undefined1 param_1)

{
  undefined8 uVar1;
  
  uVar1 = FUN_0001629e();
  *DAT_00006d4c = uVar1;
  *DAT_00006d50 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00006d88
 * name:     FUN_00006d88
 * size:     442 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00006d88(void)

{
  int *piVar1;
  int *piVar2;
  undefined1 uVar3;
  int iVar4;
  undefined2 *puVar5;
  undefined4 extraout_r1;
  int iVar6;
  undefined4 in_r3;
  int iVar7;
  undefined2 *puVar8;
  
  SystemCoreClockUpdate();
  FUN_000141e8(DAT_00006f44);
  z_impl_k_sem_take(DAT_00006f48,extraout_r1,0xffffffff,0xffffffff,in_r3);
  FUN_0000413c();
  SystemCoreClockUpdate();
  FUN_000056ec();
  FUN_00013dbc();
  FUN_00013dbc();
  FUN_00013dbc();
  FUN_0000640c();
  iVar4 = FUN_0000505c();
  if (iVar4 == 0) {
    FUN_00005254();
  }
  FUN_00006bbc();
  FUN_000065e8();
  FUN_00006a1c();
  FUN_000038ac();
  iVar4 = FUN_00005744();
  if (iVar4 != 0) {
    FUN_00003458();
    FUN_0000347c();
    FUN_00005ef4(DAT_00006f68);
    return 0;
  }
  FUN_00016242();
  iVar4 = settings_registry_id2_read_verify();
  if (iVar4 == 0) {
    FUN_000017b8(DAT_00006f4c,0);
  }
  else {
    FUN_0001de88(DAT_00006f4c,iVar4,0x558);
    FUN_00003c34(1);
  }
  piVar1 = DAT_00006f50;
  iVar4 = DAT_00006f4c;
  *DAT_00006f50 = DAT_00006f4c;
  FUN_00003458();
  FUN_00001d04(1);
  FUN_000148b0(0x32,0);
  FUN_00001d70(0,1);
  FUN_00001d70(1);
  FUN_00001d70(2,1);
  FUN_00001d70(3,1);
  FUN_000148b0(200,0);
  iVar7 = 0;
  puVar5 = DAT_00006f58;
  puVar8 = DAT_00006f54;
  do {
    iVar6 = iVar7 * 0x14 + iVar4;
    iVar7 = iVar7 + 1;
    *puVar8 = *(undefined2 *)(iVar6 + 4);
    *puVar5 = *(undefined2 *)(iVar6 + 6);
    puVar5 = puVar5 + 1;
    puVar8 = puVar8 + 1;
  } while (iVar7 != 0x44);
  FUN_000014f0(DAT_00006f54,DAT_00006f58,*piVar1,0);
  FUN_000036d4();
  iVar4 = FUN_00003c40();
  if (iVar4 != 0) {
    FUN_000040fc();
    FUN_0000eaa8();
    kscan_adc_init();
    do {
      FUN_000148b0(10,0);
      iVar4 = FUN_0000eb88();
    } while (iVar4 == 0);
    FUN_00015c32();
  }
  FUN_0000377c();
  FUN_00004114();
  uVar3 = FUN_00005360();
  FUN_000051d4(uVar3);
  FUN_0000eac0();
  iVar4 = FUN_00003c40();
  if ((iVar4 != 0) && (iVar4 = FUN_0000eb88(), iVar4 == 0)) {
    kscan_adc_init();
  }
  iVar4 = FUN_00003c40();
  piVar1 = DAT_00006f64;
  piVar2 = DAT_00006f60;
  if (iVar4 == 0) {
    FUN_00005ef4(DAT_00006f5c);
    piVar1 = DAT_00006f64;
    piVar2 = DAT_00006f60;
  }
  do {
    iVar4 = FUN_0000eb88();
    if (((iVar4 != 0) && (*piVar2 == 0)) && (iVar4 = FUN_00004344(), iVar4 != 0)) {
      FUN_0000e9dc();
    }
    *piVar2 = (*piVar2 + 1) % 10;
    if (*piVar1 == 0) {
      FUN_000070b4();
    }
    *piVar1 = (*piVar1 + 1) % 0x1e;
    FUN_00003900();
    FUN_00006ce8();
    FUN_000148b0(100,0);
  } while( true );
}

/* ============================================================================
 * address:  0x00007068
 * name:     FUN_00007068
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00007068(uint param_1)

{
  int iVar1;
  
  iVar1 = DAT_0000707c;
  *(undefined4 *)(DAT_0000707c + 200) = 7;
  *(uint *)(iVar1 + 0xc4) = param_1 & 7;
  *DAT_00007080 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00007084
 * name:     FUN_00007084
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00007084(uint param_1)

{
  undefined1 uVar1;
  
  if (param_1 < 0x14) {
    uVar1 = 0;
  }
  else if (param_1 < 0x32) {
    uVar1 = 1;
  }
  else if (param_1 < 0x4b) {
    uVar1 = 2;
  }
  else {
    uVar1 = 3;
  }
  *DAT_000070a4 = uVar1;
  return;
}

/* ============================================================================
 * address:  0x000070a8
 * name:     FUN_000070a8
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 FUN_000070a8(void)

{
  return *DAT_000070b0;
}

/* ============================================================================
 * address:  0x000070b4
 * name:     FUN_000070b4
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000070b4(void)

{
  if ((*DAT_000070d4 == '\x03') && (-1 < *(int *)(DAT_000070d0 + 0xd0) << 0x1c)) {
    *DAT_000070d4 = '\x04';
  }
  return;
}

/* ============================================================================
 * address:  0x000073b4
 * name:     FUN_000073b4
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000073b4(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 8) == 0) {
    uVar1 = 0xffffffea;
  }
  else {
    *(undefined4 *)(param_1 + 4) = DAT_000073cc;
    FUN_0000b474();
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000073d0
 * name:     storage_backend_register_vtable
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 storage_backend_register_vtable(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 8) == 0) {
    uVar1 = 0xffffffea;
  }
  else {
    *(undefined4 *)(param_1 + 4) = DAT_000073e8;
    storage_backend_register_global();
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000073ec
 * name:     FUN_000073ec
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000073ec(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  
  puVar3 = DAT_0000b98c;
  uVar2 = DAT_000073fc;
  uVar1 = DAT_000073f8;
  *DAT_0000b98c = DAT_00007400;
  puVar3[1] = uVar2;
  puVar3[2] = uVar1;
  *(undefined1 *)(puVar3 + 3) = 1;
  return;
}

/* ============================================================================
 * address:  0x00007404
 * name:     FUN_00007404
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00007404(void)

{
  int iVar1;
  char *pcVar2;
  int iVar3;
  char *pcVar4;
  char *pcVar5;
  char acStack_148 [32];
  char local_128 [272];
  
  iVar3 = DAT_0000742c;
  iVar1 = FUN_000073b4(DAT_0000742c);
  if ((iVar1 != 0) || (iVar1 = storage_backend_register_vtable(iVar3), iVar1 != 0)) {
    return iVar1;
  }
  FUN_000073ec(iVar3);
  pcVar2 = *(char **)(iVar3 + 8);
  pcVar4 = pcVar2 + -1;
  pcVar5 = acStack_148;
  do {
    pcVar4 = pcVar4 + 1;
    if (*pcVar4 == '\0') {
      return 0;
    }
    if ((pcVar2 != pcVar4) && (*pcVar4 == '/')) {
      *pcVar5 = '\0';
      iVar3 = FUN_000182d4(acStack_148,local_128);
      if (iVar3 == -2) {
        FUN_00004254();
        iVar3 = FUN_000181bc(acStack_148);
        FUN_00015c4a();
        if (iVar3 != 0) {
          return iVar3;
        }
      }
      else {
        if (iVar3 != 0) {
          return iVar3;
        }
        if (local_128[0] != '\x01') {
          return -0x11;
        }
      }
    }
    *pcVar5 = *pcVar4;
    pcVar5 = pcVar5 + 1;
  } while( true );
}

/* ============================================================================
 * address:  0x00007430
 * name:     FUN_00007430
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00007430(void)

{
  bool bVar1;
  undefined4 uVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  undefined8 uVar7;
  int local_3c;
  int local_38;
  int local_34;
  undefined4 local_30;
  int local_2c;
  undefined4 local_28;
  undefined4 uStack_24;
  undefined8 local_20;
  
  iVar4 = DAT_000074b8;
  piVar3 = DAT_000074b4;
  uVar2 = DAT_000074b0;
  while (iVar5 = z_impl_k_msgq_get(uVar2,&local_3c,0,0), iVar5 == 0) {
    iVar6 = local_3c * 9 + local_38;
    iVar5 = *(int *)(**(int **)(*piVar3 + 4) + iVar6 * 4) + -1;
    if (-1 < iVar5) {
      bVar1 = local_34 == 0;
      local_30 = CONCAT31(local_30._1_3_,0xff);
      local_28 = CONCAT31(local_28._1_3_,bVar1);
      local_2c = iVar5;
      uVar7 = thunk_FUN_00014c58();
      uVar7 = FUN_00000a6c((int)uVar7,(int)((ulonglong)uVar7 >> 0x20),10,0);
      local_20 = uVar7;
      FUN_0000816c(local_30,local_2c,local_28,uStack_24,uVar7);
      FUN_000162ae(*(char *)(iVar4 + iVar6) + '\x01',bVar1);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00007520
 * name:     FUN_00007520
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00007520(undefined4 *param_1)

{
  *param_1 = DAT_00007528;
  return 0x44;
}

/* ============================================================================
 * address:  0x0000752c
 * name:     FUN_0000752c
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0000752c(void)

{
  undefined4 uVar1;
  
  if (*DAT_00007540 == DAT_00007544) {
    uVar1 = 0;
  }
  else {
    uVar1 = 0xffffffed;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00007548
 * name:     FUN_00007548
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00007548(void)

{
  byte bVar1;
  undefined4 uVar2;
  uint extraout_r1;
  
  if (*DAT_00007568 < '\0') {
    uVar2 = 0;
  }
  else {
    bVar1 = FUN_0000752c();
    uVar2 = 0;
    if (bVar1 != extraout_r1) {
      uVar2 = 1;
    }
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000772c
 * name:     FUN_0000772c
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0000772c(undefined4 param_1,undefined4 param_2,int *param_3)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int local_3c;
  int local_38;
  int local_34;
  int local_30;
  
  uVar1 = DAT_00007798;
  uVar3 = 0;
  iVar5 = *param_3;
  while( true ) {
    if (*(uint *)(iVar5 + 0x10) <= uVar3) {
      return 1;
    }
    iVar6 = *(int *)(iVar5 + 0xc);
    iVar4 = iVar6 + uVar3 * 8;
    iVar2 = FUN_00019da6(param_1,param_2);
    if (iVar2 == 0) break;
    FUN_0001ded6(&local_3c,0,0x1c);
    local_3c = (int)*(short *)(iVar6 + uVar3 * 8);
    local_38 = (int)*(short *)(iVar4 + 2);
    local_34 = (int)*(short *)(iVar4 + 4);
    local_30 = (int)*(short *)(iVar4 + 6);
    iVar2 = FUN_00019dfa(param_1,uVar1,&local_3c);
    if (iVar2 == 0) {
      return 0;
    }
    uVar3 = uVar3 + 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000779c
 * name:     FUN_0000779c
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0000779c(undefined4 param_1,undefined4 param_2,undefined4 *param_3,int param_4)

{
  undefined1 uVar1;
  undefined4 uVar2;
  int *piVar3;
  int iVar4;
  uint uVar5;
  undefined4 local_2c;
  undefined4 *local_28;
  int local_24;
  
  uVar2 = DAT_00007800;
  uVar5 = 0;
  uVar1 = *(undefined1 *)*param_3;
  local_2c = param_2;
  local_28 = param_3;
  local_24 = param_4;
  while( true ) {
    piVar3 = (int *)FUN_000090f0(uVar1,uVar5 & 0xff);
    local_2c = 0;
    local_28 = (undefined4 *)0x0;
    local_24 = 0;
    if ((piVar3 != (int *)0x0) && (*piVar3 != 0)) {
      local_2c = FUN_00008038();
      local_28 = (undefined4 *)piVar3[1];
      local_24 = piVar3[2];
    }
    iVar4 = FUN_00019da6(param_1,param_2);
    if ((iVar4 == 0) || (iVar4 = FUN_00019dfa(param_1,uVar2,&local_2c), iVar4 == 0)) break;
    uVar5 = uVar5 + 1;
    if (uVar5 == 0x44) {
      return iVar4;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007e7c
 * name:     FUN_00007e7c
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00007e7c(void)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar2 = FUN_00013920(DAT_00007eac);
  piVar1 = DAT_00007eb0;
  *DAT_00007eb0 = iVar2;
  if (iVar2 == 0) {
    uVar3 = 0xffffffea;
  }
  else {
    FUN_0000d044(iVar2,DAT_00007eb8,0x98,DAT_00007eb4);
    FUN_000187ce(*piVar1,1);
    FUN_000187d8(*piVar1);
    uVar3 = 0;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00007ed4
 * name:     FUN_00007ed4
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00007ed4(undefined4 param_1,undefined4 param_2,int param_3)

{
  byte *pbVar1;
  int iVar2;
  undefined4 extraout_r1;
  undefined4 uVar3;
  undefined4 unaff_r4;
  undefined4 unaff_lr;
  undefined8 uVar4;
  
  uVar4 = FUN_00009688();
  pbVar1 = DAT_00007f50;
  uVar3 = (undefined4)((ulonglong)uVar4 >> 0x20);
  iVar2 = (int)uVar4;
  if (((*DAT_00007f50 & 0xfb) == 1) && ((iVar2 == 6 || (iVar2 == 3)))) {
    FUN_00008530();
    FUN_0000859c();
    *pbVar1 = (byte)uVar4;
    uVar3 = extraout_r1;
  }
  else {
    *DAT_00007f50 = (byte)uVar4;
    if (iVar2 == 5) {
      if (param_3 == 0) {
        return -0xb;
      }
      if (*(char *)(DAT_0000a974 + 0xc3) == '\0') {
        return -0xd;
      }
      iVar2 = (**(code **)(*(int *)(DAT_0000d7dc + 0xc) + 0x14))
                        (*(undefined4 *)(DAT_0000d7dc + 8),10,0,DAT_0000d7dc,unaff_r4,unaff_lr);
      if (iVar2 == 0) {
        iVar2 = 0;
      }
      else {
        iVar2 = -0xb;
      }
      return iVar2;
    }
  }
  iVar2 = z_impl_k_sem_take(DAT_00007f54,uVar3,300,0);
  if (iVar2 != 0) {
    FUN_00014098(DAT_00007f54);
    return -0xb;
  }
  iVar2 = FUN_000187ec(*DAT_00007f58,param_1,param_2,0);
  if (iVar2 != 0) {
    FUN_00014098(DAT_00007f54);
    return iVar2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007fa8
 * name:     FUN_00007fa8
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00007fa8(void)

{
  undefined4 *puVar1;
  undefined2 uVar2;
  undefined4 uVar3;
  undefined4 *puVar4;
  undefined4 uVar5;
  
  puVar1 = DAT_00007fdc;
  for (puVar4 = DAT_00007fd8; puVar4 < puVar1; puVar4 = puVar4 + 2) {
    uVar5 = *(undefined4 *)*puVar4;
    uVar3 = FUN_00000db6(uVar5);
    uVar2 = FUN_00017566(0xa001,0xffff,uVar5,uVar3);
    *(undefined2 *)(puVar4 + 1) = uVar2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007fe0
 * name:     FUN_00007fe0
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * FUN_00007fe0(char *param_1)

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
        iVar2 = FUN_00000da2(*puVar3,param_1);
        if (iVar2 == 0) {
          return puVar3;
        }
      }
    }
  }
  return (undefined4 *)0x0;
}

