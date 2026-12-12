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
 * (bucket 0x0001a000-0x0001bfff). */

/* ============================================================================
 * address:  0x0001a714
 * name:     CLOCK_GetFlexCommClkFreq
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void CLOCK_GetFlexCommClkFreq(int param_1)

{
  longlong lVar1;
  uint uVar2;
  uint uVar3;
  
  uVar2 = CLOCK_GetFlexCommInputClock();
  uVar3 = (*(uint *)(param_1 * 4 + 0x40000320) & 0xff) + 1;
  lVar1 = (ulonglong)uVar2 * (ulonglong)uVar3;
  __aeabi_uldivmod((int)lVar1,(int)((ulonglong)lVar1 >> 0x20),
               ((*(uint *)(param_1 * 4 + 0x40000320) & 0xffff) >> 8) + uVar3,0);
  return;
}

/* ============================================================================
 * address:  0x0001a740
 * name:     RESET_SetPeripheralReset
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void RESET_SetPeripheralReset(uint param_1)

{
  uint uVar1;
  int iVar2;
  
  uVar1 = 1 << (param_1 & 0xff);
  iVar2 = (param_1 >> 0x10) * 4;
  *(uint *)(iVar2 + 0x40000120) = uVar1;
  do {
  } while ((*(uint *)(iVar2 + 0x40000100) & uVar1) == 0);
  return;
}

/* ============================================================================
 * address:  0x0001a77a
 * name:     RESET_PeripheralReset
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* RESET_PeripheralReset: calls RESET_SetPeripheralReset then performs the
 * PRESETCTRLCLR (offset 0x140) clear-and-poll sequence inlined from
 * RESET_ClearPeripheralReset, matching refs/mcux-sdk devices/LPC55S69/
 * drivers/fsl_reset.c's RESET_PeripheralReset(peripheral) wrapper exactly
 * (SetPeripheralReset(p); ClearPeripheralReset(p);). Single-arg ABI
 * (reset_ip_name_t) confirmed by all 7 direct callers across src/. */
void RESET_PeripheralReset(void)

{
  uint uVar1;
  uint uVar2;
  int iVar3;
  
  uVar1 = RESET_SetPeripheralReset();
  uVar2 = 1 << (uVar1 & 0xff);
  iVar3 = (uVar1 >> 0x10) * 4;
  *(uint *)(iVar3 + 0x40000140) = uVar2;
  do {
  } while ((uVar2 & ~*(uint *)(iVar3 + 0x40000100)) == 0);
  return;
}

/* ============================================================================
 * address:  0x0001a788
 * name:     pass_through_r0
 * size:     2 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint pass_through_r0(uint incoming_r0)

{
  return incoming_r0;
}

/* ============================================================================
 * address:  0x0001a78a
 * name:     LPADC_Init
 * size:     180 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void LPADC_Init(int param_1,char *param_2)

{
  uint uVar1;
  
  _DAT_40000220 = 0x8000000;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 2;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffffd;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x100;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 0x200;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) & 0xfffffffe;
  if (*param_2 == '\0') {
    uVar1 = *(uint *)(param_1 + 0x10) | 4;
  }
  else {
    uVar1 = *(uint *)(param_1 + 0x10) & 0xfffffffb;
  }
  *(uint *)(param_1 + 0x10) = uVar1;
  *(uint *)(param_1 + 0x10) = ((byte)param_2[1] & 7) << 0x10 | *(uint *)(param_1 + 0x10);
  *(uint *)(param_1 + 0x20) =
       (*(uint *)(param_2 + 4) & 0xff) << 0x10 | (uint)(byte)param_2[2] << 0x1c |
       (byte)param_2[10] & 3 | (uint)(byte)(param_2[8] << 6) | ((byte)param_2[9] & 3) << 4;
  uVar1 = 0;
  if (param_2[0xb] != '\0') {
    uVar1 = *(uint *)(param_2 + 0xc) & 0x1ff | 0x80000000;
  }
  *(uint *)(param_1 + 0x24) = uVar1;
  *(uint *)(param_1 + 0xe0) = (*(uint *)(param_2 + 0x10) & 0xf) << 0x10;
  *(uint *)(param_1 + 0xe4) = (*(uint *)(param_2 + 0x14) & 0xf) << 0x10;
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 1;
  return;
}

/* ============================================================================
 * address:  0x0001a83e
 * name:     lpadc_config_set_defaults
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lpadc_config_set_defaults(undefined2 *param_1)

{
  fill_bytes_with_value((int)param_1 + 3,0,0x15);
  *param_1 = 1;
  *(undefined1 *)(param_1 + 1) = 0;
  *(undefined4 *)(param_1 + 2) = 0x80;
  return;
}

/* ============================================================================
 * address:  0x0001a85a
 * name:     LPADC_GetConvResultBlocking
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 LPADC_GetConvResultBlocking(int param_1,uint *param_2,int param_3)

{
  uint uVar1;
  
  do {
    uVar1 = *(uint *)(param_1 + (param_3 + 0xc0) * 4);
  } while (-1 < (int)uVar1);
  *param_2 = (uVar1 & 0xfffffff) >> 0x18;
  param_2[1] = (uVar1 & 0xffffff) >> 0x14;
  param_2[2] = (uVar1 & 0xfffff) >> 0x10;
  *(short *)(param_2 + 3) = (short)uVar1;
  return 1;
}

/* ============================================================================
 * address:  0x0001a87c
 * name:     LPADC_SetConvTriggerConfig
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void LPADC_SetConvTriggerConfig(int param_1,int param_2,uint *param_3)

{
  uint uVar1;
  
  uVar1 = (*param_3 & 0xf) << 0x18 | (param_3[1] & 0xf) << 0x10 | (param_3[2] & 0xf) << 8 |
          ((byte)param_3[3] & 1) << 1 | (*(byte *)((int)param_3 + 0xd) & 1) << 2;
  if (*(char *)((int)param_3 + 0xe) != '\0') {
    uVar1 = uVar1 | 1;
  }
  *(uint *)(param_1 + (param_2 + 0x28) * 4) = uVar1;
  return;
}

/* ============================================================================
 * address:  0x0001a8be
 * name:     LPADC_GetDefaultConvTriggerConfig
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void LPADC_GetDefaultConvTriggerConfig(undefined4 *param_1)

{
  *param_1 = 0;
  param_1[1] = 0;
  *(undefined1 *)((int)param_1 + 0xf) = 0;
  param_1[2] = 0;
  *(undefined2 *)(param_1 + 3) = 0;
  *(undefined1 *)((int)param_1 + 0xe) = 0;
  return;
}

/* ============================================================================
 * address:  0x0001a8ce
 * name:     LPADC_SetConvCommandConfig
 * size:     124 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void LPADC_SetConvCommandConfig(int param_1,int param_2,byte *param_3)

{
  uint uVar1;
  int iVar2;
  
  iVar2 = param_1 + param_2 * 8;
  *(uint *)(iVar2 + 0xf8) =
       (*param_3 & 3) << 5 | (uint)(byte)(param_3[0x20] << 7) | *(uint *)(param_3 + 4) & 0x1f;
  uVar1 = (*(uint *)(param_3 + 8) & 0xf) << 0x18 | (*(uint *)(param_3 + 0x10) & 0xf) << 0x10 |
          param_3[0x16] & 3 | (param_3[0x14] & 7) << 0xc | (param_3[0x15] & 7) << 8;
  if (param_3[0x21] != 0) {
    uVar1 = uVar1 | 4;
  }
  if (param_3[0xc] != 0) {
    uVar1 = uVar1 | 0x80;
  }
  *(uint *)(iVar2 + 0xfc) = uVar1;
  if (param_3[0x16] != 0) {
    *(uint *)(param_1 + (param_2 + 0x7f) * 4) =
         (uint)*(ushort *)(param_3 + 0x1c) | *(int *)(param_3 + 0x18) << 0x10;
  }
  return;
}

/* ============================================================================
 * address:  0x0001a94a
 * name:     zero_36_bytes_at_pointer_return_pointer_plus_1
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint zero_36_bytes_at_pointer_return_pointer_plus_1(uint param_1)

{
  fill_bytes_with_value((undefined1 *)(param_1 + 1U),0,0x23);
  *(undefined1 *)param_1 = 0;
  return param_1 + 1U;
}

/* ============================================================================
 * address:  0x0001a95e
 * name:     set_flag_bit3_at_offset16_then_tailcall_0x10004
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 180: boundary correction. Real raw extent is 12 bytes
 * (`ldr r2,[r0,#16]; orr.w r2,r2,#8; str r2,[r0,#16]; b.w 0x10004`).
 * The old 22-byte claim had the tail-call target's body
 * (wait_for_control_bits_then_write_two_division_results, 0x10004,
 * already separately named) duplicated/inlined underneath it — the
 * same decompiler bug class fixed in Rounds 163/173/174/177/179. */

void set_flag_bit3_at_offset16_then_tailcall_0x10004(int param_1)

{
  *(uint *)(param_1 + 0x10) = *(uint *)(param_1 + 0x10) | 8;
  wait_for_control_bits_then_write_two_division_results(param_1);
  return;
}

/* ============================================================================
 * address:  0x0001a96a
 * name:     DMA_GetRemainingBytes
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int DMA_GetRemainingBytes(int param_1,uint param_2)

{
  int iVar1;
  
  if (((*(uint *)(param_1 + 0x30 + ((param_2 & 0xff) >> 5) * 4) >> (param_2 & 0x1f) & 1) != 0) ||
     (iVar1 = 0, (*(uint *)(param_1 + param_2 * 0x10 + 0x408) & 0x3ffffff) >> 0x10 != 0x3ff)) {
    iVar1 = ((*(uint *)(param_1 + param_2 * 0x10 + 0x408) & 0x3ffffff) >> 0x10) + 1;
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001a9aa
 * name:     DMA_SetupDescriptor
 * size:     104 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_SetupDescriptor(uint *param_1,uint param_2,uint param_3,uint param_4,uint param_5)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  
  uVar2 = (param_2 & 0x3ff) >> 8;
  if (uVar2 == 2) {
    uVar2 = 4;
  }
  else {
    uVar2 = uVar2 + 1;
  }
  if ((((param_3 == 0) || (param_3 != uVar2 * (param_3 / uVar2))) || (param_4 == 0)) ||
     (param_4 != uVar2 * (param_4 / uVar2))) {
    param_1[1] = 0;
    param_1[2] = 0;
    *param_1 = 0;
  }
  else {
    uVar4 = (param_2 & 0x3fff) >> 0xc;
    uVar3 = (param_2 & 0xffff) >> 0xe;
    if (uVar4 == 3) {
      uVar4 = 4;
    }
    if (uVar3 == 3) {
      uVar3 = 4;
    }
    *param_1 = param_2;
    iVar1 = ((param_2 & 0x3ffffff) >> 0x10) * uVar2 + uVar2;
    param_1[2] = (uVar3 * iVar1 + param_4) - uVar3 * uVar2;
    param_1[1] = (uVar4 * iVar1 + param_3) - uVar4 * uVar2;
    param_1[3] = param_5;
  }
  return;
}

/* ============================================================================
 * address:  0x0001aa12
 * name:     DMA_SetupChannelDescriptor
 * size:     218 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_SetupChannelDescriptor(uint *param_1,uint param_2,uint param_3,uint param_4,uint param_5,short param_6,
                 uint param_7)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  
  uVar3 = (param_2 & 0x3ff) >> 8;
  if (uVar3 == 2) {
    uVar3 = 4;
  }
  else {
    uVar3 = uVar3 + 1;
  }
  if ((((param_3 == 0) || (param_3 != uVar3 * (param_3 / uVar3))) || (param_4 == 0)) ||
     (param_4 != uVar3 * (param_4 / uVar3))) {
    param_1[1] = 0;
    param_1[2] = 0;
    *param_1 = 0;
    return;
  }
  uVar5 = (param_2 & 0x3fff) >> 0xc;
  uVar4 = (param_2 & 0xffff) >> 0xe;
  if (uVar5 == 3) {
    uVar5 = 4;
  }
  if (uVar4 == 3) {
    uVar4 = 4;
  }
  iVar2 = ((param_2 & 0x3ffffff) >> 0x10) + 1;
  *param_1 = param_2;
  if (param_6 == 0) {
    param_1[1] = (uVar5 * uVar3 * iVar2 + param_3) - uVar5 * uVar3;
  }
  else {
    if (param_6 != 0x4000) {
      if (param_6 == -0x8000) {
        iVar1 = uVar3 * ((1 << (param_7 & 0xff)) + -1);
        param_1[1] = (uVar5 * uVar3 * iVar2 + param_3) - uVar5 * uVar3;
      }
      else {
        if (param_6 != -0x4000) goto LAB_0001aa82;
        iVar1 = uVar3 * ((1 << (param_7 & 0xff)) + -1);
        param_1[1] = uVar5 * iVar1 + param_3;
      }
      param_1[2] = uVar4 * iVar1 + param_4;
      goto LAB_0001aa82;
    }
    param_1[1] = uVar5 * uVar3 * ((1 << (param_7 & 0xff)) + -1) + param_3;
  }
  param_1[2] = (uVar4 * uVar3 * iVar2 + param_4) - uVar4 * uVar3;
LAB_0001aa82:
  param_1[3] = param_5;
  return;
}

/* ============================================================================
 * address:  0x0001aaec
 * name:     DMA_AbortTransfer
 * size:     100 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_AbortTransfer(int param_1)

{
  int iVar1;
  uint uVar2;
  uint uVar3;
  
  uVar2 = (uint)(*(byte *)(param_1 + 0xc) >> 5);
  iVar1 = *(int *)(param_1 + 8) + 0x28;
  *(uint *)(iVar1 + uVar2 * 4) =
       1 << (*(byte *)(param_1 + 0xc) & 0x1f) | *(uint *)(iVar1 + uVar2 * 4);
  uVar3 = (uint)(*(byte *)(param_1 + 0xc) >> 5);
  uVar2 = 1 << (*(byte *)(param_1 + 0xc) & 0x1f);
  do {
  } while ((*(uint *)(*(int *)(param_1 + 8) + 0x38 + uVar3 * 4) & uVar2) != 0);
  iVar1 = *(int *)(param_1 + 8) + 0x78;
  *(uint *)(iVar1 + uVar3 * 4) = uVar2 | *(uint *)(iVar1 + uVar3 * 4);
  uVar2 = (uint)(*(byte *)(param_1 + 0xc) >> 5);
  iVar1 = *(int *)(param_1 + 8) + 0x20;
  *(uint *)(iVar1 + uVar2 * 4) =
       1 << (*(byte *)(param_1 + 0xc) & 0x1f) | *(uint *)(iVar1 + uVar2 * 4);
  return;
}

/* ============================================================================
 * address:  0x0001ab50
 * name:     DMA_SetCallback
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* DMA_SetCallback: *handle=callback; handle[1]=userData -- exact match to
 * refs/mcux-sdk drivers/lpc_dma/fsl_dma.c's DMA_SetCallback(handle,
 * callback, userData) body (sets dma_handle_t.callback/.userData at
 * offsets 0/4). One caller passes a real function-pointer symbol as the
 * 2nd argument, confirming the callback-typed parameter. */
void DMA_SetCallback(undefined4 *param_1,undefined4 param_2,undefined4 param_3)

{
  *param_1 = param_2;
  param_1[1] = param_3;
  return;
}

/* ============================================================================
 * address:  0x0001ab56
 * name:     DMA_SetChannelConfig
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_SetChannelConfig(int param_1,int param_2,byte *param_3,uint param_4)

{
  uint uVar1;
  
  param_2 = param_2 + 0x40;
  if (param_3 == (byte *)0x0) {
    uVar1 = *(uint *)(param_1 + param_2 * 0x10) & 0xfffffffe;
  }
  else {
    uVar1 = (uint)*(ushort *)(param_3 + 4) |
            (uint)*param_3 | (uint)*(ushort *)(param_3 + 2) |
            *(uint *)(param_1 + param_2 * 0x10) & 0xffff308c;
  }
  *(uint *)(param_1 + param_2 * 0x10) = param_4 | uVar1;
  return;
}

/* ============================================================================
 * address:  0x0001ab86
 * name:     DMA_PrepareChannelTransfer
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_PrepareChannelTransfer(undefined4 *param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 char param_5,undefined4 param_6,undefined4 param_7)

{
  param_1[5] = 0;
  if (param_5 != '\0') {
    *(undefined1 *)(param_1 + 5) = 1;
  }
  *param_1 = param_2;
  param_1[1] = param_3;
  param_1[2] = param_7;
  param_1[3] = param_4;
  param_1[4] = param_6;
  return;
}

/* ============================================================================
 * address:  0x0001aba6
 * name:     DMA_StartTransfer
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void DMA_StartTransfer(int param_1)

{
  byte bVar1;
  int iVar2;
  
  bVar1 = *(byte *)(param_1 + 0xc);
  iVar2 = *(int *)(param_1 + 8) + 0x20;
  *(uint *)(iVar2 + (uint)(bVar1 >> 5) * 4) =
       1 << (bVar1 & 0x1f) | *(uint *)(iVar2 + (uint)(bVar1 >> 5) * 4);
  if (-1 < *(int *)(*(int *)(param_1 + 8) + (*(byte *)(param_1 + 0xc) + 0x40) * 0x10) << 0x1e) {
    iVar2 = *(int *)(param_1 + 8) + (uint)bVar1 * 0x10;
    *(uint *)(iVar2 + 0x408) = *(uint *)(iVar2 + 0x408) | 4;
  }
  return;
}

/* ============================================================================
 * address:  0x0001abe2
 * name:     write_1u_shifted_by_r1_to_offset_0x24_when_base_bit_clear_and_offset_bit_set_return_base
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint write_1u_shifted_by_r1_to_offset_0x24_when_base_bit_clear_and_offset_bit_set_return_base(uint *param_1,uint param_2)

{
  uint uVar1;
  
  uVar1 = ((param_2 & 0xffU) < 32U) ? (1U << (param_2 & 0xffU)) : 0U;
  if (((*param_1 & uVar1) == 0) && ((uVar1 & param_1[9]) != 0)) {
    param_1[9] = uVar1;
  }
  return (uint)param_1;
}

/* ============================================================================
 * address:  0x0001abf8
 * name:     write_word_0x800_to_0x40000220
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void write_word_0x800_to_0x40000220(void)

{
  _DAT_40000220 = 0x800;
  return;
}

/* ============================================================================
 * address:  0x0001ac06
 * name:     store_masked_low20_value_with_high12_byte_offset_at_indexed_word
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_masked_low20_value_with_high12_byte_offset_at_indexed_word(int param_1,int param_2,uint param_3)

{
  *(uint *)(param_1 + param_2 * 4 + (param_3 >> 0x14)) = param_3 & 0xfffff;
  return;
}

/* ============================================================================
 * address:  0x0001ac14
 * name:     write_word_0x800_to_0x40000240
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void write_word_0x800_to_0x40000240(void)

{
  _DAT_40000240 = 0x800;
  return;
}

/* ============================================================================
 * address:  0x0001ac36
 * name:     SCTIMER_GetDefaultConfig
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void SCTIMER_GetDefaultConfig(undefined1 *param_1)

{
  *param_1 = 1;
  param_1[1] = 0;
  param_1[2] = 0;
  param_1[3] = 0;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0;
  param_1[8] = 0xf;
  return;
}

/* ============================================================================
 * address:  0x0001ac50
 * name:     SCTIMER_UpdatePwmDutycycle
 * size:     118 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void SCTIMER_UpdatePwmDutycycle(int param_1,uint param_2,uint param_3,int param_4)

{
  longlong lVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  
  iVar2 = param_1 + param_4 * 8;
  uVar7 = *(uint *)(param_1 + (param_2 + 0xa0) * 8 + 4);
  uVar5 = *(uint *)(iVar2 + 0x30c);
  uVar3 = *(uint *)(param_1 + ((*(uint *)(iVar2 + 0x304) & 0xf) + 0x40) * 4);
  *(uint *)(param_1 + 4) = *(uint *)(param_1 + 4) | 4;
  if (param_3 < 100) {
    lVar1 = (ulonglong)param_3 * (ulonglong)uVar3;
    iVar2 = __aeabi_uldivmod((int)lVar1,(int)((ulonglong)lVar1 >> 0x20),100,0,param_4);
  }
  else {
    uVar4 = 1 << (param_2 & 0xff);
    if ((int)((uVar7 >> (param_4 + 1U & 0xff)) << 0x1f) < 0) {
      uVar4 = *(uint *)(param_1 + 0x50) | uVar4;
    }
    else {
      uVar4 = *(uint *)(param_1 + 0x50) & ~uVar4;
    }
    *(uint *)(param_1 + 0x50) = uVar4;
    iVar2 = uVar3 + 2;
  }
  iVar6 = param_1 + (uVar5 & 0xf) * 4;
  *(int *)(iVar6 + 0x100) = iVar2;
  *(int *)(iVar6 + 0x200) = iVar2;
  *(uint *)(param_1 + 4) = *(uint *)(param_1 + 4) & 0xfffffffb;
  return;
}

/* ============================================================================
 * address:  0x0001acc6
 * name:     USART_Deinit
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void USART_Deinit(uint *param_1)

{
  do {
  } while (-1 < (int)(param_1[2] << 0x1c));
  param_1[0x385] = 0xf;
  param_1[0x380] = param_1[0x380] & 0xffffcfff;
  *param_1 = *param_1 & 0xfffffffe;
  return;
}

/* ============================================================================
 * address:  0x0001ace8
 * name:     usart_config_set_defaults
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void usart_config_set_defaults(undefined4 *param_1)

{
  param_1[2] = 0;
  param_1[3] = 0;
  *param_1 = 0x1c200;
  param_1[1] = 0x10000;
  *(undefined2 *)((int)param_1 + 0x11) = 0;
  *(undefined1 *)((int)param_1 + 0x13) = 0;
  *(undefined1 *)(param_1 + 4) = 0;
  return;
}

/* ============================================================================
 * address:  0x0001ad04
 * name:     USART_SetBaudRate
 * size:     182 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 USART_SetBaudRate(int *param_1,uint param_2,uint param_3)

{
  uint uVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  
  if (((param_1 == (int *)0x0) || (param_2 == 0)) || (param_3 == 0)) {
    uVar2 = 4;
  }
  else {
    if (*param_1 << 0x14 < 0) {
      if (*param_1 << 0x11 < 0) {
        param_1[8] = param_3 / param_2 - 1;
      }
    }
    else {
      uVar5 = 0xf;
      uVar7 = 0xffffffff;
      uVar9 = 0xf;
      uVar8 = 0xffffffff;
      uVar1 = (param_2 / 100) * 3;
      uVar10 = param_2 << 4;
      do {
        uVar6 = (param_3 * 10) / uVar10 - 5;
        if (uVar6 < 0xa0000) {
          uVar6 = uVar6 / 10;
          iVar3 = uVar6 + 1;
          uVar4 = param_3 / (uVar5 * iVar3 + iVar3);
          if (param_2 < uVar4) {
            uVar4 = uVar4 - param_2;
          }
          else {
            uVar4 = param_2 - uVar4;
          }
          if (uVar4 < uVar8) {
            uVar7 = uVar6;
            uVar8 = uVar4;
            uVar9 = uVar5;
          }
        }
        uVar5 = uVar5 - 1;
        uVar10 = uVar10 - param_2;
      } while ((uVar5 != 3) && ((8 < uVar5 || (uVar1 < uVar8))));
      param_3 = param_3 / (uVar9 * (uVar7 + 1) + uVar7 + 1);
      if (param_2 < param_3) {
        param_3 = param_3 - param_2;
      }
      else {
        param_3 = param_2 - param_3;
      }
      if ((uVar1 < param_3) || (0xffff < uVar7)) {
        return 0x1651;
      }
      param_1[10] = uVar9;
      param_1[8] = uVar7;
    }
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001adba
 * name:     USART_Init
 * size:     312 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int USART_Init(uint *param_1,uint *param_2,int param_3,undefined4 param_4)

{
  int iVar1;
  int iVar2;
  uint uVar3;
  
  if (((param_1 == (uint *)0x0) || (param_2 == (uint *)0x0)) || (param_3 == 0)) {
    iVar1 = 4;
  }
  else {
    iVar1 = FLEXCOMM_Init(param_1,1,param_3,param_4,param_4);
    if (iVar1 == 0) {
      if (*(char *)((int)param_2 + 9) != '\0') {
        param_1[0x380] = param_1[0x380] | 0x10001;
        param_1[0x382] = param_1[0x382] & 0xfffff0ff;
        param_1[0x382] = (*(byte *)((int)param_2 + 0xd) & 0xf) << 8 | param_1[0x382];
        param_1[0x382] = param_1[0x382] | 1;
      }
      if ((char)param_2[2] != '\0') {
        param_1[0x380] = param_1[0x380] | 0x20002;
        param_1[0x382] = param_1[0x382] & 0xfff0ffff;
        param_1[0x382] = (*(byte *)((int)param_2 + 0xe) & 0xf) << 0x10 | param_1[0x382];
        param_1[0x382] = param_1[0x382] | 2;
      }
      *param_1 = (uint)*(byte *)((int)param_2 + 0xb) << 7 | (uint)*(byte *)((int)param_2 + 7) << 0xf
                 | (*(byte *)((int)param_2 + 0xf) & 2) << 10 | (uint)(byte)param_2[3] << 9 |
                 ((byte)param_2[1] & 3) << 4 | (*(byte *)((int)param_2 + 5) & 1) << 6 |
                 (*(byte *)((int)param_2 + 6) & 3) << 2 | (*(byte *)((int)param_2 + 0xf) & 1) << 0xe
                 | ((byte)param_2[4] & 1) << 0xc | 1;
      if (*(char *)((int)param_2 + 0xb) == '\0') {
        iVar2 = USART_SetBaudRate(param_1,*param_2,param_3);
        if (iVar2 != 0) {
          return iVar2;
        }
      }
      else {
        uVar3 = 0x2580 / *param_2;
        if (uVar3 * *param_2 != 0x2580) {
          return 0x1651;
        }
        param_1[8] = uVar3 - 1;
      }
      if (*(char *)((int)param_2 + 10) == '\0') {
        uVar3 = param_1[1] & 0xfffffeff;
      }
      else {
        uVar3 = param_1[1] | 0x100;
      }
      param_1[1] = uVar3;
    }
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x0001aef2
 * name:     USART_Enable9bitMode
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* USART_Enable9bitMode: NXP MCUXpresso SDK USART driver -- exact 30B byte match, same report */
void USART_Enable9bitMode(uint *param_1,int param_2)

{
  uint uVar1;
  
  if (param_2 == 0) {
    *param_1 = *param_1 & 0xfffffff3;
    uVar1 = *param_1 | 4;
  }
  else {
    uVar1 = *param_1 & 0xffffffc3 | 8;
  }
  *param_1 = uVar1;
  return;
}

/* ============================================================================
 * address:  0x0001af54
 * name:     configure_peripheral_control_bits_and_pack_nibbles
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 configure_peripheral_control_bits_and_pack_nibbles(undefined4 param_1,undefined4 param_2,byte *param_3)

{
  undefined4 *puVar1;
  undefined4 uVar2;
  int iVar3;
  uint uVar4;
  
  uVar4 = select_0x40038000_for_u32_low_byte_2_6_or_10_else_zero(param_1);
  iVar3 = (int)param_1;
  puVar1 = (undefined4 *)uVar4;
  if (puVar1 == (undefined4 *)0x0) {
    uVar2 = 1;
  }
  else {
    puVar1[0xc] = puVar1[0xc] | 0x4000;
    puVar1[0xc] = puVar1[0xc] | 0x8000;
    *puVar1 = 0;
    if ((iVar3 - 10U < 2) || (iVar3 - 6U < 2)) {
      puVar1[0xd] = 0x80000;
      puVar1[0xd] = 0x100000;
    }
    if (param_3 != (byte *)0x0) {
      puVar1[4] = (param_3[1] & 0xf) << 0x10 | (param_3[2] & 0xf) << 8 | *param_3 & 0xf
                  | puVar1[4] & 0xfff0f0f0;
    }
    uVar2 = 0;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001afc0
 * name:     USB_DeviceLpc3511IpEndpointPrime
 * size:     192 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* USB_DeviceLpc3511IpEndpointPrime: matches NXP usb_device_lpcip3511.c
 * (refs/mcux-usb, github nxp-mcuxpresso/mcux-sdk-middleware-usb commit
 * b330ba1) field-for-field: epState->stateUnion.stateBitField.
 * transferring=1 is byte(param_2+0x15)|=0x20 (bit13 of the bitfield);
 * epState->transferPrimedLength+=length is *(int*)(param_2+0xc)+=
 * param_5; the double-buffer producerOdd/doubleBufferBusy update for
 * non-control endpoints matches the param_3>>1!=0 branch exactly;
 * epBufferStatusUnion[odd].transactionLength=length matches the write
 * at (param_2+(odd+0xc)*2); the inlined USB_LPC3511IP_ENDPOINT_SET_
 * ENDPOINT macro reproduces the FS/HS buffer-address shift (>>0x10 vs
 * >>0xb, keyed on the controllerSpeed byte at param_1+0x16b),
 * USB_LPC3511IP_ENDPOINT_CONFIGURE_BITS_SHIFT (0x1a=26) and
 * USB_LPC3511IP_ENDPOINT_ACTIVE_MASK (0x80000000) exactly, and the
 * command/status list index (param_1+0x164 | endpointIndex<<3 |
 * odd<<2) matches epCommandStatusList[endpointIndex*2+odd]. The
 * trailing TOGGLE_RESET_MASK clear-if-set block matches the source's
 * epControlDefault bit-3 clear. ABI (lpc3511IpState, epState,
 * endpointIndex, buffer, length) confirmed by all 3 in-file callers. */
undefined4 USB_DeviceLpc3511IpEndpointPrime(int param_1,int param_2,uint param_3,uint param_4,int param_5)

{
  byte bVar1;
  bool bVar2;
  uint uVar3;
  uint uVar4;
  undefined4 uVar5;
  
  uVar5 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar5 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar4 = getBasePriority(), uVar4 == 0 || 0x20 < uVar4)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  *(byte *)(param_2 + 0x15) = *(byte *)(param_2 + 0x15) | 0x20;
  *(int *)(param_2 + 0xc) = *(int *)(param_2 + 0xc) + param_5;
  uVar4 = 0;
  if (param_3 >> 1 != 0) {
    uVar4 = *(byte *)(param_2 + 0x17) & 1;
    *(ushort *)(param_2 + 0x16) =
         (ushort)((uVar4 ^ 1) << 8) | ((*(byte *)(param_2 + 0x16) >> 6) + 1 & 3) << 6 |
         *(ushort *)(param_2 + 0x16) & 0xfe3f;
  }
  *(ushort *)(param_2 + (uVar4 + 0xc) * 2) =
       *(ushort *)(param_2 + (uVar4 + 0xc) * 2) & 0x8000 | (ushort)param_5 & 0x7fff;
  if (param_4 == 0) {
    param_4 = *(uint *)(param_1 + 8);
  }
  if (*(char *)(param_1 + 0x16b) == '\0') {
    uVar3 = param_4 >> 6 & 0xffff | param_5 << 0x10;
  }
  else {
    uVar3 = param_4 >> 6 & 0x7ff | param_5 << 0xb;
  }
  *(uint *)(*(uint *)(param_1 + 0x164) | param_3 << 3 | uVar4 << 2) =
       uVar3 | ((*(byte *)(param_2 + 0x16) & 0x3f) >> 1) << 0x1a | 0x80000000;
  bVar1 = *(byte *)(param_2 + 0x16);
  if ((int)((uint)bVar1 << 0x1c) < 0) {
    *(byte *)(param_2 + 0x16) = bVar1 & 0xc1 | (byte)(((bVar1 & 0x3f) >> 1 & 0x1b) << 1);
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    setBasePriority(uVar5);
  }
  InstructionSynchronizationBarrier(0xf);
  return 0;
}

/* ============================================================================
 * address:  0x0001b080
 * name:     adjust_endpoint_byte_count_from_descriptor_table
 * size:     90 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void adjust_endpoint_byte_count_from_descriptor_table(int param_1,int param_2,int param_3,int param_4)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = 0;
  if (param_4 != 0) {
    uVar2 = (*(byte *)(param_2 + 0x17) & 3) >> 1;
    *(ushort *)(param_2 + 0x16) =
         (ushort)((uVar2 ^ 1) << 9) | ((*(byte *)(param_2 + 0x16) >> 6) + 3 & 3) << 6 |
         *(ushort *)(param_2 + 0x16) & 0xfd3f;
  }
  uVar1 = *(uint *)(*(int *)(param_1 + 0x164) + (uVar2 + param_3 * 2) * 4);
  if (*(char *)(param_1 + 0x16b) == '\0') {
    uVar1 = (uVar1 & 0x3ffffff) >> 0x10;
  }
  else {
    uVar1 = (uVar1 & 0x3ffffff) >> 0xb;
  }
  *(uint *)(param_2 + 8) =
       *(int *)(param_2 + 8) + ((*(ushort *)(param_2 + (uVar2 + 0xc) * 2) & 0x7fff) - uVar1);
  return;
}

/* ============================================================================
 * address:  0x0001b0da
 * name:     USB_DeviceLpc3511IpSetDefaultState
 * size:     130 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* USB_DeviceLpc3511IpSetDefaultState: matches refs/mcux-usb
 * usb_device_lpcip3511.c field-for-field: zeroes epCommandStatusList[0..3]
 * then fills entries 4..23 (offsets 0x10..0x5c) with
 * USB_LPC3511IP_ENDPOINT_DISABLE_MASK (1<<30 = 0x40000000) exactly
 * matching the source's two for-loops. The `**(param_1+0x160)&=
 * 0xffffff80` statement is the compiler-inlined, constant-folded
 * USB_DeviceLpc3511IpControlPreSetDeviceAddress(lpc3511IpState,
 * &usbAddress=0) call (source: tmp32=DEVCMDSTAT;
 * tmp32&=~(W1C_MASK|DEV_ADDR_MASK); tmp32|=0; DEVCMDSTAT=tmp32 -- the
 * OR-with-0 term is eliminated by the compiler since usbAddress is a
 * local constant 0, collapsing the whole call to a single AND).
 * registerBase->EPLISTSTART/DATABUFSTART/EPINUSE/EPSKIP/EPBUFCFG
 * writes at param_1+0x160 offsets +8/+0xc/+0x18/+0x14 match in the
 * same order, and the INTSTAT/INTEN writes 0xffff/0x4000ffff/
 * 0x8000ffff match USB_LPC3511IP_MAX_PHY_ENDPOINT_MASK combined with
 * FRAME_INT_MASK/DEV_INT_MASK exactly. Single-arg (lpc3511IpState) ABI
 * confirmed by both callers (module_00010000_00011fff.c,
 * queue_scheduler.c). */
void USB_DeviceLpc3511IpSetDefaultState(int param_1)

{
  int iVar1;
  
  **(undefined4 **)(param_1 + 0x164) = 0;
  *(undefined4 *)(*(int *)(param_1 + 0x164) + 4) = 0;
  *(undefined4 *)(*(int *)(param_1 + 0x164) + 8) = 0;
  *(undefined4 *)(*(int *)(param_1 + 0x164) + 0xc) = 0;
  iVar1 = 0x10;
  do {
    *(undefined4 *)(*(int *)(param_1 + 0x164) + iVar1) = 0x40000000;
    iVar1 = iVar1 + 4;
  } while (iVar1 != 0x60);
  **(uint **)(param_1 + 0x160) = **(uint **)(param_1 + 0x160) & 0xffffff80;
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 8) = *(undefined4 *)(param_1 + 0x164);
  if (*(char *)(param_1 + 0x16b) == '\0') {
    *(undefined4 *)(*(int *)(param_1 + 0x160) + 0xc) = *(undefined4 *)(param_1 + 4);
  }
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 0x18) = 0;
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 0x14) = 0;
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 0x1c) = 0xffff;
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 0x20) = 0x4000ffff;
  *(undefined4 *)(*(int *)(param_1 + 0x160) + 0x24) = 0x8000ffff;
  *(undefined1 *)(param_1 + 0x169) = 0;
  return;
}

/* ============================================================================
 * address:  0x0001b15c
 * name:     USB_DeviceLpc3511IpGetActualBufferAndPrime
 * size:     228 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* USB_DeviceLpc3511IpGetActualBufferAndPrime: matches refs/mcux-usb
 * usb_device_lpcip3511.c field-for-field: actualBuffer=transferBuffer+
 * transferPrimedLength (param_2[0]+param_2[3]), length=min(
 * transferLength-transferPrimedLength, maxPacketSize) (maxPacketSize
 * read as the low-12-bit field of the stateUnion word at +0x14); the
 * 64-byte alignment test `(actualBuffer&0x3f)==0` and the
 * DATABUFSTART-4MB-range test `(DATABUFSTART^actualBuffer)<0x400000`
 * reproduce the source's copy-buffer decision exactly; destBuffer=
 * odd*ROUNDUP64(maxPacketSize)+epPacketBuffer matches byte-for-byte;
 * calls USB_DeviceLpc3511IpEndpointPrime exactly where the source
 * calls it. ABI (lpc3511IpState, epState, endpointIndex, isPrime)
 * confirmed by callers in USB_DeviceLpc3511IpTransaction. */
undefined4 USB_DeviceLpc3511IpGetActualBufferAndPrime(int param_1,int *param_2,uint param_3,int param_4)

{
  int iVar1;
  undefined4 uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  
  uVar5 = 0;
  if (param_4 != 0) {
    uVar5 = *(byte *)((int)param_2 + 0x17) & 1;
  }
  uVar8 = param_2[1] - param_2[3];
  uVar6 = *(ushort *)(param_2 + 5) & 0xfff;
  uVar7 = uVar6;
  if (uVar8 <= uVar6) {
    uVar7 = uVar8;
  }
  iVar1 = uVar5 + 0xc;
  uVar3 = *param_2 + param_2[3];
  *(byte *)((int)param_2 + iVar1 * 2 + 1) = *(byte *)((int)param_2 + iVar1 * 2 + 1) & 0x7f;
  uVar4 = uVar3;
  if (uVar7 == 0) goto LAB_0001b1f2;
  if (((uVar3 & 0x3f) == 0) && ((*(uint *)(*(int *)(param_1 + 0x160) + 0xc) ^ uVar3) < 0x400000)) {
    if (*(char *)(param_1 + 0x16b) == '\0') goto LAB_0001b1f2;
    if ((uVar3 & 0xefffffff) + 0xbff00000 < 0x4001) {
      if (((param_3 & 1) == 0) && (uVar8 < uVar6)) {
        *(byte *)((int)param_2 + iVar1 * 2 + 1) = *(byte *)((int)param_2 + iVar1 * 2 + 1) | 0x80;
        uVar4 = uVar5 * (uVar6 + 0x3f & 0xffffffc0) + param_2[4];
      }
      goto LAB_0001b1f2;
    }
  }
  *(byte *)((int)param_2 + iVar1 * 2 + 1) = *(byte *)((int)param_2 + iVar1 * 2 + 1) | 0x80;
  uVar4 = uVar5 * (uVar6 + 0x3f & 0xffffffc0) + param_2[4];
  if ((param_3 & 1) != 0) {
    uVar4 = copy_bytes(uVar4,uVar3,uVar7,uVar4,param_1,param_2,param_3);
  }
LAB_0001b1f2:
  if (*(char *)(param_1 + 0x169) == '\0') {
    uVar2 = USB_DeviceLpc3511IpEndpointPrime(param_1,param_2,param_3,uVar4,uVar7);
  }
  else {
    uVar2 = 1;
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0001b240
 * name:     USB_DeviceLpc3511IpTransaction
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* USB_DeviceLpc3511IpTransaction: matches refs/mcux-usb
 * usb_device_lpcip3511.c. stalled-bit check at bitfield byte+0x15
 * bit4 (bit12 overall = stalled); stallPrimed set via |0x10/|0x80
 * (bit12/bit15 of stateUnion) mirrors the stalled/stallPrimed guard;
 * entry condition `(transferPrimedLength<transferLength) ||
 * (transferLength==0)` matches param_2+0xc<param_2+4 || *4==0; control
 * endpoints (param_3>>1==0) call GetActualBufferAndPrime once,
 * non-control endpoints loop it while doubleBufferBusy (bits 6-7 of
 * byte+0x16) < 2 -- exact structural and bit match to the confirmed
 * USB_DeviceLpc3511IpGetActualBufferAndPrime. ABI (lpc3511IpState,
 * epState, endpointIndex) confirmed by caller in queue_scheduler.c. */
uint USB_DeviceLpc3511IpTransaction(undefined4 param_1,int param_2,uint param_3)

{
  byte bVar1;
  bool bVar2;
  uint uVar3;
  undefined4 uVar4;
  
  uVar4 = 0;
  bVar2 = (bool)isCurrentModePrivileged();
  if (bVar2) {
    uVar4 = getBasePriority();
  }
  bVar2 = (bool)isCurrentModePrivileged();
  if ((bVar2) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
    setBasePriority(0x20);
  }
  InstructionSynchronizationBarrier(0xf);
  bVar1 = *(byte *)(param_2 + 0x15);
  uVar3 = bVar1 & 0x10;
  if ((bVar1 & 0x10) == 0) {
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(uVar4);
    }
    InstructionSynchronizationBarrier(0xf);
    if ((*(uint *)(param_2 + 0xc) < *(uint *)(param_2 + 4)) || (*(uint *)(param_2 + 4) == 0)) {
      if (param_3 >> 1 == 0) {
        uVar3 = USB_DeviceLpc3511IpGetActualBufferAndPrime(param_1,param_2,param_3);
        return uVar3;
      }
      uVar4 = 0;
      bVar2 = (bool)isCurrentModePrivileged();
      if (bVar2) {
        uVar4 = getBasePriority();
      }
      bVar2 = (bool)isCurrentModePrivileged();
      if ((bVar2) && (uVar3 = getBasePriority(), uVar3 == 0 || 0x20 < uVar3)) {
        setBasePriority(0x20);
      }
      InstructionSynchronizationBarrier(0xf);
      if ((int)(param_3 << 0x1f) < 0) {
        do {
          uVar3 = USB_DeviceLpc3511IpGetActualBufferAndPrime(param_1,param_2,param_3,1);
          if ((uVar3 != 0) || (*(uint *)(param_2 + 4) <= *(uint *)(param_2 + 0xc))) break;
        } while (*(byte *)(param_2 + 0x16) < 0x80);
      }
      else {
        uVar3 = USB_DeviceLpc3511IpGetActualBufferAndPrime(param_1,param_2,param_3,1);
      }
      bVar2 = (bool)isCurrentModePrivileged();
      if (bVar2) {
        setBasePriority(uVar4);
      }
      InstructionSynchronizationBarrier(0xf);
    }
  }
  else {
    if (param_3 >> 1 != 0) {
      *(byte *)(param_2 + 0x15) = bVar1 | 0x80;
    }
    bVar2 = (bool)isCurrentModePrivileged();
    if (bVar2) {
      setBasePriority(uVar4);
    }
    InstructionSynchronizationBarrier(0xf);
    uVar3 = 1;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x0001b2ea
 * name:     copy_endpoint_buffer_if_active_and_nonzero_length
 * size:     76 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* This resembles USB_DeviceLpc3511IpDoPreviousTransactionMemcpy's
 * control-buffer copy branch, but the pinned source ABI is five args
 * (lpc3511IpState, epState, length, endpointIndex, odd), while this
 * firmware body consumes r0-r3 as (epState, length, endpointIndex, odd)
 * and has no matching hidden lpc3511IpState argument. With that ABI
 * mismatch, keep the firmware-local name unresolved. */
void copy_endpoint_buffer_if_active_and_nonzero_length(int *param_1,int param_2,int param_3,int param_4)

{
  if (param_3 == 0) {
    if ((*(char *)((int)param_1 + 0x19) < '\0') && (param_2 != 0)) {
      param_4 = 0;
LAB_0001b310:
      copy_bytes((param_1[2] - param_2) + *param_1,
                   param_4 * ((*(ushort *)(param_1 + 5) & 0xfff) + 0x3f & 0xffffffc0) + param_1[4],
                   param_2);
      return;
    }
  }
  else if (((*(char *)((int)param_1 + param_4 * 2 + 0x19) < '\0') && (param_2 != 0)) &&
          (-1 < param_3 << 0x1f)) goto LAB_0001b310;
  return;
}

/* ============================================================================
 * address:  0x0001b956
 * name:     USB_DeviceLpc3511IpIsrFunction
 * size:     922 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint USB_DeviceLpc3511IpIsrFunction(int param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  undefined1 uVar7;
  uint *puVar8;
  int iVar9;
  uint uVar10;
  int iVar11;
  uint uVar12;
  int iVar13;
  int iVar14;
  uint uVar15;
  short local_40;
  uint local_34;
  uint local_30;
  ushort local_2c;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar11 = *(int *)(param_1 + 8);
  uVar5 = *(uint *)(*(int *)(iVar11 + 0x160) + 0x20);
  *(uint *)(*(int *)(iVar11 + 0x160) + 0x20) = uVar5;
  puVar8 = *(uint **)(iVar11 + 0x160);
  uVar1 = puVar8[1];
  uVar5 = uVar5 & puVar8[9];
  if (-1 < (int)uVar5) goto LAB_0001b9ee;
  uVar12 = *puVar8;
  uVar1 = uVar12 << 5;
  *puVar8 = uVar12 & 0xfffffeff | 0xf000000;
  if ((int)uVar1 < 0) {
    *(undefined1 *)(iVar11 + 0x169) = 1;
    uVar7 = 0;
    if (*(char *)(iVar11 + 0x16b) == '\0') {
LAB_0001b9a6:
      *(undefined1 *)(iVar11 + 0x16a) = uVar7;
    }
    else {
      uVar1 = (**(uint **)(iVar11 + 0x160) & 0xffffff) >> 0x16;
      uVar7 = (undefined1)uVar1;
      if (uVar1 == 2) goto LAB_0001b9a6;
      if ((**(uint **)(iVar11 + 0x160) & 0xffffff) >> 0x16 == 1) {
        uVar7 = 0;
        goto LAB_0001b9a6;
      }
    }
    local_34 = 0;
    local_30 = 0;
    local_2c = 0x10;
    uVar1 = USB_DeviceNotificationTrigger(*(undefined4 *)(iVar11 + 0x15c),&local_34);
  }
  if ((int)(uVar12 << 6) < 0) {
    if ((**(uint **)(iVar11 + 0x160) & 0x20000) == 0) {
      local_2c = 0x12;
    }
    else {
      local_2c = 0x11;
    }
    local_30 = 0;
    local_34 = local_30;
    uVar1 = USB_DeviceNotificationTrigger(*(undefined4 *)(iVar11 + 0x15c),&local_34);
  }
LAB_0001b9ee:
  local_40 = (short)uVar5;
  if (local_40 != 0) {
    uVar12 = 0;
    if (((uVar5 & 1) != 0) && (uVar12 = 0, (**(uint **)(iVar11 + 0x160) & 0x100) != 0)) {
      if (((int)((uint)*(byte *)(iVar11 + 0x21) << 0x1b) < 0) ||
         ((int)((uint)*(byte *)(iVar11 + 0x3d) << 0x1b) < 0)) {
        **(uint **)(iVar11 + 0x164) = **(uint **)(iVar11 + 0x164) & 0x5fffffff;
        puVar8 = (uint *)(*(uint *)(iVar11 + 0x164) | 8);
        *puVar8 = *puVar8 & 0x5fffffff;
        *(byte *)(iVar11 + 0x21) = *(byte *)(iVar11 + 0x21) & 0xef;
        *(byte *)(iVar11 + 0x3d) = *(byte *)(iVar11 + 0x3d) & 0xef;
      }
      local_30 = 8;
      local_34 = *(uint *)(iVar11 + 4);
      if (((int)((uint)*(byte *)(iVar11 + 0x21) << 0x1a) < 0) &&
         (*(byte *)(iVar11 + 0x21) = *(byte *)(iVar11 + 0x21) & 0xdf, **(int **)(iVar11 + 0x164) < 0
         )) {
        complete_usb_endpoint_transfer_and_notify(iVar11,0);
      }
      if (((int)((uint)*(byte *)(iVar11 + 0x3d) << 0x1a) < 0) &&
         (*(byte *)(iVar11 + 0x3d) = *(byte *)(iVar11 + 0x3d) & 0xdf,
         *(int *)(*(int *)(iVar11 + 0x164) + 8) < 0)) {
        complete_usb_endpoint_transfer_and_notify(iVar11,0x80);
      }
      uVar12 = 2;
      **(uint **)(iVar11 + 0x164) = **(uint **)(iVar11 + 0x164) & 0x5fffffff;
      puVar8 = (uint *)(*(uint *)(iVar11 + 0x164) | 8);
      *puVar8 = *puVar8 & 0x5fffffff;
      *(undefined4 *)(*(int *)(iVar11 + 0x160) + 0x20) = 3;
      **(uint **)(iVar11 + 0x160) = **(uint **)(iVar11 + 0x160) | 0x100;
      local_2c = 0x100;
      copy_endpoint_buffer_if_active_and_nonzero_length(iVar11 + 0xc,0,0,(*(byte *)(iVar11 + 0x23) & 3) >> 1 ^ 1);
      USB_DeviceNotificationTrigger(*(undefined4 *)(iVar11 + 0x15c),&local_34);
    }
    iVar13 = uVar12 * 0x1c + iVar11;
LAB_0001bb04:
    do {
      uVar1 = (uVar5 >> (uVar12 & 0xff)) << 0x1f;
      if ((((int)uVar1 < 0) &&
          (iVar9 = uVar12 * 0x1c + iVar11, (int)((uint)*(byte *)(iVar9 + 0x21) << 0x1a) < 0)) &&
         (-1 < *(int *)(*(int *)(iVar11 + 0x164) +
                       (uVar12 * 2 - ((int)((uint)*(byte *)(iVar9 + 0x23) << 0x1e) >> 0x1f)) * 4)))
      {
        uVar1 = (uVar12 & 0xff) >> 1;
        uVar15 = uVar12 & 0xff;
        iVar14 = iVar13 + 0xc;
        if ((uVar12 & 0xfe) == 0) {
          uVar2 = adjust_endpoint_byte_count_from_descriptor_table(iVar11,iVar14,uVar15,uVar1);
          uVar3 = uVar2;
        }
        else {
          uVar2 = adjust_endpoint_byte_count_from_descriptor_table(iVar11,iVar14,uVar15,1);
          uVar3 = uVar2;
          if ((0x3f < *(byte *)(iVar9 + 0x22)) &&
             (uVar10 = -((int)((uint)*(byte *)(iVar9 + 0x23) << 0x1e) >> 0x1f),
             -1 < *(int *)(*(int *)(iVar11 + 0x164) + (uVar12 * 2 + uVar10) * 4))) {
            copy_endpoint_buffer_if_active_and_nonzero_length(iVar14,uVar2,uVar15,uVar10 ^ 1);
            uVar3 = adjust_endpoint_byte_count_from_descriptor_table(iVar11,iVar14,uVar15,1);
            uVar2 = uVar2 + uVar3;
          }
        }
        uVar10 = *(uint *)(iVar13 + 0x10);
        uVar6 = *(uint *)(iVar13 + 0x14);
        if (uVar2 == 0) {
          iVar9 = uVar12 * 0x1c + iVar11;
          *(byte *)(iVar9 + 0x21) = *(byte *)(iVar9 + 0x21) & 0xdf;
LAB_0001bca4:
          local_34 = *(uint *)(iVar13 + 0xc);
          local_30 = uVar6;
        }
        else {
          iVar9 = uVar12 * 0x1c + iVar11;
          uVar4 = *(ushort *)(iVar9 + 0x20) & 0xfff;
          if (uVar2 != uVar4 * (uVar2 / uVar4)) {
            *(byte *)(iVar9 + 0x21) = *(byte *)(iVar9 + 0x21) & 0xdf;
            goto LAB_0001bca4;
          }
          if (uVar10 != uVar6) {
            if (uVar1 != 0) {
              USB_DeviceLpc3511IpTransaction(iVar11,iVar14,uVar15);
              uVar1 = copy_endpoint_buffer_if_active_and_nonzero_length(iVar14,uVar3,uVar15,(*(byte *)(iVar9 + 0x23) & 3) >> 1 ^ 1);
              goto LAB_0001bc30;
            }
            copy_endpoint_buffer_if_active_and_nonzero_length(iVar14,uVar3);
            USB_DeviceLpc3511IpTransaction(iVar11,iVar14,uVar15);
LAB_0001bbe6:
            iVar13 = iVar13 + 0x1c;
            uVar12 = uVar12 + 1;
            goto LAB_0001bb04;
          }
          *(byte *)(iVar9 + 0x21) = *(byte *)(iVar9 + 0x21) & 0xdf;
          local_34 = *(uint *)(iVar13 + 0xc);
          local_30 = uVar10;
          if ((uVar12 & 1) != 0) {
            if (uVar1 == 0) {
              if (uVar10 < *(ushort *)(*(int *)(iVar11 + 4) + 6)) {
                USB_DeviceLpc3511IpEndpointPrime(iVar11,iVar14,1,0,0);
                goto LAB_0001bbe6;
              }
            }
            else if ((int)((uint)*(byte *)(iVar9 + 0x21) << 0x19) < 0) {
              uVar1 = USB_DeviceLpc3511IpEndpointPrime(iVar11,iVar14,uVar15,0,0);
              goto LAB_0001bc30;
            }
          }
        }
        local_2c = (ushort)(byte)((byte)uVar1 | (byte)(uVar15 << 7));
        copy_endpoint_buffer_if_active_and_nonzero_length(iVar14,uVar3,uVar15,(*(byte *)(uVar12 * 0x1c + iVar11 + 0x23) & 3) >> 1 ^ 1);
        uVar1 = USB_DeviceNotificationTrigger(*(undefined4 *)(iVar11 + 0x15c),&local_34);
      }
LAB_0001bc30:
      uVar12 = uVar12 + 1;
      iVar13 = iVar13 + 0x1c;
    } while (uVar12 != 0xc);
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x0001bcf0
 * name:     lfs_pair_isnull
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool lfs_pair_isnull(int *param_1)

{
  if (*param_1 != -1) {
    return param_1[1] == -1;
  }
  return true;
}

/* ============================================================================
 * address:  0x0001bd04
 * name:     lfs_pair_cmp
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_pair_cmp(int *param_1,int *param_2)

{
  if (*param_1 != *param_2) {
    if ((param_1[1] != param_2[1]) && (*param_1 != param_2[1])) {
      if (*param_2 == param_1[1]) {
        return 0;
      }
      return 1;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001bd26
 * name:     lfs_tag_dsize
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_tag_dsize(uint param_1)

{
  if ((int)(param_1 << 0x16) >> 0x16 == -1) {
    param_1 = param_1 + 1;
  }
  return (param_1 & 0x3ff) + 4;
}

/* ============================================================================
 * address:  0x0001bd3a
 * name:     lfs_gstate_xor
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_gstate_xor(int param_1,int param_2)

{
  uint *puVar1;
  uint *puVar2;
  
  puVar2 = (uint *)(param_1 + -4);
  puVar1 = (uint *)(param_2 + -4);
  do {
    puVar2 = puVar2 + 1;
    puVar1 = puVar1 + 1;
    *puVar2 = *puVar2 ^ *puVar1;
  } while (puVar2 != (uint *)(param_1 + 8));
  return;
}

/* ============================================================================
 * address:  0x0001bd56
 * name:     lfs_gstate_hasmovehere
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool lfs_gstate_hasmovehere(uint *param_1)

{
  bool bVar1;
  int iVar2;
  
  bVar1 = false;
  if ((*param_1 >> 0x14 & 0x700) != 0) {
    iVar2 = lfs_pair_cmp(param_1 + 1);
    bVar1 = iVar2 == 0;
  }
  return bVar1;
}

/* ============================================================================
 * address:  0x0001bd72
 * name:     lfs_alloc_lookahead
 * size:     52 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_alloc_lookahead(int param_1,int param_2)

{
  uint uVar1;
  uint uVar2;
  
  uVar2 = *(uint *)(*(int *)(param_1 + 0x68) + 0x20);
  uVar1 = param_2 + (uVar2 - *(int *)(param_1 + 0x54));
  uVar1 = uVar1 - uVar2 * (uVar1 / uVar2);
  if (uVar1 < *(uint *)(param_1 + 0x58)) {
    *(uint *)(*(int *)(param_1 + 100) + (uVar1 >> 5) * 4) =
         *(uint *)(*(int *)(param_1 + 100) + (uVar1 >> 5) * 4) | 1 << (uVar1 & 0x1f);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0001bdba
 * name:     lfs_fs_preporphans
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_fs_preporphans(int param_1,int param_2)

{
  uint uVar1;
  
  uVar1 = param_2 + *(int *)(param_1 + 0x30);
  *(uint *)(param_1 + 0x30) = uVar1 & 0x7fffffff | (uint)((uVar1 & 0x3ff) != 0) << 0x1f;
  return 0;
}

/* ============================================================================
 * address:  0x0001bdd6
 * name:     increment_u32_at_pointer_return_zero
 * size:     10 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

undefined4 increment_u32_at_pointer_return_zero(uint *param_1)

{
  *param_1 = *param_1 + 1;
  return 0;
}

/* ============================================================================
 * address:  0x0001bde0
 * name:     lfs_deinit
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 lfs_deinit(int param_1)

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
 * address:  0x0001be0c
 * name:     lfs_bd_read
 * size:     380 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_bd_read(int param_1,uint *param_2,uint *param_3,uint param_4,uint param_5,uint param_6,
                int param_7,uint param_8)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  
  if ((*(uint *)(*(int *)(param_1 + 0x68) + 0x20) <= param_5) ||
     (*(uint *)(*(int *)(param_1 + 0x68) + 0x1c) < param_6 + param_8)) {
    return -0x54;
  }
LAB_0001be3c:
  if (param_8 == 0) {
    return 0;
  }
  do {
    uVar5 = param_8;
    if (param_2 != (uint *)0x0) {
      while (uVar5 = param_8, param_5 == *param_2) {
        uVar4 = param_2[1];
        if (uVar4 + param_2[2] <= param_6) break;
        if (param_6 < uVar4) {
          uVar5 = uVar4 - param_6;
          if (param_8 <= uVar4 - param_6) {
            uVar5 = param_8;
          }
          break;
        }
        uVar5 = (uVar4 + param_2[2]) - param_6;
        if (param_8 <= uVar5) {
          uVar5 = param_8;
        }
        copy_bytes(param_7,param_2[3] + (param_6 - uVar4),uVar5);
        param_8 = param_8 - uVar5;
        param_7 = param_7 + uVar5;
        param_6 = param_6 + uVar5;
        if (param_8 == 0) {
          return 0;
        }
      }
    }
    if (param_5 == *param_3) {
      uVar4 = param_3[1];
      if (param_6 < param_3[2] + uVar4) {
        if (uVar4 <= param_6) {
          uVar2 = (param_3[2] + uVar4) - param_6;
          if (uVar2 <= uVar5) {
            uVar5 = uVar2;
          }
          copy_bytes(param_7,(param_6 - uVar4) + param_3[3],uVar5);
          param_7 = param_7 + uVar5;
          param_6 = param_6 + uVar5;
          param_8 = param_8 - uVar5;
          goto LAB_0001be3c;
        }
        if (uVar4 - param_6 <= uVar5) {
          uVar5 = uVar4 - param_6;
        }
      }
    }
    if (param_4 <= param_8) {
      iVar1 = *(int *)(param_1 + 0x68);
      uVar4 = *(uint *)(iVar1 + 0x14);
      if ((param_6 == uVar4 * (param_6 / uVar4)) && (uVar4 <= param_8)) break;
    }
    *param_3 = param_5;
    uVar5 = *(uint *)(*(int *)(param_1 + 0x68) + 0x14);
    iVar1 = param_6 - uVar5 * (param_6 / uVar5);
    uVar4 = param_6 - iVar1;
    param_3[1] = uVar4;
    iVar3 = *(int *)(param_1 + 0x68);
    uVar5 = *(uint *)(iVar3 + 0x14);
    uVar5 = uVar5 * (((param_4 - 1) + uVar5 + param_6) / uVar5);
    if (*(uint *)(iVar3 + 0x1c) < uVar5) {
      uVar5 = *(uint *)(iVar3 + 0x1c);
    }
    uVar5 = (iVar1 - param_6) + uVar5;
    if (*(uint *)(iVar3 + 0x28) <= uVar5) {
      uVar5 = *(uint *)(iVar3 + 0x28);
    }
    param_3[2] = uVar5;
    iVar1 = (**(code **)(*(int *)(param_1 + 0x68) + 4))
                      (*(int *)(param_1 + 0x68),param_5,uVar4,param_3[3],uVar5);
    if (iVar1 != 0) {
      return iVar1;
    }
  } while( true );
  iVar3 = uVar5 - uVar4 * (uVar5 / uVar4);
  iVar6 = uVar5 - iVar3;
  iVar1 = (**(code **)(iVar1 + 4))(iVar1,param_5,param_6,param_7,iVar6);
  if (iVar1 != 0) {
    return iVar1;
  }
  param_7 = param_7 + iVar6;
  param_6 = param_6 + iVar6;
  param_8 = param_8 + (iVar3 - uVar5);
  goto LAB_0001be3c;
}

/* ============================================================================
 * address:  0x0001bf88
 * name:     lfs_dir_get
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_dir_get(void)

{
  lfs_dir_getslice();
  return;
}

/* ============================================================================
 * address:  0x0001bfa0
 * name:     lfs_fs_parent_match
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_fs_parent_match(int *param_1,undefined4 param_2,undefined4 *param_3)

{
  int iVar1;
  int iVar2;
  undefined1 auStack_18 [12];
  
  iVar2 = *param_1;
  iVar2 = lfs_bd_read(iVar2,iVar2 + 0x10,iVar2,*(undefined4 *)(*(int *)(iVar2 + 0x68) + 0x1c),
                       *param_3,param_3[1],auStack_18,8);
  if ((iVar2 == 0) && (iVar1 = lfs_pair_cmp(auStack_18,param_1 + 1), iVar2 = 0, iVar1 != 0)) {
    iVar2 = 1;
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x0001bfdc
 * name:     lfs_dir_fetch
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void lfs_dir_fetch(void)

{
  lfs_dir_fetchmatch();
  return;
}

/* ============================================================================
 * address:  0x0001bff6
 * name:     lfs_fs_pred
 * size:     82 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int lfs_fs_pred(int param_1,undefined4 param_2,int param_3)

{
  int iVar1;
  uint uVar2;
  int iVar3;
  
  uVar2 = 0;
  *(undefined4 *)(param_3 + 0x18) = 0;
  *(undefined4 *)(param_3 + 0x1c) = 1;
  iVar3 = param_3 + 0x18;
  do {
    iVar1 = lfs_pair_isnull(iVar3);
    if (iVar1 != 0) {
      return -2;
    }
    if (*(uint *)(*(int *)(param_1 + 0x68) + 0x20) >> 1 <= uVar2) {
      return -0x54;
    }
    uVar2 = uVar2 + 1;
    iVar1 = lfs_pair_cmp(iVar3,param_2);
    if (iVar1 == 0) {
      return 0;
    }
    iVar1 = lfs_dir_fetch(param_1,param_3,iVar3);
  } while (iVar1 == 0);
  return iVar1;
}

