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
 * (bucket 0x00018000-0x00019fff). */

/* ============================================================================
 * address:  0x00018008
 * name:     thunk_FUN_00013974
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

void thunk_FUN_00013974(void)

{
  bool bVar1;
  uint uVar2;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  undefined4 in_r3;
  undefined4 uVar3;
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
  uVar3 = *(undefined4 *)(DAT_000139a0 + 8);
  FUN_0001d248();
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(uVar4);
  }
  InstructionSynchronizationBarrier(0xf);
  FUN_0000bee0(uVar3,extraout_r1,extraout_r2,in_r3);
  return;
}

/* ============================================================================
 * address:  0x0001800c
 * name:     FUN_0001800c
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001800c(undefined4 *param_1)

{
  FUN_00013974(*param_1,param_1);
  return;
}

/* ============================================================================
 * address:  0x00018014
 * name:     FUN_00018014
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018014(char param_1,int param_2)

{
  FUN_0000bffc((int)param_1,param_2 + 1);
  return;
}

/* ============================================================================
 * address:  0x00018024
 * name:     FUN_00018024
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018024(undefined4 param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  FUN_0000bb50(param_1,param_3,param_4,param_4,param_4);
  FUN_0000bffc((int)(char)param_1,param_2 + 1);
  return param_1;
}

/* ============================================================================
 * address:  0x0001803e
 * name:     FUN_0001803e
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_0001803e(undefined4 param_1)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = TT(param_1);
  uVar1 = uVar2 & 0xff;
  if ((uVar2 & 0x10000) == 0) {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018050
 * name:     FUN_00018050
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018050(uint param_1,uint *param_2,undefined4 param_3)

{
  undefined4 uVar1;
  uint local_20;
  uint *puStack_1c;
  byte local_18;
  undefined3 uStack_17;
  uint local_14;
  
  local_20 = *param_2;
  _local_18 = CONCAT31((int3)((uint)param_3 >> 8),
                       (byte)(short)param_2[2] & 0x1f | (byte)(*(short *)((int)param_2 + 10) << 5));
  local_14 = (local_20 & 0xffffffe0) + (param_2[1] - 1) & 0xffffffe0;
  if (param_1 < 8) {
    puStack_1c = param_2;
    uVar1 = FUN_0000c1f8(param_1,&local_20);
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018094
 * name:     FUN_00018094
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00018094(void)

{
  bool bVar1;
  
  bVar1 = (bool)isCurrentModePrivileged();
  if (bVar1) {
    setBasePriority(0);
  }
  software_interrupt(2);
  SystemInit(2);
  _DAT_40000308 = 0x4000000;
  return;
}

/* ============================================================================
 * address:  0x000180a0
 * name:     FUN_000180a0
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_000180a0(void)

{
  SystemInit();
  _DAT_40000308 = 0x4000000;
  return;
}

/* ============================================================================
 * address:  0x000180b4
 * name:     vfs_open_by_path
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int vfs_open_by_path(int param_1,char *param_2,uint param_3)

{
  uint uVar1;
  int iVar2;
  char *local_14;
  
  if (((param_2 == (char *)0x0) ||
      (iVar2 = param_1, local_14 = param_2, uVar1 = FUN_00000db6(param_2), uVar1 < 2)) ||
     (*param_2 != '/')) {
    iVar2 = -0x16;
  }
  else if (*(int *)(param_1 + 4) == 0) {
    iVar2 = vfs_path_mount_resolve(&local_14,param_2,0,0x2f,iVar2);
    if (-1 < iVar2) {
      if (((int)((uint)(byte)local_14[0x20] << 0x1e) < 0) && ((param_3 & 0x12) != 0)) {
        iVar2 = -0x1e;
      }
      else if (**(int **)(local_14 + 0x1c) == 0) {
        iVar2 = -0x86;
      }
      else {
        *(char **)(param_1 + 4) = local_14;
        iVar2 = (*(code *)**(undefined4 **)(local_14 + 0x1c))(param_1,param_2,param_3);
        if (iVar2 < 0) {
          *(undefined4 *)(param_1 + 4) = 0;
        }
        else {
          *(char *)(param_1 + 8) = (char)param_3;
        }
      }
    }
  }
  else {
    iVar2 = -0x10;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00018128
 * name:     vfs_close_handle
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int vfs_close_handle(int param_1)

{
  int iVar1;
  code *pcVar2;
  
  if (*(int *)(param_1 + 4) == 0) {
    iVar1 = 0;
  }
  else {
    pcVar2 = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 0x1c);
    if (pcVar2 == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (*pcVar2)();
      if (-1 < iVar1) {
        *(undefined4 *)(param_1 + 4) = 0;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001814c
 * name:     FUN_0001814c
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001814c(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 4);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018156. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00018164
 * name:     FUN_00018164
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018164(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 8);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001816e. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x0001817c
 * name:     FUN_0001817c
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001817c(int param_1)

{
  undefined4 uVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  if (*(int *)(param_1 + 4) == 0) {
    return 0xfffffff7;
  }
  UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(*(int *)(param_1 + 4) + 0x1c) + 0xc);
  if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018186. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)();
    return uVar1;
  }
  return 0xffffff7a;
}

/* ============================================================================
 * address:  0x00018194
 * name:     FUN_00018194
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00018194(undefined4 *param_1)

{
  int iVar1;
  code *pcVar2;
  
  if (param_1[1] == 0) {
    *param_1 = 0;
    iVar1 = 0;
  }
  else {
    pcVar2 = *(code **)(*(int *)(param_1[1] + 0x1c) + 0x28);
    if (pcVar2 == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (*pcVar2)();
      if (-1 < iVar1) {
        *param_1 = 0;
        param_1[1] = 0;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000181bc
 * name:     FUN_000181bc
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000181bc(char *param_1,int param_2)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_c;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_c = param_2, uVar1 = FUN_00000db6(), uVar1 < 2)) || (*param_1 != '/')
     ) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_c,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      if ((int)((uint)*(byte *)(local_c + 0x20) << 0x1e) < 0) {
        iVar2 = -0x1e;
      }
      else {
        UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_c + 0x1c) + 0x3c);
        if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x000181f6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
          iVar2 = (*UNRECOVERED_JUMPTABLE)(local_c,param_1);
          return iVar2;
        }
        iVar2 = -0x86;
      }
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001820c
 * name:     FUN_0001820c
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0001820c(char *param_1,int param_2)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_c;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_c = param_2, uVar1 = FUN_00000db6(), uVar1 < 2)) || (*param_1 != '/')
     ) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_c,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      if ((int)((uint)*(byte *)(local_c + 0x20) << 0x1e) < 0) {
        iVar2 = -0x1e;
      }
      else {
        UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_c + 0x1c) + 0x34);
        if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018246. Too many branches */
                    /* WARNING: Treating indirect jump as call */
          iVar2 = (*UNRECOVERED_JUMPTABLE)(local_c,param_1);
          return iVar2;
        }
        iVar2 = -0x86;
      }
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001825c
 * name:     FUN_0001825c
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0001825c(char *param_1,char *param_2)

{
  char *pcVar1;
  uint uVar2;
  int iVar3;
  code *UNRECOVERED_JUMPTABLE;
  char *local_18;
  char *local_14;
  
  if ((((param_1 != (char *)0x0) &&
       (local_18 = param_1, local_14 = param_2, uVar2 = FUN_00000db6(), 1 < uVar2)) &&
      (*param_1 == '/')) &&
     (((param_2 != (char *)0x0 && (uVar2 = FUN_00000db6(param_2), 1 < uVar2)) && (*param_2 == '/')))
     ) {
    iVar3 = vfs_path_mount_resolve(&local_18,param_1,&local_14);
    pcVar1 = local_18;
    if (iVar3 < 0) {
      return iVar3;
    }
    if ((int)((uint)(byte)local_18[0x20] << 0x1e) < 0) {
      return -0x1e;
    }
    iVar3 = FUN_0001dd42(param_1,param_2,local_14);
    if (iVar3 == 0) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(pcVar1 + 0x1c) + 0x38);
      if (UNRECOVERED_JUMPTABLE == (code *)0x0) {
        return -0x86;
      }
                    /* WARNING: Could not recover jumptable at 0x000182c6. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      iVar3 = (*UNRECOVERED_JUMPTABLE)(pcVar1,param_1,param_2);
      return iVar3;
    }
  }
  return -0x16;
}

/* ============================================================================
 * address:  0x000182d4
 * name:     FUN_000182d4
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000182d4(char *param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_14;
  undefined4 uStack_10;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_14 = param_2, uStack_10 = param_3, uVar1 = FUN_00000db6(), uVar1 < 2)
      ) || (*param_1 != '/')) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_14,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_14 + 0x1c) + 0x40);
      if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x0001830a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        iVar2 = (*UNRECOVERED_JUMPTABLE)(local_14,param_1,param_2);
        return iVar2;
      }
      iVar2 = -0x86;
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001831a
 * name:     FUN_0001831a
 * size:     70 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0001831a(char *param_1,int param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  char *pcVar3;
  int local_14;
  undefined4 uStack_10;
  
  if (((param_1 == (char *)0x0) ||
      (pcVar3 = param_1, local_14 = param_2, uStack_10 = param_3, uVar1 = FUN_00000db6(), uVar1 < 2)
      ) || (*param_1 != '/')) {
    iVar2 = -0x16;
  }
  else {
    iVar2 = vfs_path_mount_resolve(&local_14,param_1,0,0x2f,pcVar3);
    if (-1 < iVar2) {
      UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(local_14 + 0x1c) + 0x44);
      if (UNRECOVERED_JUMPTABLE != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00018350. Too many branches */
                    /* WARNING: Treating indirect jump as call */
        iVar2 = (*UNRECOVERED_JUMPTABLE)(local_14,param_1,param_2);
        return iVar2;
      }
      iVar2 = -0x86;
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00018360
 * name:     FUN_00018360
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00018360(int *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  
  if (param_1 == (int *)0x0) {
    iVar1 = -0x16;
  }
  else {
    FUN_0000c790(0xffffffff,0xffffffff,param_3,param_4,param_4);
    if (*param_1 == 0) {
      iVar1 = -0x16;
    }
    else if (*(code **)(param_1[7] + 0x30) == (code *)0x0) {
      iVar1 = -0x86;
    }
    else {
      iVar1 = (**(code **)(param_1[7] + 0x30))(param_1);
      if (-1 < iVar1) {
        iVar3 = *param_1;
        piVar2 = (int *)param_1[1];
        param_1[7] = 0;
        *piVar2 = iVar3;
        *(int **)(iVar3 + 4) = piVar2;
        *param_1 = 0;
        param_1[1] = 0;
      }
    }
    FUN_0000c7a0();
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000183b2
 * name:     FUN_000183b2
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000183b2(uint *param_1,int *param_2)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = param_1[1];
  uVar1 = *(uint *)(*param_2 + 4);
  if (uVar1 <= (uVar2 - 1) + *param_1) {
    if (*(int *)(*param_2 + 8) + -1 + uVar1 < *param_1) {
      return 0;
    }
    if ((uint)param_2[1] < uVar2) {
      param_2[1] = uVar2;
    }
  }
  return 1;
}

/* ============================================================================
 * address:  0x000183de
 * name:     FUN_000183de
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000183de(undefined4 *param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  iVar1 = storage_device_erase(*param_1,param_1[7] * param_2,param_1[7],param_4,param_4);
  if (-1 < iVar1) {
    return 0;
  }
  if (iVar1 + 0x5aU < 0x59) {
    return (int)*(char *)(DAT_0000cb40 + iVar1 + 0x5aU);
  }
  return -5;
}

/* ============================================================================
 * address:  0x000183f2
 * name:     FUN_000183f2
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000183f2(undefined4 *param_1,int param_2,int param_3,undefined4 param_4,undefined4 param_5)

{
  int iVar1;
  
  iVar1 = storage_device_write(*param_1,param_1[7] * param_2 + param_3,param_4,param_5,param_4);
  if (-1 < iVar1) {
    return 0;
  }
  if (iVar1 + 0x5aU < 0x59) {
    return (int)*(char *)(DAT_0000cb40 + iVar1 + 0x5aU);
  }
  return -5;
}

/* ============================================================================
 * address:  0x0001840e
 * name:     FUN_0001840e
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_0001840e(undefined4 *param_1,int param_2,int param_3,undefined4 param_4,undefined4 param_5)

{
  int iVar1;
  
  iVar1 = storage_device_read(*param_1,param_1[7] * param_2 + param_3,param_4,param_5,param_4);
  if (-1 < iVar1) {
    return 0;
  }
  if (iVar1 + 0x5aU < 0x59) {
    return (int)*(char *)(DAT_0000cb40 + iVar1 + 0x5aU);
  }
  return -5;
}

/* ============================================================================
 * address:  0x0001842a
 * name:     FUN_0001842a
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001842a(char *param_1,int param_2)

{
  *(bool *)param_2 = *param_1 == '\x02';
  *(undefined4 *)(param_2 + 0x104) = *(undefined4 *)(param_1 + 4);
  FUN_0001dd66(param_2 + 1,param_1 + 8,0x101);
  *(undefined1 *)(param_2 + 0x101) = 0;
  return;
}

/* ============================================================================
 * address:  0x00018454
 * name:     FUN_00018454
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018454(int param_1,undefined4 param_2)

{
  z_impl_k_mutex_lock(param_1 + 0xf0,param_2,0xffffffff,0xffffffff);
  return;
}

/* ============================================================================
 * address:  0x00018462
 * name:     thunk_FUN_0001401c
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

undefined4 thunk_FUN_0001401c(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  undefined4 uVar3;
  int iVar4;
  
  if (*(int *)(param_1 + 8) == 0) {
    uVar3 = 0xffffffea;
  }
  else if (*(int *)(param_1 + 8) == *(int *)(DAT_00014090 + 8)) {
    if (*(uint *)(param_1 + 0xc) < 2) {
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
      FUN_0001d3e4(*(undefined4 *)(param_1 + 8),*(undefined4 *)(param_1 + 0x10),
                   *(int *)(DAT_00014090 + 8),0x20,param_4);
      iVar4 = z_unpend_first_thread(param_1);
      *(int *)(param_1 + 8) = iVar4;
      if (iVar4 == 0) {
        *(undefined4 *)(param_1 + 0xc) = 0;
        bVar1 = (bool)isCurrentModePrivileged();
        if (bVar1) {
          setBasePriority(uVar3);
        }
        InstructionSynchronizationBarrier(0xf);
      }
      else {
        *(int *)(param_1 + 0x10) = (int)*(char *)(iVar4 + 0xe);
        *(undefined4 *)(iVar4 + 0x8c) = 0;
        z_ready_thread();
        reschedule(DAT_00014094,uVar3);
      }
    }
    else {
      *(uint *)(param_1 + 0xc) = *(uint *)(param_1 + 0xc) - 1;
    }
    uVar3 = 0;
  }
  else {
    uVar3 = 0xffffffff;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00018466
 * name:     FUN_00018466
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018466(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = lfs_file_read(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1);
  return;
}

/* ============================================================================
 * address:  0x0001849a
 * name:     FUN_0001849a
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001849a(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = thunk_FUN_0001c8aa(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1);
  return;
}

/* ============================================================================
 * address:  0x000184ce
 * name:     FUN_000184ce
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000184ce(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  uint uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = thunk_FUN_0001cb70(iVar2 + 0x74,*param_1,param_2,param_3);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1 & (int)uVar1 >> 0x1f);
  return;
}

/* ============================================================================
 * address:  0x00018504
 * name:     FUN_00018504
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018504(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = FUN_0001cdfe(iVar2 + 0x74,*param_1);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  return uVar1;
}

/* ============================================================================
 * address:  0x0001852a
 * name:     FUN_0001852a
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001852a(undefined4 *param_1,undefined4 param_2)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = lfs_file_truncate(iVar2 + 0x74,*param_1,param_2);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1);
  return;
}

/* ============================================================================
 * address:  0x0001855a
 * name:     FUN_0001855a
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001855a(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = thunk_FUN_0001cc1e(iVar2 + 0x74,*param_1);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1,extraout_r1,extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x00018586
 * name:     FUN_00018586
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018586(undefined4 *param_1)

{
  undefined4 uVar1;
  int iVar2;
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  uVar1 = thunk_FUN_0001ccb2(iVar2 + 0x74,*param_1);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cae0(param_1);
  FUN_0000cb08(uVar1);
  return;
}

/* ============================================================================
 * address:  0x000185b8
 * name:     FUN_000185b8
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000185b8(undefined4 *param_1,int param_2)

{
  int iVar1;
  int iVar2;
  undefined1 auStack_118 [264];
  
  iVar2 = *(int *)(param_1[1] + 0x10);
  FUN_00018454(iVar2);
  iVar1 = lfs_dir_read(iVar2 + 0x74,*param_1,auStack_118);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  if (iVar1 < 1) {
    if (iVar1 != 0) goto LAB_000185ee;
    *(undefined1 *)(param_2 + 1) = 0;
  }
  else {
    FUN_0001842a(auStack_118,param_2);
  }
  iVar1 = 0;
LAB_000185ee:
  FUN_0000cb08(iVar1);
  return;
}

/* ============================================================================
 * address:  0x00018600
 * name:     FUN_00018600
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018600(int param_1)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 0x10);
  FUN_00018454(iVar1);
  thunk_FUN_0001bde0(iVar1 + 0x74);
  if (-1 < (int)((uint)*(byte *)(param_1 + 0x20) << 0x1c)) {
    FUN_00017ba8(*(undefined4 *)(iVar1 + 0xec));
  }
  *(undefined4 *)(iVar1 + 0xec) = 0;
  thunk_FUN_0001401c(iVar1 + 0xf0);
  return 0;
}

/* ============================================================================
 * address:  0x00018636
 * name:     FUN_00018636
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018636(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 extraout_r1;
  undefined4 extraout_r2;
  int iVar2;
  
  iVar2 = *(int *)(param_1 + 0x10);
  uVar1 = FUN_0000cabc(param_2,param_1);
  FUN_00018454(iVar2);
  uVar1 = lfs_remove(iVar2 + 0x74,uVar1);
  thunk_FUN_0001401c(iVar2 + 0xf0);
  FUN_0000cb08(uVar1,extraout_r1,extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x0001866a
 * name:     FUN_0001866a
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001866a(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int iVar3;
  
  iVar3 = *(int *)(param_1 + 0x10);
  uVar1 = FUN_0000cabc(param_2,param_1);
  uVar2 = FUN_0000cabc(param_3,param_1);
  FUN_00018454(iVar3);
  uVar1 = lfs_rename(iVar3 + 0x74,uVar1,uVar2);
  thunk_FUN_0001401c(iVar3 + 0xf0);
  FUN_0000cb08(uVar1);
  return;
}

/* ============================================================================
 * address:  0x000187ce
 * name:     FUN_000187ce
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000187ce(int param_1,undefined1 param_2)

{
  *(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 4) + 7) = param_2;
  return 0;
}

/* ============================================================================
 * address:  0x000187d8
 * name:     FUN_000187d8
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000187d8(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  
  uVar2 = *(undefined4 *)(*(int *)(param_1 + 0x10) + 4);
  iVar1 = *(int *)(*(int *)(param_1 + 4) + 4);
  *(char *)(iVar1 + 0x10) = (char)uVar2;
  *(char *)(iVar1 + 0x11) = (char)((uint)uVar2 >> 8);
  return 0;
}

/* ============================================================================
 * address:  0x000187ec
 * name:     FUN_000187ec
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000187ec(int param_1)

{
  undefined4 uVar1;
  
  if ((*(char *)(*(int *)(param_1 + 0x10) + 0x13) != '\0') &&
     (*(char *)(*(int *)(param_1 + 0x10) + 0x14) == '\0')) {
    uVar1 = FUN_00017c4c(*(undefined1 *)(*(int *)(*(int *)(param_1 + 4) + 0x20) + 4));
    return uVar1;
  }
  return 0xfffffff5;
}

/* ============================================================================
 * address:  0x00018a04
 * name:     FUN_00018a04
 * size:     234 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Control flow encountered bad instruction data */

undefined4 FUN_00018a04(int param_1,undefined4 *param_2)

{
  byte bVar1;
  int iVar2;
  undefined4 extraout_r1;
  int iVar3;
  undefined4 uVar4;
  int iVar5;
  undefined4 uVar6;
  int *piVar7;
  int iVar8;
  undefined4 uVar9;
  int iVar10;
  uint uVar11;
  uint uVar12;
  int iVar13;
  undefined1 uVar14;
  undefined4 *puVar15;
  
  iVar13 = *(int *)(param_1 + 0x10) + 0x48;
  z_impl_k_sem_take(iVar13,param_2,0xffffffff,0xffffffff);
  bVar1 = *(byte *)(param_2 + 4);
  if (bVar1 < 0xe) {
    if (0xb < bVar1) {
      uVar14 = 0;
LAB_00018a3a:
      bVar1 = *(byte *)((int)param_2 + 0x11);
      if (bVar1 < 8) {
        uVar11 = 0xe;
        uVar12 = 0;
        puVar15 = *(undefined4 **)(param_1 + 4);
        iVar10 = *(int *)(param_1 + 0x10);
        iVar3 = iVar10 + 0x2ac;
        do {
          if ((int)(((uint)param_2[1] >> (uVar11 & 0xff)) << 0x1f) < 0) {
            *(undefined1 *)(iVar3 + 0x20) = uVar14;
            *(byte *)(iVar3 + 0x14) = bVar1;
            if (uVar12 == 0) {
              uVar12 = 0;
            }
            else {
              uVar12 = uVar12 + 1 & 0xff;
            }
            *(uint *)(iVar3 + 8) = uVar12;
            LPADC_SetConvCommandConfig(*puVar15,uVar11 + 1);
            uVar12 = uVar11 & 0xff;
          }
          uVar11 = uVar11 - 1;
          iVar3 = iVar3 + -0x24;
        } while (uVar11 != 0xffffffff);
        *(undefined4 *)(iVar10 + 0xa8) = param_2[2];
        uVar9 = param_2[1];
        uVar4 = param_2[2];
        uVar6 = param_2[3];
        *(undefined4 *)(iVar10 + 0x7c) = *param_2;
        *(undefined4 *)(iVar10 + 0x80) = uVar9;
        *(undefined4 *)(iVar10 + 0x84) = uVar4;
        *(undefined4 *)(iVar10 + 0x88) = uVar6;
        *(undefined4 *)(iVar10 + 0x8c) = param_2[4];
        *(undefined4 *)(iVar10 + 0x78) = 0;
        piVar7 = (int *)*param_2;
        if (piVar7 != (int *)0x0) {
          iVar3 = *piVar7;
          iVar2 = piVar7[1];
          iVar5 = piVar7[2];
          iVar8 = piVar7[3];
          *(int *)(iVar10 + 0x90) = iVar3;
          *(int *)(iVar10 + 0x94) = iVar2;
          *(int *)(iVar10 + 0x98) = iVar5;
          *(int *)(iVar10 + 0x9c) = iVar8;
          *(int **)(iVar10 + 0x7c) = (int *)(iVar10 + 0x90);
          *(undefined2 *)(iVar10 + 0xa0) = 0;
          if (iVar3 != 0) {
                    /* WARNING: Bad instruction - Truncating control flow here */
            halt_baddata();
          }
        }
        FUN_00018850(iVar10 + 8);
        iVar3 = z_impl_k_sem_take(iVar10 + 0x60,extraout_r1,0xffffffff,0xffffffff);
        if (iVar3 != 0) {
          *(int *)(iVar10 + 0x78) = iVar3;
        }
        uVar9 = *(undefined4 *)(iVar10 + 0x78);
        goto LAB_00018afe;
      }
    }
  }
  else if (bVar1 == 0x10) {
    uVar14 = 1;
    goto LAB_00018a3a;
  }
  uVar9 = 0xffffff7a;
LAB_00018afe:
  FUN_00014098(iVar13);
  return uVar9;
}

/* ============================================================================
 * address:  0x00018b1e
 * name:     FUN_00018b1e
 * size:     210 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Control flow encountered bad instruction data */

void FUN_00018b1e(int param_1)

{
  ushort uVar1;
  int iVar2;
  uint uVar3;
  ushort *puVar4;
  int iVar5;
  int local_28 [3];
  ushort local_1c;
  
  iVar5 = *(int *)(param_1 + 0x10);
  LPADC_GetConvResultBlocking(**(undefined4 **)(param_1 + 4),local_28,0);
  uVar3 = (uint)local_1c;
  puVar4 = *(ushort **)(iVar5 + 0xa8);
  if (*(byte *)(iVar5 + 0x8c) < 0xf) {
    uVar1 = (ushort)((uVar3 << 0x11) >> 0x14);
    if ((*(char *)((local_28[0] - 1U & 0xffff) * 0x24 + iVar5 + 0xb4) == '\x02') &&
       ((int)(uVar3 << 0x10) < 0)) {
      uVar1 = (short)((uVar3 & 0x7fff) >> 3) - 0x1000;
    }
    *(ushort **)(iVar5 + 0xa8) = puVar4 + 1;
    *puVar4 = uVar1;
  }
  else {
    *(ushort **)(iVar5 + 0xa8) = puVar4 + 1;
    *puVar4 = local_1c;
  }
  uVar3 = *(uint *)(iVar5 + 0xb0) & ~(1 << (local_28[0] - 1U & 0xff));
  *(uint *)(iVar5 + 0xb0) = uVar3;
  if (uVar3 != 0) {
    return;
  }
  if (*(int *)(iVar5 + 0x7c) == 0) {
LAB_00018bf8:
    FUN_00014098(iVar5 + 0x60);
  }
  else {
    if (*(code **)(iVar5 + 0x94) == (code *)0x0) {
LAB_00018b9e:
      if (*(ushort *)(iVar5 + 0x9c) <= *(ushort *)(iVar5 + 0xa0)) {
LAB_00018bea:
        if (*(int *)(iVar5 + 0x90) != 0) {
          FUN_0001d952(iVar5 + 0x10);
        }
        goto LAB_00018bf8;
      }
      *(ushort *)(iVar5 + 0xa0) = *(ushort *)(iVar5 + 0xa0) + 1;
    }
    else {
      iVar2 = (**(code **)(iVar5 + 0x94))(param_1,iVar5 + 0x7c,*(undefined2 *)(iVar5 + 0xa0));
      if (iVar2 != 1) {
        if (iVar2 != 2) goto LAB_00018b9e;
        goto LAB_00018bea;
      }
      *(undefined4 *)(iVar5 + 0xa8) = *(undefined4 *)(iVar5 + 0xac);
    }
    if (*(int *)(iVar5 + 0x90) != 0) {
                    /* WARNING: Bad instruction - Truncating control flow here */
      halt_baddata();
    }
    FUN_00018850(iVar5 + 8);
  }
  return;
}

/* ============================================================================
 * address:  0x00018c06
 * name:     FUN_00018c06
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018c06(undefined4 param_1,undefined4 param_2,undefined4 *param_3)

{
  undefined4 uVar1;
  
  switch(param_2) {
  case 0:
    uVar1 = 0;
    break;
  case 1:
    uVar1 = 1;
    break;
  case 2:
    uVar1 = 2;
    break;
  case 3:
    uVar1 = 3;
    break;
  case 4:
    uVar1 = 4;
    break;
  case 5:
    uVar1 = 5;
    break;
  case 6:
    uVar1 = 6;
    break;
  case 7:
    uVar1 = 7;
    break;
  case 8:
    uVar1 = 8;
    break;
  case 9:
    uVar1 = 9;
    break;
  case 10:
    uVar1 = 10;
    break;
  case 0xb:
    uVar1 = 0xb;
    break;
  case 0xc:
    uVar1 = 0xc;
    break;
  case 0xd:
    uVar1 = 0xd;
    break;
  case 0xe:
    uVar1 = CLOCK_GetHsLspiClkFreq();
    goto LAB_00018c7a;
  case 0xf:
    uVar1 = 0xf;
    break;
  case 0x10:
    uVar1 = 0x10;
    break;
  default:
    goto switchD_00018c0e_caseD_11;
  case 0x16:
    uVar1 = 0;
    goto LAB_00018c86;
  case 0x17:
    uVar1 = 1;
    goto LAB_00018c86;
  case 0x18:
    uVar1 = 2;
    goto LAB_00018c86;
  case 0x19:
    uVar1 = 3;
    goto LAB_00018c86;
  case 0x1a:
    uVar1 = 4;
LAB_00018c86:
    uVar1 = CLOCK_GetCTimerClkFreq(uVar1);
    goto LAB_00018c7a;
  case 0x1c:
  case 0x22:
    uVar1 = CLOCK_GetFreq(1);
    goto LAB_00018c7a;
  }
  uVar1 = CLOCK_GetFlexCommClkFreq(uVar1);
LAB_00018c7a:
  *param_3 = uVar1;
switchD_00018c0e_caseD_11:
  return 0;
}

/* ============================================================================
 * address:  0x00018ca8
 * name:     FUN_00018ca8
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018ca8(int param_1,uint param_2)

{
  uint uVar1;
  
  uVar1 = (param_2 & 0xff) >> 5;
  *(uint *)(param_1 + 0x28 + uVar1 * 4) =
       1 << (param_2 & 0x1f) | *(uint *)(param_1 + 0x28 + uVar1 * 4);
  return;
}

/* ============================================================================
 * address:  0x00018cc4
 * name:     FUN_00018cc4
 * size:     74 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018cc4(int param_1,uint param_2,undefined1 *param_3)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  
  iVar2 = (int)*(char *)((*(int **)(param_1 + 0x10))[2] + param_2);
  iVar3 = iVar2 * 0x130 + **(int **)(param_1 + 0x10);
  if (*(byte *)(*(int *)(param_1 + 4) + 0xc) < param_2) {
    uVar1 = 0xffffffea;
  }
  else {
    if ((*(char *)(iVar3 + 300) == '\0') || (iVar2 == -1)) {
      uVar1 = 0;
      *param_3 = 0;
    }
    else {
      *param_3 = 1;
      uVar1 = DMA_GetRemainingBytes(**(undefined4 **)(param_1 + 4));
    }
    *(undefined4 *)(param_3 + 4) = uVar1;
    uVar1 = 0;
    param_3[1] = *(undefined1 *)(iVar3 + 0x11c);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00018d0e
 * name:     FUN_00018d0e
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018d0e(int param_1,int param_2)

{
  int iVar1;
  
  iVar1 = *(char *)((*(int **)(param_1 + 0x10))[2] + param_2) * 0x130 + **(int **)(param_1 + 0x10);
  if (*(char *)(iVar1 + 300) != '\0') {
    DMA_AbortTransfer(iVar1 + 0x100);
    FUN_00018ca8(**(undefined4 **)(param_1 + 4),param_2);
    *(undefined1 *)(iVar1 + 300) = 0;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018d46
 * name:     FUN_00018d46
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00018d46(int param_1,int param_2,int param_3,int param_4)

{
  byte bVar1;
  undefined4 uVar2;
  
  if (param_3 == 0) {
    uVar2 = 0xfffffffb;
  }
  else {
    uVar2 = 0;
  }
  bVar1 = *(byte *)(param_1 + 0xc);
  if (param_4 == 2) {
    DMA_AbortTransfer();
  }
  *(byte *)(param_2 + 300) =
       (byte)(*(uint *)(*(int *)(param_2 + 0x108) + 0x38 + (uint)(bVar1 >> 5) * 4) >> (bVar1 & 0x1f)
             ) & 1;
                    /* WARNING: Could not recover jumptable at 0x00018d8c. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(param_2 + 0x118))
            (*(undefined4 *)(param_2 + 0x110),*(undefined4 *)(param_2 + 0x114),(uint)bVar1,uVar2);
  return;
}

/* ============================================================================
 * address:  0x00018dd6
 * name:     FUN_00018dd6
 * size:     310 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018dd6(int param_1,int *param_2,int param_3,int param_4)

{
  bool bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  byte bVar7;
  uint uVar8;
  int *piVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  int *piVar13;
  int local_48 [5];
  uint local_34;
  int local_30;
  byte local_2c;
  
  uVar11 = *(uint *)(param_1 + 0x128);
  uVar10 = uVar11 * 0x400;
  piVar9 = local_48;
  piVar13 = param_2 + 8;
  do {
    iVar4 = *param_2;
    iVar6 = param_2[1];
    param_2 = param_2 + 2;
    *piVar9 = iVar4;
    piVar9[1] = iVar6;
    piVar9 = piVar9 + 2;
  } while (param_2 != piVar13);
  bVar1 = false;
  uVar12 = uVar11;
  while( true ) {
    uVar3 = local_34;
    if (*(char *)(param_1 + 0x125) == '\0') {
      bVar7 = *(char *)(param_1 + 0x124) + 1;
      uVar8 = (uint)bVar7;
      *(byte *)(param_1 + 0x124) = bVar7;
      if (0xf < uVar8) {
        return 0xfffffff4;
      }
      if ((uVar10 < local_34) || (local_30 != 0)) {
        iVar4 = param_1 + uVar8 * 0x10;
      }
      else {
        iVar4 = 0;
        if (((int)((uint)local_2c << 0x19) < 0) && (iVar4 = param_1, uVar8 == 1)) {
          bVar1 = true;
          iVar4 = param_1 + 0x10;
        }
      }
    }
    else {
      iVar4 = *(int *)(*(int *)(param_1 + 0x120) + 0xc);
    }
    if ((local_2c & 0x3c) == 0x28) {
      param_3 = 0;
      uVar12 = 4;
      param_4 = param_3;
    }
    uVar8 = local_34;
    if (local_34 > uVar10) {
      uVar8 = uVar10;
    }
    uVar5 = DMA_SetChannelXferConfig(iVar4 != 0,local_34 <= uVar10,uVar12 & 0xff,param_3,param_4,uVar8);
    iVar2 = local_48[1];
    iVar6 = local_48[0];
    DMA_SetupDescriptor(*(undefined4 *)(param_1 + 0x120),uVar5,local_48[0],local_48[1],iVar4);
    *(int *)(param_1 + 0x120) = iVar4;
    if (uVar3 <= uVar10) break;
    local_34 = uVar3 + uVar11 * -0x400;
    if (param_3 != 0) {
      local_48[0] = iVar6 + uVar10;
    }
    if (param_4 != 0) {
      local_48[1] = iVar2 + uVar10;
    }
  }
  local_34 = 0;
  if (bVar1) {
    *(char *)(param_1 + 0x124) = *(char *)(param_1 + 0x124) + '\x01';
    uVar10 = DMA_SetChannelXferConfig(1,1,uVar12 & 0xff,param_3,param_4,0);
    DMA_SetupDescriptor(iVar4,uVar10 & 0xfffffffe,iVar6,iVar2,param_1);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018f0c
 * name:     FUN_00018f0c
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018f0c(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  ulonglong uVar6;
  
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
  uVar6 = FUN_0000deb4(6,param_2 + *(int *)(*(int *)(param_1 + 0x10) + 0x54),param_4);
  uVar4 = (undefined4)(uVar6 >> 0x20);
  if ((uVar6 & 0xb) == 0) {
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    FUN_0001de88(param_3,uVar4,param_4);
  }
  else {
    iVar3 = FUN_0000deb4(5,uVar4,param_4);
    if (iVar3 << 0x1f < 0) {
      bVar1 = (bool)isCurrentModePrivileged();
      if (bVar1) {
        setBasePriority(uVar5);
      }
      InstructionSynchronizationBarrier(0xf);
      return 0xfffffffb;
    }
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    FUN_0001ded6(param_3,0xff,param_4);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00018f78
 * name:     FUN_00018f78
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018f78(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 local_14;
  undefined4 uStack_10;
  
  iVar3 = *(int *)(param_1 + 0x10);
  local_14 = param_2;
  uStack_10 = param_3;
  FUN_0001d402(iVar3 + 0x3c,1,1,param_4,param_1);
  iVar1 = FUN_00010820(iVar3);
  FUN_000108b4(iVar3,4,&local_14);
  if (iVar1 == 0) {
    uVar2 = 0;
  }
  else {
    uVar2 = 0xfffffffb;
  }
  *(undefined4 *)(iVar3 + 0x54) = local_14;
  return uVar2;
}

/* ============================================================================
 * address:  0x00018fac
 * name:     FUN_00018fac
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00018fac(int param_1,int param_2,undefined4 param_3,undefined4 param_4)

{
  bool bVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  
  iVar4 = *(int *)(param_1 + 0x10);
  iVar3 = z_impl_k_sem_take(iVar4 + 0x3c,param_2,0xffffffff,0xffffffff,param_4);
  if (iVar3 == 0) {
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
    iVar3 = FUN_00010880(iVar4,param_2 + *(int *)(iVar4 + 0x54),param_3,param_4);
    bVar1 = (bool)isCurrentModePrivileged();
    if (bVar1) {
      setBasePriority(uVar5);
    }
    InstructionSynchronizationBarrier(0xf);
    FUN_00014098(iVar4 + 0x3c);
    uVar5 = 0;
    if (iVar3 != 0) {
      uVar5 = 0xffffffea;
    }
  }
  else {
    uVar5 = 0xfffffff3;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x0001900e
 * name:     FUN_0001900e
 * size:     88 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_0001900e(int param_1,code *param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint *puVar5;
  int iVar6;
  int local_34;
  uint local_30;
  int local_2c;
  uint local_28;
  int local_24;
  
  iVar2 = 0;
  (**(code **)(*(int *)(param_1 + 8) + 0x10))(param_1,&local_34,&local_30);
  uVar3 = 0;
  iVar6 = 0;
  do {
    if (local_30 <= uVar3) {
      return;
    }
    puVar5 = (uint *)(local_34 + uVar3 * 8);
    local_28 = puVar5[1];
    for (uVar4 = 0; local_24 = iVar6 + uVar4, uVar4 < *puVar5; uVar4 = uVar4 + 1) {
      local_2c = iVar2;
      iVar1 = (*param_2)(&local_2c,param_3);
      if (iVar1 == 0) {
        return;
      }
      iVar2 = iVar2 + local_28;
    }
    uVar3 = uVar3 + 1;
    iVar6 = local_24;
  } while( true );
}

/* ============================================================================
 * address:  0x00019066
 * name:     FUN_00019066
 * size:     192 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019066(int param_1,uint param_2,uint param_3)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  uint uVar6;
  int unaff_r7;
  bool bVar7;
  
  iVar1 = *(int *)(param_1 + 4);
  iVar5 = *(int *)(iVar1 + 4);
  iVar4 = *(int *)(iVar1 + 0x10);
  if ((param_3 & 0x30000) == 0x30000) {
    return 0xffffff7a;
  }
  iVar2 = *(int *)(iVar1 + 0xc);
  iVar1 = iVar4 * 0x20;
  if ((param_3 & 2) != 0) {
    unaff_r7 = iVar1 + param_2;
    *(uint *)(iVar2 + unaff_r7 * 4) = *(uint *)(iVar2 + unaff_r7 * 4) | 0x200;
  }
  uVar6 = param_3 << 0xf;
  bVar7 = (int)uVar6 < 0;
  if (bVar7) {
    unaff_r7 = iVar1 + param_2;
    uVar6 = *(uint *)(iVar2 + unaff_r7 * 4);
  }
  iVar1 = iVar1 + param_2;
  if (bVar7) {
    *(uint *)(iVar2 + unaff_r7 * 4) = uVar6 | 0x100;
  }
  *(uint *)(iVar2 + iVar1 * 4) = *(uint *)(iVar2 + iVar1 * 4) & 0xfffffff0;
  if ((param_3 & 0x30) != 0) {
    *(uint *)(iVar2 + iVar1 * 4) = *(uint *)(iVar2 + iVar1 * 4) & 0xffffffcf;
    if ((int)(param_3 << 0x1b) < 0) {
      uVar6 = *(uint *)(iVar2 + iVar1 * 4) | 0x20;
    }
    else {
      if (-1 < (int)(param_3 << 0x1a)) goto LAB_000190d6;
      uVar6 = *(uint *)(iVar2 + iVar1 * 4) | 0x10;
    }
    *(uint *)(iVar2 + iVar1 * 4) = uVar6;
  }
LAB_000190d6:
  uVar6 = 1 << (param_2 & 0xff);
  if ((int)(param_3 << 0xc) < 0) {
    *(uint *)(iVar5 + (iVar4 + 0x880) * 4) = uVar6;
  }
  if ((int)(param_3 << 0xd) < 0) {
    *(uint *)(iVar5 + (iVar4 + 0x8a0) * 4) = uVar6;
  }
  uVar3 = *(uint *)(iVar5 + (iVar4 + 0x800) * 4);
  if ((param_3 & 0x20000) == 0) {
    uVar6 = uVar3 & ~uVar6;
  }
  else {
    uVar6 = uVar6 | uVar3;
  }
  *(uint *)(iVar5 + (iVar4 + 0x800) * 4) = uVar6;
  return 0;
}

/* ============================================================================
 * address:  0x00019126
 * name:     FUN_00019126
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019126(int param_1,undefined4 *param_2)

{
  *param_2 = *(undefined4 *)
              (*(int *)(*(int *)(param_1 + 4) + 4) +
              (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x840) * 4);
  return 0;
}

/* ============================================================================
 * address:  0x0001915a
 * name:     FUN_0001915a
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001915a(int param_1,undefined4 param_2)

{
  *(undefined4 *)
   (*(int *)(*(int *)(param_1 + 4) + 4) + (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x880) * 4) =
       param_2;
  return 0;
}

/* ============================================================================
 * address:  0x0001916c
 * name:     FUN_0001916c
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001916c(int param_1,undefined4 param_2)

{
  *(undefined4 *)
   (*(int *)(*(int *)(param_1 + 4) + 4) + (*(int *)(*(int *)(param_1 + 4) + 0x10) + 0x8a0) * 4) =
       param_2;
  return 0;
}

/* ============================================================================
 * address:  0x00019190
 * name:     FUN_00019190
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019190(int param_1,undefined4 *param_2,int param_3)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  int iVar4;
  
  iVar4 = *(int *)(param_1 + 0x10);
  puVar1 = *(undefined4 **)(iVar4 + 4);
  if (puVar1 == (undefined4 *)0x0) {
LAB_000191d8:
    if (param_3 == 0) {
      return 0xffffffea;
    }
  }
  else {
    if (puVar1 == param_2) {
      uVar2 = *param_2;
      *(undefined4 *)(iVar4 + 4) = uVar2;
      if (param_2 == *(undefined4 **)(iVar4 + 8)) {
        *(undefined4 *)(iVar4 + 8) = uVar2;
      }
    }
    else {
      do {
        puVar3 = puVar1;
        puVar1 = (undefined4 *)*puVar3;
        if (puVar1 == (undefined4 *)0x0) goto LAB_000191d8;
      } while (param_2 != puVar1);
      *puVar3 = *param_2;
      if (param_2 == *(undefined4 **)(iVar4 + 8)) {
        *(undefined4 **)(iVar4 + 8) = puVar3;
      }
    }
    *param_2 = 0;
    if (param_3 == 0) {
      return 0;
    }
  }
  *param_2 = *(undefined4 *)(iVar4 + 4);
  *(undefined4 **)(iVar4 + 4) = param_2;
  if (*(int *)(iVar4 + 8) == 0) {
    *(undefined4 **)(iVar4 + 8) = param_2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x000191e2
 * name:     FUN_000191e2
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000191e2(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 4);
  FUN_000102ec(*(undefined4 *)(iVar1 + 4),*(undefined4 *)(iVar1 + 0x10),param_3,iVar1,param_4);
  return 0;
}

/* ============================================================================
 * address:  0x000191f2
 * name:     FUN_000191f2
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000191f2(int param_1,int param_2)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *puVar3;
  
  puVar1 = *(undefined4 **)(*(int *)(param_2 + 0x10) + 4);
  if (puVar1 != (undefined4 *)0x0) {
    iVar2 = *(int *)(*(int *)(param_2 + 4) + 0x10);
    puVar3 = (undefined4 *)*puVar1;
    while (puVar1 != (undefined4 *)0x0) {
      if ((puVar1[2] & 1 << (param_1 + iVar2 * -0x20 & 0xffU)) != 0) {
        (*(code *)puVar1[1])(param_2);
      }
      puVar1 = puVar3;
      if (puVar3 != (undefined4 *)0x0) {
        puVar3 = (undefined4 *)*puVar3;
      }
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00019228
 * name:     FUN_00019228
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019228(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  
  iVar1 = *(int *)(param_1 + 4);
  FUN_000102ec(*(undefined4 *)(iVar1 + 4),*(undefined4 *)(iVar1 + 0x10),param_3,iVar1,param_4);
  return 0;
}

/* ============================================================================
 * address:  0x00019238
 * name:     FUN_00019238
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019238(int param_1,uint param_2,uint param_3,uint param_4)

{
  longlong lVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  
  if ((((**(uint **)(param_1 + 4) <= param_2) || (CARRY4(param_3,param_4))) ||
      (lVar1 = (ulonglong)(param_3 + param_4) * 1000, (int)((ulonglong)lVar1 >> 0x20) != 0)) ||
     ((int)((ulonglong)param_3 * 1000 >> 0x20) != 0)) {
    uVar2 = 0xffffffea;
  }
  else {
    uVar4 = (*(uint **)(param_1 + 4))[1];
    iVar3 = uVar4 + param_2 * 0x10;
    uVar2 = FUN_00001858(*(undefined4 *)(uVar4 + param_2 * 0x10),*(undefined4 *)(iVar3 + 4),
                         (int)lVar1 * 1000,(int)((ulonglong)param_3 * 1000) * 1000,
                         *(undefined2 *)(iVar3 + 0xc),param_2);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001927c
 * name:     FUN_0001927c
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001927c(int param_1,uint param_2,uint param_3)

{
  longlong lVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  
  if ((param_2 < **(uint **)(param_1 + 4)) && (param_3 < 0x65)) {
    uVar5 = (*(uint **)(param_1 + 4))[1];
    iVar3 = uVar5 + param_2 * 0x10;
    uVar4 = *(uint *)(iVar3 + 8);
    lVar1 = (ulonglong)param_3 * (ulonglong)uVar4;
    uVar2 = FUN_00000a6c((int)lVar1,(int)((ulonglong)lVar1 >> 0x20),100,0,param_1,param_2);
    uVar2 = FUN_00001858(*(undefined4 *)(uVar5 + param_2 * 0x10),*(undefined4 *)(iVar3 + 4),uVar4,
                         uVar2,*(undefined2 *)(iVar3 + 0xc));
  }
  else {
    uVar2 = 0xffffffea;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000192d0
 * name:     FUN_000192d0
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000192d0(int param_1,undefined4 param_2)

{
  uint uVar1;
  uint *puVar2;
  
  puVar2 = *(uint **)(param_1 + 4);
  for (uVar1 = 0; uVar1 < *puVar2; uVar1 = uVar1 + 1) {
    FUN_00009f30(*(undefined4 *)(puVar2[1] + uVar1 * 0x10),param_2);
  }
  return 0;
}

/* ============================================================================
 * address:  0x000192f2
 * name:     FUN_000192f2
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000192f2(int param_1)

{
  undefined4 uVar1;
  int iVar2;
  int iVar3;
  int *piVar4;
  
  piVar4 = *(int **)(param_1 + 4);
  if (*piVar4 == 0) {
LAB_000192fa:
    uVar1 = 0xffffffed;
  }
  else {
    for (iVar3 = 0; iVar3 < *piVar4; iVar3 = iVar3 + 1) {
      iVar2 = storage_device_pointer_valid(*(undefined4 *)(piVar4[1] + iVar3 * 0x10));
      if (iVar2 == 0) goto LAB_000192fa;
    }
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001931e
 * name:     FUN_0001931e
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_0001931e(uint *param_1,uint param_2,uint *param_3)

{
  uint uVar1;
  
  uVar1 = *param_1;
  while( true ) {
    *param_3 = uVar1;
    if (*param_1 + (uint)(byte)param_1[1] * 8 <= uVar1) {
      return 0xfffffffe;
    }
    if (*(byte *)(uVar1 + 5) == param_2) break;
    uVar1 = uVar1 + 8;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019354
 * name:     FUN_00019354
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019354(uint *param_1,int param_2)

{
  uint *puVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  puVar1 = param_1;
  while (puVar1 != param_1 + param_2) {
    uVar3 = *puVar1;
    uVar4 = (uVar3 & 0xfffff) >> 0x12;
    uVar2 = uVar3 >> 0x14;
    if (uVar4 == 1) {
      uVar3 = uVar3 & 0xfbff;
    }
    else if (uVar4 == 2) {
      uVar3 = uVar3 & 0x7ff;
    }
    else if (uVar4 == 0) {
      uVar3 = uVar3 & 0x3ff;
    }
    *(uint *)(uVar2 * 4 + 0x40001000) = uVar3;
    puVar1 = puVar1 + 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019398
 * name:     FUN_00019398
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019398(int param_1,uint param_2,uint *param_3)

{
  undefined4 uVar1;
  int iVar2;
  code *pcVar3;
  int iVar4;
  uint local_14;
  uint *puStack_10;
  
  iVar4 = *(int *)(param_1 + 4);
  pcVar3 = *(code **)(*(int *)(*(int *)(iVar4 + 0xc) + 8) + 0xc);
  if ((pcVar3 == (code *)0x0) ||
     (local_14 = param_2, puStack_10 = param_3,
     iVar2 = (*pcVar3)(*(int *)(iVar4 + 0xc),*(undefined4 *)(iVar4 + 0x10),&local_14,pcVar3,param_1)
     , iVar2 != 0)) {
    uVar1 = 0xffffffea;
  }
  else {
    *param_3 = local_14 / *(uint *)(iVar4 + 4);
    param_3[1] = 0;
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x000193c6
 * name:     FUN_000193c6
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_000193c6(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  undefined4 *puVar3;
  int iVar4;
  undefined4 *local_1c;
  undefined4 uStack_18;
  undefined4 uStack_14;
  
  puVar3 = *(undefined4 **)(param_1 + 4);
  iVar4 = *(int *)(param_1 + 0x10);
  local_1c = param_2;
  uStack_18 = param_3;
  uStack_14 = param_4;
  iVar1 = FUN_0001931e(puVar3[2],0,&local_1c,param_4,param_1);
  if (-1 < iVar1) {
    iVar1 = FUN_00019354(*local_1c,*(undefined1 *)(local_1c + 1),0);
    if (iVar1 == 0) {
      SCTIMER_GetDefaultConfig(&local_1c);
      uStack_18._0_2_ = CONCAT11((char)puVar3[1] + -1,(undefined1)uStack_18);
      iVar1 = SCTIMER_Init(*puVar3,&local_1c);
      if (iVar1 == 0) {
        iVar1 = 0;
        iVar2 = iVar4;
        do {
          *(char *)(iVar2 + 0x50) = (char)iVar1;
          iVar1 = iVar1 + 1;
          *(undefined1 *)(iVar2 + 0x51) = 1;
          *(undefined1 *)(iVar2 + 0x52) = 0;
          iVar2 = iVar2 + 3;
        } while (iVar1 != 10);
        FUN_0001ded6(iVar4,0,0x28);
        iVar1 = 0;
      }
      else {
        iVar1 = -5;
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00019438
 * name:     FUN_00019438
 * size:     246 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019438(int param_1,uint param_2,uint param_3,uint param_4,byte param_5)

{
  undefined4 uVar1;
  int iVar2;
  code *pcVar3;
  uint uVar4;
  uint uVar5;
  int *piVar6;
  int iVar7;
  int iVar8;
  uint local_24;
  
  piVar6 = *(int **)(param_1 + 4);
  iVar7 = *(int *)(param_1 + 0x10);
  if (param_2 < 10) {
    if (param_3 == 0) {
      return 0xffffff7a;
    }
    iVar8 = iVar7 + param_2 * 3;
    *(byte *)(iVar8 + 0x51) = ~param_5 & 1;
    uVar4 = (param_4 * 100) / param_3;
    uVar5 = uVar4 & 0xff;
    if (uVar5 == 0) {
      iVar7 = *piVar6;
      *(uint *)(iVar7 + 4) = *(uint *)(iVar7 + 4) | 4;
      uVar4 = 1 << (param_2 & 0xff);
      if (*(char *)(iVar8 + 0x51) == '\x01') {
        uVar4 = *(uint *)(iVar7 + 0x50) & ~uVar4;
      }
      else {
        uVar4 = uVar4 | *(uint *)(iVar7 + 0x50);
      }
      *(uint *)(iVar7 + 0x50) = uVar4;
    }
    else {
      local_24 = param_4;
      if ((*(uint *)(iVar7 + param_2 * 4) == param_3) || (*(byte *)(iVar8 + 0x52) == uVar5)) {
        *(uint *)(iVar7 + param_2 * 4) = param_3;
        SCTIMER_UpdatePwmDutycycle(*piVar6,param_2 & 0xff,uVar5,*(undefined4 *)(iVar7 + param_2 * 4 + 0x28),
                     param_1,param_2,param_3);
      }
      else {
        *(uint *)(iVar7 + param_2 * 4) = param_3;
        pcVar3 = *(code **)(*(int *)(piVar6[3] + 8) + 0xc);
        if (((pcVar3 == (code *)0x0) ||
            (iVar2 = (*pcVar3)(piVar6[3],piVar6[4],&local_24), iVar2 != 0)) ||
           (uVar5 = piVar6[1], local_24 / uVar5 < param_3)) goto LAB_00019522;
        *(uint *)(*piVar6 + 4) = *(uint *)(*piVar6 + 4) | 4;
        *(char *)(iVar8 + 0x52) = (char)uVar4;
        iVar7 = SCTIMER_SetupPwm(*piVar6,param_2 * 3 + 0x50 + iVar7,0,(local_24 / uVar5) / param_3,
                             local_24,iVar7 + (param_2 + 10) * 4);
        if (iVar7 == 1) {
          return 0xffffff7a;
        }
        *(uint *)(*piVar6 + 4) = *(uint *)(*piVar6 + 4) & 0xfffffffb;
      }
    }
    uVar1 = 0;
  }
  else {
LAB_00019522:
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001968e
 * name:     FUN_0001968e
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_0001968e(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  int *piVar5;
  
  piVar5 = *(int **)(param_1 + 8);
  uVar3 = 0;
  if (*piVar5 != 0) {
    bVar1 = *(byte *)(*(int *)(param_1 + 4) + 0x1a);
    uVar3 = bVar1 & 1;
    if ((bVar1 & 1) == 0) {
      iVar4 = *(int *)(param_1 + 0x10);
      z_impl_k_mutex_lock(iVar4,param_2,0xffffffff,0xffffffff,param_4);
      iVar2 = *(int *)(iVar4 + 0x14) + 1;
      *(int *)(iVar4 + 0x14) = iVar2;
      if (iVar2 == 1) {
        uVar3 = (*(code *)*piVar5)(param_1);
        if ((int)uVar3 < 0) {
          *(int *)(iVar4 + 0x14) = *(int *)(iVar4 + 0x14) + -1;
        }
      }
      FUN_0001401c(iVar4);
    }
    else {
      uVar3 = 0;
    }
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x000196dc
 * name:     FUN_000196dc
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_000196dc(int param_1)

{
  return *(uint *)(param_1 + 0xe04) & 0xff0000ff | *(uint *)(param_1 + 8) & 0xffff00 |
         (*(uint *)(param_1 + 8) & 0xff) << 0x10;
}

/* ============================================================================
 * address:  0x00019700
 * name:     FUN_00019700
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019700(int param_1,undefined1 *param_2)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  
  iVar3 = **(int **)(param_1 + 4);
  iVar1 = FUN_000196dc(iVar3);
  if (iVar1 << 0x19 < 0) {
    uVar2 = 0;
    *param_2 = (char)*(undefined4 *)(iVar3 + 0xe30);
  }
  else {
    uVar2 = 0xffffffff;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019720
 * name:     FUN_00019720
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019720(int param_1,undefined4 param_2)

{
  int iVar1;
  int iVar2;
  int *piVar3;
  
  piVar3 = *(int **)(param_1 + 4);
  do {
    iVar2 = *piVar3;
    iVar1 = FUN_000196dc(iVar2);
  } while (-1 < iVar1 << 0x1b);
  *(undefined4 *)(iVar2 + 0xe20) = param_2;
  return;
}

/* ============================================================================
 * address:  0x00019738
 * name:     FUN_00019738
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

byte FUN_00019738(int param_1)

{
  uint uVar1;
  int iVar2;
  byte bVar3;
  
  iVar2 = **(int **)(param_1 + 4);
  uVar1 = FUN_000196dc(iVar2);
  bVar3 = (uVar1 & 0x164c) != 0;
  if ((uVar1 & 0x1650) != 0) {
    bVar3 = bVar3 | 2;
  }
  *(undefined4 *)(iVar2 + 8) = 0x1000;
  *(undefined4 *)(iVar2 + 0xe04) = 3;
  if ((uVar1 & 0x164f) != 0) {
    bVar3 = bVar3 | 4;
  }
  return bVar3;
}

/* ============================================================================
 * address:  0x0001977a
 * name:     FUN_0001977a
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_0001977a(int param_1,int param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  byte bVar3;
  int iVar4;
  int *piVar5;
  
  bVar3 = 0;
  piVar5 = *(int **)(param_1 + 4);
  while( true ) {
    uVar2 = (uint)bVar3;
    if (param_3 <= (int)uVar2) {
      return uVar2;
    }
    iVar4 = *piVar5;
    bVar3 = bVar3 + 1;
    iVar1 = FUN_000196dc(iVar4);
    if (-1 < iVar1 << 0x1a) break;
    *(uint *)(iVar4 + 0xe20) = (uint)*(byte *)(param_2 + uVar2);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000197ac
 * name:     FUN_000197ac
 * size:     50 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_000197ac(int param_1,int param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  byte bVar3;
  int iVar4;
  int *piVar5;
  
  bVar3 = 0;
  piVar5 = *(int **)(param_1 + 4);
  while( true ) {
    uVar2 = (uint)bVar3;
    if (param_3 <= (int)uVar2) {
      return uVar2;
    }
    iVar4 = *piVar5;
    bVar3 = bVar3 + 1;
    iVar1 = FUN_000196dc(iVar4);
    if (-1 < iVar1 << 0x19) break;
    *(char *)(param_2 + uVar2) = (char)*(undefined4 *)(iVar4 + 0xe30);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x000197ea
 * name:     FUN_000197ea
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_000197ea(int param_1)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = **(int **)(param_1 + 4);
  uVar1 = FUN_000196dc(iVar3);
  uVar2 = 0;
  if ((*(uint *)(iVar3 + 0xe10) & 4) != 0) {
    uVar2 = (uVar1 & 0x1f) >> 4;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001981c
 * name:     FUN_0001981c
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_0001981c(int param_1)

{
  uint uVar1;
  
  uVar1 = FUN_000196dc(**(undefined4 **)(param_1 + 4));
  return (uVar1 & 0x7f) >> 6;
}

/* ============================================================================
 * address:  0x00019842
 * name:     FUN_00019842
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019842(int param_1,undefined4 param_2,undefined4 param_3)

{
  undefined4 *puVar1;
  
  puVar1 = *(undefined4 **)(param_1 + 0x10);
  *puVar1 = param_2;
  puVar1[1] = param_3;
  return;
}

/* ============================================================================
 * address:  0x000198da
 * name:     FUN_000198da
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_000198da(int param_1)

{
  int iVar1;
  
  iVar1 = **(int **)(param_1 + 4);
  *(undefined4 *)(iVar1 + 0xc) = 0;
  *(undefined4 *)(iVar1 + 0xe10) = 8;
  return;
}

/* ============================================================================
 * address:  0x000198ea
 * name:     FUN_000198ea
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000198ea(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined8 uVar3;
  
  uVar3 = FUN_000197ea();
  if ((int)uVar3 == 0) {
    uVar2 = 0;
    if ((*(int *)(**(int **)(param_1 + 4) + 0xe10) << 0x1c < 0) &&
       (iVar1 = FUN_0001981c(param_1,(int)((ulonglong)uVar3 >> 0x20),
                             *(undefined4 *)(**(int **)(param_1 + 4) + 0xc)), uVar2 = 0, iVar1 != 0)
       ) {
      uVar2 = 1;
    }
  }
  else {
    uVar2 = 1;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019916
 * name:     FUN_00019916
 * size:     172 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int FUN_00019916(int param_1)

{
  int iVar1;
  code *pcVar2;
  undefined4 *puVar3;
  char cVar4;
  int iVar5;
  undefined4 local_30;
  undefined4 *local_2c;
  char local_28;
  undefined2 local_24;
  
  puVar3 = *(undefined4 **)(param_1 + 4);
  iVar5 = *(int *)(param_1 + 0x10);
  iVar1 = FUN_0001931e(puVar3[6],0,&local_2c);
  if (-1 < iVar1) {
    iVar1 = FUN_00019354(*local_2c,*(undefined1 *)(local_2c + 1),0);
    if (iVar1 == 0) {
      iVar1 = storage_device_pointer_valid(puVar3[1]);
      if (iVar1 == 0) {
        iVar1 = -0x13;
      }
      else {
        pcVar2 = *(code **)(*(int *)(puVar3[1] + 8) + 0xc);
        if ((pcVar2 == (code *)0x0) ||
           (iVar1 = (*pcVar2)(puVar3[1],puVar3[2],&local_30), iVar1 != 0)) {
          iVar1 = -0x16;
        }
        else {
          if (*(char *)(puVar3 + 4) == '\x01') {
            cVar4 = '\x03';
          }
          else {
            cVar4 = (*(char *)(puVar3 + 4) == '\x02') * '\x02';
          }
          FUN_0001ace8(&local_2c);
          local_24 = 0x101;
          local_2c = (undefined4 *)puVar3[3];
          *(undefined4 **)(iVar5 + 8) = local_2c;
          *(undefined1 *)(iVar5 + 0xc) = *(undefined1 *)(puVar3 + 4);
          *(undefined1 *)(iVar5 + 0xd) = 1;
          *(undefined2 *)(iVar5 + 0xe) = 3;
          local_28 = cVar4;
          USART_Init(*puVar3,&local_2c,local_30);
          (*(code *)puVar3[5])(param_1);
          iVar1 = 0;
        }
      }
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x000199d0
 * name:     FUN_000199d0
 * size:     244 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_000199d0(undefined4 *param_1)

{
  uint uVar1;
  ushort uVar2;
  uint uVar3;
  undefined4 *puVar4;
  int iVar5;
  uint uVar6;
  undefined4 uVar7;
  undefined4 *puVar8;
  uint uVar9;
  ushort uVar10;
  int *piVar11;
  uint uVar12;
  ushort uVar13;
  
  piVar11 = (int *)*param_1;
  if (*(ushort *)(piVar11 + 4) <= *(ushort *)(param_1 + 2)) {
    return 0;
  }
  iVar5 = (uint)*(ushort *)((int)param_1 + 10) * 4;
  uVar3 = *(uint *)(*piVar11 + (uint)*(ushort *)((int)param_1 + 10) * 4);
  uVar1 = uVar3 & 3;
  uVar9 = (uVar3 & 0xffff) >> 8;
  *(char *)((int)param_1 + 0x16) = (char)(uVar3 >> 8);
  uVar2 = (ushort)((uVar3 << 0x18) >> 0x10);
  uVar10 = uVar2 >> 10;
  if (uVar1 == 1) {
    uVar13 = (ushort)((uVar3 << 4) >> 0x14);
    uVar1 = *(uint *)(*piVar11 + iVar5 + 4);
    uVar10 = uVar2 >> 10 | (ushort)((uVar1 >> 0x1c) << 6);
    uVar12 = uVar1 & 0xffff;
    uVar6 = uVar3 >> 0x1c;
    uVar2 = (ushort)((uVar1 << 4) >> 0x14);
  }
  else {
    uVar13 = (ushort)(uVar3 >> 0x10);
    if (uVar1 == 2) {
      iVar5 = *piVar11 + iVar5;
      uVar12 = *(uint *)(iVar5 + 8);
      uVar10 = uVar2 >> 10 | (ushort)((*(uint *)(iVar5 + 4) >> 8) << 6);
      uVar6 = (uint)(char)*(uint *)(iVar5 + 4);
      uVar2 = *(ushort *)(iVar5 + 0xc);
    }
    else if (uVar1 == 0) {
      uVar6 = (uVar3 & 0xfffffff) >> 0x18;
      uVar12 = (uVar3 & 0xffffff) >> 0x10;
      uVar2 = uVar13 >> 0xc;
      uVar13 = 1;
    }
    else {
      iVar5 = *piVar11 + iVar5;
      uVar12 = *(uint *)(iVar5 + 8);
      uVar10 = uVar2 >> 10 | (ushort)((*(uint *)(iVar5 + 4) >> 8) << 6);
      uVar13 = *(ushort *)(iVar5 + 0x10);
      uVar2 = *(ushort *)(iVar5 + 0xc);
      uVar6 = (uint)(char)*(uint *)(iVar5 + 4);
    }
  }
  *(ushort *)((int)param_1 + 0x12) = uVar2;
  *(ushort *)(param_1 + 5) = uVar13;
  *(ushort *)(param_1 + 4) = uVar10;
  if (param_1[1] == 0) {
    param_1[6] = 0;
    param_1[8] = 0;
    goto LAB_00019a20;
  }
  puVar4 = (undefined4 *)(param_1[1] + uVar12);
  param_1[6] = puVar4;
  if (uVar6 == 0) {
    iVar5 = 0;
    if ((uVar9 & 0x30) != 0x20) goto LAB_00019a92;
    if (uVar9 < 0x40) {
      puVar8 = param_1 + 5;
LAB_00019aaa:
      param_1[8] = puVar8;
      goto LAB_00019aac;
    }
    puVar8 = (undefined4 *)0x0;
    if ((uVar9 & 0xc0) != 0x80) goto LAB_00019aaa;
    param_1[8] = param_1 + 5;
  }
  else {
    iVar5 = (int)puVar4 - uVar6;
LAB_00019a92:
    param_1[8] = iVar5;
    if ((uVar9 & 0xc0) != 0x80) {
LAB_00019aac:
      param_1[7] = puVar4;
      goto LAB_00019a20;
    }
  }
  param_1[7] = *puVar4;
LAB_00019a20:
  if ((uVar9 & 0xe) == 8) {
    uVar7 = *(undefined4 *)(piVar11[1] + (uint)*(ushort *)((int)param_1 + 0xe) * 4);
  }
  else {
    uVar7 = 0;
  }
  param_1[9] = uVar7;
  return 1;
}

/* ============================================================================
 * address:  0x00019ac4
 * name:     FUN_00019ac4
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019ac4(int *param_1)

{
  uint uVar1;
  short sVar2;
  ushort uVar3;
  uint uVar4;
  
  uVar3 = (short)param_1[2] + 1;
  *(ushort *)(param_1 + 2) = uVar3;
  if (uVar3 < *(ushort *)((int *)*param_1 + 4)) {
    uVar1 = *(uint *)(*(int *)*param_1 + (uint)*(ushort *)((int)param_1 + 10) * 4);
    uVar4 = uVar1 >> 8;
    *(ushort *)((int)param_1 + 10) = *(ushort *)((int)param_1 + 10) + (short)(1 << (uVar1 & 3));
    sVar2 = (short)param_1[3];
    if ((uVar4 & 0x30) == 0) {
      sVar2 = sVar2 + 1;
    }
    *(short *)(param_1 + 3) = sVar2;
    sVar2 = *(short *)((int)param_1 + 0xe);
    if ((uVar4 & 0xe) == 8) {
      sVar2 = sVar2 + 1;
    }
    *(short *)((int)param_1 + 0xe) = sVar2;
  }
  else {
    param_1[2] = 0;
    param_1[3] = 0;
  }
  return;
}

/* ============================================================================
 * address:  0x00019b14
 * name:     FUN_00019b14
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019b14(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  FUN_0001ded6(param_1 + 2,0,0x20);
  *param_1 = param_2;
  param_1[1] = param_3;
  FUN_000199d0(param_1);
  return;
}

/* ============================================================================
 * address:  0x00019b34
 * name:     FUN_00019b34
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019b34(int param_1,int *param_2,undefined4 param_3,undefined4 param_4)

{
  int *piVar1;
  uint uVar2;
  
  uVar2 = *(uint *)**(undefined4 **)(*param_2 + 8) >> 8 & 0xc0;
  if (uVar2 == 0x80) {
    piVar1 = param_2 + 1;
  }
  else {
    piVar1 = (int *)param_2[1];
  }
  FUN_00019b14(param_1,*(undefined4 **)(*param_2 + 8),piVar1,uVar2,param_4);
  *(int **)(param_1 + 0x20) = param_2 + 3;
  return;
}

/* ============================================================================
 * address:  0x00019b5a
 * name:     FUN_00019b5a
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool FUN_00019b5a(int param_1)

{
  FUN_00019ac4();
  FUN_000199d0();
  return *(short *)(param_1 + 8) != 0;
}

/* ============================================================================
 * address:  0x00019b70
 * name:     FUN_00019b70
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019b70(undefined4 *param_1,uint param_2)

{
  short sVar1;
  undefined4 uVar2;
  ushort uVar3;
  uint uVar4;
  int *piVar5;
  
  uVar3 = *(ushort *)(param_1 + 4);
  uVar4 = (uint)uVar3;
  if (uVar4 == param_2) {
LAB_00019b7c:
    uVar2 = 1;
  }
  else {
    piVar5 = (int *)*param_1;
    if (param_2 <= *(ushort *)(piVar5 + 5)) {
      if (param_2 < uVar4) {
        uVar3 = *(ushort *)(piVar5 + 4);
      }
      sVar1 = *(short *)(param_1 + 2);
      if (param_2 < uVar4) {
        *(ushort *)(param_1 + 2) = uVar3;
      }
      do {
        FUN_00019ac4(param_1);
        if (((((param_2 ^ *(uint *)(*piVar5 + (uint)*(ushort *)((int)param_1 + 10) * 4) >> 2) & 0x3f
              ) == 0) && (FUN_000199d0(), *(ushort *)(param_1 + 4) == param_2)) &&
           ((*(byte *)((int)param_1 + 0x16) & 0xf) != 10)) goto LAB_00019b7c;
      } while (*(short *)(param_1 + 2) != sVar1);
      FUN_000199d0(param_1);
    }
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019bd2
 * name:     FUN_00019bd2
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019bd2(undefined4 *param_1)

{
  short sVar1;
  undefined4 uVar2;
  
  if ((*(byte *)((int)param_1 + 0x16) & 0xf) == 10) {
    uVar2 = 1;
  }
  else {
    sVar1 = *(short *)(param_1 + 2);
    do {
      FUN_00019ac4(param_1);
      if ((*(uint *)(*(int *)*param_1 + (uint)*(ushort *)((int)param_1 + 10) * 4) & 0xfff) >> 8 ==
          10) {
        uVar2 = FUN_000199d0();
        return uVar2;
      }
    } while (*(short *)(param_1 + 2) != sVar1);
    FUN_000199d0();
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019c14
 * name:     thunk_FUN_00019b14
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

void thunk_FUN_00019b14(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  FUN_0001ded6(param_1 + 2,0,0x20);
  *param_1 = param_2;
  param_1[1] = param_3;
  FUN_000199d0(param_1);
  return;
}

/* ============================================================================
 * address:  0x00019c18
 * name:     thunk_FUN_00019b34
 * size:     4 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

void thunk_FUN_00019b34(int param_1,int *param_2,undefined4 param_3,undefined4 param_4)

{
  int *piVar1;
  uint uVar2;
  
  uVar2 = *(uint *)**(undefined4 **)(*param_2 + 8) >> 8 & 0xc0;
  if (uVar2 == 0x80) {
    piVar1 = param_2 + 1;
  }
  else {
    piVar1 = (int *)param_2[1];
  }
  FUN_00019b14(param_1,*(undefined4 **)(*param_2 + 8),piVar1,uVar2,param_4);
  *(int **)(param_1 + 0x20) = param_2 + 3;
  return;
}

/* ============================================================================
 * address:  0x00019c1c
 * name:     FUN_00019c1c
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019c1c(int param_1,int param_2,int param_3)

{
  undefined4 uVar1;
  int *piVar2;
  code *UNRECOVERED_JUMPTABLE;
  
  if (((*(short *)(param_3 + 0x12) == 8) &&
      (piVar2 = *(int **)(param_3 + 0x1c), piVar2 != (int *)0x0)) &&
     (((param_1 != 0 &&
       (UNRECOVERED_JUMPTABLE = (code *)*piVar2, UNRECOVERED_JUMPTABLE != (code *)0x0)) ||
      ((param_2 != 0 &&
       (UNRECOVERED_JUMPTABLE = (code *)*piVar2, param_1 = param_2,
       UNRECOVERED_JUMPTABLE != (code *)0x0)))))) {
                    /* WARNING: Could not recover jumptable at 0x00019c3a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (*UNRECOVERED_JUMPTABLE)(param_1,param_3,piVar2 + 1);
    return uVar1;
  }
  return 1;
}

/* ============================================================================
 * address:  0x00019c50
 * name:     FUN_00019c50
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019c50(undefined4 *param_1,undefined4 param_2,uint param_3)

{
  undefined4 uVar1;
  int iVar2;
  
  if (((param_3 == 0) || ((code *)*param_1 == (code *)0x0)) ||
     ((!CARRY4(param_3,param_1[3]) &&
      ((param_3 + param_1[3] <= (uint)param_1[2] && (iVar2 = (*(code *)*param_1)(), iVar2 != 0))))))
  {
    uVar1 = 1;
    param_1[3] = param_1[3] + param_3;
  }
  else {
    uVar1 = 0;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00019c80
 * name:     FUN_00019c80
 * size:     80 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019c80(undefined4 param_1,uint param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  byte *pbVar2;
  int iVar3;
  uint uVar4;
  undefined4 local_14;
  undefined4 uStack_10;
  undefined4 uStack_c;
  
  uVar4 = param_2 & 0xff;
  local_14 = param_2;
  uStack_10 = param_3;
  uStack_c = param_4;
  if (param_2 < 0x80) {
    iVar3 = 1;
  }
  else {
    uVar4 = param_2 & 0x7f;
    param_2 = param_2 >> 7;
    pbVar2 = (byte *)&local_14;
    iVar1 = 0;
    do {
      iVar3 = iVar1;
      *pbVar2 = (byte)uVar4 | 0x80;
      uVar4 = param_2 & 0x7f;
      param_2 = param_2 >> 7;
      if (iVar3 + 1 == 4) break;
      pbVar2 = pbVar2 + 1;
      iVar1 = iVar3 + 1;
    } while (param_2 != 0);
    *(char *)((int)&local_14 + iVar3 + 1) = (char)uVar4;
    iVar3 = iVar3 + 2;
  }
  FUN_00019c50(param_1,&local_14,iVar3,uVar4,param_1);
  return;
}

/* ============================================================================
 * address:  0x00019cda
 * name:     FUN_00019cda
 * size:     200 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019cda(undefined4 param_1,int param_2)

{
  short sVar1;
  undefined4 uVar2;
  uint uVar3;
  byte bVar4;
  uint uVar5;
  int iVar6;
  byte *pbVar7;
  byte abStack_1c [4];
  byte local_18 [5];
  undefined1 local_13;
  
  sVar1 = *(short *)(param_2 + 0x12);
  bVar4 = *(byte *)(param_2 + 0x16) & 0xf;
  if (bVar4 == 2) {
    if (sVar1 == 1) {
      uVar3 = (uint)**(byte **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
    if (sVar1 == 2) {
      uVar3 = (uint)**(ushort **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
    if (sVar1 == 4) {
      uVar3 = **(uint **)(param_2 + 0x1c);
      goto LAB_00019cf2;
    }
LAB_00019d94:
    uVar2 = 0;
  }
  else {
    if (sVar1 == 1) {
      uVar3 = (uint)**(char **)(param_2 + 0x1c);
    }
    else if (sVar1 == 2) {
      uVar3 = (uint)**(short **)(param_2 + 0x1c);
    }
    else {
      if (sVar1 != 4) goto LAB_00019d94;
      uVar3 = **(uint **)(param_2 + 0x1c);
    }
    if (bVar4 == 3) {
      uVar2 = FUN_00019c80(param_1,uVar3 << 1 ^ (int)uVar3 >> 0x1f);
      return uVar2;
    }
    if (-1 < (int)uVar3) {
LAB_00019cf2:
      uVar2 = FUN_00019c80(param_1,uVar3);
      return uVar2;
    }
    uVar5 = uVar3 & 0x7f;
    iVar6 = 4;
    pbVar7 = abStack_1c;
    do {
      uVar3 = uVar3 >> 7;
      iVar6 = iVar6 + -1;
      *pbVar7 = (byte)uVar5 | 0x80;
      uVar5 = uVar3 & 0x7f;
      pbVar7 = pbVar7 + 1;
    } while (iVar6 != 0);
    uVar3 = 0x1fffffff;
    iVar6 = 4;
    uVar5 = uVar5 | 0x70;
    pbVar7 = abStack_1c + 3;
    do {
      iVar6 = iVar6 + 1;
      pbVar7 = pbVar7 + 1;
      *pbVar7 = (byte)uVar5 | 0x80;
      uVar5 = uVar3 & 0x7f;
      uVar3 = uVar3 >> 7;
    } while (iVar6 != 9);
    local_13 = (undefined1)uVar5;
    uVar2 = FUN_00019c50(param_1,abStack_1c,10);
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00019d98
 * name:     FUN_00019d98
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019d98(undefined4 param_1,undefined4 param_2)

{
  FUN_00019c50(param_1,param_2,4);
  return;
}

/* ============================================================================
 * address:  0x00019d9e
 * name:     FUN_00019d9e
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019d9e(undefined4 param_1,uint param_2,int param_3)

{
  FUN_00019c80(param_1,param_2 | param_3 << 3);
  return;
}

/* ============================================================================
 * address:  0x00019da6
 * name:     FUN_00019da6
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019da6(undefined4 param_1,int param_2)

{
  undefined4 uVar1;
  
  switch(*(byte *)(param_2 + 0x16) & 0xf) {
  case 0:
  case 1:
  case 2:
  case 3:
    uVar1 = 0;
    break;
  case 4:
    uVar1 = 5;
    break;
  case 5:
    uVar1 = 1;
    break;
  case 6:
  case 7:
  case 8:
  case 9:
  case 0xb:
    uVar1 = 2;
    break;
  default:
    return 0;
  }
  uVar1 = FUN_00019d9e(param_1,uVar1,*(undefined2 *)(param_2 + 0x10));
  return uVar1;
}

/* ============================================================================
 * address:  0x00019dda
 * name:     FUN_00019dda
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void FUN_00019dda(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  
  iVar1 = FUN_00019c80(param_1,param_3);
  if (iVar1 != 0) {
    FUN_00019c50(param_1,param_2,param_3);
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00019dfa
 * name:     FUN_00019dfa
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FUN_00019dfa(int *param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  int local_28;
  int local_24;
  int iStack_20;
  int local_1c;
  
  FUN_0001ded6(&local_28,0,0x10);
  iVar1 = FUN_0001a068(&local_28,param_2,param_3);
  if ((iVar1 != 0) && (iVar2 = FUN_00019c80(param_1,local_1c), iVar1 = local_1c, iVar2 != 0)) {
    local_28 = *param_1;
    if (local_28 == 0) {
      uVar3 = FUN_00019c50(param_1,0,local_1c);
      return uVar3;
    }
    if ((uint)(param_1[3] + local_1c) <= (uint)param_1[2]) {
      local_24 = param_1[1];
      iStack_20 = local_1c;
      local_1c = 0;
      uVar3 = FUN_0001a068(&local_28,param_2,param_3);
      param_1[3] = param_1[3] + local_1c;
      param_1[1] = local_24;
      if (iVar1 == local_1c) {
        return uVar3;
      }
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00019e6e
 * name:     FUN_00019e6e
 * size:     448 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint FUN_00019e6e(int *param_1,int *param_2)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  byte bVar4;
  ushort uVar5;
  int *piVar6;
  undefined1 local_30 [12];
  int local_24;
  
  bVar4 = *(byte *)((int)param_2 + 0x16) & 0x30;
  if (bVar4 == 0x30) {
    if (*(short *)param_2[8] != (short)param_2[4]) {
      return 1;
    }
  }
  else if (bVar4 == 0x10) {
    if ((char *)param_2[8] == (char *)0x0) {
      if ((*(byte *)((int)param_2 + 0x16) < 0x40) && (iVar2 = FUN_0000ee90(param_2), iVar2 != 0)) {
        return 1;
      }
    }
    else if (*(char *)param_2[8] == '\0') {
      return 1;
    }
  }
  bVar4 = *(byte *)((int)param_2 + 0x16);
  if (param_2[7] == 0) {
    return (uint)((bVar4 & 0x30) != 0);
  }
  if ((bVar4 & 0xc0) == 0x40) {
    if (*(code **)(*param_2 + 0xc) != (code *)0x0) {
                    /* WARNING: Could not recover jumptable at 0x00019ee0. Too many branches */
                    /* WARNING: Treating indirect jump as call */
      uVar1 = (**(code **)(*param_2 + 0xc))(0,param_1,param_2);
      return uVar1;
    }
  }
  else {
    if ((bVar4 & 0x30) != 0x20) {
      uVar1 = FUN_0000ef60(param_1,param_2);
      return uVar1;
    }
    uVar1 = (uint)*(ushort *)param_2[8];
    if (uVar1 != 0) {
      if (((bVar4 & 0xc0) == 0x80) || (uVar1 <= *(ushort *)(param_2 + 5))) {
        if (5 < (bVar4 & 0xf)) {
          uVar5 = 0;
          do {
            if ((*(byte *)((int)param_2 + 0x16) & 0xce) == 0x86) {
              piVar6 = (int *)param_2[7];
              iVar2 = *piVar6;
              param_2[7] = iVar2;
              if (iVar2 != 0) {
                iVar2 = FUN_0000ef60(param_1,param_2);
                param_2[7] = (int)piVar6;
                goto LAB_0001a010;
              }
              iVar2 = FUN_00019da6();
              if (iVar2 == 0) {
LAB_00019fdc:
                param_2[7] = (int)piVar6;
                return 0;
              }
              local_30[0] = 0;
              iVar2 = FUN_00019c50(param_1,local_30,1);
              if (iVar2 == 0) goto LAB_00019fdc;
              param_2[7] = (int)piVar6;
            }
            else {
              iVar2 = FUN_0000ef60(param_1,param_2);
LAB_0001a010:
              if (iVar2 == 0) {
                return 0;
              }
            }
            uVar5 = uVar5 + 1;
            param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
            if (uVar1 <= uVar5) {
              return 1;
            }
          } while( true );
        }
        iVar2 = FUN_00019d9e(param_1,2,(short)param_2[4]);
        if (iVar2 != 0) {
          bVar4 = *(byte *)((int)param_2 + 0x16) & 0xf;
          if (bVar4 == 4) {
            iVar2 = uVar1 << 2;
          }
          else if (bVar4 == 5) {
            iVar2 = uVar1 << 3;
          }
          else {
            uVar5 = 0;
            FUN_0001ded6(local_30,0,0x10);
            iVar2 = param_2[7];
            do {
              iVar3 = FUN_00019cda(local_30,param_2);
              if (iVar3 == 0) {
                return 0;
              }
              uVar5 = uVar5 + 1;
              param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
            } while (uVar5 < uVar1);
            param_2[7] = iVar2;
            iVar2 = local_24;
          }
          iVar3 = FUN_00019c80(param_1,iVar2);
          if (iVar3 != 0) {
            if (*param_1 == 0) {
              uVar1 = FUN_00019c50(param_1,0,iVar2);
              return uVar1;
            }
            uVar5 = 0;
            while( true ) {
              if ((*(byte *)((int)param_2 + 0x16) & 0xe) == 4) {
                if (*(short *)((int)param_2 + 0x12) != 4) {
                  return 0;
                }
                iVar2 = FUN_00019d98(param_1,param_2[7]);
              }
              else {
                iVar2 = FUN_00019cda(param_1,param_2);
              }
              if (iVar2 == 0) break;
              uVar5 = uVar5 + 1;
              param_2[7] = param_2[7] + (uint)*(ushort *)((int)param_2 + 0x12);
              if (uVar1 <= uVar5) {
                return 1;
              }
            }
            return 0;
          }
        }
      }
      return 0;
    }
  }
  return 1;
}

