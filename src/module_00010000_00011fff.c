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
 * (bucket 0x00010000-0x00011fff). */

/* ============================================================================
 * address:  0x00010004
 * name:     wait_for_control_bits_then_write_two_division_results
 * size:     92 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void wait_for_control_bits_then_write_two_division_results(int param_1)

{
  unsigned int uVar1;
  unsigned int uVar2;
  unsigned int uVar3;
  unsigned int uVar4;
  unsigned int uVar5;

  for (;;) {
    uVar2 = *(unsigned int *)(param_1 + 0xf0);
    if ((uVar2 & 0x01000000) == 0) {
      continue;
    }
    uVar3 = *(unsigned int *)(param_1 + 0xf4);
    if ((uVar3 & 0x01000000) != 0) {
      break;
    }
  }
  uVar4 = 0x1ffff - (uVar2 & 0xffff);
  uVar5 = 0x1ffff - (uVar3 & 0xffff);
  uVar1 = (uVar2 << 16) / uVar4;
  *(unsigned int *)(param_1 + 0xf8) = uVar1 | 0x01000000;
  uVar1 = (uVar3 << 16) / uVar5;
  *(unsigned int *)(param_1 + 0xfc) = uVar1 | 0x01000000;
  while ((*(unsigned int *)(param_1 + 0x14) & 0x400) == 0) {
  }
  return;
}

/* ============================================================================
 * address:  0x00010060
 * name:     DMA_GetInstance
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 DMA_GetInstance(int param_1)

{
  undefined4 uVar1;
  
  if (param_1 == DAT_00010078) {
    return 0;
  }
  if (param_1 == DAT_00010078 + 0x25000) {
    uVar1 = 1;
  }
  else {
    uVar1 = 2;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001007c
 * name:     DMA_Init
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_Init(uint *param_1)

{
  ushort uVar1;
  int iVar2;
  
  iVar2 = DMA_GetInstance((int)param_1);
  uVar1 = *(ushort *)(DAT_000100bc + iVar2 * 2);
  *(int *)(((uVar1 >> 8) + 0x88) * 4 + 0x40000000) = 1 << (sbyte)uVar1;
  RESET_PeripheralReset(*(undefined4 *)(DAT_000100c0 + iVar2 * 4));
  param_1[2] = *(uint *)(DAT_000100c4 + iVar2 * 4);
  *param_1 = *param_1 | 1;
  return;
}

/* ============================================================================
 * address:  0x000100c8
 * name:     DMA_Deinit
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_Deinit(uint *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  ushort uVar1;
  uint uVar2;
  undefined8 uVar3;
  
  uVar2 = *param_1;
  *param_1 = uVar2 & 0xfffffffe;
  uVar3 = DMA_GetInstance(param_1,1,uVar2 & 0xfffffffe,param_4,param_4);
  uVar1 = *(ushort *)(DAT_000100f4 + (int)uVar3 * 2);
  *(int *)(((uVar1 >> 8) + 0x90) * 4 + 0x40000000) = (int)((ulonglong)uVar3 >> 0x20) << (sbyte)uVar1
  ;
  return;
}

/* ============================================================================
 * address:  0x000100f8
 * name:     DMA_CreateHandle
 * size:     96 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_CreateHandle(int param_1,undefined4 param_2)

{
  int iVar1;
  uint extraout_r2;
  uint uVar2;
  undefined8 uVar3;
  
  uVar3 = DMA_GetInstance(param_2);
  fill_bytes_with_value(param_1,0,0x10);
  *(int *)(DAT_00010158 + ((int)uVar3 * 0x17 + extraout_r2) * 4) = param_1;
  iVar1 = DAT_0001015c;
  *(int *)(param_1 + 8) = (int)((ulonglong)uVar3 >> 0x20);
  uVar2 = (uint)*(char *)(iVar1 + (int)uVar3);
  *(char *)(param_1 + 0xc) = (char)extraout_r2;
  if (-1 < (int)uVar2) {
    *(int *)(DAT_00010160 + (uVar2 >> 5) * 4) = 1 << (uVar2 & 0x1f);
  }
  uVar2 = (extraout_r2 & 0xff) >> 5;
  iVar1 = *(int *)(param_1 + 8) + 0x48;
  *(uint *)(iVar1 + uVar2 * 4) = 1 << (extraout_r2 & 0x1f) | *(uint *)(iVar1 + uVar2 * 4);
  return;
}

/* ============================================================================
 * address:  0x00010164
 * name:     DMA_SubmitChannelTransferParameter
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_SubmitChannelTransferParameter(int param_1)

{
  undefined8 uVar1;
  
  uVar1 = DMA_GetInstance(*(undefined4 *)(param_1 + 8));
  DMA_SetupDescriptor(*(int *)(DAT_00010198 + (int)uVar1 * 4) + (uint)*(byte *)(param_1 + 0xc) * 0x10);
  *(int *)(*(int *)(param_1 + 8) + (uint)*(byte *)(param_1 + 0xc) * 0x10 + 0x408) =
       (int)((ulonglong)uVar1 >> 0x20);
  return;
}

/* ============================================================================
 * address:  0x0001019c
 * name:     DMA_SubmitChannelTransfer
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 DMA_SubmitChannelTransfer(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  undefined2 uVar5;
  int iVar6;
  int iVar7;
  undefined8 uVar8;
  int iVar9;
  undefined4 *puVar10;
  
  uVar4 = (uint)*(byte *)(param_1 + 0xc);
  iVar6 = *(int *)(param_1 + 8);
  if ((int)((*(uint *)(iVar6 + 0x30 + (uint)(*(byte *)(param_1 + 0xc) >> 5) * 4) >> (uVar4 & 0x1f))
           << 0x1f) < 0) {
    uVar2 = 5000;
  }
  else {
    iVar9 = param_1;
    puVar10 = param_2;
    uVar8 = DMA_GetInstance(iVar6);
    iVar3 = (int)((ulonglong)uVar8 >> 0x20);
    iVar7 = *(int *)(DAT_0001021c + (int)uVar8 * 4);
    DMA_SetChannelConfig(iVar6,uVar4,*(undefined4 *)(iVar3 + 0x10),*(undefined1 *)(iVar3 + 0x14),iVar9,
                 puVar10,param_3,param_4);
    iVar6 = param_2[4];
    if (iVar6 == 0) {
      uVar1 = 0;
      uVar5 = 0;
    }
    else {
      uVar5 = *(undefined2 *)(iVar6 + 4);
      uVar1 = (*(ushort *)(iVar6 + 2) & 0xfff) >> 8;
    }
    DMA_SetupChannelDescriptor(iVar7 + uVar4 * 0x10,param_2[3],*param_2,param_2[1],param_2[2],uVar5,uVar1);
    uVar2 = 0;
    *(undefined4 *)(*(int *)(param_1 + 8) + (uint)*(byte *)(param_1 + 0xc) * 0x10 + 0x408) =
         param_2[3];
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x00010220
 * name:     DMA_IRQHandle
 * size:     200 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw ABI model: the caller-supplied controller base enters in r0, and the
 * incoming r3 value occupies the fifth stack-argument position at each
 * callback call. This is candidate-static flow, not proof of runtime dispatch. */
void DMA_IRQHandle(int param_1,undefined4 param_2,undefined4 param_3,undefined4 in_r3)

{
  int iVar1;
  uint uVar2;
  undefined4 *puVar3;
  uint uVar4;
  int *piVar5;
  int iVar6;
  
  iVar1 = DMA_GetInstance(param_1);
  iVar6 = 0;
  piVar5 = (int *)(iVar1 * 0x5c + DAT_000102e8);
  do {
    puVar3 = (undefined4 *)*piVar5;
    if (puVar3 != (undefined4 *)0x0) {
      uVar2 = (uint)(*(byte *)(puVar3 + 3) >> 5);
      uVar4 = *(byte *)(puVar3 + 3) & 0x1f;
      iVar1 = puVar3[2] + 0x58;
      if ((int)((*(uint *)(puVar3[2] + 0x48 + uVar2 * 4) >> uVar4) << 0x1f) < 0) {
        if ((int)((*(uint *)(iVar1 + uVar2 * 4) >> uVar4) << 0x1f) < 0) {
          *(int *)(iVar1 + uVar2 * 4) = 1 << uVar4;
          if ((code *)*puVar3 != (code *)0x0) {
            (*(code *)*puVar3)(puVar3,puVar3[1],1,0,in_r3);
          }
        }
        if ((int)((*(uint *)(puVar3[2] + 0x60 + (uint)(*(byte *)(puVar3 + 3) >> 5) * 4) >> uVar4) <<
                 0x1f) < 0) {
          *(int *)(puVar3[2] + 0x60 + (uint)(*(byte *)(puVar3 + 3) >> 5) * 4) = 1 << uVar4;
          if ((code *)*puVar3 != (code *)0x0) {
            (*(code *)*puVar3)(puVar3,puVar3[1],1,1,in_r3);
          }
        }
      }
      if ((int)((*(uint *)(puVar3[2] + 0x40 + (uint)(*(byte *)(puVar3 + 3) >> 5) * 4) >> uVar4) <<
               0x1f) < 0) {
        *(int *)(puVar3[2] + 0x40 + (uint)(*(byte *)(puVar3 + 3) >> 5) * 4) = 1 << uVar4;
        if ((code *)*puVar3 != (code *)0x0) {
          (*(code *)*puVar3)(puVar3,puVar3[1],0,2,in_r3);
        }
      }
    }
    iVar6 = iVar6 + 1;
    piVar5 = piVar5 + 1;
  } while (iVar6 != 0x17);
  return;
}

/* ============================================================================
 * address:  0x000102ec
 * name:     enable_clock_bit_and_reset_peripheral_by_index
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void enable_clock_bit_and_reset_peripheral_by_index(undefined4 param_1,int param_2)

{
  ushort uVar1;
  
  uVar1 = *(ushort *)(DAT_00010310 + param_2 * 2);
  *(int *)(((uVar1 >> 8) + 0x88) * 4 + 0x40000000) = 1 << (sbyte)uVar1;
  RESET_PeripheralReset(*(undefined4 *)(DAT_00010314 + param_2 * 4));
  return;
}

/* ============================================================================
 * address:  0x00010318
 * name:     reset_gpio_port_and_configure_priority_mask
 * size:     96 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void reset_gpio_port_and_configure_priority_mask(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  
  puVar3 = DAT_00010378;
  if (param_1 == 0x40004000) {
    fill_bytes_with_value(DAT_00010380,0,0x20,param_4,param_4);
    uVar4 = 8;
  }
  else {
    uVar4 = 2;
    *DAT_00010378 = 0;
    puVar3[1] = 0;
  }
  uVar6 = 0;
  uVar5 = 0;
  do {
    iVar1 = uVar5 * 3;
    uVar5 = uVar5 + 1;
    uVar6 = uVar6 | 6 << (iVar1 + 8U & 0xff);
  } while (uVar5 < uVar4);
  if (param_1 == 0x40004000) {
    _DAT_40000220 = 0x40000;
    uVar2 = 0x12;
  }
  else {
    _DAT_40000228 = 0x40000000;
    uVar2 = DAT_0001037c;
  }
  RESET_PeripheralReset(uVar2);
  *(uint *)(param_1 + 0x30) = uVar6;
  return;
}

/* ============================================================================
 * address:  0x00010384
 * name:     configure_gpio_pin_interrupt_trigger_and_callback
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_gpio_pin_interrupt_trigger_and_callback(uint *param_1,uint param_2,uint param_3,undefined4 param_4)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  
  iVar3 = DAT_000103c8;
  if (param_1 != (uint *)0x40004000) {
    iVar3 = DAT_000103cc;
  }
  uVar2 = 1 << (param_2 & 0xff);
  param_1[7] = uVar2;
  param_1[8] = uVar2;
  *(undefined4 *)(iVar3 + param_2 * 4) = param_4;
  uVar1 = uVar2;
  if ((param_3 & 0x10) == 0) {
    uVar1 = 0;
  }
  *param_1 = *param_1 & ~uVar2 | uVar1;
  if ((param_3 & 0x11) == 0) {
    param_1[3] = uVar2;
  }
  else {
    param_1[2] = uVar2;
  }
  if ((int)(param_3 << 0x1e) < 0) {
    param_1[5] = uVar2;
  }
  else {
    param_1[6] = uVar2;
  }
  return;
}

/* ============================================================================
 * address:  0x00010408
 * name:     SCTIMER_Init
 * size:     154 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 SCTIMER_Init(uint *param_1,byte *param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 uVar1;
  undefined4 *puVar2;
  
  _DAT_40000224 = 4;
  RESET_PeripheralReset(DAT_000104a4);
  *param_1 = (param_2[2] & 0xf) << 3 | (param_2[1] & 3) << 1 | (uint)*param_2 |
             (param_2[8] & 0xf) << 9;
  param_1[1] = (uint)param_2[5] << 5 | (uint)param_2[3] << 4 | 4;
  param_1[1] = param_1[1] | 8;
  if (*param_2 == 0) {
    param_1[1] = (uint)param_2[6] << 0x15 | (uint)param_2[4] << 0x14 | param_1[1] | 0x40000;
    param_1[1] = param_1[1] | 0x80000;
  }
  param_1[0x14] = (uint)param_2[7];
  *DAT_000104a8 = 0;
  *DAT_000104ac = 0;
  uVar1 = DAT_000104b4;
  *DAT_000104b0 = 0;
  puVar2 = DAT_000104b8;
  *DAT_000104b8 = 0;
  fill_bytes_with_value(uVar1,0,0x40,puVar2,param_4);
  *DAT_000104bc = DAT_000104c0;
  return 0;
}

/* ============================================================================
 * address:  0x000104c4
 * name:     SCTIMER_CreateAndScheduleEvent
 * size:     252 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1
SCTIMER_CreateAndScheduleEvent(int *param_1,uint param_2,int param_3,uint param_4,char param_5,uint *param_6)

{
  uint *puVar1;
  uint *puVar2;
  uint *puVar3;
  uint uVar4;
  uint uVar5;
  
  puVar3 = DAT_000105cc;
  puVar2 = DAT_000105c8;
  puVar1 = DAT_000105c0;
  uVar4 = *DAT_000105c0;
  if (0xf < uVar4) {
    return 1;
  }
  uVar5 = (param_2 & 0x3fff) >> 0xc;
  if (uVar5 == 2) {
    param_1[(uVar4 + 0x60) * 2 + 1] = param_2 | (param_4 & 0xf) << 6;
  }
  else {
    if ((int)((9U >> uVar5) << 0x1f) < 0) {
      param_2 = param_2 | (param_4 & 0xf) << 6;
    }
    if (param_5 == '\x01') {
      if (*param_1 << 0x1f < 0) {
        return 1;
      }
      uVar5 = *DAT_000105c8;
      if (0xf < uVar5) {
        return 1;
      }
      *(short *)(param_1 + uVar5 + 0x40) = (short)param_3;
      *(short *)(param_1 + uVar5 + 0x80) = (short)param_3;
    }
    else {
      if (param_5 == '\x02') {
        if ((*param_1 << 0x1f < 0) || (uVar5 = *DAT_000105cc, 0xf < uVar5)) {
          return 1;
        }
        param_1[uVar5 + 0x40] = (uint)*(ushort *)(param_1 + uVar5 + 0x40) | param_3 << 0x10;
        param_1[uVar5 + 0x80] = (uint)*(ushort *)(param_1 + uVar5 + 0x80) | param_3 << 0x10;
        param_1[(uVar4 + 0x60) * 2 + 1] = param_2 | uVar5 | 0x10;
        *puVar3 = uVar5 + 1;
        goto LAB_000104f2;
      }
      if (param_5 != '\x04') {
        return 1;
      }
      if (-1 < *param_1 << 0x1f) {
        return 1;
      }
      uVar5 = *DAT_000105c8;
      if (0xf < uVar5) {
        return 1;
      }
      param_1[uVar5 + 0x40] = param_3;
      param_1[uVar5 + 0x80] = param_3;
    }
    param_1[(uVar4 + 0x60) * 2 + 1] = param_2 | uVar5;
    *puVar2 = uVar5 + 1;
  }
LAB_000104f2:
  param_1[(uVar4 + 0x60) * 2] = 1 << (*DAT_000105c4 & 0xff);
  *param_6 = uVar4;
  *puVar1 = uVar4 + 1;
  return 0;
}

/* ============================================================================
 * address:  0x000105d0
 * name:     SCTIMER_SetupPwm
 * size:     380 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4
SCTIMER_SetupPwm(int param_1,byte *param_2,int param_3,uint param_4,uint param_5,uint *param_6)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint local_28;
  uint local_24 [2];
  
  local_28 = 0;
  local_24[0] = 0;
  if (0x10 < *DAT_0001074c + 2U) {
    return 1;
  }
  param_5 = param_5 / (((*(uint *)(param_1 + 4) & 0x1fff) >> 5) + 1);
  if (param_3 == 1) {
    *(uint *)(param_1 + 4) = *(uint *)(param_1 + 4) | 0x10;
  }
  else if (param_3 == 0) {
    param_5 = param_5 / param_4 - 1;
    goto LAB_00010620;
  }
  param_5 = param_5 / (param_4 << 1);
LAB_00010620:
  if (param_2[2] < 100) {
    lVar1 = (ulonglong)(uint)param_2[2] * (ulonglong)param_5;
    iVar5 = __aeabi_uldivmod((int)lVar1,(int)((ulonglong)lVar1 >> 0x20),100,0);
  }
  else {
    iVar5 = param_5 + 2;
  }
  iVar2 = SCTIMER_CreateAndScheduleEvent(param_1,0x1000,param_5,0,4,&local_28);
  iVar5 = SCTIMER_CreateAndScheduleEvent(param_1,0x1000,iVar5,0,4,local_24);
  if (iVar5 != 0 || iVar2 != 0) {
    return 1;
  }
  uVar6 = 1 << (local_28 & 0xff);
  *(uint *)(param_1 + 8) = uVar6 & 0xffff | *(uint *)(param_1 + 8);
  *param_6 = local_28;
  uVar4 = 1 << (local_24[0] & 0xff);
  if (param_2[1] == 1) {
    uVar3 = 1 << *param_2;
    if (param_3 == 0) {
      *(uint *)(param_1 + 0x50) = *(uint *)(param_1 + 0x50) & ~uVar3;
      iVar5 = param_1 + (uint)*param_2 * 8;
      *(uint *)(iVar5 + 0x500) = uVar6 | *(uint *)(iVar5 + 0x500);
      param_1 = param_1 + (uint)*param_2 * 8;
      *(uint *)(param_1 + 0x504) = uVar4 | *(uint *)(param_1 + 0x504);
      return 0;
    }
    *(uint *)(param_1 + 0x50) = *(uint *)(param_1 + 0x50) | uVar3;
    iVar5 = param_1 + (uint)*param_2 * 8;
    *(uint *)(iVar5 + 0x504) = uVar4 | *(uint *)(iVar5 + 0x504);
    uVar4 = 1 << ((uint)*param_2 << 1 & 0xff) |
            *(uint *)(param_1 + 0x54) & ~(3 << ((uint)*param_2 << 1 & 0xff));
  }
  else {
    uVar3 = 1 << *param_2;
    if (param_3 == 0) {
      *(uint *)(param_1 + 0x50) = *(uint *)(param_1 + 0x50) | uVar3;
      iVar5 = param_1 + (uint)*param_2 * 8;
      *(uint *)(iVar5 + 0x504) = uVar6 | *(uint *)(iVar5 + 0x504);
      param_1 = param_1 + (uint)*param_2 * 8;
      *(uint *)(param_1 + 0x500) = uVar4 | *(uint *)(param_1 + 0x500);
      return 0;
    }
    *(uint *)(param_1 + 0x50) = *(uint *)(param_1 + 0x50) & ~uVar3;
    iVar5 = param_1 + (uint)*param_2 * 8;
    *(uint *)(iVar5 + 0x500) = uVar4 | *(uint *)(iVar5 + 0x500);
    uVar4 = 1 << ((uint)*param_2 << 1 & 0xff) |
            *(uint *)(param_1 + 0x54) & ~(3 << ((uint)*param_2 << 1 & 0xff));
  }
  *(uint *)(param_1 + 0x54) = uVar4;
  return 0;
}

/* ============================================================================
 * address:  0x00010750
 * name:     SCTIMER_IncreaseState
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool SCTIMER_IncreaseState(void)

{
  uint uVar1;
  
  uVar1 = *DAT_00010764;
  if (uVar1 < 0x20) {
    *DAT_00010764 = uVar1 + 1;
  }
  return uVar1 >= 0x20;
}

/* ============================================================================
 * address:  0x00010768
 * name:     read_u32_at_0x200079ec
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_at_0x200079ec(void)

{
  return *DAT_00010770;
}

/* ============================================================================
 * address:  0x00010774
 * name:     FLEXCOMM_GetInstance
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FLEXCOMM_GetInstance(int base)

{
  uint iVar1;
  int *piVar2;
  
  iVar1 = 0;
  piVar2 = DAT_0001078c;
  do {
    if (*piVar2 == base) {
      return iVar1;
    }
    iVar1 = iVar1 + 1;
    piVar2 = piVar2 + 1;
  } while (iVar1 != 9);
  return iVar1;
}

/* ============================================================================
 * address:  0x00010790
 * name:     FLEXCOMM_Init
 * size:     116 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 FLEXCOMM_Init(int param_1,uint param_2)

{
  ushort uVar1;
  uint uVar2;
  int iVar3;
  undefined4 uVar4;
  
  iVar3 = FLEXCOMM_GetInstance(param_1);
  uVar1 = *(ushort *)(DAT_00010804 + iVar3 * 2);
  *(int *)(((uVar1 >> 8) + 0x88) * 4 + 0x40000000) = 1 << (sbyte)uVar1;
  RESET_PeripheralReset(*(undefined4 *)(DAT_00010808 + iVar3 * 4));
  if (param_2 == 0) {
LAB_000107d2:
    if ((*(int *)(param_1 + 0xff8) << 0x1c < 0) && ((*(uint *)(param_1 + 0xff8) & 7) != param_2)) {
      uVar4 = 1;
    }
    else {
      uVar4 = 0;
      *(uint *)(param_1 + 0xff8) = param_2;
    }
  }
  else {
    if (param_2 < 5) {
      uVar2 = *(uint *)(param_1 + 0xff8) >> (param_2 + 3 & 0xff) & 1;
LAB_000107d0:
      if (uVar2 != 0) goto LAB_000107d2;
    }
    else if (param_2 == 5) {
      uVar2 = *(uint *)(param_1 + 0xff8) & 0x80;
      goto LAB_000107d0;
    }
    uVar4 = 3;
  }
  return uVar4;
}

/* ============================================================================
 * address:  0x0001080c
 * name:     is_0x130010f6_byte_equal_to_3
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool is_0x130010f6_byte_equal_to_3(void)

{
  return *(unsigned char *)0x130010f6 == 3;
}

/* ============================================================================
 * address:  0x00010820
 * name:     set_field0x28_then_invoke_vtable4_and_fixup_sentinel
 * size:     40 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_field0x28_then_invoke_vtable4_and_fixup_sentinel(int param_1)

{
  *(undefined4 *)(param_1 + 0x28) = 0x60;
  (**(code **)(*(int *)(DAT_00010848 + 0x100) + 4))();
  if (*(int *)(param_1 + 4) == 0xa0000) {
    *(int *)(param_1 + 4) = *(int *)(param_1 + 0xc) * -0x11 + 0xa0000;
  }
  return;
}

/* ============================================================================
 * address:  0x0001084c
 * name:     dispatch_fixed_handler_or_vtable_slot_0x08_by_flag3
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_fixed_handler_or_vtable_slot_0x08_by_flag3(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  code *UNRECOVERED_JUMPTABLE;
  undefined8 uVar1;
  
  uVar1 = is_0x130010f6_byte_equal_to_3();
  UNRECOVERED_JUMPTABLE = DAT_00010878;
  if ((int)uVar1 != 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_0001087c + 0x100) + 8);
  }
                    /* WARNING: Could not recover jumptable at 0x00010864. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(param_1,(int)((ulonglong)uVar1 >> 0x20),extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x00010880
 * name:     dispatch_fixed_handler_or_vtable_slot_0x0c_by_flag3
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_fixed_handler_or_vtable_slot_0x0c_by_flag3(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  code *UNRECOVERED_JUMPTABLE;
  undefined8 uVar1;
  
  uVar1 = is_0x130010f6_byte_equal_to_3();
  UNRECOVERED_JUMPTABLE = DAT_000108ac;
  if ((int)uVar1 != 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_000108b0 + 0x100) + 0xc);
  }
                    /* WARNING: Could not recover jumptable at 0x00010898. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(param_1,(int)((ulonglong)uVar1 >> 0x20),extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x000108b4
 * name:     tailcall_pointer_from_0x13001100_base_offset_0x18
 * size:     10 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint tailcall_pointer_from_0x13001100_base_offset_0x18(uint param_1,uint param_2,void *param_3)

{
  uint (*target)(uint,uint,void *);

  target = (uint (*)(uint,uint,void *))*(uint *)(*(uint *)0x13001100 + 0x18);
  return target(param_1,param_2,param_3);
}

/* ============================================================================
 * address:  0x000108c4
 * name:     dispatch_vtable_slot_0x24_or_0x30_by_flag3
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_vtable_slot_0x24_or_0x30_by_flag3(undefined4 param_1)

{
  int iVar1;
  code *UNRECOVERED_JUMPTABLE;
  
  iVar1 = is_0x130010f6_byte_equal_to_3();
  if (iVar1 == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_000108e4 + 0x100) + 0x24);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_000108e4 + 0x100) + 0x30);
  }
                    /* WARNING: Could not recover jumptable at 0x000108dc. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(param_1);
  return;
}

/* ============================================================================
 * address:  0x000108e8
 * name:     dispatch_vtable_slot_0x28_or_0x34_by_flag3
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_vtable_slot_0x28_or_0x34_by_flag3(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined4 extraout_r2;
  code *UNRECOVERED_JUMPTABLE;
  
  iVar1 = is_0x130010f6_byte_equal_to_3();
  if (iVar1 == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_00010908 + 0x100) + 0x28);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_00010908 + 0x100) + 0x34);
  }
                    /* WARNING: Could not recover jumptable at 0x00010900. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(extraout_r2);
  return;
}

/* ============================================================================
 * address:  0x0001090c
 * name:     dispatch_vtable_slot_0x2c_or_0x38_by_flag3
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void dispatch_vtable_slot_0x2c_or_0x38_by_flag3(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  undefined4 extraout_r2;
  code *UNRECOVERED_JUMPTABLE;
  undefined8 uVar1;
  
  uVar1 = is_0x130010f6_byte_equal_to_3();
  if ((int)uVar1 == 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_00010930 + 0x100) + 0x2c);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(DAT_00010930 + 0x100) + 0x38);
  }
                    /* WARNING: Could not recover jumptable at 0x0001092a. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(param_1,(int)((ulonglong)uVar1 >> 0x20),extraout_r2,param_4);
  return;
}

/* ============================================================================
 * address:  0x00010988
 * name:     select_0x40038000_for_u32_low_byte_2_6_or_10_else_zero
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint select_0x40038000_for_u32_low_byte_2_6_or_10_else_zero(uint param_1)

{
  uint low_byte;

  low_byte = param_1 & 0xffU;
  if (low_byte == 2U || low_byte == 6U || low_byte == 10U) {
    return 0x40038000U;
  }
  return 0;
}

/* ============================================================================
 * address:  0x000109b8
 * name:     claim_first_fit_run_of_64_byte_units_for_size
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint claim_first_fit_run_of_64_byte_units_for_size(uint param_1)

{
  /* Pseudocode register intrinsics: raw MRS BASEPRI, MSR BASEPRI_MAX, then restore BASEPRI. */
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  
  uVar5 = (param_1 + 0x3fU) >> 6;
  uVar6 = getBasePriority();
  setBasePriorityMax(0x20);
  InstructionSynchronizationBarrier(0xf);
  uVar4 = 0;
  do {
    uVar2 = uVar4 + uVar5;
    do {
      if (uVar4 == uVar2) {
        uVar5 = uVar4 - uVar5;
        for (uVar2 = uVar5; uVar4 != uVar2; uVar2 = uVar2 + 1) {
          *(byte *)(DAT_00010a30 + (uVar2 >> 3)) =
               (byte)(1 << (uVar2 & 7)) | *(byte *)(DAT_00010a30 + (uVar2 >> 3));
        }
        setBasePriority(uVar6);
        InstructionSynchronizationBarrier(0xf);
        return DAT_00010a34 + uVar5 * 0x40;
      }
      if (uVar4 == 0xd0) {
        setBasePriority(uVar6);
        InstructionSynchronizationBarrier(0xf);
        return 0;
      }
      uVar7 = uVar4 >> 3;
      uVar3 = uVar4 & 7;
      uVar4 = uVar4 + 1;
    } while (((uint)*(byte *)(DAT_00010a30 + uVar7) & 1U << uVar3) == 0);
  } while (true);
}

/* ============================================================================
 * address:  0x00010a38
 * name:     clear_64_byte_bitmap_run_for_pointer_and_size
 * size:     94 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_64_byte_bitmap_run_for_pointer_and_size(uint param_1,uint param_2)

{
  int iVar2;
  int iVar3;
  byte bVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  
  iVar2 = DAT_00010a9c;
  if ((DAT_00010a98 <= param_1) && (param_1 < DAT_00010a98 + 0x3400)) {
    iVar3 = param_1 - DAT_00010a98;
    if (iVar3 < 0) {
      iVar3 = iVar3 + 0x3f;
    }
    uVar7 = getBasePriority();
    setBasePriorityMax(0x20);
    InstructionSynchronizationBarrier(0xf);
    bVar4 = 0;
    while( true ) {
      uVar5 = (uint)bVar4;
      bVar4 = bVar4 + 1;
      if ((param_2 + 0x3fU >> 6) <= uVar5) break;
      uVar5 = uVar5 + (iVar3 >> 6);
      uVar6 = uVar5 >> 3;
      *(byte *)(iVar2 + uVar6) = *(byte *)(iVar2 + uVar6) & ~(byte)(1 << (uVar5 & 7));
    }
    setBasePriority(uVar7);
    InstructionSynchronizationBarrier(0xf);
  }
  return;
}

/* ============================================================================
 * address:  0x00010aa0
 * name:     initialize_usb_device_context_for_mode_4_or_6
 * size:     146 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int initialize_usb_device_context_for_mode_4_or_6(uint param_1,undefined4 param_2,undefined4 *param_3)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  
  uVar1 = DAT_00010b40;
  uVar2 = DAT_00010b38;
  puVar3 = DAT_00010b34;
  if (param_1 - 6U < 2) {
    if (param_1 != 6) {
      return 6;
    }
    *(undefined1 *)(DAT_00010b34 + 0xb5) = 6;
    puVar3[0xb4] = uVar2;
    puVar3[0xb3] = DAT_00010b3c;
    *(undefined1 *)((int)puVar3 + 0x2d7) = 1;
    puVar3 = puVar3 + 0x5b;
  }
  else {
    if (param_1 != 4) {
      return 6;
    }
    *(undefined1 *)(DAT_00010b34 + 0x5a) = 4;
    puVar3[0x59] = uVar1;
    puVar3[0x58] = DAT_00010b44;
    *(undefined1 *)((int)puVar3 + 0x16b) = 0;
  }
  uVar2 = claim_first_fit_run_of_64_byte_units_for_size(0x40);
  *puVar3 = uVar2;
  uVar2 = claim_first_fit_run_of_64_byte_units_for_size(0x40);
  puVar3[1] = uVar2;
  uVar2 = claim_first_fit_run_of_64_byte_units_for_size(0x40);
  puVar3[2] = uVar2;
  *(uint *)puVar3[0x58] = *(uint *)puVar3[0x58] & 0xfffef77f;
  USB_DeviceLpc3511IpSetDefaultState(puVar3);
  *(uint *)puVar3[0x58] = *(uint *)puVar3[0x58] | 0x80;
  puVar3[0x57] = param_2;
  *param_3 = puVar3;
  return 0;
}

/* ============================================================================
 * address:  0x00010b48
 * name:     reset_r0_plus_0x160_fields_and_release_three_64_byte_buffers
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int reset_r0_plus_0x160_fields_and_release_three_64_byte_buffers(undefined4 *param_1)

{
  uint *puVar1;
  uint *puVar2;
  uint uVar3;

  if (param_1 == (undefined4 *)0x0) {
    return 3;
  }
  puVar1 = (uint *)param_1[0x58];
  puVar1[8] = 0xc000ffffU;
  puVar1[9] = 0;
  puVar2 = (uint *)param_1[0x58];
  *puVar2 = *puVar2 & ~0x7fU;
  puVar2 = (uint *)param_1[0x58];
  uVar3 = *puVar2 & ~0x10200U;
  *puVar2 = uVar3 & ~0x80U;
  clear_64_byte_bitmap_run_for_pointer_and_size(param_1[0],0x40);
  clear_64_byte_bitmap_run_for_pointer_and_size(param_1[1],0x40);
  clear_64_byte_bitmap_run_for_pointer_and_size(param_1[2],0x40);
  return 0;
}

/* ============================================================================
 * address:  0x00010c10
 * name:     lfs_dir_getslice
 * size:     286 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_getslice(int param_1,undefined4 *param_2,uint param_3,uint param_4,int param_5,int param_6,
                uint param_7)

{
  uint uVar1;
  int iVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint local_2c [2];
  
  uVar4 = param_2[3];
  local_2c[0] = param_2[4];
  iVar2 = lfs_gstate_hasmovehere(param_1 + 0x3c);
  uVar5 = (param_3 & 0xfffff) >> 10;
  if (iVar2 != 0) {
    if (uVar5 == 0) {
      iVar2 = 0;
    }
    else {
      iVar2 = DAT_00010d30;
      if ((param_4 & 0xfffff) >> 10 < (*(uint *)(param_1 + 0x3c) & 0xfffff) >> 10) {
        iVar2 = 0;
      }
    }
  }
  do {
    uVar1 = local_2c[0];
    iVar3 = lfs_tag_dsize(local_2c[0]);
    if (uVar4 < iVar3 + 4U) goto LAB_00010cc2;
    uVar4 = uVar4 - iVar3;
    iVar3 = lfs_bd_read(param_1,0,param_1,4,*param_2,uVar4,local_2c,4);
    if (iVar3 != 0) {
      return iVar3;
    }
    local_2c[0] = ((local_2c[0] << 0x18 | (local_2c[0] >> 8 & 0xff) << 0x10 |
                    (local_2c[0] >> 0x10 & 0xff) << 8 | local_2c[0] >> 0x18) ^ uVar1) & 0x7fffffff;
    if (((uVar5 != 0) && ((uVar1 >> 0x14 & 0x700) == 0x400)) &&
       ((uVar1 & 0xfffff) >> 10 <= (param_4 - iVar2 & 0xfffff) >> 10)) {
      if ((param_4 - iVar2 & 0xffc00 | 0x40100000) == uVar1) goto LAB_00010cc2;
      iVar2 = iVar2 + (char)(uVar1 >> 0x14) * 0x400;
    }
  } while (((param_4 - iVar2 ^ uVar1) & param_3) != 0);
  if ((int)(uVar1 << 0x16) >> 0x16 == -1) {
LAB_00010cc2:
    iVar3 = -2;
  }
  else {
    uVar5 = uVar1 & 0x3ff;
    if (param_7 <= (uVar1 & 0x3ff)) {
      uVar5 = param_7;
    }
    iVar3 = lfs_bd_read(param_1,0,param_1,uVar5,*param_2,param_5 + 4 + uVar4,param_6,uVar5);
    if (iVar3 == 0) {
      fill_bytes_with_value(param_6 + uVar5,0,param_7 - uVar5);
      iVar3 = iVar2 + uVar1;
    }
  }
  return iVar3;
}

/* ============================================================================
 * address:  0x00010d34
 * name:     lfs_dir_getgstate
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_getgstate(undefined4 param_1,undefined4 param_2,undefined4 param_3)

{
  int iVar1;
  undefined1 auStack_1c [16];
  
  iVar1 = lfs_dir_get(param_1,param_2,DAT_00010d64,DAT_00010d60,auStack_1c);
  if (iVar1 < 0) {
    if (iVar1 != -2) {
      return iVar1;
    }
  }
  else {
    lfs_gstate_xor(param_3,auStack_1c);
  }
  return 0;
}

/* ============================================================================
 * address:  0x00010d68
 * name:     lfs_dir_getinfo
 * size:     128 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_dir_getinfo(int param_1,undefined4 param_2,int param_3,undefined1 *param_4)

{
  uint uVar1;
  undefined1 auStack_20 [4];
  undefined4 local_1c;
  
  if (param_3 == 0x3ff) {
    *(undefined2 *)(param_4 + 8) = *DAT_00010de8;
    *param_4 = 2;
  }
  else {
    uVar1 = lfs_dir_get(param_1,param_2,DAT_00010dec,*(int *)(param_1 + 0x6c) + 1U | param_3 << 10,
                         param_4 + 8);
    if ((int)uVar1 < 0) {
      return uVar1;
    }
    *param_4 = (char)(uVar1 >> 0x14);
    uVar1 = lfs_dir_get(param_1,param_2,DAT_00010df0,param_3 << 10 | 0x20000008,auStack_20);
    if ((int)uVar1 < 0) {
      return uVar1;
    }
    if (uVar1 >> 0x14 == 0x202) {
      *(undefined4 *)(param_4 + 4) = local_1c;
    }
    else if (uVar1 >> 0x14 == 0x201) {
      *(uint *)(param_4 + 4) = uVar1 & 0x3ff;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00010df4
 * name:     lfs_dir_fetchmatch
 * size:     1018 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Type propagation algorithm not settling */

uint lfs_dir_fetchmatch(int param_1,uint *param_2,uint *param_3,uint param_4,uint param_5,ushort *param_6,
                 code *param_7,undefined4 param_8)

{
  int iVar1;
  uint uVar2;
  undefined4 uVar3;
  uint uVar4;
  ushort uVar5;
  bool bVar6;
  uint uVar7;
  uint uVar8;
  int iVar9;
  uint uVar10;
  uint uVar11;
  uint local_5c;
  uint local_58;
  int local_50;
  uint local_48;
  uint local_44;
  uint local_40 [4];
  uint local_30;
  int local_2c;
  
  uVar4 = *(uint *)(*(int *)(param_1 + 0x68) + 0x20);
  if ((*param_3 < uVar4) && (param_3[1] < uVar4)) {
    local_40[0] = 0;
    local_40[1] = 0;
    uVar4 = lfs_bd_read(param_1,0,param_1,4,*param_3,0,local_40,4);
    if ((uVar4 == 0) || (uVar4 == 0xffffffac)) {
      uVar4 = lfs_bd_read(param_1,0,param_1,4,param_3[1],0,local_40 + 1,4);
      if (uVar4 == 0) {
        uVar4 = (uint)(0 < (int)(local_40[1] - local_40[0]));
      }
      else {
        if (uVar4 != 0xffffffac) {
          return uVar4;
        }
        uVar4 = 0;
      }
      uVar7 = 0xffffffff;
      *param_2 = param_3[uVar4];
      param_2[1] = param_3[uVar4 ^ 1];
      param_2[2] = local_40[uVar4];
      param_2[3] = 0;
      local_50 = 2;
      do {
        local_40[2] = *DAT_0001115c;
        local_40[3] = DAT_0001115c[1];
        local_48 = lfs_crc(0xffffffff,param_2 + 2,4);
        iVar9 = 0;
        local_5c = 0;
        local_58 = 0;
        uVar2 = uVar7;
        uVar11 = 0xffffffff;
        while( true ) {
          uVar8 = uVar2;
          iVar1 = lfs_tag_dsize(uVar11);
          iVar9 = iVar9 + iVar1;
          uVar2 = lfs_bd_read(param_1,0,param_1,*(undefined4 *)(*(int *)(param_1 + 0x68) + 0x1c),
                               *param_2,iVar9,&local_44,4);
          if (uVar2 != 0) break;
          local_48 = lfs_crc(local_48,&local_44,4);
          uVar10 = (local_44 << 0x18 | (local_44 >> 8 & 0xff) << 0x10 |
                    (local_44 >> 0x10 & 0xff) << 8 | local_44 >> 0x18) ^ uVar11;
          local_44 = uVar10;
          if ((int)uVar10 < 0) {
            bVar6 = false;
            if ((uVar11 >> 0x14 & 0x700) == 0x500) {
              uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x18);
              bVar6 = param_2[3] == uVar2 * (param_2[3] / uVar2);
            }
            *(bool *)((int)param_2 + 0x16) = bVar6;
            goto LAB_00010f56;
          }
          iVar1 = lfs_tag_dsize(uVar10);
          uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x1c);
          if (uVar2 < (uint)(iVar1 + iVar9)) goto LAB_00010efe;
          if ((uVar10 >> 0x14 & 0x700) == 0x500) {
            uVar2 = lfs_bd_read(param_1,0,param_1,uVar2,*param_2,iVar9 + 4,&local_30,4);
            if (uVar2 != 0) break;
            if (local_30 != local_48) goto LAB_00010efe;
            uVar11 = uVar10 ^ (local_44 >> 0x14) << 0x1f;
            uVar3 = lfs_crc(*(undefined4 *)(param_1 + 0x2c),&local_48,4);
            *(undefined4 *)(param_1 + 0x2c) = uVar3;
            iVar1 = lfs_tag_dsize(local_44);
            *(short *)(param_2 + 5) = (short)local_5c;
            param_2[3] = iVar1 + iVar9;
            param_2[4] = uVar11;
            param_2[6] = local_40[2];
            param_2[7] = local_40[3];
            *(char *)((int)param_2 + 0x17) = (char)local_58;
            local_48 = 0xffffffff;
            uVar7 = uVar8;
            uVar2 = uVar8;
          }
          else {
            uVar2 = 4;
            while( true ) {
              uVar11 = lfs_tag_dsize(local_44);
              if (uVar11 <= uVar2) break;
              uVar11 = lfs_bd_read(param_1,0,param_1,
                                    *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x1c),*param_2,
                                    iVar9 + uVar2,&local_30,1);
              if (uVar11 != 0) {
                if (uVar11 != 0xffffffac) {
                  return uVar11;
                }
                *(undefined1 *)((int)param_2 + 0x16) = 0;
                break;
              }
              local_48 = lfs_crc(local_48,&local_30,1);
              uVar2 = uVar2 + 1;
            }
            uVar11 = local_44 >> 0x14;
            uVar2 = uVar11 & 0x700;
            if (uVar2 == 0) {
              uVar2 = (local_44 & 0xfffff) >> 10;
              if (local_5c <= uVar2) {
                local_5c = uVar2 + 1;
              }
            }
            else if (uVar2 == 0x400) {
              local_5c = (int)(char)uVar11 + local_5c & 0xffff;
              if (local_44 == (uVar8 & DAT_00011160 | 0x4ff00000)) {
                uVar8 = uVar8 | 0x80000000;
              }
              else if ((uVar8 != 0xffffffff) &&
                      ((local_44 & 0xfffff) >> 10 <= (uVar8 & 0xfffff) >> 10)) {
                uVar8 = uVar8 + (char)uVar11 * 0x400;
              }
            }
            else if (uVar2 == 0x600) {
              local_58 = uVar11 & 1;
              iVar1 = lfs_bd_read(param_1,0,param_1,
                                   *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x1c),*param_2,
                                   iVar9 + 4,local_40 + 2,8);
              if (iVar1 == -0x54) goto LAB_00010efe;
            }
            uVar2 = uVar8;
            uVar11 = uVar10;
            if (((local_44 ^ param_5) & param_4) == 0) {
              local_2c = iVar9 + 4;
              local_30 = *param_2;
              uVar10 = (*param_7)(param_8,local_44,&local_30);
              if ((int)uVar10 < 0) {
                if (uVar10 != 0xffffffac) {
                  return uVar10;
                }
                *(undefined1 *)((int)param_2 + 0x16) = 0;
                goto LAB_00010f56;
              }
              uVar2 = local_44;
              if (uVar10 != 0) {
                if ((DAT_000111f8 & (uVar8 ^ local_44)) == 0) {
                  uVar2 = 0xffffffff;
                }
                else {
                  uVar2 = uVar8;
                  if ((uVar10 == 2) && ((local_44 & 0xfffff) >> 10 <= (uVar8 & 0xfffff) >> 10)) {
                    uVar2 = local_44 | 0x80000000;
                  }
                }
              }
            }
          }
        }
        if (uVar2 != 0xffffffac) {
          return uVar2;
        }
LAB_00010efe:
        *(undefined1 *)((int)param_2 + 0x16) = 0;
LAB_00010f56:
        if (param_2[3] != 0) {
          iVar9 = lfs_gstate_hasmovehere(param_1 + 0x3c,param_2);
          if (iVar9 != 0) {
            uVar4 = (uVar7 & 0xfffff) >> 10;
            uVar2 = (*(uint *)(param_1 + 0x3c) & 0xfffff) >> 10;
            if (uVar4 == uVar2) {
              if (param_6 != (ushort *)0x0) {
                uVar4 = (uVar7 & 0xfffff) >> 10;
                uVar5 = (ushort)uVar4;
                if ((ushort)param_2[5] <= uVar4) {
                  uVar5 = (ushort)param_2[5];
                }
                *param_6 = uVar5;
              }
              goto LAB_00010f96;
            }
            if (uVar7 == 0xffffffff) {
              if (param_6 != (ushort *)0x0) {
                uVar5 = (ushort)param_2[5];
                if (0x3fe < uVar5) {
                  uVar5 = 0x3ff;
                }
                *param_6 = uVar5;
              }
              uVar7 = 0xffffffff;
              goto LAB_00010f96;
            }
            if (uVar2 < uVar4) {
              uVar7 = uVar7 - 0x400;
            }
          }
          if (param_6 != (ushort *)0x0) {
            uVar4 = (uVar7 & 0xfffff) >> 10;
            uVar5 = (ushort)uVar4;
            if ((ushort)param_2[5] <= uVar4) {
              uVar5 = (ushort)param_2[5];
            }
            *param_6 = uVar5;
          }
          if (-1 < (int)uVar7) {
            return uVar7;
          }
LAB_00010f96:
          if ((uVar7 & 0xfffff) >> 10 < (uint)(ushort)param_2[5]) {
            return 0xfffffffe;
          }
          return 0;
        }
        uVar2 = *param_2;
        *param_2 = param_2[1];
        param_2[1] = uVar2;
        param_2[2] = local_40[uVar4 ^ 1];
        if (local_50 == 1) goto LAB_00010e0c;
        local_50 = 1;
      } while( true );
    }
  }
  else {
LAB_00010e0c:
    uVar4 = 0xffffffac;
  }
  return uVar4;
}

/* ============================================================================
 * address:  0x000111fc
 * name:     lfs_fs_parent
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_fs_parent(int param_1,undefined4 param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  
  uVar2 = 0;
  *(undefined4 *)(param_3 + 0x18) = 0;
  *(undefined4 *)(param_3 + 0x1c) = 1;
  while( true ) {
    iVar1 = lfs_pair_isnull(param_3 + 0x18);
    if (iVar1 != 0) {
      return -2;
    }
    if (*(uint *)(*(int *)(param_1 + 0x68) + 0x20) >> 1 <= uVar2) break;
    uVar2 = uVar2 + 1;
    iVar1 = lfs_dir_fetchmatch(param_1,param_3);
    if ((iVar1 != 0) && (iVar1 != -2)) {
      return iVar1;
    }
  }
  return -0x54;
}

/* ============================================================================
 * address:  0x00011278
 * name:     lfs_dir_find
 * size:     312 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_dir_find(int param_1,int param_2,undefined4 *param_3,undefined2 *param_4)

{
  char *pcVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 *puVar6;
  uint uVar7;
  char *pcVar8;
  char *pcVar9;
  char *pcVar10;
  int local_34;
  char *pcStack_30;
  int local_2c;
  
  pcVar8 = (char *)*param_3;
  if (param_4 != (undefined2 *)0x0) {
    *param_4 = 0x3ff;
  }
  uVar7 = DAT_000113b0;
  *(undefined4 *)(param_2 + 0x18) = *(undefined4 *)(param_1 + 0x20);
  *(undefined4 *)(param_2 + 0x1c) = *(undefined4 *)(param_1 + 0x24);
LAB_000112a0:
  do {
    iVar2 = count_initial_chars_absent_from_set(pcVar8,PTR_DAT_000113b4);
    pcVar9 = pcVar8 + iVar2;
    iVar3 = count_initial_chars_present_in_set(pcVar9,PTR_DAT_000113b4);
    pcVar10 = pcVar9 + iVar3;
    if (iVar3 != 1) goto LAB_000112cc;
    pcVar1 = pcVar8 + iVar2;
    pcVar8 = pcVar10;
  } while (*pcVar1 == '.');
  goto LAB_000112de;
LAB_000112cc:
  if ((iVar3 != 2) ||
     (iVar2 = compare_byte_ranges(pcVar9,PTR_DAT_000113b8,2), pcVar8 = pcVar10, iVar2 != 0)) {
LAB_000112de:
    iVar2 = 1;
    pcVar8 = pcVar10;
    while( true ) {
      iVar4 = count_initial_chars_absent_from_set(pcVar8,PTR_DAT_000113b4);
      pcVar8 = pcVar8 + iVar4;
      iVar4 = count_initial_chars_present_in_set(pcVar8,PTR_DAT_000113b4);
      if (iVar4 == 0) break;
      if ((iVar4 == 2) && (iVar5 = compare_byte_ranges(pcVar8,PTR_DAT_000113b8), iVar5 == 0)) {
        iVar2 = iVar2 + -1;
        if (iVar2 == 0) {
          pcVar8 = pcVar8 + 2;
          goto LAB_000112a0;
        }
      }
      else {
        iVar2 = iVar2 + 1;
      }
      pcVar8 = pcVar8 + iVar4;
    }
    if (*pcVar9 == '\0') {
      return uVar7;
    }
    *param_3 = pcVar9;
    if (uVar7 >> 0x14 != 2) {
      return 0xffffffec;
    }
    uVar7 = (uVar7 & 0xfffff) >> 10;
    if ((uVar7 != 0x3ff) &&
       (uVar7 = lfs_dir_get(param_1,param_2,DAT_000113c4,DAT_000113c0 | uVar7 << 10,param_2 + 0x18)
       , (int)uVar7 < 0)) {
      return uVar7;
    }
    while( true ) {
      iVar2 = find_character_in_string(pcVar9,0x2f);
      puVar6 = param_4;
      if (iVar2 != 0) {
        puVar6 = (undefined2 *)0x0;
      }
      local_34 = param_1;
      pcStack_30 = pcVar9;
      local_2c = iVar3;
      uVar7 = lfs_dir_fetchmatch(param_1,param_2,param_2 + 0x18,0x78000000,iVar3,puVar6,
                           PTR_FUN_0001c0ac_1_000113bc,&local_34);
      if ((int)uVar7 < 0) {
        return uVar7;
      }
      pcVar8 = pcVar10;
      if (uVar7 != 0) break;
      if (*(char *)(param_2 + 0x17) == '\0') {
        return 0xfffffffe;
      }
    }
  }
  goto LAB_000112a0;
}

/* ============================================================================
 * address:  0x000113c8
 * name:     lfs_dir_traverse
 * size:     646 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Type propagation algorithm not settling */

int lfs_dir_traverse(undefined4 param_1,byte *param_2,uint param_3,byte *param_4,undefined4 *param_5,
                uint param_6,uint param_7,ushort param_8,ushort param_9,short param_10,
                code *param_11,int *param_12)

{
  byte *pbVar1;
  int iVar2;
  byte *extraout_r1;
  uint extraout_r2;
  byte *pbVar3;
  uint uVar4;
  byte *pbVar5;
  int iVar6;
  uint uVar7;
  byte *pbVar8;
  int iVar9;
  byte *pbVar10;
  undefined8 uVar11;
  byte *local_c0;
  byte *local_bc;
  byte *local_ac;
  int local_a8;
  byte *local_a4;
  uint local_a0 [7];
  ushort auStack_84 [4];
  int aiStack_7c [22];
  
  uVar7 = 0;
  local_bc = (byte *)(uint)param_9;
  pbVar10 = (byte *)(uint)param_8;
  iVar9 = (int)param_10;
  iVar6 = 0;
  pbVar8 = param_2;
  local_c0 = param_4;
LAB_000113e6:
  do {
    while( true ) {
      do {
        iVar2 = lfs_tag_dsize(local_c0,param_2,param_3);
        param_3 = iVar2 + extraout_r2;
        if (param_3 < *(uint *)(pbVar8 + 0xc)) {
          iVar2 = lfs_bd_read(param_1,0,param_1,4,*(undefined4 *)pbVar8,param_3,&local_ac,4);
          if (iVar2 != 0) {
            return iVar2;
          }
          local_c0 = (byte *)((uint)local_c0 ^
                              ((int)local_ac << 0x18 | ((uint)local_ac >> 8 & 0xff) << 0x10 |
                               ((uint)local_ac >> 0x10 & 0xff) << 8 | (uint)local_ac >> 0x18) |
                             0x80000000);
          pbVar5 = (byte *)&local_a8;
          local_a8 = *(int *)pbVar8;
          local_a4 = (byte *)(param_3 + 4);
          local_ac = local_c0;
        }
        else {
          if ((int)param_6 < 1) {
            iVar2 = 0;
            goto LAB_00011534;
          }
          local_ac = (byte *)*param_5;
          pbVar5 = (byte *)param_5[1];
          param_5 = param_5 + 2;
          param_6 = param_6 - 1;
          param_3 = extraout_r2;
        }
        param_2 = local_ac;
      } while ((((uint)local_ac ^ uVar7) & param_7 & DAT_00011650) != 0);
      if ((param_7 & 0xfffff) >> 10 == 0) break;
      local_a0[iVar6 * 0xf + 2] = (uint)local_c0;
      auStack_84[iVar6 * 0x1e] = (ushort)pbVar10;
      local_a0[iVar6 * 0xf + 3] = (uint)param_5;
      auStack_84[iVar6 * 0x1e + 2] = (ushort)iVar9;
      local_a0[iVar6 * 0xf + 4] = param_6;
      local_a0[iVar6 * 0xf + 5] = param_7;
      local_a0[iVar6 * 0xf + 6] = uVar7;
      aiStack_7c[iVar6 * 0xf + 3] = (int)pbVar5;
      auStack_84[iVar6 * 0x1e + 1] = (ushort)local_bc;
      local_a0[iVar6 * 0xf] = (uint)pbVar8;
      local_a0[iVar6 * 0xf + 1] = param_3;
      aiStack_7c[iVar6 * 0xf] = (int)param_11;
      aiStack_7c[iVar6 * 0xf + 1] = (int)param_12;
      aiStack_7c[iVar6 * 0xf + 2] = (int)local_ac;
      aiStack_7c[iVar6 * 0xf + 4] = local_a8;
      aiStack_7c[iVar6 * 0xf + 5] = (int)local_a4;
      param_12 = aiStack_7c + iVar6 * 0xf + 2;
      param_11 = DAT_00011654;
      uVar7 = 0;
      iVar9 = 0;
      pbVar10 = (byte *)0x0;
      param_7 = 0;
      local_bc = (byte *)0x0;
      param_2 = local_a4;
      iVar6 = iVar6 + 1;
    }
    while( true ) {
      pbVar1 = local_ac;
      if ((((param_7 & 0xfffff) >> 10 != 0) &&
          ((pbVar3 = (byte *)(((uint)local_ac & 0xfffff) >> 10), pbVar3 < pbVar10 ||
           (param_2 = local_bc, local_bc <= pbVar3)))) ||
         (uVar4 = ((uint)local_ac & 0x7fffffff) >> 0x14, uVar4 == 0)) goto LAB_000113e6;
      param_2 = (byte *)0x101;
      if (uVar4 == 0x101) break;
      if (uVar4 == 0x102) {
        uVar4 = 0;
        goto LAB_000114e8;
      }
      uVar11 = (*param_11)(param_12,local_ac + iVar9 * 0x400,pbVar5);
      param_2 = (byte *)((ulonglong)uVar11 >> 0x20);
      iVar2 = (int)uVar11;
      if (iVar2 < 0) {
        return iVar2;
      }
      if (iVar2 == 0) goto LAB_000113e6;
LAB_00011534:
      if (iVar6 == 0) {
        return iVar2;
      }
      iVar6 = iVar6 + -1;
      local_c0 = (byte *)local_a0[iVar6 * 0xf + 2];
      param_2 = (byte *)aiStack_7c[iVar6 * 0xf + 5];
      param_5 = (undefined4 *)local_a0[iVar6 * 0xf + 3];
      uVar7 = local_a0[iVar6 * 0xf + 6];
      param_6 = local_a0[iVar6 * 0xf + 4];
      pbVar10 = (byte *)(uint)auStack_84[iVar6 * 0x1e];
      param_7 = local_a0[iVar6 * 0xf + 5];
      iVar9 = (int)(short)auStack_84[iVar6 * 0x1e + 2];
      local_bc = (byte *)(uint)auStack_84[iVar6 * 0x1e + 1];
      pbVar5 = (byte *)aiStack_7c[iVar6 * 0xf + 3];
      param_11 = (code *)aiStack_7c[iVar6 * 0xf];
      pbVar8 = (byte *)local_a0[iVar6 * 0xf];
      param_3 = local_a0[iVar6 * 0xf + 1];
      param_12 = (int *)aiStack_7c[iVar6 * 0xf + 1];
      local_ac = (byte *)aiStack_7c[iVar6 * 0xf + 2];
      local_a8 = aiStack_7c[iVar6 * 0xf + 4];
      local_a4 = param_2;
    }
    if (param_11 != DAT_00011654) {
      fill_bytes_with_value(local_a0 + iVar6 * 0xf,0);
      auStack_84[iVar6 * 0x1e] = (ushort)pbVar10;
      local_a0[iVar6 * 0xf + 2] = (uint)local_c0;
      auStack_84[iVar6 * 0x1e + 2] = (ushort)iVar9;
      local_a0[iVar6 * 0xf + 3] = (uint)param_5;
      local_a0[iVar6 * 0xf] = (uint)pbVar8;
      local_a0[iVar6 * 0xf + 1] = param_3;
      local_a0[iVar6 * 0xf + 4] = param_6;
      local_a0[iVar6 * 0xf + 5] = param_7;
      local_a0[iVar6 * 0xf + 6] = uVar7;
      uVar7 = 0x20000000;
      auStack_84[iVar6 * 0x1e + 1] = (ushort)local_bc;
      param_3 = 0;
      aiStack_7c[iVar6 * 0xf] = (int)param_11;
      aiStack_7c[iVar6 * 0xf + 1] = (int)param_12;
      pbVar10 = (byte *)((uint)pbVar1 & 0x3ff);
      iVar9 = (int)(short)(((ushort)((uint)((int)pbVar1 << 0xc) >> 0x16) -
                           (ushort)((uint)((int)pbVar1 << 0x16) >> 0x16)) + (ushort)iVar9);
      local_bc = pbVar10 + 1;
      param_5 = (undefined4 *)0x0;
      param_6 = 0;
      param_7 = DAT_00011658;
      local_c0 = (byte *)0xffffffff;
      param_2 = extraout_r1;
      iVar6 = iVar6 + 1;
      pbVar8 = pbVar5;
    }
  } while( true );
LAB_000114e8:
  if (((uint)local_ac & 0x3ff) <= uVar4) goto LAB_000113e6;
  uVar11 = (*param_11)(param_12,*(uint *)(pbVar5 + 8) |
                                ((((uint)local_ac & 0xfffff) >> 10) + iVar9) * 0x400 |
                                (*pbVar5 + 0x300) * 0x100000,*(undefined4 *)(pbVar5 + 4));
  param_2 = (byte *)((ulonglong)uVar11 >> 0x20);
  iVar2 = (int)uVar11;
  if (iVar2 < 0) {
    return iVar2;
  }
  pbVar5 = pbVar5 + 0xc;
  if (iVar2 != 0) goto LAB_000113e6;
  uVar4 = uVar4 + 1;
  goto LAB_000114e8;
}

/* ============================================================================
 * address:  0x0001165c
 * name:     lfs_dir_getread
 * size:     192 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_getread(int param_1,undefined4 param_2,int *param_3,int param_4,undefined4 param_5,
                uint param_6,int param_7,uint param_8)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  
  if (*(uint *)(*(int *)(param_1 + 0x68) + 0x1c) < param_6 + param_8) {
    return -0x54;
  }
LAB_0001167c:
  if (param_8 == 0) {
    return 0;
  }
  do {
    if (*param_3 == -2) {
      uVar2 = param_3[1];
      if ((param_6 < param_3[2] + uVar2) && (uVar2 <= param_6)) break;
    }
    *param_3 = -2;
    uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x14);
    iVar1 = uVar2 * (param_6 / uVar2);
    param_3[1] = iVar1;
    uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x14);
    uVar2 = uVar2 * ((param_4 + -1 + uVar2 + param_6) / uVar2);
    uVar3 = *(uint *)(*(int *)(param_1 + 0x68) + 0x28);
    if (uVar3 <= uVar2) {
      uVar2 = uVar3;
    }
    param_3[2] = uVar2;
    iVar1 = lfs_dir_getslice(param_1,param_2,DAT_0001171c,param_5,iVar1,param_3[3],uVar2);
    if (iVar1 < 0) {
      return iVar1;
    }
  } while( true );
  uVar3 = (param_3[2] + uVar2) - param_6;
  if (param_8 <= uVar3) {
    uVar3 = param_8;
  }
  copy_bytes(param_7,(param_6 - uVar2) + param_3[3],uVar3);
  param_6 = param_6 + uVar3;
  param_7 = param_7 + uVar3;
  param_8 = param_8 - uVar3;
  goto LAB_0001167c;
}

/* ============================================================================
 * address:  0x00011720
 * name:     lfs_file_flushedread
 * size:     210 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_file_flushedread(int param_1,int param_2,int param_3,uint param_4)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  
  uVar1 = DAT_000117f4;
  if (*(uint *)(param_2 + 0x34) < *(uint *)(param_2 + 0x2c)) {
    uVar5 = *(uint *)(param_2 + 0x2c) - *(uint *)(param_2 + 0x34);
    if (param_4 <= uVar5) {
      uVar5 = param_4;
    }
    iVar7 = param_2 + 0x40;
    for (uVar6 = uVar5; uVar6 != 0; uVar6 = uVar6 - uVar2) {
      if ((-1 < *(int *)(param_2 + 0x30) << 0xd) ||
         (*(int *)(param_2 + 0x3c) == *(int *)(*(int *)(param_1 + 0x68) + 0x1c))) {
        if (*(int *)(param_2 + 0x30) << 0xb < 0) {
          *(undefined4 *)(param_2 + 0x38) = 0xfffffffe;
          *(undefined4 *)(param_2 + 0x3c) = *(undefined4 *)(param_2 + 0x34);
        }
        else {
          uVar2 = lfs_ctz_find(param_1,iVar7,*(undefined4 *)(param_2 + 0x28),
                               *(undefined4 *)(param_2 + 0x2c),*(undefined4 *)(param_2 + 0x34),
                               param_2 + 0x38,param_2 + 0x3c);
          if (uVar2 != 0) {
            return uVar2;
          }
        }
        *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x40000;
      }
      iVar4 = *(int *)(*(int *)(param_1 + 0x68) + 0x1c);
      uVar2 = iVar4 - *(int *)(param_2 + 0x3c);
      if (uVar6 <= uVar2) {
        uVar2 = uVar6;
      }
      if ((*(uint *)(param_2 + 0x30) & 0x100000) == 0) {
        uVar3 = lfs_bd_read(param_1,0,iVar7,iVar4,*(undefined4 *)(param_2 + 0x38),
                             *(int *)(param_2 + 0x3c),param_3,uVar2);
      }
      else {
        uVar3 = lfs_dir_getread(param_1,param_2 + 8,iVar7,iVar4,
                             uVar1 | (uint)*(ushort *)(param_2 + 4) << 10);
      }
      if (uVar3 != 0) {
        return uVar3;
      }
      param_3 = param_3 + uVar2;
      *(uint *)(param_2 + 0x34) = *(int *)(param_2 + 0x34) + uVar2;
      *(uint *)(param_2 + 0x3c) = *(int *)(param_2 + 0x3c) + uVar2;
    }
  }
  else {
    uVar5 = 0;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x000117f8
 * name:     lfs_fs_traverse_
 * size:     318 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_fs_traverse_(int param_1,code *param_2,undefined4 param_3,int param_4)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int *piVar6;
  uint uVar7;
  undefined4 local_50;
  undefined4 local_4c;
  undefined1 auStack_48 [20];
  ushort local_34;
  undefined4 local_30;
  undefined4 local_2c;
  
  fill_bytes_with_value(auStack_48,0,0x1c);
  uVar7 = 0;
  local_2c = 1;
  do {
    iVar2 = lfs_pair_isnull(&local_30);
    if (iVar2 != 0) {
      piVar6 = *(int **)(param_1 + 0x28);
      do {
        if (piVar6 == (int *)0x0) {
          return 0;
        }
        if (*(char *)((int)piVar6 + 6) == '\x01') {
          if (((piVar6[0xc] & 0x110000U) == 0x10000) &&
             (uVar7 = lfs_ctz_traverse(param_1,piVar6 + 0x10,param_1,piVar6[10],piVar6[0xb],param_2,
                                   param_3), uVar7 != 0)) {
            return uVar7;
          }
          if (((piVar6[0xc] & 0x120000U) == 0x20000) &&
             (uVar7 = lfs_ctz_traverse(param_1,piVar6 + 0x10,param_1,piVar6[0xe],piVar6[0xd],param_2,
                                   param_3), uVar7 != 0)) {
            return uVar7;
          }
        }
        piVar6 = (int *)*piVar6;
      } while( true );
    }
    if (*(uint *)(*(int *)(param_1 + 0x68) + 0x20) >> 1 <= uVar7) {
      return 0xffffffac;
    }
    uVar7 = uVar7 + 1;
    uVar3 = (*param_2)(param_3,local_30);
    if (uVar3 != 0) {
      return uVar3;
    }
    uVar3 = (*param_2)(param_3,local_2c);
    if (uVar3 != 0) {
      return uVar3;
    }
    uVar4 = lfs_dir_fetch(param_1,auStack_48,&local_30);
    uVar1 = DAT_00011940;
    uVar3 = DAT_0001193c;
    if (uVar4 != 0) {
      return uVar4;
    }
    for (uVar4 = 0; (uVar4 & 0xffff) < (uint)local_34; uVar4 = uVar4 + 1) {
      uVar5 = lfs_dir_get(param_1,auStack_48,DAT_00011938,uVar3 & uVar4 << 10 | uVar1,&local_50);
      if ((int)uVar5 < 0) {
        if (uVar5 != 0xfffffffe) {
          return uVar5;
        }
      }
      else {
        if (uVar5 >> 0x14 == 0x202) {
          uVar5 = lfs_ctz_traverse(param_1,0,param_1,local_50,local_4c,param_2,param_3);
        }
        else {
          if ((param_4 == 0) || (uVar5 >> 0x14 != 0x200)) goto LAB_0001188c;
          uVar5 = (*param_2)(param_3,local_50);
          if (uVar5 != 0) {
            return uVar5;
          }
          uVar5 = (*param_2)(param_3,local_4c);
        }
        if (uVar5 != 0) {
          return uVar5;
        }
      }
LAB_0001188c:
    }
  } while( true );
}

/* ============================================================================
 * address:  0x00011944
 * name:     lfs_alloc
 * size:     194 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_alloc(int param_1,int *param_2,undefined4 param_3,undefined4 param_4)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  int iVar4;
  
  do {
    while( true ) {
      uVar1 = *(uint *)(param_1 + 0x5c);
      uVar3 = *(uint *)(param_1 + 0x60);
      if (uVar1 == *(uint *)(param_1 + 0x58)) break;
      *(uint *)(param_1 + 0x5c) = uVar1 + 1;
      *(uint *)(param_1 + 0x60) = uVar3 - 1;
      if ((1 << (uVar1 & 0x1f) & *(uint *)(*(int *)(param_1 + 100) + (uVar1 >> 5) * 4)) == 0) {
        uVar3 = *(uint *)(*(int *)(param_1 + 0x68) + 0x20);
        uVar1 = *(int *)(param_1 + 0x54) + uVar1;
        *param_2 = uVar1 - uVar3 * (uVar1 / uVar3);
        while( true ) {
          uVar1 = *(uint *)(param_1 + 0x5c);
          if (uVar1 == *(uint *)(param_1 + 0x58)) {
            return 0;
          }
          if ((1 << (uVar1 & 0x1f) & *(uint *)(*(int *)(param_1 + 100) + (uVar1 >> 5) * 4)) == 0)
          break;
          *(uint *)(param_1 + 0x5c) = uVar1 + 1;
          *(int *)(param_1 + 0x60) = *(int *)(param_1 + 0x60) + -1;
        }
        return 0;
      }
    }
    if (uVar3 == 0) {
      return -0x1c;
    }
    iVar2 = *(int *)(param_1 + 0x68);
    uVar1 = *(uint *)(param_1 + 0x58) + *(int *)(param_1 + 0x54);
    *(uint *)(param_1 + 0x54) = uVar1 - *(uint *)(iVar2 + 0x20) * (uVar1 / *(uint *)(iVar2 + 0x20));
    iVar4 = *(int *)(iVar2 + 0x2c);
    *(undefined4 *)(param_1 + 0x5c) = 0;
    uVar1 = iVar4 * 8;
    if (uVar1 < uVar3 || uVar1 - uVar3 == 0) {
      *(uint *)(param_1 + 0x58) = uVar1;
    }
    else {
      *(uint *)(param_1 + 0x58) = uVar3;
    }
    fill_bytes_with_value(*(undefined4 *)(param_1 + 100),0,*(undefined4 *)(iVar2 + 0x2c),uVar1,param_4);
    iVar2 = lfs_fs_traverse_(param_1,DAT_00011a08,param_1,1);
  } while (iVar2 == 0);
  *(undefined4 *)(param_1 + 0x58) = 0;
  *(undefined4 *)(param_1 + 0x5c) = 0;
  *(undefined4 *)(param_1 + 0x60) = *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x20);
  return iVar2;
}

/* ============================================================================
 * address:  0x00011a0c
 * name:     lfs_fs_size_
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_fs_size_(int param_1)

{
  int iVar1;
  int local_c;
  
  local_c = 0;
  iVar1 = lfs_fs_traverse_(param_1,DAT_00011a24,&local_c,0,param_1);
  if (iVar1 == 0) {
    iVar1 = local_c;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00011a28
 * name:     lfs_file_relocate
 * size:     228 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_file_relocate(int param_1,int param_2)

{
  undefined4 uVar1;
  int iVar2;
  uint uVar3;
  undefined1 uStack_2d;
  undefined4 local_2c [2];
  
  do {
    iVar2 = lfs_alloc(param_1,local_2c);
    uVar1 = local_2c[0];
    if (iVar2 != 0) {
      return iVar2;
    }
    iVar2 = tailcall_callback_from_r0_plus_0x0c_return_r0(*(undefined4 *)(param_1 + 0x68),local_2c[0]);
    if (iVar2 == 0) {
      uVar3 = 0;
      while( true ) {
        if (*(uint *)(param_2 + 0x3c) <= uVar3) {
          copy_bytes(*(undefined4 *)(param_2 + 0x4c),*(undefined4 *)(param_1 + 0x1c),
                       *(undefined4 *)(*(int *)(param_1 + 0x68) + 0x28));
          *(undefined4 *)(param_2 + 0x40) = *(undefined4 *)(param_1 + 0x10);
          *(undefined4 *)(param_2 + 0x44) = *(undefined4 *)(param_1 + 0x14);
          *(undefined4 *)(param_2 + 0x48) = *(undefined4 *)(param_1 + 0x18);
          lfs_cache_zero(*(undefined4 *)(param_1 + 0x68),param_1 + 0x10);
          *(undefined4 *)(param_2 + 0x38) = uVar1;
          *(uint *)(param_2 + 0x30) = *(uint *)(param_2 + 0x30) | 0x20000;
          return 0;
        }
        iVar2 = *(uint *)(param_2 + 0x3c) - uVar3;
        if ((*(uint *)(param_2 + 0x30) & 0x100000) == 0) {
          iVar2 = lfs_bd_read(param_1,param_2 + 0x40,param_1,iVar2,*(undefined4 *)(param_2 + 0x38),
                               uVar3,&uStack_2d,1);
        }
        else {
          iVar2 = lfs_dir_getread(param_1,param_2 + 8,param_2 + 0x40,iVar2,
                               DAT_00011b0c | (uint)*(ushort *)(param_2 + 4) << 10);
        }
        if (iVar2 != 0) {
          return iVar2;
        }
        iVar2 = lfs_bd_prog(param_1,param_1 + 0x10,param_1,1,uVar1,uVar3,&uStack_2d,1);
        if (iVar2 != 0) break;
        uVar3 = uVar3 + 1;
      }
    }
    if (iVar2 != -0x54) {
      return iVar2;
    }
    *(undefined4 *)(param_1 + 0x10) = 0xffffffff;
  } while( true );
}

/* ============================================================================
 * address:  0x00011b10
 * name:     lfs_dir_compact
 * size:     478 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_dir_compact(int param_1,undefined4 *param_2,undefined4 param_3,undefined4 param_4,
                undefined4 param_5,short param_6,short param_7)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  undefined4 uVar5;
  int iVar6;
  int iVar7;
  undefined8 uVar8;
  int local_54;
  int *piStack_50;
  uint local_4c;
  int iStack_48;
  int local_44;
  int local_40;
  undefined4 local_3c;
  undefined4 local_38;
  undefined4 local_34;
  undefined4 uStack_30;
  int local_2c;
  
  iVar3 = *(int *)(*(int *)(param_1 + 0x68) + 0x24);
  uVar2 = param_2[2] + 1;
  if ((iVar3 < 1) ||
     (uVar4 = iVar3 + 1U | 1, local_40 = uVar2 - uVar4 * (uVar2 / uVar4), local_40 != 0)) {
    iVar3 = 0;
    param_2[2] = uVar2;
  }
  else {
    iVar6 = 1;
    param_2[2] = uVar2;
    local_3c = 1;
    iVar3 = lfs_pair_cmp(param_2,&local_40);
    if (iVar3 != 0) goto LAB_00011b86;
    iVar3 = 1;
  }
  iVar7 = 0;
  while( true ) {
    iVar6 = iVar3;
    local_40 = param_2[1];
    local_3c = 0;
    local_38 = 0xffffffff;
    local_34 = 0xffffffff;
    uStack_30 = 0;
    local_2c = *(int *)(*(int *)(param_1 + 0x68) + 0x48);
    if (local_2c == 0) {
      local_2c = *(int *)(*(int *)(param_1 + 0x68) + 0x1c);
    }
    local_2c = local_2c + -8;
    iVar3 = tailcall_callback_from_r0_plus_0x0c_return_r0(*(undefined4 *)(param_1 + 0x68),param_2[1]);
    if (iVar3 == 0) {
      iVar3 = lfs_dir_commitprog(param_1,&local_40,param_2 + 2,4);
      if ((iVar3 == 0) &&
         (local_54 = param_1, piStack_50 = &local_40,
         iVar3 = lfs_dir_traverse(param_1,param_5,0,0xffffffff,param_3,param_4,DAT_00011cf4,param_6,
                              param_7,(int)-param_6,DAT_00011cf0,&local_54), iVar3 == 0)) {
        uVar8 = lfs_pair_isnull(param_2 + 6);
        if (((int)uVar8 != 0) ||
           (iVar3 = lfs_dir_commitattr(param_1,&local_40,
                                 DAT_00011cf8 | (*(byte *)((int)param_2 + 0x17) + 0x600) * 0x100000,
                                 (int)((ulonglong)uVar8 >> 0x20)), iVar3 == 0)) {
          local_4c = 0;
          iStack_48 = 0;
          local_44 = 0;
          if (iVar7 == 0) {
            lfs_gstate_xor(&local_4c,param_1 + 0x3c);
            lfs_gstate_xor(&local_4c,param_1 + 0x30);
          }
          lfs_gstate_xor(&local_4c,param_1 + 0x48);
          local_4c = local_4c & 0xfffffc00;
          iVar3 = lfs_dir_getgstate(param_1,param_2,&local_4c);
          if (iVar3 != 0) {
            return iVar3;
          }
          if ((((local_4c == 0 && iStack_48 == 0) && local_44 == 0) ||
              (iVar3 = lfs_dir_commitattr(param_1,&local_40,DAT_00011cfc,&local_4c), iVar3 == 0)) &&
             (iVar3 = lfs_dir_commitcrc(param_1,&local_40), iVar3 == 0)) {
            uVar5 = *param_2;
            *param_2 = param_2[1];
            param_2[1] = uVar5;
            param_2[3] = local_3c;
            *(short *)(param_2 + 5) = param_7 - param_6;
            param_2[4] = local_38;
            *(undefined4 *)(param_1 + 0x48) = 0;
            *(undefined4 *)(param_1 + 0x4c) = 0;
            *(undefined4 *)(param_1 + 0x50) = 0;
            if (iVar7 == 0) {
              *(undefined4 *)(param_1 + 0x3c) = *(undefined4 *)(param_1 + 0x30);
              *(undefined4 *)(param_1 + 0x40) = *(undefined4 *)(param_1 + 0x34);
              *(undefined4 *)(param_1 + 0x44) = *(undefined4 *)(param_1 + 0x38);
              return 0;
            }
            return iVar7;
          }
        }
      }
    }
    if (iVar3 != -0x54) {
      return iVar3;
    }
LAB_00011b86:
    *(undefined4 *)(param_1 + 0x10) = 0xffffffff;
    local_40 = 0;
    local_3c = 1;
    iVar3 = lfs_pair_cmp(param_2,&local_40);
    if (iVar3 == 0) break;
    iVar1 = lfs_alloc(param_1,param_2 + 1);
    iVar7 = 1;
    iVar3 = 0;
    if (iVar1 != 0) {
      if (iVar1 != -0x1c) {
        return iVar1;
      }
      iVar7 = iVar6;
      iVar3 = 0;
      if (iVar6 == 0) {
        return -0x1c;
      }
    }
  }
  return -0x1c;
}

/* ============================================================================
 * address:  0x00011d00
 * name:     lfs_dir_relocatingcommit
 * size:     970 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint lfs_dir_relocatingcommit(int param_1,uint *param_2,uint *param_3,uint *param_4,int param_5,int param_6)

{
  ushort uVar1;
  bool bVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint *puVar8;
  int iVar9;
  uint uVar10;
  int *piVar11;
  uint uVar12;
  int local_54;
  uint *local_50;
  uint local_4c;
  uint local_48;
  uint local_44;
  uint local_40;
  uint local_3c;
  uint local_38;
  undefined4 local_34;
  uint uStack_30;
  int local_2c;
  
  bVar2 = false;
  for (puVar8 = param_4; param_4 + param_5 * 2 != puVar8; puVar8 = puVar8 + 2) {
    uVar3 = (*puVar8 & 0x7fffffff) >> 0x14;
    if (uVar3 == 0x401) {
      *(short *)(param_2 + 5) = (short)param_2[5] + 1;
    }
    else if (uVar3 == 0x4ff) {
      bVar2 = true;
      *(short *)(param_2 + 5) = (short)param_2[5] + -1;
    }
    else if ((*puVar8 >> 0x14 & 0x700) == 0x600) {
      param_2[6] = *(uint *)puVar8[1];
      param_2[7] = *(uint *)(puVar8[1] + 4);
      *(byte *)((int)param_2 + 0x17) = (byte)((*puVar8 << 0xb) >> 0x1f);
    }
  }
  if ((bVar2) && ((short)param_2[5] == 0)) {
    uVar3 = lfs_fs_pred(param_1,param_2,param_6);
    if (uVar3 == 0) {
      if (*(char *)(param_6 + 0x17) != '\0') {
        uVar3 = 2;
        goto LAB_00011ed2;
      }
    }
    else if (uVar3 != 0xfffffffe) {
      return uVar3;
    }
  }
  if (*(char *)((int)param_2 + 0x16) != '\0') {
    local_40 = *param_2;
    local_3c = param_2[3];
    local_34 = 0xffffffff;
    local_38 = param_2[4];
    local_2c = *(int *)(*(int *)(param_1 + 0x68) + 0x48);
    if (local_2c == 0) {
      local_2c = *(int *)(*(int *)(param_1 + 0x68) + 0x1c);
    }
    local_2c = local_2c + -8;
    local_54 = param_1;
    local_50 = &local_40;
    uStack_30 = local_3c;
    uVar3 = lfs_dir_traverse(param_1,param_2,local_3c,local_38,param_4,param_5,0,0,0,0,DAT_000120cc,
                         &local_54);
    if (uVar3 == 0) {
      local_4c = uVar3;
      local_48 = uVar3;
      local_44 = uVar3;
      lfs_gstate_xor(&local_4c,(undefined4 *)(param_1 + 0x30));
      lfs_gstate_xor(&local_4c,(undefined4 *)(param_1 + 0x3c));
      lfs_gstate_xor(&local_4c,param_1 + 0x48);
      local_4c = local_4c & 0xfffffc00;
      if ((local_48 != 0 || local_44 != 0) || local_4c != 0) {
        uVar3 = lfs_dir_getgstate(param_1,param_2,&local_4c);
        if (uVar3 != 0) {
          return uVar3;
        }
        uVar3 = lfs_dir_commitattr(param_1,&local_40,DAT_000120d0,&local_4c);
        if (uVar3 != 0) goto LAB_00011e34;
      }
      uVar3 = lfs_dir_commitcrc(param_1,&local_40);
      if (uVar3 == 0) {
        param_2[3] = local_3c;
        param_2[4] = local_38;
        *(undefined4 *)(param_1 + 0x3c) = *(undefined4 *)(param_1 + 0x30);
        *(undefined4 *)(param_1 + 0x40) = *(undefined4 *)(param_1 + 0x34);
        *(undefined4 *)(param_1 + 0x44) = *(undefined4 *)(param_1 + 0x38);
        *(undefined4 *)(param_1 + 0x48) = 0;
        *(undefined4 *)(param_1 + 0x4c) = 0;
        *(undefined4 *)(param_1 + 0x50) = 0;
        uVar3 = 0;
        goto LAB_00011ed2;
      }
    }
LAB_00011e34:
    if ((uVar3 != 0xffffffe4) && (uVar3 != 0xffffffac)) {
      return uVar3;
    }
  }
  *(undefined4 *)(param_1 + 0x10) = 0xffffffff;
  uVar10 = (uint)(ushort)param_2[5];
  do {
    uVar7 = uVar10;
    for (uVar10 = 0; uVar12 = uVar7 - uVar10, 1 < uVar12; uVar10 = uVar10 + (uVar12 >> 1)) {
      local_40 = 0;
      uVar3 = lfs_dir_traverse(param_1,param_2,0,0xffffffff,param_4,param_5,DAT_000120d8,uVar10 & 0xffff
                           ,uVar7,(int)(short)-(short)uVar10,DAT_000120d4,&local_40);
      if (uVar3 != 0) goto LAB_00011f9e;
      if (uVar12 < 0xff) {
        iVar6 = *(int *)(param_1 + 0x68);
        uVar3 = *(uint *)(iVar6 + 0x1c);
        uVar5 = uVar3 - 0x24;
        if (*(uint *)(iVar6 + 0x48) != 0) {
          uVar3 = *(uint *)(iVar6 + 0x48);
        }
        uVar4 = *(uint *)(iVar6 + 0x18);
        uVar4 = uVar4 * (((uVar4 - 1) + (uVar3 >> 1)) / uVar4);
        if (uVar5 <= uVar4) {
          uVar4 = uVar5;
        }
        if (local_40 <= uVar4) break;
      }
    }
    if (uVar10 == 0) goto LAB_00011d52;
    uVar3 = lfs_dir_split(param_1,param_2,param_4,param_5,param_2,uVar10 & 0xffff,uVar7);
    uVar10 = uVar10 & 0xffff;
  } while (uVar3 == 0);
  if (uVar3 == 0xffffffe4) {
LAB_00011d52:
    iVar6 = *(int *)(*(int *)(param_1 + 0x68) + 0x24);
    if ((0 < iVar6) &&
       (uVar3 = iVar6 + 1U | 1, uVar3 = (param_2[2] + 1) - uVar3 * ((param_2[2] + 1) / uVar3),
       uVar3 == 0)) {
      local_3c = 1;
      local_40 = uVar3;
      iVar6 = lfs_pair_cmp(param_2,&local_40);
      if (iVar6 == 0) {
        uVar3 = lfs_fs_size_(param_1);
        if ((int)uVar3 < 0) {
          return uVar3;
        }
        if (uVar3 < *(uint *)(*(int *)(param_1 + 0x68) + 0x20) >> 1) {
          uVar3 = lfs_dir_split(param_1,param_2,param_4,param_5,param_2,0,uVar7);
          if (uVar3 == 0) {
            uVar7 = 0;
          }
          else if (uVar3 != 0xffffffe4) goto LAB_00011f9e;
        }
      }
    }
    uVar3 = lfs_dir_compact(param_1,param_2,param_4,param_5,param_2,0,uVar7);
  }
LAB_00011f9e:
  if ((int)uVar3 < 0) {
    return uVar3;
  }
LAB_00011ed2:
  local_40 = *param_3;
  piVar11 = *(int **)(param_1 + 0x28);
  local_3c = param_3[1];
  do {
    if (piVar11 == (int *)0x0) {
      return uVar3;
    }
    puVar8 = (uint *)(piVar11 + 2);
    iVar6 = lfs_pair_cmp(puVar8,&local_40);
    if (iVar6 == 0) {
      uVar10 = param_2[1];
      uVar7 = param_2[2];
      uVar12 = param_2[3];
      *puVar8 = *param_2;
      piVar11[3] = uVar10;
      piVar11[4] = uVar7;
      piVar11[5] = uVar12;
      uVar10 = param_2[5];
      uVar7 = param_2[6];
      uVar12 = param_2[7];
      piVar11[6] = param_2[4];
      piVar11[7] = uVar10;
      piVar11[8] = uVar7;
      piVar11[9] = uVar12;
      if (puVar8 != param_3) {
        iVar6 = 0;
        while( true ) {
          uVar1 = *(ushort *)(piVar11 + 1);
          uVar10 = (uint)uVar1;
          if (iVar6 == param_5) break;
          uVar7 = param_4[iVar6 * 2];
          uVar12 = (uVar7 & 0x7fffffff) >> 0x14;
          if (uVar12 == 0x4ff) {
            uVar7 = (uVar7 & 0xfffff) >> 10;
            if (uVar7 == uVar10) {
              piVar11[2] = 0xffffffff;
              piVar11[3] = 0xffffffff;
            }
            else if ((uVar7 < uVar10) &&
                    (*(ushort *)(piVar11 + 1) = uVar1 - 1, *(char *)((int)piVar11 + 6) == '\x02')) {
              iVar9 = piVar11[10] + -1;
              goto LAB_000120a2;
            }
          }
          else if (((uVar12 == 0x401) && ((uVar7 & 0xfffff) >> 10 <= uVar10)) &&
                  (*(ushort *)(piVar11 + 1) = uVar1 + 1, *(char *)((int)piVar11 + 6) == '\x02')) {
            iVar9 = piVar11[10] + 1;
LAB_000120a2:
            piVar11[10] = iVar9;
          }
          iVar6 = iVar6 + 1;
        }
      }
      while( true ) {
        if ((*(ushort *)(piVar11 + 1) < *(ushort *)(piVar11 + 7)) ||
           (*(char *)((int)piVar11 + 0x1f) == '\0')) break;
        *(ushort *)(piVar11 + 1) = *(ushort *)(piVar11 + 1) - *(ushort *)(piVar11 + 7);
        uVar10 = lfs_dir_fetch(param_1,puVar8,piVar11 + 8);
        if (uVar10 != 0) {
          return uVar10;
        }
      }
    }
    piVar11 = (int *)*piVar11;
  } while( true );
}

