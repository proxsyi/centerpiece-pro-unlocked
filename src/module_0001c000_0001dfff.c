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
 * (bucket 0x0001c000-0x0001dfff). */

/* ============================================================================
 * address:  0x0001c048
 * name:     lfs_bd_cmp
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_bd_cmp(undefined4 param_1,undefined4 param_2,int param_3,undefined4 param_4,int param_5,
                int param_6,uint param_7)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  undefined1 auStack_30 [12];
  
  uVar2 = 0;
  while( true ) {
    if (param_7 <= uVar2) {
      return 0;
    }
    uVar3 = param_7 - uVar2;
    if (7 < uVar3) {
      uVar3 = 8;
    }
    iVar1 = lfs_bd_read(param_1,0,param_2,param_3 - uVar2,param_4,uVar2 + param_5,auStack_30,uVar3)
    ;
    if (iVar1 != 0) break;
    iVar1 = compare_byte_ranges(auStack_30,param_6 + uVar2,uVar3);
    if (iVar1 != 0) {
      if (iVar1 < 0) {
        return 1;
      }
      return 2;
    }
    uVar2 = uVar2 + uVar3;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001c0ac
 * name:     lfs_dir_find_match
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_find_match(undefined4 *param_1,uint param_2,undefined4 *param_3)

{
  int iVar1;
  uint uVar2;
  
  param_2 = param_2 & 0x3ff;
  uVar2 = param_1[2];
  if (param_2 <= (uint)param_1[2]) {
    uVar2 = param_2;
  }
  iVar1 = lfs_bd_cmp(*param_1,*param_1,uVar2,*param_3,param_3[1],param_1[1],uVar2);
  if ((iVar1 == 0) && (param_1[2] != param_2)) {
    if ((uint)param_1[2] < param_2) {
      iVar1 = 1;
    }
    else {
      iVar1 = 2;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001c0e6
 * name:     lfs_ctz_index
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_ctz_index(int param_1,uint *param_2)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  uVar3 = *param_2;
  uVar4 = *(int *)(param_1 + 0x1c) - 8;
  if (uVar3 < uVar4) {
    uVar2 = 0;
  }
  else {
    iVar1 = lfs_popc(uVar3 / uVar4 - 1);
    uVar2 = (uVar3 + (iVar1 + 2) * -4) / uVar4;
    iVar1 = lfs_popc(uVar2);
    *param_2 = (uVar3 + iVar1 * -4) - uVar2 * uVar4;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001c120
 * name:     lfs_ctz_find
 * size:     146 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_ctz_find(int param_1,undefined4 param_2,undefined4 param_3,int param_4,undefined4 param_5,
                undefined4 *param_6,undefined4 *param_7)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  undefined4 *puVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  undefined4 uVar10;
  uint uVar11;
  undefined4 local_34 [2];
  int local_2c [2];
  
  puVar5 = param_6;
  if (param_4 == 0) {
    *param_6 = 0xffffffff;
    param_5 = 0;
  }
  else {
    uVar10 = *(undefined4 *)(param_1 + 0x68);
    local_2c[0] = param_4 + -1;
    local_34[0] = param_3;
    uVar6 = lfs_ctz_index(uVar10,local_2c);
    uVar7 = lfs_ctz_index(uVar10,&param_5);
    for (; uVar7 < uVar6; uVar6 = uVar6 - (1 << (uVar11 & 0xff))) {
      bVar2 = (byte)uVar6;
      bVar3 = (byte)(uVar6 >> 8);
      bVar4 = (byte)(uVar6 >> 0x10);
      bVar1 = (byte)(uVar6 >> 0x18);
      uVar9 = LZCOUNT((uint)(byte)((((((((bVar2 & 1) << 1 | bVar2 >> 1 & 1) << 1 | bVar2 >> 2 & 1)
                                       << 1 | bVar2 >> 3 & 1) << 1 | bVar2 >> 4 & 1) << 1 |
                                    bVar2 >> 5 & 1) << 1 | bVar2 >> 6 & 1) << 1 | bVar2 >> 7) <<
                      0x18 | (uint)(byte)((((((((bVar3 & 1) << 1 | bVar3 >> 1 & 1) << 1 |
                                              bVar3 >> 2 & 1) << 1 | bVar3 >> 3 & 1) << 1 |
                                            bVar3 >> 4 & 1) << 1 | bVar3 >> 5 & 1) << 1 |
                                          bVar3 >> 6 & 1) << 1 | bVar3 >> 7) << 0x10 |
                      (uint)(byte)((((((((bVar4 & 1) << 1 | bVar4 >> 1 & 1) << 1 | bVar4 >> 2 & 1)
                                       << 1 | bVar4 >> 3 & 1) << 1 | bVar4 >> 4 & 1) << 1 |
                                    bVar4 >> 5 & 1) << 1 | bVar4 >> 6 & 1) << 1 | bVar4 >> 7) << 8 |
                      (uint)(byte)((((((((bVar1 & 1) << 1 | bVar1 >> 1 & 1) << 1 | bVar1 >> 2 & 1)
                                       << 1 | bVar1 >> 3 & 1) << 1 | bVar1 >> 4 & 1) << 1 |
                                    bVar1 >> 5 & 1) << 1 | bVar1 >> 6 & 1) << 1 | bVar1 >> 7));
      uVar11 = 0x1f - LZCOUNT(uVar6 - uVar7);
      if (uVar9 <= uVar11) {
        uVar11 = uVar9;
      }
      iVar8 = lfs_bd_read(param_1,0,param_2,4,local_34[0],uVar11 << 2,local_34,4);
      if (iVar8 != 0) {
        return iVar8;
      }
    }
    *puVar5 = local_34[0];
  }
  *param_7 = param_5;
  return 0;
}

/* ============================================================================
 * address:  0x0001c1b2
 * name:     lfs_ctz_traverse
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_ctz_traverse(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5,
                 code *param_6,undefined4 param_7)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int local_34;
  undefined4 local_30 [3];
  
  if (param_5 != 0) {
    local_34 = param_5 + -1;
    uVar1 = lfs_ctz_index(*(undefined4 *)(param_1 + 0x68),&local_34);
    for (; (iVar2 = (*param_6)(param_7,param_4), iVar2 == 0 && (uVar1 != 0));
        uVar1 = uVar1 + (uVar3 - 2)) {
      uVar3 = uVar1 & 1;
      iVar2 = (2 - uVar3) * 4;
      iVar2 = lfs_bd_read(param_1,param_2,param_3,iVar2,param_4,0,local_30,iVar2);
      if (iVar2 != 0) {
        return;
      }
      iVar2 = 0;
      if (uVar3 == 0) {
        iVar2 = (*param_6)(param_7,local_30[0]);
        if (iVar2 != 0) {
          return;
        }
        iVar2 = 1;
      }
      param_4 = local_30[iVar2];
    }
  }
  return;
}

/* ============================================================================
 * address:  0x0001c224
 * name:     lfs_dir_alloc
 * size:     124 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_alloc(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  
  iVar1 = lfs_alloc(param_1,param_2 + 1,param_3,param_4,param_1,param_2,param_3,param_4);
  if ((iVar1 == 0) && (iVar2 = lfs_alloc(param_1,param_2), iVar1 = iVar2, iVar2 == 0)) {
    param_2[2] = 0;
    iVar1 = lfs_bd_read(param_1,0,param_1,4,*param_2,0,param_2 + 2,4);
    if ((iVar1 == 0) || (iVar1 == -0x54)) {
      iVar1 = *(int *)(*(int *)(param_1 + 0x68) + 0x24);
      if (0 < iVar1) {
        uVar3 = iVar1 + 1U | 1;
        param_2[2] = uVar3 * ((param_2[2] + -1 + uVar3) / uVar3);
      }
      param_2[3] = 4;
      param_2[4] = 0xffffffff;
      param_2[5] = 0;
      param_2[6] = 0xffffffff;
      param_2[7] = 0xffffffff;
      iVar1 = iVar2;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001c2a0
 * name:     tailcall_callback_from_r0_plus_0x0c_return_r0
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* ABI/evidence abstraction: at callback entry, raw code has replaced r3 with
 * [r0+0x0c] while leaving r0-r2 and SP unchanged. The three direct callers
 * establish the stable callback inputs in r0/r1. r2 is caller-dependent
 * (allocator residue at 0x11a46 and 0x1c570; 0xffffffff at 0x11b76), so
 * target-specific use is unresolved and is not modeled as a common semantic
 * third argument here. */
int tailcall_callback_from_r0_plus_0x0c_return_r0(int param_1,undefined4 param_2)

{
  int (*callback)(int,undefined4);

  callback = *(int (**)(int,undefined4))(param_1 + 0xc);
  return callback(param_1,param_2);
}

/* ============================================================================
 * address:  0x0001c2a4
 * name:     lfs_cache_zero
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_cache_zero(int param_1,undefined4 *param_2)

{
  fill_bytes_with_value(param_2[3],0xff,*(undefined4 *)(param_1 + 0x28));
  *param_2 = 0xffffffff;
  return;
}

/* ============================================================================
 * address:  0x0001c2ba
 * name:     lfs_init
 * size:     174 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_init(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  *(int *)(param_1 + 0x68) = param_2;
  if (*(int *)(param_2 + 0x30) == 0) {
    iVar3 = allocate_aligned_8_under_lock(*(undefined4 *)(param_2 + 0x28));
    *(int *)(param_1 + 0xc) = iVar3;
    if (iVar3 != 0) goto LAB_0001c2ca;
LAB_0001c340:
    lfs_deinit(param_1);
    uVar1 = 0xfffffff4;
  }
  else {
    *(int *)(param_1 + 0xc) = *(int *)(param_2 + 0x30);
LAB_0001c2ca:
    if (*(int *)(param_2 + 0x34) == 0) {
      iVar3 = allocate_aligned_8_under_lock(*(undefined4 *)(param_2 + 0x28));
      *(int *)(param_1 + 0x1c) = iVar3;
      if (iVar3 == 0) goto LAB_0001c340;
    }
    else {
      *(int *)(param_1 + 0x1c) = *(int *)(param_2 + 0x34);
    }
    lfs_cache_zero(param_2,param_1);
    lfs_cache_zero(*(undefined4 *)(param_1 + 0x68),param_1 + 0x10);
    iVar3 = *(int *)(param_1 + 0x68);
    if (*(int *)(iVar3 + 0x38) == 0) {
      iVar2 = allocate_aligned_8_under_lock(*(undefined4 *)(iVar3 + 0x2c));
      *(int *)(param_1 + 100) = iVar2;
      if (iVar2 == 0) goto LAB_0001c340;
    }
    else {
      *(int *)(param_1 + 100) = *(int *)(iVar3 + 0x38);
    }
    iVar2 = *(int *)(iVar3 + 0x3c);
    if (iVar2 == 0) {
      iVar2 = 0xff;
    }
    *(int *)(param_1 + 0x6c) = iVar2;
    iVar2 = *(int *)(iVar3 + 0x40);
    uVar1 = 0;
    if (iVar2 == 0) {
      iVar2 = 0x7fffffff;
    }
    *(int *)(param_1 + 0x70) = iVar2;
    iVar3 = *(int *)(iVar3 + 0x44);
    *(undefined4 *)(param_1 + 0x28) = 0;
    *(undefined4 *)(param_1 + 0x2c) = 0;
    if (iVar3 == 0) {
      iVar3 = 0x3fe;
    }
    *(int *)(param_1 + 0x74) = iVar3;
    *(undefined4 *)(param_1 + 0x3c) = 0;
    *(undefined4 *)(param_1 + 0x40) = 0;
    *(undefined4 *)(param_1 + 0x20) = 0xffffffff;
    *(undefined4 *)(param_1 + 0x24) = 0xffffffff;
    *(undefined4 *)(param_1 + 0x30) = 0;
    *(undefined4 *)(param_1 + 0x34) = 0;
    *(undefined4 *)(param_1 + 0x48) = 0;
    *(undefined4 *)(param_1 + 0x4c) = 0;
    *(undefined4 *)(param_1 + 0x44) = 0;
    *(undefined4 *)(param_1 + 0x38) = 0;
    *(undefined4 *)(param_1 + 0x50) = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001c368
 * name:     lfs_bd_flush
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_bd_flush(int param_1,uint *param_2,undefined4 *param_3,int param_4)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  
  if (*param_2 < 0xfffffffe) {
    iVar1 = *(int *)(param_1 + 0x68);
    uVar3 = *(uint *)(iVar1 + 0x18);
    iVar2 = uVar3 * (((param_2[2] + uVar3) - 1) / uVar3);
    iVar1 = (**(code **)(iVar1 + 8))(iVar1,*param_2,param_2[1],param_2[3],iVar2);
    if (iVar1 != 0) {
      return iVar1;
    }
    if (param_4 != 0) {
      *param_3 = 0xffffffff;
      iVar2 = lfs_bd_cmp(param_1,param_3,iVar2,*param_2,param_2[1],param_2[3],iVar2);
      if (iVar2 < 0) {
        return iVar2;
      }
      if (iVar2 != 0) {
        return -0x54;
      }
    }
    lfs_cache_zero(*(undefined4 *)(param_1 + 0x68),param_2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001c3e0
 * name:     lfs_bd_prog
 * size:     148 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_bd_prog(int param_1,int *param_2,undefined4 param_3,undefined4 param_4,int param_5,
                uint param_6,int param_7,uint param_8)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  
  iVar4 = param_1;
  uVar5 = param_3;
  do {
    if (param_8 == 0) {
      return 0;
    }
    while (((*param_2 != param_5 || (uVar1 = param_2[1], param_6 < uVar1)) ||
           (uVar3 = *(int *)(*(int *)(param_1 + 0x68) + 0x28) + uVar1, uVar3 <= param_6))) {
      *param_2 = param_5;
      uVar1 = *(uint *)(*(int *)(param_1 + 0x68) + 0x18);
      param_2[1] = uVar1 * (param_6 / uVar1);
      param_2[2] = 0;
    }
    uVar3 = uVar3 - param_6;
    if (param_8 <= uVar3) {
      uVar3 = param_8;
    }
    copy_bytes((param_6 - uVar1) + param_2[3],param_7,uVar3,param_2[3],iVar4,uVar3,uVar5);
    param_6 = param_6 + uVar3;
    param_7 = param_7 + uVar3;
    param_8 = param_8 - uVar3;
    uVar1 = param_6 - param_2[1];
    if (param_6 - param_2[1] < (uint)param_2[2]) {
      uVar1 = param_2[2];
    }
    param_2[2] = uVar1;
  } while ((*(uint *)(*(int *)(param_1 + 0x68) + 0x28) != uVar1) ||
          (iVar2 = lfs_bd_flush(param_1,param_2,param_3,param_4), iVar2 == 0));
  return iVar2;
}

/* ============================================================================
 * address:  0x0001c474
 * name:     lfs_file_flushedwrite
 * size:     620 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_file_flushedwrite(int param_1,int param_2,int param_3,uint param_4)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  byte bVar4;
  undefined4 uVar5;
  int iVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  int iVar10;
  undefined4 uVar11;
  int iVar12;
  uint uVar13;
  uint uVar14;
  uint local_54;
  int local_4c;
  undefined4 local_34;
  uint local_30;
  undefined4 local_2c [2];
  
  if (*(int *)(param_2 + 0x30) << 0xb < 0) {
    iVar8 = *(int *)(param_1 + 0x68);
    uVar7 = *(int *)(param_2 + 0x34) + param_4;
    if (uVar7 < *(uint *)(param_2 + 0x2c)) {
      uVar7 = *(uint *)(param_2 + 0x2c);
    }
    uVar9 = *(uint *)(iVar8 + 0x48);
    if (uVar9 == 0) {
      uVar9 = *(uint *)(iVar8 + 0x1c);
    }
    uVar13 = 0x3fe;
    if (*(uint *)(iVar8 + 0x28) < 0x3ff) {
      uVar13 = *(uint *)(iVar8 + 0x28);
    }
    uVar14 = uVar9 >> 3;
    if (uVar13 <= uVar9 >> 3) {
      uVar14 = uVar13;
    }
    if (uVar14 < uVar7) {
      *(int *)(param_2 + 0x3c) = *(int *)(param_2 + 0x34);
      *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
      uVar7 = lfs_file_relocate(param_1,param_2);
      uVar9 = *(uint *)(param_2 + 0x30);
      if (uVar7 != 0) goto LAB_0001c4ca;
      *(uint *)(param_2 + 0x30) = uVar9 & 0xffefffff;
    }
  }
  iVar8 = param_2 + 0x40;
  local_54 = param_4;
  local_4c = param_3;
  while( true ) {
    if (local_54 == 0) {
      return param_4;
    }
    iVar10 = *(int *)(param_2 + 0x30);
    if (-1 < iVar10 << 0xe) break;
    if (*(int *)(param_2 + 0x3c) == *(int *)(*(int *)(param_1 + 0x68) + 0x1c)) {
      if (-1 < iVar10 << 0xb) goto LAB_0001c548;
LAB_0001c50a:
      *(undefined4 *)(param_2 + 0x38) = 0xfffffffe;
      iVar10 = *(int *)(param_2 + 0x34);
LAB_0001c58e:
      *(int *)(param_2 + 0x3c) = iVar10;
LAB_0001c648:
      *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x20000;
    }
    uVar9 = *(int *)(*(int *)(param_1 + 0x68) + 0x1c) - *(int *)(param_2 + 0x3c);
    if (local_54 <= uVar9) {
      uVar9 = local_54;
    }
    while (uVar7 = lfs_bd_prog(param_1,iVar8,param_1,1,*(undefined4 *)(param_2 + 0x38),
                                *(undefined4 *)(param_2 + 0x3c),local_4c,uVar9), uVar7 != 0) {
      if ((uVar7 != 0xffffffac) || (uVar7 = lfs_file_relocate(param_1,param_2), uVar7 != 0))
      goto LAB_0001c53c;
    }
    *(uint *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + uVar9;
    *(uint *)(param_2 + 0x3c) = *(int *)(param_2 + 0x3c) + uVar9;
    local_4c = local_4c + uVar9;
    local_54 = local_54 - uVar9;
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
  }
  if (iVar10 << 0xb < 0) goto LAB_0001c50a;
  if (*(int *)(param_2 + 0x34) == 0) {
LAB_0001c548:
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
    uVar11 = *(undefined4 *)(param_2 + 0x38);
    iVar10 = *(int *)(param_2 + 0x34);
    while (uVar7 = lfs_alloc(param_1,&local_34), uVar5 = local_34, uVar7 == 0) {
      uVar7 = tailcall_callback_from_r0_plus_0x0c_return_r0(*(undefined4 *)(param_1 + 0x68),local_34);
      if (uVar7 == 0) {
        if (iVar10 == 0) {
          *(undefined4 *)(param_2 + 0x38) = uVar5;
          iVar10 = 0;
          goto LAB_0001c58e;
        }
        iVar12 = *(int *)(param_1 + 0x68);
        local_30 = iVar10 - 1;
        iVar6 = lfs_ctz_index(iVar12,&local_30);
        uVar9 = local_30 + 1;
        local_30 = uVar9;
        if (uVar9 == *(uint *)(iVar12 + 0x1c)) {
          iVar6 = iVar6 + 1;
          bVar2 = (byte)iVar6;
          bVar3 = (byte)((uint)iVar6 >> 8);
          bVar4 = (byte)((uint)iVar6 >> 0x10);
          bVar1 = (byte)((uint)iVar6 >> 0x18);
          uVar14 = LZCOUNT((uint)(byte)((((((((bVar2 & 1) << 1 | bVar2 >> 1 & 1) << 1 |
                                            bVar2 >> 2 & 1) << 1 | bVar2 >> 3 & 1) << 1 |
                                          bVar2 >> 4 & 1) << 1 | bVar2 >> 5 & 1) << 1 |
                                        bVar2 >> 6 & 1) << 1 | bVar2 >> 7) << 0x18 |
                           (uint)(byte)((((((((bVar3 & 1) << 1 | bVar3 >> 1 & 1) << 1 |
                                            bVar3 >> 2 & 1) << 1 | bVar3 >> 3 & 1) << 1 |
                                          bVar3 >> 4 & 1) << 1 | bVar3 >> 5 & 1) << 1 |
                                        bVar3 >> 6 & 1) << 1 | bVar3 >> 7) << 0x10 |
                           (uint)(byte)((((((((bVar4 & 1) << 1 | bVar4 >> 1 & 1) << 1 |
                                            bVar4 >> 2 & 1) << 1 | bVar4 >> 3 & 1) << 1 |
                                          bVar4 >> 4 & 1) << 1 | bVar4 >> 5 & 1) << 1 |
                                        bVar4 >> 6 & 1) << 1 | bVar4 >> 7) << 8 |
                           (uint)(byte)((((((((bVar1 & 1) << 1 | bVar1 >> 1 & 1) << 1 |
                                            bVar1 >> 2 & 1) << 1 | bVar1 >> 3 & 1) << 1 |
                                          bVar1 >> 4 & 1) << 1 | bVar1 >> 5 & 1) << 1 |
                                        bVar1 >> 6 & 1) << 1 | bVar1 >> 7));
          uVar13 = uVar14 + 1;
          uVar9 = 0;
          local_2c[0] = uVar11;
          while( true ) {
            uVar7 = lfs_bd_prog(param_1,iVar8,param_1,1,uVar5,uVar9 << 2,local_2c,4);
            if (uVar7 != 0) break;
            if ((uVar14 != uVar9) &&
               (uVar7 = lfs_bd_read(param_1,0,param_1,4,local_2c[0],uVar9 << 2,local_2c,4),
               uVar7 != 0)) goto LAB_0001c53c;
            uVar9 = uVar9 + 1;
            if (uVar13 <= uVar9) {
              *(undefined4 *)(param_2 + 0x38) = uVar5;
              iVar10 = uVar13 * 4;
              goto LAB_0001c58e;
            }
          }
        }
        else {
          uVar13 = 0;
          while( true ) {
            if (uVar9 <= uVar13) {
              *(undefined4 *)(param_2 + 0x38) = uVar5;
              *(uint *)(param_2 + 0x3c) = uVar9;
              goto LAB_0001c648;
            }
            uVar7 = lfs_bd_read(param_1,0,param_1,uVar9 - uVar13,uVar11,uVar13,local_2c,1);
            if (uVar7 != 0) goto LAB_0001c53c;
            uVar7 = lfs_bd_prog(param_1,iVar8,param_1,1,uVar5,uVar13,local_2c,1);
            if (uVar7 != 0) break;
            uVar13 = uVar13 + 1;
          }
        }
      }
      if (uVar7 != 0xffffffac) break;
      *(undefined4 *)(param_2 + 0x40) = 0xffffffff;
    }
  }
  else {
    uVar7 = lfs_ctz_find(param_1,iVar8,*(undefined4 *)(param_2 + 0x28),
                         *(undefined4 *)(param_2 + 0x2c),*(int *)(param_2 + 0x34) + -1,
                         param_2 + 0x38,param_2 + 0x3c);
    if (uVar7 == 0) {
      lfs_cache_zero(*(undefined4 *)(param_1 + 0x68),iVar8);
      goto LAB_0001c548;
    }
  }
LAB_0001c53c:
  uVar9 = *(uint *)(param_2 + 0x30);
LAB_0001c4ca:
  *(uint *)(param_2 + 0x30) = uVar9 | 0x80000;
  return uVar7;
}

/* ============================================================================
 * address:  0x0001c6e0
 * name:     lfs_dir_commitprog
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_commitprog(int param_1,undefined4 *param_2,undefined4 param_3,int param_4)

{
  int iVar1;
  undefined4 uVar2;
  
  iVar1 = lfs_bd_prog(param_1,param_1 + 0x10,param_1,0,*param_2,param_2[1],param_3,param_4);
  if (iVar1 == 0) {
    uVar2 = lfs_crc(param_2[3],param_3,param_4);
    param_2[3] = uVar2;
    param_2[1] = param_2[1] + param_4;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001c71e
 * name:     lfs_dir_commitattr
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_commitattr(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 *param_4)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  uint extraout_r2;
  uint uVar5;
  int iVar6;
  undefined8 uVar7;
  undefined1 uStack_2d;
  uint local_2c [2];
  
  uVar7 = lfs_tag_dsize(param_3);
  iVar4 = (int)((ulonglong)uVar7 >> 0x20);
  iVar1 = (int)uVar7;
  if (*(uint *)(iVar4 + 0x14) < (uint)(*(int *)(iVar4 + 4) + iVar1)) {
    iVar3 = -0x1c;
  }
  else {
    uVar5 = extraout_r2 & 0x7fffffff ^ *(uint *)(iVar4 + 8);
    local_2c[0] = uVar5 << 0x18 | (uVar5 >> 8 & 0xff) << 0x10 | (uVar5 >> 0x10 & 0xff) << 8 |
                  uVar5 >> 0x18;
    iVar2 = lfs_dir_commitprog(param_1,iVar4,local_2c,4);
    iVar3 = iVar2;
    if (iVar2 == 0) {
      iVar6 = iVar1 + -4;
      if ((int)extraout_r2 < 0) {
        do {
          if (iVar6 == 0) goto LAB_0001c7b6;
          iVar3 = lfs_bd_read(param_1,0,param_1,iVar6,*param_4,(param_4[1] + -4 + iVar1) - iVar6,
                               &uStack_2d,1);
          if (iVar3 != 0) {
            return iVar3;
          }
          iVar3 = lfs_dir_commitprog(param_1,iVar4,&uStack_2d,1);
          iVar6 = iVar6 + -1;
        } while (iVar3 == 0);
      }
      else {
        iVar3 = lfs_dir_commitprog(param_1,iVar4,param_4,iVar6);
        if (iVar3 == 0) {
LAB_0001c7b6:
          *(uint *)(iVar4 + 8) = extraout_r2 & 0x7fffffff;
          iVar3 = iVar2;
        }
      }
    }
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x0001c7d4
 * name:     lfs_file_flush
 * size:     214 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_file_flush(int *param_1,int param_2)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  bool bVar4;
  undefined1 uStack_6d;
  undefined1 auStack_6c [40];
  undefined4 local_44;
  uint uStack_40;
  undefined4 local_3c;
  uint uStack_38;
  int local_2c;
  int iStack_28;
  int iStack_24;
  int iStack_20;
  
  uVar2 = *(uint *)(param_2 + 0x30);
  if ((int)(uVar2 << 0xd) < 0) {
    iVar1 = uVar2 << 0xb;
    bVar4 = -1 < iVar1;
    if (bVar4) {
      iVar1 = -1;
    }
    if (bVar4) {
      *(int *)(param_2 + 0x40) = iVar1;
    }
    *(uint *)(param_2 + 0x30) = uVar2 & 0xfffbffff;
  }
  if ((int)(*(uint *)(param_2 + 0x30) << 0xe) < 0) {
    uVar2 = *(uint *)(param_2 + 0x34);
    uVar3 = *(uint *)(param_2 + 0x2c);
    if ((*(uint *)(param_2 + 0x30) & 0x100000) == 0) {
      fill_bytes_with_value(auStack_6c,0,0x54);
      local_44 = *(undefined4 *)(param_2 + 0x28);
      local_3c = 1;
      local_2c = *param_1;
      iStack_28 = param_1[1];
      iStack_24 = param_1[2];
      iStack_20 = param_1[3];
      uStack_40 = uVar3;
      uStack_38 = uVar2;
LAB_0001c82c:
      *param_1 = -1;
LAB_0001c82e:
      if (*(uint *)(param_2 + 0x34) < *(uint *)(param_2 + 0x2c)) goto LAB_0001c85c;
      while (iVar1 = lfs_bd_flush(param_1,param_2 + 0x40,param_1,1), iVar1 != 0) {
        if (iVar1 != -0x54) {
          return iVar1;
        }
        iVar1 = lfs_file_relocate(param_1,param_2);
        if (iVar1 != 0) {
          return iVar1;
        }
      }
      goto LAB_0001c892;
    }
    if (uVar2 < uVar3) {
      *(uint *)(param_2 + 0x34) = uVar3;
    }
    else {
      *(uint *)(param_2 + 0x34) = uVar2;
    }
LAB_0001c892:
    *(undefined4 *)(param_2 + 0x28) = *(undefined4 *)(param_2 + 0x38);
    *(undefined4 *)(param_2 + 0x2c) = *(undefined4 *)(param_2 + 0x34);
    *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) & 0xfffdffff | 0x10000;
    *(uint *)(param_2 + 0x34) = uVar2;
  }
  return 0;
LAB_0001c85c:
  iVar1 = lfs_file_flushedread(param_1,auStack_6c,&uStack_6d,1);
  if (iVar1 < 0) {
    return iVar1;
  }
  iVar1 = lfs_file_flushedwrite(param_1,param_2,&uStack_6d,1);
  if (iVar1 < 0) {
    return iVar1;
  }
  if (*param_1 != -1) goto code_r0x0001c886;
  goto LAB_0001c82e;
code_r0x0001c886:
  local_2c = -1;
  goto LAB_0001c82c;
}

/* ============================================================================
 * address:  0x0001c8aa
 * name:     lfs_file_write_
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_file_write_(int param_1,uint param_2,undefined4 param_3,int param_4)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  
  iVar3 = param_1;
  uVar4 = param_2;
  if ((-1 < *(int *)(param_2 + 0x30) << 0xd) || (iVar1 = lfs_file_flush(), iVar1 == 0)) {
    if ((int)(*(uint *)(param_2 + 0x30) << 0x14) < 0) {
      if (*(uint *)(param_2 + 0x34) < *(uint *)(param_2 + 0x2c)) {
        *(uint *)(param_2 + 0x34) = *(uint *)(param_2 + 0x2c);
      }
    }
    uVar2 = *(uint *)(param_2 + 0x34);
    if (*(uint *)(param_1 + 0x70) < uVar2 + param_4) {
      iVar1 = -0x1b;
    }
    else if (((*(uint *)(param_2 + 0x30) & 0x20000) == 0) && (*(uint *)(param_2 + 0x2c) < uVar2)) {
      *(uint *)(param_2 + 0x34) = *(uint *)(param_2 + 0x2c);
      do {
        if (uVar2 <= *(uint *)(param_2 + 0x34)) goto LAB_0001c8d6;
        uVar4 = uVar4 & 0xffffff;
        iVar1 = lfs_file_flushedwrite(param_1,param_2,&stack0xffffffdf,1,iVar3,uVar4);
      } while (-1 < iVar1);
    }
    else {
LAB_0001c8d6:
      iVar1 = lfs_file_flushedwrite(param_1,param_2,param_3,param_4,iVar3,uVar4);
      if (-1 < iVar1) {
        *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) & 0xfff7ffff;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001c936
 * name:     lfs_dir_commitcrc
 * size:     454 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_commitcrc(undefined4 *param_1,undefined4 *param_2)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  int local_40;
  uint local_34;
  uint local_30;
  undefined4 local_2c;
  
  uVar3 = *(uint *)(param_1[0x1a] + 0x18);
  uVar3 = uVar3 * ((param_2[1] + uVar3 + 7) / uVar3);
  uVar7 = 0;
  local_40 = 0;
  while( true ) {
    uVar4 = param_2[1];
    if (uVar3 <= uVar4) {
      *param_1 = 0xffffffff;
      iVar1 = lfs_bd_flush(param_1,param_1 + 4,param_1,0);
      if ((iVar1 == 0) && (iVar1 = (**(code **)(param_1[0x1a] + 0x10))(), iVar1 == 0)) {
        uVar4 = param_2[4];
        uVar6 = uVar7;
        while (uVar4 < uVar3) {
          iVar5 = -1;
          for (; uVar4 < uVar6 + 4; uVar4 = uVar4 + 1) {
            if ((uVar7 == uVar4) && (local_40 != iVar5)) {
              return -0x54;
            }
            iVar2 = lfs_bd_read(param_1,0,param_1,(uVar6 + 4) - uVar4,*param_2,uVar4,&local_30,1);
            if (iVar2 != 0) {
              return iVar2;
            }
            iVar5 = lfs_crc(iVar5,&local_30,1);
          }
          if (iVar5 != 0) {
            return -0x54;
          }
          if (uVar3 - uVar6 < 0x3ff) {
            uVar4 = uVar6 + (uVar3 - uVar6);
          }
          else {
            uVar4 = uVar6 + 0x3fe;
          }
          if ((uVar4 < uVar3) && (uVar3 - 8 <= uVar4)) {
            uVar4 = uVar3 - 8;
          }
          uVar6 = uVar4 + 4;
        }
      }
      return iVar1;
    }
    iVar1 = uVar4 + 4;
    if (uVar3 - iVar1 < 0x3ff) {
      uVar4 = iVar1 + (uVar3 - iVar1);
    }
    else {
      uVar4 = uVar4 + 0x402;
    }
    if ((uVar4 < uVar3) && (uVar3 - 8 <= uVar4)) {
      uVar4 = uVar3 - 8;
    }
    local_34 = 0xffffffff;
    iVar5 = lfs_bd_read(param_1,0,param_1,4,*param_2,uVar4,&local_34,4);
    if ((iVar5 != 0) && (iVar5 != -0x54)) break;
    uVar6 = ~(local_34 << 0x18 | (local_34 >> 8 & 0xff) << 0x10 | (local_34 >> 0x10 & 0xff) << 8 |
             local_34 >> 0x18);
    local_34 = uVar4 - iVar1 | (0x500 - ((int)uVar6 >> 0x1f)) * 0x100000 | 0xffc00;
    uVar4 = local_34 ^ param_2[2];
    local_30 = uVar4 << 0x18 | (uVar4 >> 8 & 0xff) << 0x10 | (uVar4 >> 0x10 & 0xff) << 8 |
               uVar4 >> 0x18;
    local_2c = lfs_crc(param_2[3],&local_30,4);
    param_2[3] = local_2c;
    iVar1 = lfs_bd_prog(param_1,param_1 + 4,param_1,0,*param_2,param_2[1],&local_30,8);
    if (iVar1 != 0) {
      return iVar1;
    }
    if (uVar7 == 0) {
      local_40 = param_2[3];
      uVar7 = param_2[1] + 4;
    }
    param_2[1] = (local_34 & 0x3ff) + 4 + param_2[1];
    param_2[2] = uVar6 & 0x80000000 ^ local_34;
    param_2[3] = 0xffffffff;
  }
  return iVar5;
}

/* ============================================================================
 * address:  0x0001cafc
 * name:     lfs_dir_split
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_split(int param_1,int param_2,undefined4 param_3,undefined4 param_4,undefined4 param_5,
                short param_6,undefined2 param_7)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined4 extraout_r2;
  undefined4 local_40;
  undefined4 local_3c;
  undefined1 local_29;
  undefined4 local_28;
  undefined4 local_24;
  
  iVar1 = lfs_dir_alloc(param_1,&local_40);
  iVar2 = iVar1;
  if (iVar1 == 0) {
    local_29 = *(undefined1 *)(param_2 + 0x17);
    local_28 = *(undefined4 *)(param_2 + 0x18);
    local_24 = *(undefined4 *)(param_2 + 0x1c);
    iVar2 = lfs_dir_compact(param_1,&local_40,param_3,param_4,param_5,param_6,param_7);
    if (-1 < iVar2) {
      *(undefined4 *)(param_2 + 0x18) = local_40;
      *(undefined4 *)(param_2 + 0x1c) = local_3c;
      *(undefined1 *)(param_2 + 0x17) = 1;
      iVar3 = lfs_pair_cmp(param_2,param_1 + 0x20);
      iVar2 = iVar1;
      if ((iVar3 == 0) && (param_6 == 0)) {
        *(undefined4 *)(param_1 + 0x20) = local_40;
        *(undefined4 *)(param_1 + 0x24) = extraout_r2;
      }
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001cb70
 * name:     lfs_file_seek_
 * size:     146 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_file_seek_(uint param_1,uint param_2,uint param_3,int param_4)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  undefined4 uVar4;
  uint local_20;
  uint local_1c;
  
  local_20 = *(uint *)(param_2 + 0x34);
  if (param_4 != 0) {
    uVar3 = local_20;
    if (param_4 != 1) {
      if (param_4 != 2) {
        if (*(uint *)(param_1 + 0x70) < local_20) {
          return 0xffffffea;
        }
        return local_20;
      }
      uVar3 = *(uint *)(param_2 + 0x2c);
      if ((*(int *)(param_2 + 0x30) << 0xe < 0) && (uVar3 < local_20)) {
        uVar3 = local_20;
      }
    }
    param_3 = uVar3 + param_3;
    if ((int)param_3 < 0) {
      return 0xffffffea;
    }
  }
  if (*(uint *)(param_1 + 0x70) < param_3) {
    return 0xffffffea;
  }
  if (param_3 != local_20) {
    uVar3 = param_1;
    local_1c = param_2;
    if (-1 < *(int *)(param_2 + 0x30) << 0xe) {
      uVar4 = *(undefined4 *)(param_1 + 0x68);
      iVar1 = lfs_ctz_index(uVar4,&local_20);
      local_1c = param_3;
      iVar2 = lfs_ctz_index(uVar4,&local_1c);
      uVar3 = local_20;
      if (((iVar1 == iVar2) && (*(uint *)(param_2 + 0x44) <= local_1c)) &&
         (local_1c < *(uint *)(param_2 + 0x44) + *(int *)(param_2 + 0x48))) {
        *(uint *)(param_2 + 0x34) = param_3;
        *(uint *)(param_2 + 0x3c) = local_1c;
        return param_3;
      }
    }
    local_20 = uVar3;
    uVar3 = lfs_file_flush(param_1,param_2);
    if (uVar3 == 0) {
      *(uint *)(param_2 + 0x34) = param_3;
      return param_3;
    }
    return uVar3;
  }
  return local_20;
}

/* ============================================================================
 * address:  0x0001cc02
 * name:     lfs_dir_commit
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Removing unreachable block (ram,0x00012468) */
/* WARNING: Removing unreachable block (ram,0x00012478) */

void lfs_dir_commit(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  undefined4 uVar5;
  int iStack_98;
  int iStack_94;
  uint auStack_90 [3];
  int *piStack_84;
  undefined1 auStack_80 [20];
  undefined4 uStack_6c;
  int iStack_68;
  int iStack_64;
  undefined1 auStack_60 [20];
  undefined4 uStack_4c;
  int iStack_48;
  int iStack_44;
  undefined1 auStack_40 [40];
  
  iVar2 = lfs_dir_orphaningcommit();
  uVar1 = DAT_0001253c;
  if ((iVar2 < 0) || (iVar2 == 0)) {
    return;
  }
  if ((*(uint *)(param_1 + 0x30) & 0x3ff) == 0) {
    return;
  }
  uVar4 = 0;
  uVar5 = DAT_00012540;
  do {
    fill_bytes_with_value(auStack_80,0,0x1c);
    uStack_6c = CONCAT13(1,(undefined3)uStack_6c);
    iStack_64 = 1;
    do {
      while( true ) {
        iVar2 = lfs_pair_isnull(&iStack_68);
        if (iVar2 != 0) {
          uVar3 = (uint)*(byte *)(param_1 + 0x30);
          if (uVar4 <= *(byte *)(param_1 + 0x30)) {
            uVar3 = uVar4;
          }
          lfs_fs_preporphans(param_1,(int)(char)-(char)uVar3);
          return;
        }
        iVar2 = lfs_dir_fetch(param_1,auStack_60,&iStack_68);
        if (iVar2 != 0) {
          return;
        }
        if (uStack_6c._3_1_ == '\0') break;
LAB_00012512:
        uStack_6c = uStack_4c;
        iStack_68 = iStack_48;
        iStack_64 = iStack_44;
      }
      iVar2 = lfs_fs_parent(param_1,&iStack_68,auStack_40);
      if (iVar2 < 0) {
        if (iVar2 != -2) {
          return;
        }
        goto LAB_00012512;
      }
      iVar2 = lfs_dir_get(param_1,auStack_40,uVar1,iVar2,&iStack_98);
      if (iVar2 < 0) {
        return;
      }
      if (((iStack_98 == iStack_68) && (iStack_94 == iStack_64)) ||
         ((iStack_98 == iStack_64 && (iStack_68 == iStack_94)))) goto LAB_00012512;
      iVar2 = lfs_gstate_hasmovehere(param_1 + 0x30,auStack_80);
      if (iVar2 == 0) {
LAB_000124e0:
        auStack_90[0] = 0;
      }
      else {
        uVar3 = (*(uint *)(param_1 + 0x30) & 0xfffff) >> 10;
        *(uint *)(param_1 + 0x30) = DAT_00012534 & *(uint *)(param_1 + 0x30);
        *(undefined4 *)(param_1 + 0x34) = 0;
        *(undefined4 *)(param_1 + 0x38) = 0;
        if (uVar3 == 0x3ff) goto LAB_000124e0;
        auStack_90[0] = DAT_00012538 | uVar3 << 10;
      }
      auStack_90[1] = 0;
      auStack_90[2] = uVar5;
      piStack_84 = &iStack_98;
      iVar2 = lfs_dir_orphaningcommit(param_1,auStack_80,auStack_90,2);
      if (iVar2 < 0) {
        return;
      }
      uVar4 = (uint)(char)((char)uVar4 + '\x01');
    } while (iVar2 != 3);
  } while( true );
}

/* ============================================================================
 * address:  0x0001cc1e
 * name:     lfs_file_sync_
 * size:     148 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_file_sync_(undefined4 param_1,int param_2)

{
  int iVar1;
  uint extraout_r2;
  uint uVar2;
  undefined1 *puVar3;
  undefined4 *puVar4;
  undefined4 local_28;
  undefined4 uStack_24;
  uint local_20;
  undefined1 *puStack_1c;
  uint local_18;
  undefined4 local_14;
  
  puVar4 = &local_28;
  if (-1 < *(int *)(param_2 + 0x30) << 0xc) {
    iVar1 = lfs_file_flush();
    if (iVar1 != 0) {
      *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x80000;
      return iVar1;
    }
    if ((int)(*(uint *)(param_2 + 0x30) << 0xf) < 0) {
      iVar1 = lfs_pair_isnull(param_2 + 8);
      if (iVar1 == 0) {
        puVar3 = (undefined1 *)(extraout_r2 << 0xb);
        if (-1 < (int)puVar3) {
          local_28 = *(undefined4 *)(param_2 + 0x28);
          uStack_24 = *(undefined4 *)(param_2 + 0x2c);
          uVar2 = 8;
          iVar1 = 0x202;
        }
        else {
          iVar1 = 0x201;
          uVar2 = extraout_r2;
          puVar4 = (undefined4 *)puVar3;
        }
        if (-1 >= (int)puVar3) {
          uVar2 = *(uint *)(param_2 + 0x2c);
          puVar4 = *(undefined4 **)(param_2 + 0x4c);
        }
        local_20 = uVar2 | (uint)*(ushort *)(param_2 + 4) << 10 | iVar1 << 0x14;
        local_18 = *(uint *)(*(int *)(param_2 + 0x50) + 8) | (uint)*(ushort *)(param_2 + 4) << 10 |
                   0x10200000;
        local_14 = *(undefined4 *)(*(int *)(param_2 + 0x50) + 4);
        puStack_1c = (undefined1 *)puVar4;
        iVar1 = lfs_dir_commit(param_1,param_2 + 8,&local_20,2);
        if (iVar1 != 0) {
          *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x80000;
          return iVar1;
        }
        *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) & 0xfffeffff;
      }
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001ccb2
 * name:     lfs_file_close_
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_file_close_(int param_1,undefined4 *param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  undefined4 *puVar5;
  bool bVar6;
  
  uVar2 = lfs_file_sync_();
  puVar1 = (undefined4 *)(param_1 + 0x28);
  puVar5 = *(undefined4 **)(param_1 + 0x28);
  do {
    puVar4 = puVar1;
    if (puVar5 == (undefined4 *)0x0) goto LAB_0001ccce;
    bVar6 = param_2 != puVar5;
    puVar3 = (undefined4 *)*puVar5;
    puVar1 = puVar5;
    puVar5 = puVar3;
  } while (bVar6);
  *puVar4 = puVar3;
LAB_0001ccce:
  if (*(int *)param_2[0x14] == 0) {
    lfs_free(param_2[0x13]);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001cce4
 * name:     thunk_lfs_deinit
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_lfs_deinit(int param_1)

{
  if (*(int *)(*(int *)(param_1 + 0x68) + 0x30) == 0) {
    lfs_free(*(undefined4 *)(param_1 + 0xc));
  }
  if (*(int *)(*(int *)(param_1 + 0x68) + 0x34) == 0) {
    lfs_free(*(undefined4 *)(param_1 + 0x1c));
  }
  if (*(int *)(*(int *)(param_1 + 0x68) + 0x38) == 0) {
    lfs_free(*(undefined4 *)(param_1 + 100));
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001cce8
 * name:     lfs_stat_
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_stat_(int param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  undefined4 local_34;
  undefined1 auStack_30 [36];
  
  local_34 = param_2;
  uVar1 = lfs_dir_find(param_1,auStack_30,&local_34,0);
  if (-1 < (int)uVar1) {
    uVar1 = lfs_dir_getinfo(param_1,auStack_30,(uVar1 & 0xfffff) >> 10,param_3);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001cd12
 * name:     thunk_lfs_file_opencfg_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

uint thunk_lfs_file_opencfg_(int param_1,undefined4 *param_2,undefined4 param_3,uint param_4,
                       undefined4 param_5)

{
  undefined4 uVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int *piVar5;
  uint uVar6;
  undefined4 *puVar7;
  undefined4 uStack_3c;
  uint auStack_38 [3];
  undefined4 uStack_2c;
  uint uStack_28;
  undefined4 uStack_24;
  
  uStack_3c = param_3;
  if (((param_4 & 2) != 0) && (uVar2 = lfs_fs_forceconsistency(), uVar2 != 0)) {
    return uVar2;
  }
  puVar7 = param_2 + 2;
  param_2[0x14] = param_5;
  param_2[0xc] = param_4;
  param_2[0xd] = 0;
  param_2[0xf] = 0;
  param_2[0x13] = 0;
  uVar2 = lfs_dir_find(param_1,puVar7,&uStack_3c,param_2 + 1);
  uVar1 = uStack_3c;
  if ((int)uVar2 < 0) {
    if ((uVar2 != 0xfffffffe) || (*(short *)(param_2 + 1) == 0x3ff)) goto LAB_00012654;
    *(undefined1 *)((int)param_2 + 6) = 1;
    *param_2 = *(undefined4 *)(param_1 + 0x28);
    *(undefined4 **)(param_1 + 0x28) = param_2;
    if ((param_4 & 0x100) == 0) goto LAB_00012654;
    uVar2 = string_length(uStack_3c);
    uVar6 = DAT_00012818;
    if (uVar2 <= *(uint *)(param_1 + 0x6c)) {
      uVar4 = (uint)*(ushort *)(param_2 + 1);
      auStack_38[0] = DAT_00012810 | uVar4 << 10;
      auStack_38[2] = uVar2 | uVar4 << 10 | 0x100000;
      uStack_28 = DAT_00012818 | uVar4 << 10;
      uStack_2c = uVar1;
      auStack_38[1] = 0;
      uStack_24 = 0;
      uVar2 = lfs_dir_commit(param_1,puVar7,auStack_38,3);
      if (uVar2 != 0xffffffe4) {
        if (uVar2 != 0) goto LAB_00012654;
        goto LAB_000126cc;
      }
    }
    uVar2 = 0xffffffdc;
LAB_00012654:
    param_2[0xc] = param_2[0xc] | 0x80000;
    lfs_file_close_(param_1,param_2);
    return uVar2;
  }
  *(undefined1 *)((int)param_2 + 6) = 1;
  *param_2 = *(undefined4 *)(param_1 + 0x28);
  *(undefined4 **)(param_1 + 0x28) = param_2;
  if ((param_4 & 0x200) != 0) {
    uVar2 = 0xffffffef;
    goto LAB_00012654;
  }
  if (uVar2 >> 0x14 != 1) {
    uVar2 = 0xffffffeb;
    goto LAB_00012654;
  }
  if ((param_4 & 0x400) == 0) {
    uVar2 = lfs_dir_get(param_1,puVar7,DAT_00012814,
                         (uint)*(ushort *)(param_2 + 1) << 10 | 0x20000008,param_2 + 10);
    uVar6 = uVar2;
    if ((int)uVar2 < 0) goto LAB_00012654;
  }
  else {
    param_2[0xc] = param_2[0xc] | 0x10000;
    uVar6 = (uint)*(ushort *)(param_2 + 1) << 10 | 0x20100000;
  }
LAB_000126cc:
  uVar1 = DAT_0001281c;
  for (uVar4 = 0; piVar5 = (int *)param_2[0x14], uVar4 < (uint)piVar5[2]; uVar4 = uVar4 + 1) {
    if ((((int)(param_2[0xc] << 0x1f) < 0) &&
        (iVar3 = piVar5[1] + uVar4 * 0xc,
        uVar2 = lfs_dir_get(param_1,puVar7,uVar1,
                             *(uint *)(iVar3 + 8) | (uint)*(ushort *)(param_2 + 1) << 10 |
                             (*(byte *)(piVar5[1] + uVar4 * 0xc) + 0x300) * 0x100000,
                             *(undefined4 *)(iVar3 + 4)), (int)uVar2 < 0)) && (uVar2 != 0xfffffffe))
    goto LAB_00012654;
    if ((int)(param_2[0xc] << 0x1e) < 0) {
      if (*(uint *)(param_1 + 0x74) < *(uint *)(uVar4 * 0xc + *(int *)(param_2[0x14] + 4) + 8)) {
        uVar2 = 0xffffffe4;
        goto LAB_00012654;
      }
      param_2[0xc] = param_2[0xc] | 0x10000;
    }
  }
  if (*piVar5 == 0) {
    iVar3 = allocate_aligned_8_under_lock(*(undefined4 *)(*(int *)(param_1 + 0x68) + 0x28));
    param_2[0x13] = iVar3;
    if (iVar3 == 0) {
      uVar2 = 0xfffffff4;
      goto LAB_00012654;
    }
  }
  else {
    param_2[0x13] = *piVar5;
  }
  lfs_cache_zero(*(undefined4 *)(param_1 + 0x68),param_2 + 0x10);
  if (uVar6 >> 0x14 == 0x201) {
    param_2[0xc] = param_2[0xc] | 0x100000;
    param_2[10] = 0xfffffffe;
    param_2[0xb] = uVar6 & 0x3ff;
    param_2[0x10] = 0xfffffffe;
    param_2[0x11] = 0;
    uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x28);
    param_2[0x12] = uVar2;
    if ((uVar6 & 0x3ff) != 0) {
      uVar6 = 0x3fe;
      if (uVar2 < 0x3ff) {
        uVar6 = uVar2;
      }
      uVar2 = lfs_dir_get(param_1,puVar7,DAT_00012814,
                           uVar6 | (uint)*(ushort *)(param_2 + 1) << 10 | 0x20000000,param_2[0x13]);
      if ((int)uVar2 < 0) goto LAB_00012654;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001cd16
 * name:     thunk_lfs_file_close_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_lfs_file_close_(int param_1,undefined4 *param_2)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  undefined4 *puVar5;
  bool bVar6;
  
  uVar2 = lfs_file_sync_();
  puVar1 = (undefined4 *)(param_1 + 0x28);
  puVar5 = *(undefined4 **)(param_1 + 0x28);
  do {
    puVar4 = puVar1;
    if (puVar5 == (undefined4 *)0x0) goto LAB_0001ccce;
    bVar6 = param_2 != puVar5;
    puVar3 = (undefined4 *)*puVar5;
    puVar1 = puVar5;
    puVar5 = puVar3;
  } while (bVar6);
  *puVar4 = puVar3;
LAB_0001ccce:
  if (*(int *)param_2[0x14] == 0) {
    lfs_free(param_2[0x13]);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001cd1a
 * name:     thunk_lfs_file_sync_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

int thunk_lfs_file_sync_(undefined4 param_1,int param_2)

{
  int iVar1;
  uint extraout_r2;
  uint uVar2;
  undefined1 *puVar3;
  undefined4 *puVar4;
  undefined4 uStack_28;
  undefined4 uStack_24;
  uint uStack_20;
  undefined1 *puStack_1c;
  uint uStack_18;
  undefined4 uStack_14;
  
  puVar4 = &uStack_28;
  if (-1 < *(int *)(param_2 + 0x30) << 0xc) {
    iVar1 = lfs_file_flush();
    if (iVar1 != 0) {
      *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x80000;
      return iVar1;
    }
    if ((int)(*(uint *)(param_2 + 0x30) << 0xf) < 0) {
      iVar1 = lfs_pair_isnull(param_2 + 8);
      if (iVar1 == 0) {
        puVar3 = (undefined1 *)(extraout_r2 << 0xb);
        if (-1 < (int)puVar3) {
          uStack_28 = *(undefined4 *)(param_2 + 0x28);
          uStack_24 = *(undefined4 *)(param_2 + 0x2c);
          uVar2 = 8;
          iVar1 = 0x202;
        }
        else {
          iVar1 = 0x201;
          uVar2 = extraout_r2;
          puVar4 = (undefined4 *)puVar3;
        }
        if (-1 >= (int)puVar3) {
          uVar2 = *(uint *)(param_2 + 0x2c);
          puVar4 = *(undefined4 **)(param_2 + 0x4c);
        }
        uStack_20 = uVar2 | (uint)*(ushort *)(param_2 + 4) << 10 | iVar1 << 0x14;
        uStack_18 = *(uint *)(*(int *)(param_2 + 0x50) + 8) | (uint)*(ushort *)(param_2 + 4) << 10 |
                    0x10200000;
        uStack_14 = *(undefined4 *)(*(int *)(param_2 + 0x50) + 4);
        puStack_1c = (undefined1 *)puVar4;
        iVar1 = lfs_dir_commit(param_1,param_2 + 8,&uStack_20,2);
        if (iVar1 != 0) {
          *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x80000;
          return iVar1;
        }
        *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) & 0xfffeffff;
      }
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001cd1e
 * name:     lfs_file_read
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_file_read(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  if ((*(int *)(param_2 + 0x30) << 0xe < 0) && (iVar1 = lfs_file_flush(), iVar1 != 0)) {
    return;
  }
  lfs_file_flushedread(param_1,param_2,param_3,param_4);
  return;
}

/* ============================================================================
 * address:  0x0001cd4c
 * name:     thunk_lfs_file_write_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

int thunk_lfs_file_write_(int param_1,uint param_2,undefined4 param_3,int param_4)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  
  iVar3 = param_1;
  uVar4 = param_2;
  if ((-1 < *(int *)(param_2 + 0x30) << 0xd) || (iVar1 = lfs_file_flush(), iVar1 == 0)) {
    if ((int)(*(uint *)(param_2 + 0x30) << 0x14) < 0) {
      if (*(uint *)(param_2 + 0x34) < *(uint *)(param_2 + 0x2c)) {
        *(uint *)(param_2 + 0x34) = *(uint *)(param_2 + 0x2c);
      }
    }
    uVar2 = *(uint *)(param_2 + 0x34);
    if (*(uint *)(param_1 + 0x70) < uVar2 + param_4) {
      iVar1 = -0x1b;
    }
    else if (((*(uint *)(param_2 + 0x30) & 0x20000) == 0) && (*(uint *)(param_2 + 0x2c) < uVar2)) {
      *(uint *)(param_2 + 0x34) = *(uint *)(param_2 + 0x2c);
      do {
        if (uVar2 <= *(uint *)(param_2 + 0x34)) goto LAB_0001c8d6;
        uVar4 = uVar4 & 0xffffff;
        iVar1 = lfs_file_flushedwrite(param_1,param_2,&stack0xffffffdf,1,iVar3,uVar4);
      } while (-1 < iVar1);
    }
    else {
LAB_0001c8d6:
      iVar1 = lfs_file_flushedwrite(param_1,param_2,param_3,param_4,iVar3,uVar4);
      if (-1 < iVar1) {
        *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) & 0xfff7ffff;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001cd50
 * name:     thunk_lfs_file_seek_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

uint thunk_lfs_file_seek_(uint param_1,uint param_2,uint param_3,int param_4)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  undefined4 uVar4;
  uint uStack_20;
  uint uStack_1c;
  
  uStack_20 = *(uint *)(param_2 + 0x34);
  if (param_4 != 0) {
    uVar3 = uStack_20;
    if (param_4 != 1) {
      if (param_4 != 2) {
        if (*(uint *)(param_1 + 0x70) < uStack_20) {
          return 0xffffffea;
        }
        return uStack_20;
      }
      uVar3 = *(uint *)(param_2 + 0x2c);
      if ((*(int *)(param_2 + 0x30) << 0xe < 0) && (uVar3 < uStack_20)) {
        uVar3 = uStack_20;
      }
    }
    param_3 = uVar3 + param_3;
    if ((int)param_3 < 0) {
      return 0xffffffea;
    }
  }
  if (*(uint *)(param_1 + 0x70) < param_3) {
    return 0xffffffea;
  }
  if (param_3 != uStack_20) {
    uVar3 = param_1;
    uStack_1c = param_2;
    if (-1 < *(int *)(param_2 + 0x30) << 0xe) {
      uVar4 = *(undefined4 *)(param_1 + 0x68);
      iVar1 = lfs_ctz_index(uVar4,&uStack_20);
      uStack_1c = param_3;
      iVar2 = lfs_ctz_index(uVar4,&uStack_1c);
      uVar3 = uStack_20;
      if (((iVar1 == iVar2) && (*(uint *)(param_2 + 0x44) <= uStack_1c)) &&
         (uStack_1c < *(uint *)(param_2 + 0x44) + *(int *)(param_2 + 0x48))) {
        *(uint *)(param_2 + 0x34) = param_3;
        *(uint *)(param_2 + 0x3c) = uStack_1c;
        return param_3;
      }
    }
    uStack_20 = uVar3;
    uVar3 = lfs_file_flush(param_1,param_2);
    if (uVar3 == 0) {
      *(uint *)(param_2 + 0x34) = param_3;
      return param_3;
    }
    return uVar3;
  }
  return uStack_20;
}

/* ============================================================================
 * address:  0x0001cd54
 * name:     lfs_file_truncate
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_file_truncate(undefined4 param_1,int param_2,uint param_3)

{
  uint uVar1;
  uint uVar2;
  undefined1 local_19;
  
  if ((int)param_3 < 0) {
    uVar1 = 0xffffffea;
  }
  else {
    uVar1 = *(uint *)(param_2 + 0x2c);
    uVar2 = *(uint *)(param_2 + 0x34);
    if ((*(int *)(param_2 + 0x30) << 0xe < 0) && (uVar1 < uVar2)) {
      uVar1 = uVar2;
    }
    if (param_3 < uVar1) {
      uVar1 = lfs_file_flush(param_1,param_2);
      if (uVar1 != 0) {
        return uVar1;
      }
      uVar1 = lfs_ctz_find(param_1,param_2 + 0x40,*(undefined4 *)(param_2 + 0x28),
                           *(undefined4 *)(param_2 + 0x2c),param_3,param_2 + 0x38,param_2 + 0x3c);
      if (uVar1 != 0) {
        return uVar1;
      }
      *(uint *)(param_2 + 0x34) = param_3;
      *(undefined4 *)(param_2 + 0x28) = *(undefined4 *)(param_2 + 0x38);
      *(uint *)(param_2 + 0x2c) = param_3;
      *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x50000;
    }
    else if (param_3 != uVar1) {
      uVar1 = lfs_file_seek_(param_1,param_2,0,2);
      while( true ) {
        if ((int)uVar1 < 0) {
          return uVar1;
        }
        if (param_3 <= *(uint *)(param_2 + 0x34)) break;
        local_19 = 0;
        uVar1 = lfs_file_write_(param_1,param_2,&local_19,1);
      }
    }
    uVar1 = lfs_file_seek_(param_1,param_2,uVar2,0);
    uVar1 = uVar1 & (int)uVar1 >> 0x1f;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001cdfe
 * name:     lfs_file_tell_
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_file_tell_(undefined4 param_1,int param_2)

{
  return *(undefined4 *)(param_2 + 0x34);
}

/* ============================================================================
 * address:  0x0001ce02
 * name:     lfs_dir_close
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_dir_close(int param_1,undefined4 *param_2)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  bool bVar5;
  
  puVar1 = (undefined4 *)(param_1 + 0x28);
  puVar4 = *(undefined4 **)(param_1 + 0x28);
  do {
    puVar3 = puVar1;
    if (puVar4 == (undefined4 *)0x0) {
      return 0;
    }
    bVar5 = param_2 != puVar4;
    puVar2 = (undefined4 *)*puVar4;
    puVar1 = puVar4;
    puVar4 = puVar2;
  } while (bVar5);
  *puVar3 = puVar2;
  return 0;
}

/* ============================================================================
 * address:  0x0001ce1c
 * name:     thunk_lfs_fs_size_
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

int thunk_lfs_fs_size_(int param_1)

{
  return lfs_fs_size_(param_1);
}

/* ============================================================================
 * address:  0x0001ce20
 * name:     tailcall_1d164_when_byte12_at_most_1
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_1d164_when_byte12_at_most_1(int param_1)

{
  if (*(byte *)(param_1 + 12) <= 1) {
    return copy_payload_append_crc16_and_notify(param_1);
  }
  return (undefined4)param_1;
}

/* ============================================================================
 * address:  0x0001ce2c
 * name:     route_context_state_callback
 * size:     92 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 route_context_state_callback(int param_1)

{
  byte bVar1;
  byte bVar2;
  int iVar3;
  int iVar4;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 extraout_r1_00;
  undefined4 extraout_r2_00;

  iVar4 = param_1 - 0x48;
  bVar1 = *(byte *)(param_1 - 0x3c);
  if (bVar1 <= 1) {
    load_field4_then_tailcall_1cfd2(iVar4,extraout_r1,extraout_r2);
    iVar3 = FUN_0001d0d0(iVar4);
    *(int *)(param_1 + 0x21c) = iVar3;
  }
  else if (bVar1 != 2) {
    return (undefined4)param_1;
  }
  bVar2 = *(byte *)(param_1 - 0x3b);
  if (bVar2 != 0) {
    return z_impl_k_sem_give(param_1 - 0x18);
  }
  iVar3 = FUN_000132cc(iVar4);
  if (iVar3 != 0) {
    return tailcall_1d164_when_byte12_at_most_1(iVar4);
  }
  if (*(byte *)(param_1 - 0x3c) <= 1) {
    return load_field4_then_tailcall_1cfb0(iVar4,extraout_r1_00,extraout_r2_00);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001ce88
 * name:     enqueue_valid_node_in_indexed_queue
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 enqueue_valid_node_in_indexed_queue(uint param_1,int node)

{
  int queue;
  int tail;

  queue = get_indexed_context_if_word18_bit0_set((undefined1)param_1);
  if ((node == 0) || (*(char *)(node + 0xc) < 0)) {
    return 0xffffffea;
  }
  *(undefined1 *)(node + 0xd) = 0;
  *(int *)node = 0;
  tail = *(int *)(queue + 0x278);
  if (tail == 0) {
    *(int *)(queue + 0x274) = node;
    *(int *)(queue + 0x278) = node;
  }
  else {
    *(int *)tail = node;
    *(int *)(queue + 0x278) = node;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001cebc
 * name:     tailcall_nested_table_offset40_or_minus88
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_nested_table_offset40_or_minus88(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;

  iVar1 = *(int *)(*(int *)(param_1 + 8) + 0x40);
  if (iVar1 != 0) {
    return (*(undefined4 (**)(int,undefined4,undefined4))iVar1)(param_1,param_2,param_3);
  }
  return 0xffffffa8;
}

/* ============================================================================
 * address:  0x0001ceca
 * name:     tailcall_k_work_submit_for_field34_plus48
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_k_work_submit_for_field34_plus48(int param_1)

{
  int iVar1;

  iVar1 = *(int *)(param_1 + 0x34);
  if (iVar1 == 0) {
    return 0;
  }
  return k_work_submit(iVar1 + 0x48);
}

/* ============================================================================
 * address:  0x0001cf0a
 * name:     start_timer_then_update_fields_from_table18_result
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 start_timer_then_update_fields_from_table18_result(int param_1)

{
  uint uVar1;
  uint uVar2;
  undefined8 uVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  ushort uVar9;

  uVar1 = *(uint *)(param_1 + 8);
  uVar2 = uVar1 + 0x63;
  uVar3 = __aeabi_uldivmod(uVar2,(uint)(uVar2 < uVar1),0x64,0);
  z_impl_k_timer_start(param_1 + 0x18,0,(int)uVar3,(int)((ulonglong)uVar3 >> 0x20),0,0);
  iVar4 = *(int *)(param_1 + 4);
  uVar9 = *(ushort *)(param_1 + 0x50);
  iVar5 = *(int *)(*(int *)(iVar4 + 8) + 0x18);
  iVar6 = -88;
  if (iVar5 != 0) {
    iVar6 = (*(int (**)(int,int,int))iVar5)(iVar4,*(int *)(param_1 + 0xc),0x100 - (int)uVar9);
  }
  uVar7 = *(uint *)(param_1 + 0xc) + (uint)iVar6;
  *(uint *)(param_1 + 0xc) = uVar7;
  uVar8 = (uint)uVar9 + (uint)iVar6;
  *(ushort *)(param_1 + 0x50) = (ushort)uVar8;
  return (undefined4)uVar8;
}

/* ============================================================================
 * address:  0x0001cf62
 * name:     tailcall_nested_table_offset48_or_return_input
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_nested_table_offset48_or_return_input(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;

  iVar1 = *(int *)(*(int *)(param_1 + 8) + 0x48);
  if (iVar1 != 0) {
    return (*(undefined4 (**)(int,undefined4,undefined4))iVar1)(param_1,param_2,param_3);
  }
  return (undefined4)param_1;
}

/* ============================================================================
 * address:  0x0001cf6e
 * name:     tailcall_handler_selected_by_flag
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 tailcall_handler_selected_by_flag(int param_1,byte param_2,int param_3)

{
  uint uVar1;
  uint uVar2;
  int iVar2;

  uVar2 = param_2;
  uVar1 = 0;
  if (uVar2 < 0x20) {
    uVar1 = 1U << uVar2;
  }
  iVar2 = *(int *)(*(int *)(param_1 + 0x10));
  if ((uVar1 & iVar2) != 0) {
    param_3 = param_3 ^ 1;
  }
  if (param_3 != 0) {
    return (*(undefined4 (**)(int,uint,int))(*(int *)(param_1 + 8) + 0xc))
             (param_1,uVar1,param_3);
  }
  return (*(undefined4 (**)(int,uint,int))(*(int *)(param_1 + 8) + 0x10))
           (param_1,uVar1,param_3);
}

/* ============================================================================
 * address:  0x0001cf8e
 * name:     call_nested_table_offset20_then_optional_flag_dispatch
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_nested_table_offset20_then_optional_flag_dispatch(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;

  iVar1 = *(int *)param_1;
  iVar2 = *(int *)(*(int *)(iVar1 + 8) + 0x20);
  uVar3 = (undefined4)iVar1;
  if (iVar2 != 0) {
    uVar3 = (*(undefined4 (**)(int,undefined4,undefined4))iVar2)(iVar1,param_2,param_3);
  }
  iVar2 = *(int *)(param_1 + 0x10);
  if (iVar2 != 0) {
    return tailcall_handler_selected_by_flag(*(int *)iVar2,*(byte *)(iVar2 + 4),0);
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x0001cfb0
 * name:     dispatch_optional_flag_then_tailcall_offset40
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_optional_flag_then_tailcall_offset40(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined4 extraout_r1;
  undefined4 extraout_r2;

  iVar1 = *(int *)(param_1 + 0x14);
  if (iVar1 != 0) {
    tailcall_handler_selected_by_flag(*(int *)iVar1,*(byte *)(iVar1 + 4),1);
    param_2 = extraout_r1;
    param_3 = extraout_r2;
  }
  iVar1 = *(int *)(param_1 + 4);
  iVar2 = *(int *)(*(int *)(iVar1 + 8) + 0x28);
  if (iVar2 != 0) {
    return (*(undefined4 (**)(int,undefined4,undefined4))iVar2)(iVar1,param_2,param_3);
  }
  return (undefined4)iVar1;
}

/* ============================================================================
 * address:  0x0001cfd2
 * name:     call_offset44_handler_then_optional_flag_dispatch
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_offset44_handler_then_optional_flag_dispatch(int param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;

  iVar1 = *(int *)(param_1 + 4);
  uVar3 = (undefined4)iVar1;
  iVar2 = *(int *)(*(int *)(*(int *)iVar1 + 8) + 0x2c);
  if (iVar2 != 0) {
    uVar3 = (*(undefined4 (**)(int,undefined4,undefined4))iVar2)(iVar1,param_2,param_3);
  }
  iVar2 = *(int *)(param_1 + 0x14);
  if (iVar2 != 0) {
    return tailcall_handler_selected_by_flag(*(int *)iVar2,*(byte *)(iVar2 + 4),0);
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x0001cff4
 * name:     dispatch_table44_then_table40_table34_or_1cf0a
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_table44_then_table40_table34_or_1cf0a(undefined4 param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined4 uVar4;

  if (param_2 == 0) {
    return param_1;
  }
  iVar1 = *(int *)(param_2 + 4);
  iVar2 = *(int *)(iVar1 + 4);
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x44);
  if (iVar3 != 0) {
    uVar4 = (*(undefined4 (**)(int,int,undefined4))iVar3)(iVar2,param_2,param_3);
    if (uVar4 == 0) {
      return uVar4;
    }
  }
  uVar4 = tailcall_nested_table_offset40_or_minus88(iVar2,param_2,param_3);
  if (uVar4 == 0) {
    return uVar4;
  }
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x34);
  if (iVar3 != 0) {
    uVar4 = (*(undefined4 (**)(int,int,undefined4))iVar3)(iVar2,param_2,param_3);
    if (uVar4 == 0) {
      return uVar4;
    }
  }
  return start_timer_then_update_fields_from_table18_result(iVar1);
}

/* ============================================================================
 * address:  0x0001d02e
 * name:     dispatch_nested_callbacks_and_update_fields
 * size:     150 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 dispatch_nested_callbacks_and_update_fields(undefined4 param_1,int param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  ushort uVar5;
  uint uVar6;
  undefined4 uVar7;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 extraout_r1_00;
  undefined4 extraout_r2_00;
  undefined4 extraout_r1_01;
  undefined4 extraout_r2_01;
  undefined4 extraout_r1_02;
  undefined4 extraout_r2_02;
  undefined4 extraout_r1_03;
  undefined4 extraout_r2_03;
  undefined4 extraout_r1_04;
  undefined4 extraout_r2_04;
  undefined4 extraout_r1_05;
  undefined4 extraout_r2_05;
  int saved_descriptor;

  if (param_2 == 0) {
    return param_1;
  }
  saved_descriptor = param_2;
  iVar1 = *(int *)(saved_descriptor + 4);
  iVar2 = *(int *)iVar1;
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x44);
  if (iVar3 != 0) {
    uVar5 = (*(undefined4 (**)(int,int,undefined4))iVar3)(iVar2,param_2,param_3);
    if (uVar5 == 0) {
      return uVar5;
    }
    param_2 = (int)extraout_r1;
    param_3 = extraout_r2;
  }
  uVar5 = tailcall_nested_table_offset40_or_minus88(iVar2,param_2,param_3);
  param_2 = (int)extraout_r1_00;
  param_3 = extraout_r2_00;
  if (uVar5 == 0) {
    return uVar5;
  }
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x34);
  if (iVar3 != 0) {
    uVar7 = (*(undefined4 (**)(int,int,undefined4))iVar3)(iVar2,param_2,param_3);
    param_2 = (int)extraout_r1_01;
    param_3 = extraout_r2_01;
    if (uVar7 == 0) {
      goto LAB_0001d056;
    }
  }
  start_timer_then_update_fields_from_table18_result(iVar1);
  param_2 = (int)extraout_r1_02;
  param_3 = extraout_r2_02;
LAB_0001d056:
  iVar2 = *(int *)iVar1;
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x24);
  if (iVar3 != 0) {
    uVar5 = (*(undefined4 (**)(int,undefined4,undefined4))iVar3)(iVar2,param_2,param_3);
    if (uVar5 == 0) {
      return uVar5;
    }
    param_2 = (int)extraout_r1_03;
    param_3 = extraout_r2_03;
  }
  iVar4 = *(int *)(saved_descriptor + 4);
  iVar2 = *(int *)iVar4;
  uVar4 = *(ushort *)(iVar4 + 0x50);
  if (uVar4 != 0) {
    iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x14);
    iVar1 = *(int *)(iVar4 + 0xc);
    if (iVar3 == 0) {
      uVar5 = 0xffffffa8;
    }
    else {
      uVar5 = (*(undefined4 (**)(int,int,uint))iVar3)(iVar2,iVar1,(uint)uVar4);
    }
    uVar6 = (uint)uVar4 - (uint)uVar5;
    *(ushort *)(iVar4 + 0x50) = (ushort)uVar6;
    uVar6 = *(uint *)(iVar4 + 0xc) + (uint)uVar5;
    *(uint *)(iVar4 + 0xc) = uVar6;
    return uVar5;
  }
  param_3 = 0;
  iVar3 = *(int *)(*(int *)(iVar2 + 8) + 0x30);
  if (iVar3 != 0) {
    uVar5 = (*(undefined4 (**)(int,int,int))iVar3)(iVar2,param_2,0);
    if (uVar5 == 0) {
      return uVar5;
    }
    param_2 = (int)extraout_r1_04;
    param_3 = extraout_r2_04;
  }
  *(int *)(iVar4 + 0xc) = iVar4 + 0x52;
  call_nested_table_offset20_then_optional_flag_dispatch(iVar4,param_2,param_3);
  return dispatch_optional_flag_then_tailcall_offset40(iVar4,extraout_r1_05,extraout_r2_05);
}

/* ============================================================================
 * address:  0x0001d0c4
 * name:     load_field4_then_tailcall_1cfd2
 * size:     6 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 load_field4_then_tailcall_1cfd2(int param_1,undefined4 param_2,undefined4 param_3)

{
  return call_offset44_handler_then_optional_flag_dispatch(*(int *)(param_1 + 4),param_2,param_3);
}

/* ============================================================================
 * address:  0x0001d0ca
 * name:     load_field4_then_tailcall_1cfb0
 * size:     6 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 load_field4_then_tailcall_1cfb0(int param_1,undefined4 param_2,undefined4 param_3)

{
  return dispatch_optional_flag_then_tailcall_offset40(*(int *)(param_1 + 4),param_2,param_3);
}

/* ============================================================================
 * address:  0x0001d164
 * name:     copy_payload_append_crc16_and_notify
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 copy_payload_append_crc16_and_notify(int param_1)

{
  int iVar1;
  int iVar2;
  ushort uVar3;
  ushort uVar4;
  undefined4 extraout_r1;
  undefined4 extraout_r2;

  if (*(byte *)(param_1 + 12) != 0) {
    return 0xffffff7a;
  }
  iVar1 = *(int *)(param_1 + 4);
  *(byte *)(iVar1 + 0x52) = *(byte *)(param_1 + 0x164);
  *(byte *)(iVar1 + 0x53) = *(byte *)(param_1 + 0x165);
  uVar3 = *(ushort *)(param_1 + 0x162);
  copy_bytes(iVar1 + 0x54,(undefined1 *)(param_1 + 0x166),uVar3);
  uVar4 = crc16_reflect(0xa001,0xffff,(byte *)(iVar1 + 0x52),uVar3 + 2);
  *(ushort *)(param_1 + 0x262) = uVar4;
  *(byte *)(iVar1 + uVar3 + 0x54) = (byte)uVar4;
  *(byte *)(iVar1 + uVar3 + 0x55) = (byte)(uVar4 >> 8);
  *(ushort *)(iVar1 + 0x50) = uVar3 + 4;
  *(int *)(iVar1 + 12) = iVar1 + 0x52;
  call_offset44_handler_then_optional_flag_dispatch(iVar1,extraout_r1,extraout_r2);
  iVar1 = *(int *)(param_1 + 4);
  iVar2 = *(int *)(iVar1 + 16);
  if (iVar2 != 0) {
    tailcall_handler_selected_by_flag(*(int *)iVar2,*(byte *)(iVar2 + 4),1);
  }
  iVar2 = *(int *)(*(int *)(*(int *)iVar1 + 8) + 28);
  if (iVar2 != 0) {
    ((void (*)(void))iVar2)();
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001d1f0
 * name:     write_context_fields_and_increment_counter
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 write_context_fields_and_increment_counter(int param_1,undefined1 param_2)

{
  ushort uVar1;

  *(undefined1 *)(param_1 + 0x166) = param_2;
  uVar1 = *(ushort *)(param_1 + 0x26c);
  *(ushort *)(param_1 + 0x26c) = uVar1 + 1U;
  *(byte *)(param_1 + 0x165) = *(byte *)(param_1 + 0x165) | 0x80;
  *(undefined2 *)(param_1 + 0x162) = 1;
  /* Raw code leaves r0 unchanged; preserve the incoming context pointer. */
  return param_1;
}

/* ============================================================================
 * address:  0x0001d212
 * name:     zero_context_fields_268_26c_270
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 zero_context_fields_268_26c_270(int param_1)

{
  *(undefined4 *)(param_1 + 0x268) = 0;
  *(undefined4 *)(param_1 + 0x26c) = 0;
  *(undefined2 *)(param_1 + 0x270) = 0;
  /* Raw code leaves r0 unchanged; preserve the incoming context pointer. */
  return param_1;
}

/* ============================================================================
 * address:  0x0001d236
 * name:     arch_system_halt
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* arch_system_halt: raw Thumb is byte-exact for Zephyr's weak default
 * arch_system_halt(reason) (kernel/fatal.c) = inlined arch_irq_lock()
 * (mov r2,#32; mrs r3,BASEPRI; msr BASEPRI_MAX,r2; isb) followed by an
 * infinite self-branch loop, confirmed identical in both pinned Zephyr
 * tags (v2.7.0 3f826560.../v3.2.0 4256cd41...). Constant 0x20 is
 * Z_EXC_PRIO(_IRQ_PRIO_OFFSET) for a 3-priority-bit Cortex-M, not a free
 * parameter. The `reason` argument is unused (matches upstream: the body
 * never references it). Function never returns (FUNC_NORETURN); its sole
 * caller invoke_arch_system_halt_noreturn is a thin forwarding stub whose decompiled tail
 * (the pointer-copy loop Ghidra renders after this call) is a noreturn/
 * tail-call boundary artifact, not real control flow -- disregarded per
 * project precedent. */
void arch_system_halt(void)

{
  bool bVar1;
  uint uVar2;
  
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  do {
                    /* WARNING: Do nothing block with infinite loop */
  } while( true );
}

/* ============================================================================
 * address:  0x0001d248
 * name:     invoke_arch_system_halt_noreturn
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invoke_arch_system_halt_noreturn(void)

{
  arch_system_halt();
}

/* ============================================================================
 * address:  0x0001d24e
 * name:     thunk_fill_bytes_with_value
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

void thunk_fill_bytes_with_value(undefined1 *param_1,undefined1 param_2,int param_3)

{
  undefined1 *puVar1;
  
  puVar1 = param_1 + param_3;
  for (; param_1 != puVar1; param_1 = param_1 + 1) {
    *param_1 = param_2;
  }
  return;
}

/* ============================================================================
 * address:  0x0001d252
 * name:     thunk_copy_bytes
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

int thunk_copy_bytes(int param_1,undefined1 *param_2,int param_3)

{
  return copy_bytes(param_1,param_2,param_3);
}

/* ============================================================================
 * address:  0x0001d256
 * name:     sys_heap_init
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void sys_heap_init(undefined4 *param_1,int param_2,int param_3)

{
  short sVar1;
  undefined2 *puVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  
  param_1[3] = param_1 + 3;
  param_1[4] = param_1 + 3;
  puVar2 = (undefined2 *)(param_2 + 7U & 0xfffffff8);
  uVar4 = (param_2 + param_3 + -4 & 0xfffffff8U) - (int)puVar2;
  uVar5 = uVar4 >> 3;
  uVar3 = (0x24 - LZCOUNT(uVar5)) * 4 + 7U >> 3;
  *param_1 = puVar2;
  *(uint *)(puVar2 + 4) = uVar5;
  *(undefined4 *)(puVar2 + 6) = 0;
  fill_bytes_with_value(puVar2 + 8,0,(0x20 - LZCOUNT(uVar5)) * 4);
  puVar2[1] = (ushort)(uVar3 << 1) | 1;
  sVar1 = (short)uVar5 - (short)uVar3;
  *puVar2 = 0;
  puVar2[uVar3 * 4 + 1] = sVar1 * 2;
  puVar2[uVar3 * 4] = (short)uVar3;
  *(undefined2 *)((int)puVar2 + uVar4 + 2) = 0;
  *(short *)((int)puVar2 + uVar4) = sVar1;
  puVar2[uVar5 * 4 + 1] = puVar2[uVar5 * 4 + 1] | 1;
  free_list_add(puVar2,uVar3);
  return;
}

/* ============================================================================
 * address:  0x0001d268
 * name:     k_heap_aligned_alloc
 * size:     134 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_heap_aligned_alloc(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,int param_5,
                int param_6)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  int local_30;
  int iStack_2c;
  
  convert_relative_timeout_to_absolute_deadline(&local_30,param_2,param_5,param_6);
  iVar4 = iStack_2c;
  iVar3 = local_30;
  uVar5 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar5 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  while ((uVar6 = sys_heap_aligned_alloc(param_1,param_2,param_3), (int)uVar6 == 0 &&
         (param_5 != 0 || param_6 != 0))) {
    compute_remaining_ticks_until_deadline(&local_30,(int)((ulonglong)uVar6 >> 0x20),iVar3,iVar4);
    param_6 = iStack_2c;
    param_5 = local_30;
    z_pend_curr(param_1 + 0x14,uVar5,param_1 + 0xc);
    uVar5 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar5 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d2ee
 * name:     k_heap_alloc
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_heap_alloc(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  k_heap_aligned_alloc(param_1,4,param_2,param_4,param_3,param_4,param_3);
  return;
}

/* ============================================================================
 * address:  0x0001d302
 * name:     k_heap_free
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_heap_free(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 extraout_r2;
  undefined4 uVar4;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  sys_heap_free();
  iVar3 = z_unpend_all(param_1 + 0xc);
  if (iVar3 == 0) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar4);
    }
    InstructionSynchronizationBarrier(0xf);
    return;
  }
  reschedule(param_1 + 0x14,uVar4,extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x0001d368
 * name:     k_mem_slab_free
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_mem_slab_free(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 extraout_r2;
  undefined4 uVar4;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if ((*(int *)(param_1 + 0xc) == 0) && (iVar3 = z_unpend_first_thread(), iVar3 != 0)) {
    *(undefined4 *)(iVar3 + 0x8c) = 0;
    *(undefined4 **)(iVar3 + 0x14) = param_2;
    z_ready_thread();
    reschedule(param_1 + 8,uVar4,extraout_r2,param_4);
    return;
  }
  *param_2 = *(undefined4 *)(param_1 + 0xc);
  *(undefined4 **)(param_1 + 0xc) = param_2;
  *(int *)(param_1 + 0x18) = *(int *)(param_1 + 0x18) + -1;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d3b6
 * name:     arch_is_in_isr
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool arch_is_in_isr(void)

{
  bool bVar1;
  uint uVar2;
  
  uVar2 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar2 = getCurrentExceptionNumber();
    uVar2 = uVar2 & 0x1ff;
  }
  return uVar2 != 0;
}

/* ============================================================================
 * address:  0x0001d3c2
 * name:     return_minus88
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 return_minus88(void)

{
  return 0xffffffa8;
}

/* ============================================================================
 * address:  0x0001d3cc
 * name:     idle
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void idle(void)

{
  bool bVar1;
  uint uVar2;
  
  do {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    arch_cpu_idle();
  } while( true );
}

/* ============================================================================
 * address:  0x0001d3e4
 * name:     set_thread_priority_and_requeue_in_ready_list
 * size:     150 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 set_thread_priority_and_requeue_in_ready_list(int *param_1,int param_2)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 *puVar5;
  undefined4 uVar6;
  int iVar7;
  undefined4 *puVar8;
  undefined4 *puVar9;
  undefined4 uVar10;
  undefined8 uVar11;
  
  if (*(char *)((int)param_1 + 0xe) == param_2) {
    return 0;
  }
  uVar10 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar10 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  if (((*(byte *)((int)param_1 + 0xd) & 0x1f) == 0) && (param_1[6] == 0)) {
    *(byte *)((int)param_1 + 0xd) = *(byte *)((int)param_1 + 0xd) & 0x7f;
    uVar11 = sys_dlist_remove();
    iVar3 = DAT_00014674;
    iVar7 = (int)((ulonglong)uVar11 >> 0x20);
    iVar4 = (int)uVar11;
    *(byte *)(iVar4 + 0xd) = *(byte *)(iVar4 + 0xd) | 0x80;
    *(char *)(iVar4 + 0xe) = (char)((ulonglong)uVar11 >> 0x20);
    puVar8 = (undefined4 *)(iVar3 + 0x1c);
    puVar9 = (undefined4 *)0x0;
    if ((undefined4 *)*puVar8 != puVar8) {
      puVar9 = (undefined4 *)*puVar8;
    }
    puVar5 = *(undefined4 **)(iVar3 + 0x20);
    for (; puVar9 != (undefined4 *)0x0; puVar9 = (undefined4 *)*puVar9) {
      if ((iVar7 != *(char *)((int)puVar9 + 0xe)) && (iVar7 < *(char *)((int)puVar9 + 0xe))) {
        puVar8 = (undefined4 *)puVar9[1];
        *param_1 = (int)puVar9;
        param_1[1] = (int)puVar8;
        *puVar8 = param_1;
        puVar9[1] = param_1;
        goto LAB_00014660;
      }
      if (puVar5 == puVar9) break;
    }
    *param_1 = (int)puVar8;
    param_1[1] = (int)puVar5;
    *puVar5 = param_1;
    *(int **)(iVar3 + 0x20) = param_1;
LAB_00014660:
    update_cache(1);
    uVar6 = 1;
  }
  else {
    uVar6 = 0;
    *(char *)((int)param_1 + 0xe) = (char)param_2;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar10);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar6;
}

/* ============================================================================
 * address:  0x0001d3f4
 * name:     z_impl_k_mutex_init
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void z_impl_k_mutex_init(int param_1)

{
  *(int *)param_1 = param_1;
  *(int *)(param_1 + 4) = param_1;
  *(undefined4 *)(param_1 + 8) = 0;
  *(undefined4 *)(param_1 + 0xc) = 0;
  return;
}

/* ============================================================================
 * address:  0x0001d402
 * name:     z_impl_k_sem_init
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 z_impl_k_sem_init(int param_1,uint param_2,uint param_3)

{
  if ((param_3 != 0) && (param_2 <= param_3)) {
    *(uint *)(param_1 + 8) = param_2;
    *(uint *)(param_1 + 0xc) = param_3;
    *(int *)param_1 = param_1;
    *(int *)(param_1 + 4) = param_1;
    *(int *)(param_1 + 0x10) = param_1 + 0x10;
    *(int *)(param_1 + 0x14) = param_1 + 0x10;
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x0001d422
 * name:     flag_test_and_clear
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint flag_test_and_clear(uint *param_1,uint param_2)

{
  uint uVar1;
  
  uVar1 = *param_1;
  *param_1 = uVar1 & ~(1 << (param_2 & 0xff));
  return uVar1 >> (param_2 & 0xff) & 1;
}

/* ============================================================================
 * address:  0x0001d438
 * name:     unschedule_locked
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool unschedule_locked(int param_1)

{
  bool bVar1;
  int iVar2;
  
  iVar2 = flag_test_and_clear(param_1 + 0xc,3);
  bVar1 = false;
  if (iVar2 != 0) {
    iVar2 = z_abort_timeout(param_1 + 0x10);
    bVar1 = iVar2 == 0;
  }
  return bVar1;
}

/* ============================================================================
 * address:  0x0001d456
 * name:     notify_queue_locked
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool notify_queue_locked(int param_1)

{
  if (param_1 != 0) {
    return z_sched_wake((int *)(param_1 + 0xe0),0,0);
  }
  return false;
}

/* ============================================================================
 * address:  0x0001d464
 * name:     cancel_async_locked
 * size:     102 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint cancel_async_locked(undefined4 *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  uint uVar3;
  undefined4 *puVar4;
  undefined4 uVar5;
  uint uVar6;
  int iVar7;
  undefined4 *puVar8;
  
  uVar6 = param_1[3];
  if (-1 < (int)(uVar6 << 0x1e)) {
    iVar7 = param_1[2];
    iVar2 = flag_test_and_clear(param_1 + 3,2);
    if (iVar2 != 0) {
      puVar1 = *(undefined4 **)(iVar7 + 0xd8);
      puVar8 = (undefined4 *)((uVar6 & 3) >> 1);
      while (puVar4 = puVar1, puVar4 != (undefined4 *)0x0) {
        if (param_1 == puVar4) {
          uVar5 = *param_1;
          if (puVar8 == (undefined4 *)0x0) {
            *(undefined4 *)(iVar7 + 0xd8) = uVar5;
            if (param_1 == *(undefined4 **)(iVar7 + 0xdc)) {
              *(undefined4 *)(iVar7 + 0xdc) = uVar5;
            }
          }
          else {
            *puVar8 = uVar5;
            if (param_1 == *(undefined4 **)(iVar7 + 0xdc)) {
              *(undefined4 **)(iVar7 + 0xdc) = puVar8;
            }
          }
          *param_1 = 0;
          break;
        }
        puVar8 = puVar4;
        puVar1 = (undefined4 *)*puVar4;
      }
    }
  }
  uVar3 = param_1[3] & 0xf;
  uVar6 = 0;
  if (uVar3 != 0) {
    param_1[3] = param_1[3] | 2;
    uVar6 = uVar3 | 2;
  }
  return uVar6;
}

/* ============================================================================
 * address:  0x0001d4ca
 * name:     work_timeout
 * size:     62 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void work_timeout(int param_1,undefined4 param_2,undefined4 param_3)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 local_14;
  
  uVar4 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar4 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  local_14 = 0;
  iVar3 = flag_test_and_clear(param_1 + -4,3);
  if (iVar3 != 0) {
    local_14 = *(undefined4 *)(param_1 + 0x18);
    submit_to_queue_locked(param_1 + -0x10,&local_14);
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  return;
}

/* ============================================================================
 * address:  0x0001d508
 * name:     k_work_init
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_work_init(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  fill_bytes_with_value(param_1,0,0x10,param_4,param_4);
  *(undefined4 *)(param_1 + 4) = param_2;
  return;
}

/* ============================================================================
 * address:  0x0001d51a
 * name:     z_work_submit_to_queue
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_work_submit_to_queue(undefined4 param_1,undefined4 param_2)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  uint uVar5;
  undefined4 local_c;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  local_c = param_1;
  uVar5 = submit_to_queue_locked((undefined4 *)param_2,(int *)&local_c);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return (int)uVar5;
}

/* ============================================================================
 * address:  0x0001d542
 * name:     k_work_submit_to_queue
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int k_work_submit_to_queue(undefined4 param_1,undefined4 param_2)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = z_work_submit_to_queue(param_1,param_2);
  if (0 < iVar3) {
    uVar4 = 0;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      uVar4 = getBasePriority();
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
      setBasePriority(0x20);
    }
    InstructionSynchronizationBarrier(0xf);
    arch_irq_unlock(uVar4);
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x0001d564
 * name:     k_work_cancel
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint k_work_cancel(undefined4 *param_1)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  uint result;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  result = cancel_async_locked(param_1);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return result;
}

/* ============================================================================
 * address:  0x0001d584
 * name:     k_work_init_delayable
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void k_work_init_delayable(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  fill_bytes_with_value(param_1,0,0x30,param_4,param_4);
  *(undefined4 *)(param_1 + 4) = param_2;
  *(undefined4 *)(param_1 + 0xc) = 0x100;
  return;
}

/* ============================================================================
 * address:  0x0001d59c
 * name:     cancel_delayable_async_locked
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint cancel_delayable_async_locked(undefined4 param_1)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  
  uVar3 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar3 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  unschedule_locked((int)param_1);
  uVar2 = cancel_async_locked((undefined4 *)param_1);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar3);
  }
  InstructionSynchronizationBarrier(0xf);
  return uVar2;
}

/* ============================================================================
 * address:  0x0001d5c4
 * name:     sys_dlist_remove
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void sys_dlist_remove(int *param_1)

{
  int *piVar1;
  int iVar2;
  
  iVar2 = *param_1;
  piVar1 = (int *)param_1[1];
  *piVar1 = iVar2;
  *(int **)(iVar2 + 4) = piVar1;
  *param_1 = 0;
  param_1[1] = 0;
  return;
}

/* ============================================================================
 * address:  0x0001d5d4
 * name:     unpend_thread_no_timeout
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void unpend_thread_no_timeout(void)

{
  int iVar1;
  
  iVar1 = sys_dlist_remove();
  *(byte *)(iVar1 + 0xd) = *(byte *)(iVar1 + 0xd) & 0xfd;
  *(undefined4 *)(iVar1 + 8) = 0;
  return;
}

/* ============================================================================
 * address:  0x0001d5e8
 * name:     z_sched_prio_cmp
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_sched_prio_cmp(int param_1,int param_2)

{
  int iVar1;
  
  if ((int)*(char *)(param_1 + 0xe) == (int)*(char *)(param_2 + 0xe)) {
    iVar1 = 0;
  }
  else {
    iVar1 = (int)*(char *)(param_2 + 0xe) - (int)*(char *)(param_1 + 0xe);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001d5fa
 * name:     add_to_waitq_locked
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void add_to_waitq_locked(int *param_1,int *param_2)

{
  int *piVar1;
  int *piVar2;
  
  clear_negative_priority_flag_dequeue_and_update_cache();
  *(byte *)((int)param_1 + 0xd) = *(byte *)((int)param_1 + 0xd) | 2;
  if (param_2 != (int *)0x0) {
    param_1[2] = (int)param_2;
    piVar2 = (int *)*param_2;
    if (param_2 != piVar2) {
      for (; piVar2 != (undefined4 *)0x0; piVar2 = (int *)*piVar2) {
        if ((*(char *)((int)param_1 + 0xe) != *(char *)((int)piVar2 + 0xe)) &&
           (*(char *)((int)param_1 + 0xe) < *(char *)((int)piVar2 + 0xe))) {
          piVar1 = (int *)piVar2[1];
          *param_1 = (int)piVar2;
          param_1[1] = (int)piVar1;
          *piVar1 = (int)param_1;
          piVar2[1] = (int)param_1;
          return;
        }
        if (piVar2 == (undefined4 *)param_2[1]) break;
      }
    }
    piVar2 = (int *)param_2[1];
    *param_1 = (int)param_2;
    param_1[1] = (int)piVar2;
    *piVar2 = (int)param_1;
    param_2[1] = (int)param_1;
  }
  return;
}

/* ============================================================================
 * address:  0x0001dc80
 * name:     register_matching_event_and_abort_timeout
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 register_matching_event_and_abort_timeout(int param_1,int *param_2)

{
  uint uVar1;
  
  uVar1 = param_2[1] & *(uint *)(param_1 + 0x68);
  if (*(int *)(param_1 + 0x6c) << 0x1f < 0) {
    if (*(uint *)(param_1 + 0x68) != uVar1) {
      return 0;
    }
  }
  else if (uVar1 == 0) {
    return 0;
  }
  *(undefined1 *)(param_1 + 0x70) = 1;
  *(int *)(param_1 + 100) = *param_2;
  *param_2 = param_1;
  z_abort_timeout(param_1 + 0x18);
  return 0;
}

/* ============================================================================
 * address:  0x0001dcb0
 * name:     swap_flag_and_notify_waiters_via_list_iteration
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 swap_flag_and_notify_waiters_via_list_iteration(int param_1,undefined4 param_2)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  int local_28;
  undefined4 local_24;
  undefined4 uStack_20;
  
  uVar3 = DAT_00014ee0;
  uStack_20 = 0xffffffff;
  local_28 = 0;
  uVar7 = 0;
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    uVar7 = getBasePriority();
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if ((bVar1) && (uVar2 = getBasePriority(), uVar2 == 0 || 0x20 < uVar2)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  uVar6 = *(undefined4 *)(param_1 + 8);
  *(undefined4 *)(param_1 + 8) = param_2;
  local_24 = param_2;
  iterate_singly_linked_list_with_callback_under_lock(param_1,uVar3,&local_28);
  iVar4 = local_28;
  while (iVar4 != 0) {
    *(undefined4 *)(iVar4 + 0x8c) = 0;
    *(undefined4 *)(iVar4 + 0x68) = param_2;
    iVar5 = *(int *)(iVar4 + 100);
    clear_timeout_flag_and_unpend_if_conditions_met(iVar4,0);
    iVar4 = iVar5;
  }
  reschedule(param_1 + 0xc,uVar7);
  return uVar6;
}

/* ============================================================================
 * address:  0x0001dcb8
 * name:     shift_r2_left_once_then_tailcall_k_event_wait_internal
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint shift_r2_left_once_then_tailcall_k_event_wait_internal(int param_1,uint param_2,uint param_3,
                 undefined4 param_4,uint param_5,uint param_6)

{
  return k_event_wait_internal(param_1,param_2,param_3 << 1,param_4,param_5,param_6);
}

/* ============================================================================
 * address:  0x0001dcbe
 * name:     return_r0_unchanged
 * size:     2 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint return_r0_unchanged(uint incoming_r0)

{
  return incoming_r0;
}

/* ============================================================================
 * address:  0x0001dcc0
 * name:     wait_for_sufficient_range_then_copy_bytes
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void wait_for_sufficient_range_then_copy_bytes(undefined4 param_1,undefined4 param_2,uint param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  uint extraout_r2;
  undefined8 uVar3;
  
  uVar3 = CONCAT44(param_2,param_1);
  if (param_3 <= param_4) goto LAB_0001dcca;
LAB_0001dcc6:
  do {
    uVar3 = set_base_priority_zero_then_software_interrupt_2();
    param_3 = extraout_r2;
LAB_0001dcca:
    uVar2 = (uint)((ulonglong)uVar3 >> 0x20);
    uVar1 = (uint)uVar3;
    if (uVar2 <= uVar1) {
      if (uVar1 < uVar2 + param_3) goto LAB_0001dcc6;
      if (uVar2 != uVar1) goto LAB_0001dcde;
    }
    if (uVar1 + param_3 <= uVar2) {
LAB_0001dcde:
      copy_bytes();
      return;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x0001dce6
 * name:     compare_byte_ranges
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int compare_byte_ranges(byte *param_1,int param_2,int param_3)

{
  byte *pbVar1;
  byte *pbVar2;
  
  pbVar1 = (byte *)(param_2 + -1);
  pbVar2 = param_1 + param_3;
  while( true ) {
    if (param_1 == pbVar2) {
      return 0;
    }
    pbVar1 = pbVar1 + 1;
    if ((uint)*param_1 != (uint)*pbVar1) break;
    param_1 = param_1 + 1;
  }
  return (uint)*param_1 - (uint)*pbVar1;
}

/* ============================================================================
 * address:  0x0001dd06
 * name:     find_character_in_string
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char * find_character_in_string(char *param_1,char param_2)

{
  char *pcVar1;
  
  do {
    pcVar1 = param_1;
    if (*pcVar1 == '\0') {
      if (param_2 != '\0') {
        pcVar1 = (char *)0x0;
      }
      return pcVar1;
    }
    param_1 = pcVar1 + 1;
  } while (*pcVar1 != param_2);
  return pcVar1;
}

/* ============================================================================
 * address:  0x0001dd20
 * name:     count_initial_chars_present_in_set
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int count_initial_chars_present_in_set(char *param_1,int param_2)

{
  char *pcVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar1 = param_1;
  while( true ) {
    pcVar3 = pcVar1;
    if (*pcVar3 == '\0') break;
    pcVar2 = (char *)(param_2 + -1);
    while( true ) {
      pcVar2 = pcVar2 + 1;
      pcVar1 = pcVar3 + 1;
      if (*pcVar2 == '\0') break;
      if (*pcVar2 == *pcVar3) goto LAB_0001dd3e;
    }
  }
LAB_0001dd3e:
  return (int)pcVar3 - (int)param_1;
}

/* ============================================================================
 * address:  0x0001dd42
 * name:     compare_strings_with_limit
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int compare_strings_with_limit(byte *param_1,int param_2,int param_3)

{
  byte *pbVar1;
  int iVar2;
  byte *pbVar3;
  uint uVar4;
  
  if (param_3 == 0) {
    iVar2 = 0;
  }
  else {
    pbVar3 = (byte *)(param_2 + -1);
    pbVar1 = param_1;
    do {
      uVar4 = (uint)*pbVar1;
      pbVar3 = pbVar3 + 1;
      if ((uVar4 != *pbVar3) || (pbVar1 + 1 == param_1 + param_3)) break;
      pbVar1 = pbVar1 + 1;
    } while (uVar4 != 0);
    iVar2 = uVar4 - *pbVar3;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001dd66
 * name:     copy_string_and_zero_fill_remaining
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char * copy_string_and_zero_fill_remaining(char *param_1,int param_2,int param_3)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  char *pcVar4;
  
  pcVar4 = (char *)(param_2 + -1);
  pcVar2 = param_1;
  do {
    pcVar3 = pcVar2;
    if (param_3 == 0) break;
    pcVar4 = pcVar4 + 1;
    cVar1 = *pcVar4;
    param_3 = param_3 + -1;
    pcVar3 = pcVar2 + 1;
    *pcVar2 = cVar1;
    pcVar2 = pcVar3;
  } while (cVar1 != '\0');
  fill_bytes_with_value(pcVar3,0);
  return param_1;
}

/* ============================================================================
 * address:  0x0001dd86
 * name:     count_initial_chars_absent_from_set
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int count_initial_chars_absent_from_set(char *param_1,int param_2)

{
  char *pcVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar1 = param_1;
  while( true ) {
    pcVar3 = pcVar1;
    if (*pcVar3 == '\0') break;
    pcVar2 = (char *)(param_2 + -1);
    do {
      pcVar2 = pcVar2 + 1;
      if (*pcVar2 == '\0') goto LAB_0001dda2;
      pcVar1 = pcVar3 + 1;
    } while (*pcVar2 != *pcVar3);
  }
LAB_0001dda2:
  return (int)pcVar3 - (int)param_1;
}

/* ============================================================================
 * address:  0x0001dda6
 * name:     call_optional_callback_at_offset0c
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 call_optional_callback_at_offset0c(int param_1)

{
  undefined4 uVar1;
  
  if (*(code **)(param_1 + 0xc) != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001ddaa. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(param_1 + 0xc))();
    return uVar1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001ddb0
 * name:     convert_uint_to_digit_string_by_base
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void convert_uint_to_digit_string_by_base(uint param_1,char *param_2,uint param_3)

{
  bool bVar1;
  char cVar2;
  char cVar3;
  uint uVar4;
  
  if ((int)(param_3 << 0x16) < 0) {
    param_3 = param_3 & 0xfffffdff;
    cVar2 = '\a';
  }
  else {
    cVar2 = '\'';
  }
  do {
    uVar4 = param_1 - param_3 * (param_1 / param_3);
    cVar3 = (char)uVar4;
    if (9 < (uVar4 & 0xff)) {
      cVar3 = cVar3 + cVar2;
    }
    *param_2 = cVar3 + '0';
    bVar1 = param_3 <= param_1;
    param_2 = param_2 + 1;
    param_1 = param_1 / param_3;
  } while (bVar1);
  return;
}

/* ============================================================================
 * address:  0x0001dde8
 * name:     call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(void *param_1,int *param_2)

{
  int iVar1;
  
  iVar1 = atomic_decrement_resource_count_or_initialize((ushort *)param_1);
  if (iVar1 >= 0) *param_2 = *param_2 + 1;
  return iVar1;
}

/* ============================================================================
 * address:  0x0001ddfc
 * name:     store_value_by_width_flags
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_value_by_width_flags(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 ushort param_5)

{
  if ((param_5 & 1) == 0) {
    if ((param_5 & 0x10) != 0) {
      *(char *)param_1 = (char)param_3;
      return;
    }
    if ((param_5 & 8) != 0) {
      *param_1 = param_3;
      param_1[1] = param_4;
      return;
    }
    if ((-1 < (int)((uint)param_5 << 0x1d)) && ((int)((uint)param_5 << 0x1a) < 0)) {
      *(short *)param_1 = (short)param_3;
      return;
    }
    *param_1 = param_3;
  }
  return;
}

/* ============================================================================
 * address:  0x0001de2c
 * name:     release_slot_and_decrement_counter_if_claim_succeeded
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw: mov r4,r2 (saves param_3 pointer); bl 0x1df80 (passes param_1/param_2
 * through unchanged in r0/r1); if result >= 0, decrement *param_3. */

void release_slot_and_decrement_counter_if_claim_succeeded
               (undefined4 param_1,undefined4 param_2,int *param_3)

{
  int iVar1;
  
  iVar1 = atomic_claim_counter_slot_if_flag_bit0_set(param_1,param_2);
  if (-1 < iVar1) {
    *param_3 = *param_3 + -1;
  }
  return;
}

/* ============================================================================
 * address:  0x0001de42
 * name:     retry_claim_until_non_retryable_then_release
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int retry_claim_until_non_retryable_then_release(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  
  do {
    iVar1 = call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status(param_1,param_2);
    if (iVar1 < 0) {
      return iVar1;
    }
  } while ((iVar1 - 9U < 5) || (iVar1 == 0x20));
  release_slot_and_decrement_counter_if_claim_succeeded(iVar1,param_1,param_2);
  return iVar1;
}

/* ============================================================================
 * address:  0x0001de6c
 * name:     bounded_memchr
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char * bounded_memchr(char *param_1,char param_2,int param_3)

{
  char *pcVar1;
  char *pcVar2;
  
  pcVar1 = param_1;
  do {
    pcVar2 = pcVar1;
    if (pcVar2 == param_1 + param_3) {
      return (char *)0x0;
    }
    pcVar1 = pcVar2 + 1;
  } while (*pcVar2 != param_2);
  return pcVar2;
}

/* ============================================================================
 * address:  0x0001df80
 * name:     atomic_claim_counter_slot_if_flag_bit0_set
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 178: fixed a decompiler misrecognition of ldaexh/stlexh (load/
 * store-exclusive half-word with acquire/release semantics), the same bug
 * class fixed for the word-sized LDAEX/STLEX forms in Round 162. The old
 * 18-byte claim cut off mid-instruction, right at the first ldaexh, and
 * Ghidra emitted a bogus halt_baddata() for the undecoded remainder.
 * Real extent is 50 bytes, ending cleanly with bx lr immediately before
 * the already-cataloged get_fpscr_rounding_mode_bits at 0x1dfb2. */

undefined4 atomic_claim_counter_slot_if_flag_bit0_set(uint param_1,int param_2)

{
  byte bVar1;
  ushort uVar2;
  uint uVar3;
  undefined4 uVar4;

  bVar1 = *(byte *)(param_2 + 2);
  if ((bVar1 & 1) == 0) {
    return 0xffffffff;
  }
  uVar3 = param_1 + 1;
  if (uVar3 == 0) {
    return 0xffffffff;
  }
  do {
    uVar2 = __ldaex((ushort *)param_2);
    if (uVar2 != 0) {
      return 0xffffffff;
    }
    uVar4 = __stlex((ushort)uVar3, (ushort *)param_2);
  } while (uVar4 != 0);
  bVar1 = *(byte *)(param_2 + 2);
  bVar1 = bVar1 & ~8;
  *(byte *)(param_2 + 2) = bVar1;
  return param_1 & 0xff;
}

/* ============================================================================
 * address:  0x0001dfb2
 * name:     get_fpscr_rounding_mode_bits
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint get_fpscr_rounding_mode_bits(void)

{
  uint in_fpscr;
  
  return in_fpscr & 0xc00000;
}

/* ============================================================================
 * address:  0x0001dfbc
 * name:     read_u32_at_0x20007588
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_at_0x20007588(void)

{
  return *DAT_0001dfc4;
}

