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
 * (bucket 0x00012000-0x00013fff). */

/* ============================================================================
 * address:  0x000120dc
 * name:     lfs_dir_orphaningcommit
 * size:     770 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_dir_orphaningcommit(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  undefined4 extraout_r2;
  undefined4 extraout_r2_00;
  int *piVar7;
  undefined4 *puVar8;
  undefined4 local_88;
  undefined4 local_84;
  undefined1 local_80 [8];
  uint local_78;
  undefined4 *local_74;
  uint local_70;
  undefined4 *local_6c;
  undefined4 local_68;
  undefined4 uStack_64;
  undefined4 uStack_60;
  undefined4 uStack_5c;
  undefined4 local_58;
  uint uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 local_48;
  undefined4 local_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 local_38;
  uint uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  
  for (piVar7 = *(int **)(param_1 + 0x28); piVar7 != (int *)0x0; piVar7 = (int *)*piVar7) {
    if ((((piVar7 + 2 != param_2) && (iVar5 = lfs_pair_cmp(piVar7 + 2,param_2), iVar5 == 0)) &&
        (*(char *)((int)piVar7 + 6) == '\x01')) &&
       ((piVar7[0xc] << 0xb < 0 && (*(uint *)(*(int *)(param_1 + 0x68) + 0x28) < (uint)piVar7[0xb]))
       )) {
      piVar7[0xf] = piVar7[0xd];
      *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
      uVar4 = lfs_file_relocate(param_1,piVar7);
      if (uVar4 != 0) {
        return uVar4;
      }
      piVar7[0xc] = piVar7[0xc] & 0xffefffff;
      uVar4 = lfs_file_flush(param_1,piVar7);
      if (uVar4 != 0) {
        return uVar4;
      }
    }
  }
  local_88 = *param_2;
  local_84 = param_2[1];
  local_68 = *param_2;
  uStack_64 = param_2[1];
  uStack_60 = param_2[2];
  uStack_5c = param_2[3];
  local_58 = param_2[4];
  uStack_54 = param_2[5];
  uStack_50 = param_2[6];
  uStack_4c = param_2[7];
  uVar4 = lfs_dir_relocatingcommit(param_1,&local_68,param_2,param_3,param_4,&local_48);
  if ((int)uVar4 < 0) {
    return uVar4;
  }
  iVar5 = lfs_pair_cmp(param_2,&local_88);
  if (iVar5 == 0) {
    *param_2 = local_68;
    param_2[1] = uStack_64;
    param_2[2] = uStack_60;
    param_2[3] = uStack_5c;
    param_2[4] = local_58;
    param_2[5] = uStack_54;
    param_2[6] = uStack_50;
    param_2[7] = uStack_4c;
  }
  if (uVar4 == 2) {
    uVar4 = lfs_dir_getgstate(param_1,param_2,param_1 + 0x48);
    if (uVar4 != 0) {
      return uVar4;
    }
    local_88 = local_48;
    local_84 = local_44;
    local_78 = DAT_000123e0 | (*(byte *)((int)param_2 + 0x17) + 0x600) * 0x100000;
    local_74 = param_2 + 6;
    uVar4 = lfs_dir_relocatingcommit(param_1,&local_48,&local_88,&local_78,1,0);
    if ((int)uVar4 < 0) {
      return uVar4;
    }
    local_68 = local_48;
    uStack_64 = local_44;
    uStack_60 = uStack_40;
    uStack_5c = uStack_3c;
    local_58 = local_38;
    uStack_54 = uStack_34;
    uStack_50 = uStack_30;
    uStack_4c = uStack_2c;
  }
  bVar1 = false;
LAB_000121a4:
  if (uVar4 == 1) {
    do {
      iVar5 = lfs_pair_cmp(&local_88,param_1 + 0x20);
      uVar2 = uStack_64;
      if (iVar5 == 0) {
        *(undefined4 *)(param_1 + 0x20) = local_68;
        *(undefined4 *)(param_1 + 0x24) = uStack_64;
      }
      for (puVar8 = *(undefined4 **)(param_1 + 0x28); puVar8 != (undefined4 *)0x0;
          puVar8 = (undefined4 *)*puVar8) {
        iVar5 = lfs_pair_cmp(&local_88,puVar8 + 2);
        if (iVar5 == 0) {
          puVar8[2] = extraout_r2;
          puVar8[3] = uVar2;
        }
        if ((*(char *)((int)puVar8 + 6) == '\x02') &&
           (iVar5 = lfs_pair_cmp(&local_88,puVar8 + 0xb), iVar5 == 0)) {
          puVar8[0xb] = extraout_r2_00;
          puVar8[0xc] = uVar2;
        }
      }
      uVar4 = lfs_fs_parent(param_1,&local_88,&local_48);
      if ((int)uVar4 < 0) {
        if (uVar4 != 0xfffffffe) {
          return uVar4;
        }
        iVar5 = 0;
        goto LAB_00012306;
      }
      uVar6 = lfs_fs_preporphans(param_1,1);
      if (uVar6 != 0) {
        return uVar6;
      }
      iVar5 = lfs_gstate_hasmovehere(param_1 + 0x30,&local_48);
      uVar3 = local_44;
      uVar2 = local_48;
      if (iVar5 == 0) {
LAB_00012294:
        local_78 = 0;
      }
      else {
        uVar6 = (*(uint *)(param_1 + 0x30) & 0xfffff) >> 10;
        *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) & 0x800003ff;
        *(undefined4 *)(param_1 + 0x34) = 0;
        *(undefined4 *)(param_1 + 0x38) = 0;
        if (uVar6 < (uVar4 & 0xfffff) >> 10) {
          uVar4 = uVar4 - 0x400;
        }
        else if (uVar6 == 0x3ff) goto LAB_00012294;
        local_78 = DAT_000123e4 | uVar6 << 10;
      }
      local_74 = (undefined4 *)0x0;
      local_70 = uVar4;
      local_6c = &local_68;
      uVar4 = lfs_dir_relocatingcommit(param_1,&local_48,local_80,&local_78,2,0);
      if ((int)uVar4 < 0) {
        return uVar4;
      }
      if (uVar4 != 1) goto LAB_00012334;
      local_68 = local_48;
      uStack_64 = local_44;
      uStack_60 = uStack_40;
      uStack_5c = uStack_3c;
      local_58 = local_38;
      uStack_54 = uStack_34;
      uStack_50 = uStack_30;
      uStack_4c = uStack_2c;
      local_88 = uVar2;
      local_84 = uVar3;
      bVar1 = true;
    } while( true );
  }
LAB_0001231a:
  if (bVar1) {
    uVar4 = 3;
  }
  else {
    uVar4 = 0;
  }
  return uVar4;
LAB_00012334:
  iVar5 = 1;
LAB_00012306:
  uVar4 = lfs_fs_pred(param_1,&local_88,&local_48);
  if (uVar4 != 0) {
    if (uVar4 != 0xfffffffe) {
      return uVar4;
    }
    goto LAB_0001231a;
  }
  if (((*(uint *)(param_1 + 0x30) & 0x3ff) != 0) &&
     (uVar4 = lfs_fs_preporphans(param_1,-iVar5), uVar4 != 0)) {
    return uVar4;
  }
  iVar5 = lfs_gstate_hasmovehere(param_1 + 0x30,&local_48);
  if (iVar5 != 0) {
    uVar4 = (*(uint *)(param_1 + 0x30) & 0xfffff) >> 10;
    *(uint *)(param_1 + 0x30) = *(uint *)(param_1 + 0x30) & 0x800003ff;
    *(undefined4 *)(param_1 + 0x34) = 0;
    *(undefined4 *)(param_1 + 0x38) = 0;
    if (uVar4 != 0x3ff) {
      local_78 = DAT_000123e4 | uVar4 << 10;
      goto LAB_00012358;
    }
  }
  local_78 = 0;
LAB_00012358:
  local_88 = local_48;
  local_84 = local_44;
  local_70 = DAT_000123e0 | ((uStack_34 >> 0x18) + 0x600) * 0x100000;
  local_74 = (undefined4 *)0x0;
  local_6c = &local_68;
  uVar4 = lfs_dir_relocatingcommit(param_1,&local_48,&local_88,&local_78,2,0);
  if ((int)uVar4 < 0) {
    return uVar4;
  }
  local_68 = local_48;
  uStack_64 = local_44;
  uStack_60 = uStack_40;
  uStack_5c = uStack_3c;
  local_58 = local_38;
  uStack_54 = uStack_34;
  uStack_50 = uStack_30;
  uStack_4c = uStack_2c;
  goto LAB_000121a4;
}

/* ============================================================================
 * address:  0x00012544
 * name:     lfs_fs_forceconsistency
 * size:     416 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_fs_forceconsistency(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  undefined4 uVar4;
  uint uVar5;
  undefined4 uVar6;
  int local_98;
  int local_94;
  uint local_90;
  int *local_8c;
  undefined4 uStack_88;
  int *local_84;
  undefined1 local_80 [20];
  undefined4 uStack_6c;
  int local_68;
  int local_64;
  undefined1 local_60 [20];
  uint uStack_4c;
  int iStack_48;
  int iStack_44;
  undefined1 auStack_40 [16];
  uint local_30;
  int iStack_2c;
  undefined1 auStack_28 [16];
  
  if ((*(uint *)(param_1 + 0x3c) >> 0x14 & 0x700) != 0) {
    iStack_2c = lfs_dir_fetch(param_1,auStack_28,param_1 + 0x40);
    uVar5 = DAT_000125a0;
    if (iStack_2c == 0) {
      *(undefined4 *)(param_1 + 0x38) = 0;
      *(uint *)(param_1 + 0x30) = uVar5 & *(uint *)(param_1 + 0x30);
      *(undefined4 *)(param_1 + 0x34) = 0;
      local_30 = DAT_000125a4 | *(uint *)(param_1 + 0x3c) & 0xffc00;
      iVar2 = lfs_dir_commit(param_1,auStack_28,&local_30,1);
      if (iVar2 == 0) goto LAB_000123e8;
    }
    return;
  }
LAB_000123e8:
  uVar1 = DAT_0001253c;
  if ((*(uint *)(param_1 + 0x30) & 0x3ff) == 0) {
    return;
  }
  uVar5 = 0;
  uVar6 = DAT_00012540;
  do {
    fill_bytes_with_value(local_80,0,0x1c);
    uStack_6c = CONCAT13(1,(undefined3)uStack_6c);
    local_64 = 1;
    do {
      while( true ) {
        iVar2 = lfs_pair_isnull(&local_68);
        if (iVar2 != 0) {
          uVar3 = (uint)*(byte *)(param_1 + 0x30);
          if (uVar5 <= *(byte *)(param_1 + 0x30)) {
            uVar3 = uVar5;
          }
          lfs_fs_preporphans(param_1,(int)(char)-(char)uVar3);
          return;
        }
        iVar2 = lfs_dir_fetch(param_1,local_60,&local_68);
        if (iVar2 != 0) {
          return;
        }
        if (uStack_6c._3_1_ == '\0') break;
LAB_00012512:
        uStack_6c = uStack_4c;
        local_68 = iStack_48;
        local_64 = iStack_44;
      }
      iVar2 = lfs_fs_parent(param_1,&local_68,auStack_40);
      if (iVar2 < 0) {
        if (iVar2 != -2) {
          return;
        }
        iVar2 = lfs_dir_getgstate(param_1,local_60,param_1 + 0x48);
        if (iVar2 != 0) {
          return;
        }
        local_90 = DAT_00012530 | ((uStack_4c >> 0x18) + 0x600) * 0x100000;
        local_8c = &iStack_48;
        uVar4 = 1;
      }
      else {
        iVar2 = lfs_dir_get(param_1,auStack_40,uVar1,iVar2,&local_98);
        if (iVar2 < 0) {
          return;
        }
        if (((local_98 == local_68) && (local_94 == local_64)) ||
           ((local_98 == local_64 && (local_68 == local_94)))) goto LAB_00012512;
        iVar2 = lfs_gstate_hasmovehere(param_1 + 0x30,local_80);
        if (iVar2 == 0) {
LAB_000124e0:
          local_90 = 0;
        }
        else {
          uVar3 = (*(uint *)(param_1 + 0x30) & 0xfffff) >> 10;
          *(uint *)(param_1 + 0x30) = DAT_00012534 & *(uint *)(param_1 + 0x30);
          *(undefined4 *)(param_1 + 0x34) = 0;
          *(undefined4 *)(param_1 + 0x38) = 0;
          if (uVar3 == 0x3ff) goto LAB_000124e0;
          local_90 = DAT_00012538 | uVar3 << 10;
        }
        local_8c = (int *)0x0;
        uVar4 = 2;
        uStack_88 = uVar6;
        local_84 = &local_98;
      }
      iVar2 = lfs_dir_orphaningcommit(param_1,local_80,&local_90,uVar4);
      if (iVar2 < 0) {
        return;
      }
      uVar5 = (uint)(char)((char)uVar5 + '\x01');
    } while (iVar2 != 3);
  } while( true );
}

/* ============================================================================
 * address:  0x000125a8
 * name:     lfs_dir_drop
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_dir_drop(uint param_1,undefined4 param_2,int param_3)

{
  int iVar1;
  uint local_18;
  int local_14;
  
  local_18 = param_1;
  local_14 = param_2;
  iVar1 = lfs_dir_getgstate(param_1,param_3,param_1 + 0x48);
  if (iVar1 == 0) {
    local_18 = DAT_000125e0 | (*(byte *)(param_3 + 0x17) + 0x600) * 0x100000;
    local_14 = param_3 + 0x18;
    lfs_dir_commit(param_1,param_2,&local_18,1);
  }
  return;
}

/* ============================================================================
 * address:  0x000125e4
 * name:     lfs_file_opencfg_
 * size:     556 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_file_opencfg_(int param_1,undefined4 *param_2,undefined4 param_3,uint param_4,undefined4 param_5
                 )

{
  undefined4 uVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  int *piVar5;
  uint uVar6;
  undefined4 *puVar7;
  undefined4 local_3c;
  uint local_38 [3];
  undefined4 uStack_2c;
  uint local_28;
  undefined4 uStack_24;
  
  local_3c = param_3;
  if (((param_4 & 2) != 0) && (uVar2 = lfs_fs_forceconsistency(), uVar2 != 0)) {
    return uVar2;
  }
  puVar7 = param_2 + 2;
  param_2[0x14] = param_5;
  param_2[0xc] = param_4;
  param_2[0xd] = 0;
  param_2[0xf] = 0;
  param_2[0x13] = 0;
  uVar2 = lfs_dir_find(param_1,puVar7,&local_3c,param_2 + 1);
  uVar1 = local_3c;
  if ((int)uVar2 < 0) {
    if ((uVar2 != 0xfffffffe) || (*(short *)(param_2 + 1) == 0x3ff)) goto LAB_00012654;
    *(undefined1 *)((int)param_2 + 6) = 1;
    *param_2 = *(undefined4 *)(param_1 + 0x28);
    *(undefined4 **)(param_1 + 0x28) = param_2;
    if ((param_4 & 0x100) == 0) goto LAB_00012654;
    uVar2 = string_length(local_3c);
    uVar6 = DAT_00012818;
    if (uVar2 <= *(uint *)(param_1 + 0x6c)) {
      uVar4 = (uint)*(ushort *)(param_2 + 1);
      local_38[0] = DAT_00012810 | uVar4 << 10;
      local_38[2] = uVar2 | uVar4 << 10 | 0x100000;
      local_28 = DAT_00012818 | uVar4 << 10;
      uStack_2c = uVar1;
      local_38[1] = 0;
      uStack_24 = 0;
      uVar2 = lfs_dir_commit(param_1,puVar7,local_38,3);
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
 * address:  0x00012820
 * name:     lfs_format
 * size:     182 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_format(int param_1)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  int local_68 [4];
  undefined4 local_58;
  undefined4 local_54;
  undefined4 local_50;
  undefined4 local_4c;
  undefined4 local_48;
  int iStack_44;
  undefined4 local_40;
  undefined4 local_3c;
  undefined4 local_38;
  int *local_34;
  undefined1 auStack_30 [22];
  undefined1 local_1a;
  
  iVar1 = lfs_init();
  if (iVar1 == 0) {
    fill_bytes_with_value(*(undefined4 *)(param_1 + 100),0,*(undefined4 *)(*(int *)(param_1 + 0x68) + 0x2c));
    iVar1 = *(int *)(param_1 + 0x68);
    *(undefined4 *)(param_1 + 0x54) = 0;
    uVar2 = *(uint *)(iVar1 + 0x20);
    uVar3 = *(int *)(iVar1 + 0x2c) * 8;
    if (uVar3 < uVar2 || uVar3 - uVar2 == 0) {
      *(uint *)(param_1 + 0x58) = uVar3;
    }
    else {
      *(uint *)(param_1 + 0x58) = uVar2;
    }
    *(undefined4 *)(param_1 + 0x5c) = 0;
    *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(iVar1 + 0x20);
    iVar1 = lfs_dir_alloc(param_1,auStack_30);
    if (iVar1 == 0) {
      local_68[2] = 0x20000;
      local_68[3] = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x1c);
      local_58 = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
      local_54 = *(undefined4 *)(param_1 + 0x6c);
      local_50 = *(undefined4 *)(param_1 + 0x70);
      local_4c = *(undefined4 *)(param_1 + 0x74);
      local_48 = DAT_000128d8;
      local_40 = DAT_000128dc;
      local_3c = DAT_000128e0;
      local_38 = DAT_000128e4;
      local_34 = local_68 + 2;
      iStack_44 = iVar1;
      iVar1 = lfs_dir_commit(param_1,auStack_30,&local_48,3);
      if (iVar1 == 0) {
        local_1a = 0;
        iVar1 = lfs_dir_commit(param_1,auStack_30,0,0);
        if (iVar1 == 0) {
          local_68[1] = 1;
          local_68[0] = iVar1;
          iVar1 = lfs_dir_fetch(param_1,auStack_30,local_68);
        }
      }
    }
    lfs_deinit(param_1);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000128e8
 * name:     lfs_mount
 * size:     320 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_mount(int param_1)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  int iVar5;
  uint uVar6;
  int local_64;
  undefined4 uStack_60;
  undefined4 local_5c;
  uint local_58;
  int local_54;
  int local_50;
  uint local_4c;
  uint local_48;
  uint local_44;
  undefined4 local_40;
  undefined4 local_3c;
  undefined1 auStack_28 [4];
  undefined4 local_24;
  
  iVar5 = lfs_init();
  if (iVar5 == 0) {
    fill_bytes_with_value(&local_40,0,0x1c);
    uVar4 = DAT_00012a38;
    uVar3 = DAT_00012a34;
    uVar1 = DAT_00012a28;
    local_24 = 1;
    uVar6 = 0;
    while (iVar5 = lfs_pair_isnull(auStack_28), iVar5 == 0) {
      if (*(uint *)(*(int *)(param_1 + 0x68) + 0x20) >> 1 <= uVar6) {
        iVar5 = -0x54;
        goto LAB_000129c6;
      }
      local_5c = 8;
      uStack_60 = uVar1;
      local_64 = param_1;
      iVar5 = lfs_dir_fetchmatch(param_1,&local_40,auStack_28,DAT_00012a30,DAT_00012a2c,0,uVar3,&local_64)
      ;
      uVar6 = uVar6 + 1;
      if (iVar5 < 0) goto LAB_000129c6;
      if ((iVar5 != 0) && ((iVar5 << 0x16) >> 0x16 != -1)) {
        *(undefined4 *)(param_1 + 0x20) = local_40;
        uVar2 = DAT_00012a30;
        *(undefined4 *)(param_1 + 0x24) = local_3c;
        iVar5 = lfs_dir_get(param_1,&local_40,uVar2,uVar4,&local_58);
        if (-1 < iVar5) {
          if ((local_58 >> 0x10 == 2) && ((local_58 & 0xffff) == 0)) {
            if (local_4c != 0) {
              if (*(uint *)(param_1 + 0x6c) < local_4c) goto LAB_000129c0;
              *(uint *)(param_1 + 0x6c) = local_4c;
            }
            if (local_48 != 0) {
              if (*(uint *)(param_1 + 0x70) < local_48) goto LAB_000129c0;
              *(uint *)(param_1 + 0x70) = local_48;
            }
            if (local_44 != 0) {
              if (*(uint *)(param_1 + 0x74) < local_44) goto LAB_000129c0;
              *(uint *)(param_1 + 0x74) = local_44;
            }
            if ((local_50 == *(int *)(*(int *)(param_1 + 0x68) + 0x20)) &&
               (local_54 == *(int *)(*(int *)(param_1 + 0x68) + 0x1c))) goto LAB_00012a08;
          }
LAB_000129c0:
          iVar5 = -0x16;
        }
        goto LAB_000129c6;
      }
LAB_00012a08:
      iVar5 = lfs_dir_getgstate(param_1,&local_40,param_1 + 0x30);
      if (iVar5 != 0) goto LAB_000129c6;
    }
    iVar5 = lfs_pair_isnull(param_1 + 0x20);
    if (iVar5 == 0) {
      *(int *)(param_1 + 0x30) = *(int *)(param_1 + 0x30) - (*(int *)(param_1 + 0x30) >> 0x1f);
      *(undefined4 *)(param_1 + 0x3c) = *(undefined4 *)(param_1 + 0x30);
      *(undefined4 *)(param_1 + 0x40) = *(undefined4 *)(param_1 + 0x34);
      *(undefined4 *)(param_1 + 0x44) = *(undefined4 *)(param_1 + 0x38);
      uVar6 = *(uint *)(*(int *)(param_1 + 0x68) + 0x20);
      *(undefined4 *)(param_1 + 0x5c) = 0;
      *(uint *)(param_1 + 0x54) =
           *(uint *)(param_1 + 0x2c) - uVar6 * (*(uint *)(param_1 + 0x2c) / uVar6);
      *(undefined4 *)(param_1 + 0x58) = 0;
      *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
      return 0;
    }
    iVar5 = -0x16;
LAB_000129c6:
    thunk_lfs_deinit(param_1);
  }
  return iVar5;
}

/* ============================================================================
 * address:  0x00012a3c
 * name:     lfs_remove
 * size:     214 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_remove(int param_1,undefined4 param_2)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  undefined4 local_6c;
  uint local_68 [2];
  undefined1 auStack_60 [32];
  undefined4 local_40;
  undefined2 local_3c;
  undefined1 local_3a;
  undefined1 auStack_38 [20];
  uint local_24;
  
  local_6c = param_2;
  uVar1 = lfs_fs_forceconsistency();
  if ((uVar1 == 0) && (uVar1 = lfs_dir_find(param_1,auStack_60,&local_6c,0), -1 < (int)uVar1)) {
    uVar2 = (uVar1 & 0xfffff) >> 10;
    if (uVar2 == 0x3ff) {
      uVar1 = 0xffffffea;
    }
    else {
      local_40 = *(undefined4 *)(param_1 + 0x28);
      uVar3 = uVar1 >> 0x14;
      uVar2 = uVar2 << 10;
      if (uVar3 == 2) {
        uVar1 = lfs_dir_get(param_1,auStack_60,DAT_00012b14,uVar2 | 0x20000008,local_68);
        if ((int)uVar1 < 0) {
          return uVar1;
        }
        uVar1 = lfs_dir_fetch(param_1,auStack_38,local_68);
        if (uVar1 != 0) {
          return uVar1;
        }
        if ((local_24 & 0xff00ffff) != 0) {
          return 0xffffffd9;
        }
        uVar1 = lfs_fs_preporphans(param_1,1);
        if (uVar1 != 0) {
          return uVar1;
        }
        local_3a = 0;
        local_3c = 0;
        *(undefined4 **)(param_1 + 0x28) = &local_40;
      }
      local_68[1] = 0;
      local_68[0] = uVar2 | 0x4ff00000;
      uVar1 = lfs_dir_commit(param_1,auStack_60,local_68,1);
      *(undefined4 *)(param_1 + 0x28) = local_40;
      if ((((uVar1 == 0) && (uVar3 == 2)) && (uVar1 = lfs_fs_preporphans(param_1,0xffffffff), uVar1 == 0))
         && (uVar1 = lfs_fs_pred(param_1,auStack_38,auStack_60), uVar1 == 0)) {
        uVar1 = lfs_dir_drop(param_1,auStack_60,auStack_38);
      }
    }
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00012b18
 * name:     lfs_rename
 * size:     576 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_rename(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  undefined2 uVar2;
  undefined1 uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  ushort local_ca;
  undefined4 local_c8;
  undefined4 local_c4;
  uint local_c0;
  uint uStack_bc;
  undefined4 local_b8;
  undefined4 local_b4;
  undefined1 auStack_98 [32];
  undefined4 local_78;
  undefined2 local_74;
  undefined1 local_72;
  undefined1 auStack_70 [20];
  uint local_5c;
  uint local_50 [3];
  undefined4 uStack_44;
  uint local_40;
  undefined4 local_3c;
  uint local_38;
  undefined4 *puStack_34;
  uint local_30;
  undefined4 local_2c;
  
  local_c8 = param_2;
  local_c4 = param_3;
  uVar4 = lfs_fs_forceconsistency();
  if (uVar4 != 0) {
    return uVar4;
  }
  uVar4 = lfs_dir_find(param_1,&local_b8,&local_c8,0);
  if ((int)uVar4 < 0) {
    return uVar4;
  }
  uVar9 = (uVar4 & 0xfffff) >> 10;
  if (uVar9 == 0x3ff) {
    return 0xffffffea;
  }
  uVar5 = lfs_dir_find(param_1,auStack_98,&local_c4,&local_ca);
  uVar8 = uVar9;
  if ((int)uVar5 < 0) {
    if (uVar5 != 0xfffffffe) {
      return uVar5;
    }
    uVar7 = (uint)local_ca;
    if (uVar7 == 0x3ff) {
      return 0xfffffffe;
    }
    iVar6 = lfs_pair_cmp(&local_b8,auStack_98);
    local_78 = *(undefined4 *)(param_1 + 0x28);
    uVar10 = string_length(local_c4);
    if (*(uint *)(param_1 + 0x6c) < uVar10) {
      return 0xffffffdc;
    }
    uVar2 = local_74;
    uVar3 = local_72;
    if (iVar6 == 0) {
      if (uVar7 <= uVar9) {
        uVar8 = uVar9 + 1;
      }
    }
    else {
LAB_00012bc4:
      local_72 = uVar3;
      local_74 = uVar2;
      *(uint *)(param_1 + 0x30) =
           DAT_00012d58 & *(uint *)(param_1 + 0x30) | uVar9 << 10 | 0x4ff00000;
      *(undefined4 *)(param_1 + 0x34) = local_b8;
      *(undefined4 *)(param_1 + 0x38) = local_b4;
      if (uVar5 != 0xfffffffe) goto LAB_00012c5c;
    }
    local_50[0] = 0;
  }
  else {
    if ((uVar5 & 0xfffff) >> 10 == 0x3ff) {
      return 0xffffffea;
    }
    iVar6 = lfs_pair_cmp(&local_b8,auStack_98);
    local_78 = *(undefined4 *)(param_1 + 0x28);
    if (uVar4 >> 0x14 != uVar5 >> 0x14) {
      return 0xffffffeb;
    }
    if (iVar6 == 0) {
      if (uVar9 == local_ca) {
        return 0;
      }
      if (uVar5 >> 0x14 == 2) goto LAB_00012bfe;
    }
    else {
      uVar2 = local_74;
      uVar3 = local_72;
      if (uVar5 >> 0x14 != 2) goto LAB_00012bc4;
LAB_00012bfe:
      uVar7 = lfs_dir_get(param_1,auStack_98,DAT_00012d60,DAT_00012d5c | (uint)local_ca << 10,
                           local_50);
      if ((int)uVar7 < 0) {
        return uVar7;
      }
      uVar7 = lfs_dir_fetch(param_1,auStack_70,local_50);
      if (uVar7 != 0) {
        return uVar7;
      }
      if ((local_5c & 0xff00ffff) != 0) {
        return 0xffffffd9;
      }
      uVar7 = lfs_fs_preporphans(param_1,1);
      if (uVar7 != 0) {
        return uVar7;
      }
      local_72 = 0;
      local_74 = 0;
      *(undefined4 **)(param_1 + 0x28) = &local_78;
      uVar2 = 0;
      uVar3 = 0;
      if (iVar6 != 0) goto LAB_00012bc4;
    }
    iVar6 = 0;
LAB_00012c5c:
    local_50[0] = DAT_00012d64 | (uint)local_ca << 10;
  }
  uVar1 = local_c4;
  uVar7 = 0;
  uVar10 = (uint)local_ca << 10;
  local_50[2] = DAT_00012d68 | (uint)local_ca << 10;
  uStack_44 = 0;
  local_50[1] = 0;
  local_40 = string_length(local_c4);
  local_3c = uVar1;
  local_40 = uVar4 & 0xfff00000 | uVar10 | local_40;
  local_38 = uVar10 | uVar9 | 0x10100000;
  if (iVar6 == 0) {
    uVar7 = DAT_00012d64 | uVar8 << 10;
  }
  local_2c = 0;
  puStack_34 = &local_b8;
  local_30 = uVar7;
  uVar8 = lfs_dir_commit(param_1,auStack_98,local_50,5);
  uVar4 = DAT_00012d58;
  if (uVar8 != 0) {
LAB_00012cce:
    *(undefined4 *)(param_1 + 0x28) = local_78;
    return uVar8;
  }
  if ((iVar6 != 0) && ((*(uint *)(param_1 + 0x30) >> 0x14 & 0x700) != 0)) {
    *(undefined4 *)(param_1 + 0x38) = 0;
    *(uint *)(param_1 + 0x30) = uVar4 & *(uint *)(param_1 + 0x30);
    *(undefined4 *)(param_1 + 0x34) = 0;
    local_c0 = DAT_00012d64 | uVar9 << 10;
    uStack_bc = uVar8;
    uVar8 = lfs_dir_commit(param_1,&local_b8,&local_c0,1);
    if (uVar8 != 0) goto LAB_00012cce;
  }
  *(undefined4 *)(param_1 + 0x28) = local_78;
  if ((uVar5 == 0xfffffffe) || ((uVar5 & 0x7fffffff) >> 0x14 != 2)) {
    return 0;
  }
  uVar4 = lfs_fs_preporphans(param_1,0xffffffff);
  if (uVar4 != 0) {
    return uVar4;
  }
  uVar4 = lfs_fs_pred(param_1,auStack_70,auStack_98);
  if (uVar4 == 0) {
    uVar4 = lfs_dir_drop(param_1,auStack_98,auStack_70);
    return uVar4;
  }
  return uVar4;
}

/* ============================================================================
 * address:  0x00012d6c
 * name:     lfs_mkdir
 * size:     318 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_mkdir(int param_1,undefined4 param_2)

{
  uint uVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  ushort local_b6;
  undefined4 local_b4;
  uint local_b0;
  undefined4 *puStack_ac;
  undefined1 auStack_a8 [32];
  undefined4 local_88;
  undefined4 uStack_84;
  undefined4 uStack_80;
  undefined4 uStack_7c;
  undefined4 local_78;
  undefined4 uStack_74;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  uint local_68;
  undefined1 *local_64;
  uint local_60;
  undefined4 uStack_5c;
  uint local_58;
  undefined1 *puStack_54;
  uint local_50;
  undefined1 *puStack_4c;
  undefined4 local_48;
  undefined2 local_44;
  undefined1 local_42;
  undefined4 local_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined4 local_30;
  undefined4 uStack_2c;
  undefined4 uStack_28;
  undefined4 uStack_24;
  
  local_b4 = param_2;
  iVar3 = lfs_fs_forceconsistency();
  if (iVar3 == 0) {
    local_48 = *(undefined4 *)(param_1 + 0x28);
    iVar3 = lfs_dir_find(param_1,&local_40,&local_b4,&local_b6);
    uVar2 = local_b4;
    if (iVar3 == -2) {
      uVar5 = (uint)local_b6;
      if (uVar5 != 0x3ff) {
        uVar4 = string_length(local_b4);
        if (*(uint *)(param_1 + 0x6c) < uVar4) {
          iVar3 = -0x24;
        }
        else {
          *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
          iVar3 = lfs_dir_alloc(param_1,auStack_a8);
          if (iVar3 == 0) {
            local_88 = local_40;
            uStack_84 = uStack_3c;
            uStack_80 = uStack_38;
            uStack_7c = uStack_34;
            local_78 = local_30;
            uStack_74 = uStack_2c;
            uStack_70 = uStack_28;
            uStack_6c = uStack_24;
            do {
              uVar1 = DAT_00012eb4;
              if (uStack_74._3_1_ == '\0') {
                local_b0 = DAT_00012eb4;
                puStack_ac = &uStack_70;
                iVar3 = lfs_dir_commit(param_1,auStack_a8,&local_b0,1);
                if (iVar3 != 0) {
                  return iVar3;
                }
                if (uStack_2c._3_1_ != '\0') {
                  iVar3 = lfs_fs_preporphans(param_1,1);
                  if (iVar3 != 0) {
                    return iVar3;
                  }
                  local_42 = 0;
                  local_44 = 0;
                  *(undefined4 **)(param_1 + 0x28) = &local_48;
                  local_68 = uVar1;
                  local_64 = auStack_a8;
                  iVar3 = lfs_dir_commit(param_1,&local_88,&local_68,1);
                  *(undefined4 *)(param_1 + 0x28) = local_48;
                  if (iVar3 != 0) {
                    return iVar3;
                  }
                  iVar3 = lfs_fs_preporphans(param_1,0xffffffff);
                  if (iVar3 != 0) {
                    return iVar3;
                  }
                }
                local_68 = DAT_00012eac | uVar5 << 10;
                local_64 = (undefined1 *)0x0;
                local_60 = uVar4 | uVar5 << 10 | 0x200000;
                local_58 = DAT_00012eb0 | uVar5 << 10;
                local_50 = DAT_00012eb4;
                if (uStack_2c._3_1_ != '\0') {
                  local_50 = 0;
                }
                uStack_5c = uVar2;
                puStack_54 = auStack_a8;
                puStack_4c = auStack_a8;
                iVar3 = lfs_dir_commit(param_1,&local_40,&local_68,4);
                return iVar3;
              }
              iVar3 = lfs_dir_fetch(param_1,&local_88,&uStack_70);
            } while (iVar3 == 0);
          }
        }
      }
    }
    else if (-1 < iVar3) {
      iVar3 = -0x11;
    }
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x00012eb8
 * name:     lfs_dir_open
 * size:     124 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_dir_open(int param_1,undefined4 *param_2,undefined4 param_3)

{
  uint uVar1;
  undefined4 *puVar2;
  undefined4 local_24;
  undefined4 local_20;
  undefined4 local_1c;
  
  puVar2 = param_2 + 2;
  local_24 = param_3;
  uVar1 = lfs_dir_find(param_1,puVar2,&local_24,0);
  if (-1 < (int)uVar1) {
    if (uVar1 >> 0x14 == 2) {
      uVar1 = (uVar1 & 0xfffff) >> 10;
      if (uVar1 == 0x3ff) {
        local_20 = *(undefined4 *)(param_1 + 0x20);
        local_1c = *(undefined4 *)(param_1 + 0x24);
      }
      else {
        uVar1 = lfs_dir_get(param_1,puVar2,DAT_00012f38,DAT_00012f34 | uVar1 << 10,&local_20);
        if ((int)uVar1 < 0) {
          return uVar1;
        }
      }
      uVar1 = lfs_dir_fetch(param_1,puVar2,&local_20);
      if (uVar1 == 0) {
        *(undefined2 *)(param_2 + 1) = 0;
        param_2[0xb] = param_2[2];
        param_2[10] = 0;
        param_2[0xc] = param_2[3];
        *(undefined1 *)((int)param_2 + 6) = 2;
        *param_2 = *(undefined4 *)(param_1 + 0x28);
        *(undefined4 **)(param_1 + 0x28) = param_2;
      }
    }
    else {
      uVar1 = 0xffffffec;
    }
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00013014
 * name:     get_indexed_context_if_word18_bit0_set
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 get_indexed_context_if_word18_bit0_set(uint param_1)

{
  uint context_base;
  uint marker;

  if (param_1 > 1) {
    return 0;
  }
  context_base = 0x20000d00 + param_1 * 0x280;
  /* The raw instruction is an acquire-load (LDA); preserve its ordering here. */
  marker = *(volatile uint *)(context_base + 0x18);
  if ((marker & 1) == 0) {
    return 0;
  }
  return context_base;
}

/* ============================================================================
 * address:  0x00013038
 * name:     map_indexed_context_base_to_index_or_minus19
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int map_indexed_context_base_to_index_or_minus19(uint param_1)

{
  if (param_1 == 0x20000d00) {
    return 0;
  }
  if (param_1 == 0x20000f80) {
    return 1;
  }
  return -19;
}

/* ============================================================================
 * address:  0x00013058
 * name:     match_name_against_primary_or_alias_return_status
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 match_name_against_primary_or_alias_return_status(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 uVar3;
  
  puVar1 = DAT_0001307c;
  iVar2 = compare_strings((byte *)param_1,*DAT_0001307c);
  uVar3 = 0;
  if (iVar2 != 0) {
    iVar2 = compare_strings(param_1,puVar1[0xa0]);
    if (iVar2 == 0) {
      uVar3 = 1;
    }
    else {
      uVar3 = 0xffffffed;
    }
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00013080
 * name:     configure_indexed_context_slot
 * size:     236 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw-boundary reconstruction; exclusive-load/store retry loops are summarized
 * in comments rather than represented as portable C atomics. */
int configure_indexed_context_slot(byte param_1,undefined4 param_2,
                                   undefined4 param_3,undefined4 param_4,
                                   undefined4 param_5,undefined4 param_6)

{
  byte *pbVar1;
  uint uVar2;
  int iVar4;
  byte bVar6;

  bVar6 = (byte)param_1;
  if (param_3 == 0) {
    return -22;
  }
  if (bVar6 > 1) {
    return -22;
  }
  pbVar1 = (byte *)(0x20000d00 + (uint)bVar6 * 0x280);
  /* Pseudocode-only abstraction (not a firmware call): the LDAEX/STLEX loop
   * at 0x130ca-0x130d8 atomically sets bit 0 at +0x18 and retries failed
   * stores; the returned word is the pre-update value in r8. */
  uVar2 = exclusive_set_bit0_previous_word((uint *)(pbVar1 + 0x18));
  if ((uVar2 & 1) != 0) {
    return -22;
  }
  z_impl_k_mutex_init(pbVar1 + 0x1c);
  z_impl_k_sem_init(pbVar1 + 0x30,0,1);
  k_work_init(pbVar1 + 0x48,0x0001ce2d);
  *(uint *)(pbVar1 + 0x274) = 0;
  *(uint *)(pbVar1 + 0x278) = 0;
  pbVar1[0x0d] = 0;
  if ((uint)param_2 <= 1) {
    iVar4 = FUN_0001316c(pbVar1,param_2,param_3,param_4,param_5,param_6);
    if (iVar4 != 0) {
      /* Pseudocode-only abstraction (not a firmware call): the LDAEX/STLEX
       * loop at 0x1311a-0x1312a clears bit 0 and retries failed stores. */
      exclusive_clear_bit0((uint *)(pbVar1 + 0x18));
      return -22;
    }
  }
  else if ((uint)param_2 != 2) {
    /* Pseudocode-only abstraction (not a firmware call): the LDAEX/STLEX
     * loop at 0x1311a-0x1312a clears bit 0 and retries failed stores. */
    exclusive_clear_bit0((uint *)(pbVar1 + 0x18));
    return -134;
  }
  pbVar1[0x27c] = (byte)param_4;
  *(undefined4 *)(pbVar1 + 0x14) = param_3;
  zero_context_fields_268_26c_270(pbVar1);
  return 0;
}

/* ============================================================================
 * address:  0x00013920
 * name:     device_get_binding
 * size:     76 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * device_get_binding(char *param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  undefined4 *puVar4;
  
  puVar1 = DAT_00013970;
  if ((param_1 != (char *)0x0) && (puVar3 = DAT_0001396c, *param_1 != '\0')) {
    for (; puVar4 = DAT_0001396c, puVar3 < puVar1; puVar3 = puVar3 + 6) {
      iVar2 = storage_device_pointer_valid(puVar3);
      if ((iVar2 != 0) && ((char *)*puVar3 == param_1)) {
        return puVar3;
      }
    }
    for (; puVar4 < puVar1; puVar4 = puVar4 + 6) {
      iVar2 = storage_device_pointer_valid(puVar4);
      if ((iVar2 != 0) && (iVar2 = compare_strings(param_1,*puVar4), iVar2 == 0)) {
        return puVar4;
      }
    }
  }
  return (undefined4 *)0x0;
}

/* ============================================================================
 * address:  0x00013974
 * name:     handle_fatal_error_halt_and_abort_thread
 * size:     48 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* The int return type and z_impl_k_thread_abort expression are reconstruction
 * abstractions for raw r0/tail-transfer flow, not a recovered C signature or
 * proof that the helper returns. The entry accepts the two forwarded AAPCS32
 * register values but does not consume them. The pinned arch_system_halt
 * path loops forever; the continuation bytes are not established as executed.
 * If the halt call did return, the raw B.W would propagate the target's r0. */
int handle_fatal_error_halt_and_abort_thread(undefined4 param_1,
                                             undefined4 param_2)

{
  uint saved_basepri;
  undefined4 current_thread;

  /* These intrinsic-like names model raw MRS/MSR/ISB instructions, not calls. */
  saved_basepri = getBasePriority();
  setBasePriorityMax(0x20);
  InstructionSynchronizationBarrier(0xf);
  current_thread = *(undefined4 *)(0x20007d10 + 8);
  invoke_arch_system_halt_noreturn();
  /* Unreachable on the pinned halt path; retained to model the raw bytes. */
  setBasePriority(saved_basepri);
  InstructionSynchronizationBarrier(0xf);
  return z_impl_k_thread_abort(current_thread);
}

/* ============================================================================
 * address:  0x000139a4
 * name:     invoke_callback_range_and_clamp_status_byte
 * size:     96 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void invoke_callback_range_and_clamp_status_byte(int param_1)

{
  int iVar1;
  code *pcVar2;
  undefined1 *puVar3;
  int iVar4;
  undefined4 *puVar5;
  undefined4 *puVar6;
  
  puVar5 = *(undefined4 **)(DAT_00013a04 + param_1 * 4);
  puVar6 = *(undefined4 **)(DAT_00013a04 + (param_1 + 1) * 4);
  do {
    if (puVar6 <= puVar5) {
      return;
    }
    pcVar2 = (code *)*puVar5;
    iVar4 = puVar5[1];
    if (iVar4 == 0) {
      (*pcVar2)();
    }
    else {
      if (pcVar2 == (code *)0x0) {
        *(byte *)(*(int *)(iVar4 + 0xc) + 1) = *(byte *)(*(int *)(iVar4 + 0xc) + 1) | 1;
      }
      else {
        iVar1 = (*pcVar2)(iVar4);
        puVar3 = *(undefined1 **)(iVar4 + 0xc);
        if (iVar1 != 0) {
          if (iVar1 < 0) {
            iVar1 = -iVar1;
          }
          if (0xfe < iVar1) {
            iVar1 = 0xff;
          }
          *puVar3 = (char)iVar1;
          *(byte *)(*(int *)(iVar4 + 0xc) + 1) = *(byte *)(*(int *)(iVar4 + 0xc) + 1) | 1;
          goto LAB_000139fc;
        }
        puVar3[1] = puVar3[1] | 1;
      }
      guard_work_item_on_flag8_then_tailcall_handler(iVar4);
    }
LAB_000139fc:
    puVar5 = puVar5 + 2;
  } while( true );
}

/* ============================================================================
 * address:  0x00013a08
 * name:     candidate_static_thread_entry
 * size:     44 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Candidate-static ABI model. The callback results and initializer return are
 * passed in r0 at the raw call boundaries, but the bounded initializer/unlock
 * path and main's first clock-mode dispatcher overwrite those values before
 * they affect the modeled behavior. This is not runtime or hardware evidence.
 */
undefined4 candidate_static_thread_entry(void)

{
  undefined4 result;

  *(undefined1 *)0x20009c91 = 1;
  invoke_callback_range_and_clamp_status_byte(3);
  invoke_callback_range_and_clamp_status_byte(4);
  z_init_static_threads();
  result = main();
  *(byte *)0x2000511c = *(byte *)0x2000511c & 0xfe;
  return result;
}

/* ============================================================================
 * address:  0x00013a3c
 * name:     zero_ram_region
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void zero_ram_region(void)

{
  thunk_fill_bytes_with_value(DAT_00013a4c,0,DAT_00013a50 - DAT_00013a4c);
  return;
}

/* ============================================================================
 * address:  0x00013a54
 * name:     setup_indexed_worker_thread
 * size:     100 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* The final LDAEX/STLEX sequence atomically increments the word at
 * 0x20007d0c and retries when the exclusive store fails. This is a bounded
 * candidate-static reconstruction, not evidence that startup executed it. */
void setup_indexed_worker_thread(int param_1)

{
  byte bVar1;
  int iVar2;
  int iVar3;
  uint old;
  uint status;
  
  iVar3 = param_1 * 0xd8 + DAT_00013ab8;
  iVar2 = param_1 * 0x18 + DAT_00013abc;
  z_setup_new_thread(iVar3,param_1 * 0x140 + DAT_00013ac0,0x140,DAT_00013ac4,iVar2,0,0,0xf,1,0);
  bVar1 = *(byte *)(iVar3 + 0xd);
  *(char *)(iVar2 + 0x10) = (char)param_1;
  *(byte *)(iVar3 + 0xd) = bVar1 & 0xfb;
  *(int *)(iVar2 + 4) = DAT_00013ac8 + (param_1 + 1) * 0x800;
  *(int *)(iVar2 + 0xc) = iVar3;
  do {
    old = __ldaex((uint *)0x20007d0c);
    status = __stlex(old + 1,(uint *)0x20007d0c);
  } while (status != 0);
  return;
}

/* ============================================================================
 * address:  0x00013ad0
 * name:     z_cstart
 * size:     210 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int z_cstart(void)

{
  bool bVar1;
  undefined4 uVar2;
  int iVar3;
  int extraout_r2;
  int extraout_r3;
  undefined4 in_cr14;
  undefined1 auStack_e0 [12];
  undefined2 local_d4;
  undefined1 uStack_bc;
  undefined1 uStack_b8;
  undefined4 local_6c;
  undefined4 uStack_68;
  
  invoke_callback_range_and_clamp_status_byte(0);
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setMainStackPointer(0x2000df18);
  }
  DAT_e000ed22 = 0xe0;
  DAT_e000ed1f = 0;
  DAT_e000ed18 = 0;
  DAT_e000ed19 = 0;
  DAT_e000ed1a = 0;
  DAT_e000ed20 = 0;
  _DAT_e000ed24 = _DAT_e000ed24 | 0x70000;
  z_arm_fault_init();
  write_u32_0x10_to_0xe000ed10();
  _DAT_e000ed28 = 0xffffffff;
  _DAT_e000ed2c = 0xffffffff;
  arm_core_mpu_configure_dynamic_mpu_regions();
  configure_mpu_static_region_and_mark_dynamic_area();
  local_d4 = 0x101;
  local_6c = 0;
  uStack_68 = 0;
  store_0x200014e8_at_param_offset_0x80(auStack_e0);
  _DAT_20007d18 = auStack_e0;
  no_op_return();
  invoke_callback_range_and_clamp_status_byte(1);
  invoke_callback_range_and_clamp_status_byte(2);
  z_sched_init();
  _DAT_20007d28 = 0x20005110;
  uVar2 = z_setup_new_thread(0x20005110,0x2000e058,0x800,&LAB_00013a08_1,0,0,0,1,1,&DAT_00023ba6);
  DAT_2000511d = DAT_2000511d & 0xfb;
  z_ready_thread(0x20005110);
  setup_indexed_worker_thread(0);
  arm_thread_context_switch_trampoline(0x20005110,uVar2,&LAB_00013a08_1);
  software_interrupt(0x18);
  coprocessor_store(0,in_cr14,0);
  *(undefined4 *)(extraout_r2 + -9) = 0;
  iRam00000058 = extraout_r3 + -0xa6;
  HardFault._0_1_ = uStack_b8;
  HardFault._1_1_ = 4;
  HardFault._2_1_ = uStack_bc;
  UsageFault = (undefined *)0x0;
  Reserved1 = (undefined *)0x0;
  NMI = (undefined *)0x0;
  HardFault._3_1_ = 0;
  iRam0000005c = iRam00000058;
  iVar3 = copy_header_into_aligned_buffer_offset_and_zero_remainder(0,0);
  uRam0000007c = iVar3 + 7U & 0xfffffff8;
  DAT_00000074 = 0;
  _LAB_00000078 = 0;
  iVar3 = -uRam0000007c;
  arch_new_thread(0,0,iVar3);
  uRam00000054 = 0;
  uRam00000070 = 0;
  uRam00000080 = 0;
  if (*(int *)(DAT_00013cc8 + 8) != 0) {
    uRam00000080 = *(undefined4 *)(*(int *)(DAT_00013cc8 + 8) + 0x80);
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x00013bec
 * name:     k_mem_slab_alloc
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int k_mem_slab_alloc(int param_1,undefined4 *param_2,int param_3,int param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 *puVar5;
  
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
  puVar5 = *(undefined4 **)(param_1 + 0xc);
  if (puVar5 == (undefined4 *)0x0) {
    if (param_3 != 0 || param_4 != 0) {
      iVar3 = z_pend_curr(param_1 + 8,uVar4,param_1,param_4,param_3,param_4);
      if (iVar3 != 0) {
        return iVar3;
      }
      *param_2 = *(undefined4 *)(*(int *)(DAT_00013c44 + 8) + 0x14);
      return 0;
    }
    iVar3 = -0xc;
    *param_2 = 0;
  }
  else {
    *param_2 = puVar5;
    *(undefined4 *)(param_1 + 0xc) = *puVar5;
    *(int *)(param_1 + 0x18) = *(int *)(param_1 + 0x18) + 1;
    iVar3 = 0;
  }
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  return iVar3;
}

/* ============================================================================
 * address:  0x00013f28
 * name:     z_impl_k_mutex_lock
 * size:     236 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int z_impl_k_mutex_lock(int *param_1, long long timeout)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  int extraout_r3;
  int *piVar5;
  undefined4 uVar6;
  unsigned long long timeout_bits;
  int timeout_low;
  int timeout_high;
  
  timeout_bits = (unsigned long long)timeout;
  timeout_low = (int)(uint)timeout_bits;
  timeout_high = (int)(uint)(timeout_bits >> 32);
  iVar3 = DAT_00014014;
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
  if (param_1[3] == 0) {
    iVar4 = (int)*(char *)(*(int *)(DAT_00014014 + 8) + 0xe);
LAB_00013f6e:
    param_1[3] = param_1[3] + 1;
    iVar3 = *(int *)(iVar3 + 8);
    param_1[4] = iVar4;
    param_1[2] = iVar3;
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    return 0;
  }
  if (param_1[2] == *(int *)(DAT_00014014 + 8)) {
    iVar4 = param_1[4];
    goto LAB_00013f6e;
  }
  if (timeout_low == 0 && timeout_high == 0) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    return 0xfffffff0;
  }
  iVar3 = (int)*(char *)(*(int *)(DAT_00014014 + 8) + 0xe);
  iVar4 = (int)*(char *)(param_1[2] + 0xe);
  if (iVar4 <= iVar3) {
    iVar3 = iVar4;
  }
  if (iVar3 < -0x7f) {
    iVar3 = -0x7f;
  }
  if (iVar3 < iVar4) {
    iVar3 = set_thread_priority_and_requeue_in_ready_list();
    iVar4 = extraout_r3;
  }
  else {
    iVar3 = 0;
  }
  iVar4 = z_pend_curr(DAT_00014018,uVar6,param_1,iVar4,timeout_low,timeout_high);
  if (iVar4 == 0) {
    return 0;
  }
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
  if (param_1[2] != 0) {
    piVar5 = (int *)*param_1;
    iVar4 = param_1[4];
    if ((param_1 != piVar5) && (piVar5 != (int *)0x0)) {
      if (*(char *)((int)piVar5 + 0xe) <= iVar4) {
        iVar4 = (int)*(char *)((int)piVar5 + 0xe);
      }
      if (iVar4 < -0x7f) {
        iVar4 = -0x7f;
      }
    }
    iVar4 = set_thread_priority_and_requeue_in_ready_list(param_1[2],iVar4);
    if (iVar4 != 0) goto LAB_00013ff4;
  }
  if (iVar3 == 0) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar6);
    }
    InstructionSynchronizationBarrier(0xf);
    return 0xfffffff5;
  }
LAB_00013ff4:
  reschedule(DAT_00014018,uVar6);
  return 0xfffffff5;
}

