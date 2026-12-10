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
 * (bucket 0x00002000-0x00003fff). */

/* ============================================================================
 * address:  0x00002368
 * name:     initialize_lpadc_with_dma_and_scale_samples
 * size:     216 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_lpadc_with_dma_and_scale_samples(int param_1,int param_2,int param_3)

{
  int *piVar1;
  undefined4 uVar2;
  undefined4 extraout_r1;
  undefined4 extraout_r1_00;
  undefined4 uVar3;
  int *piVar4;
  uint *puVar5;
  uint uVar6;
  int iVar7;
  
  uVar6 = *(uint *)(DAT_00002440 + 0xe0);
  while ((uVar6 & 0x1f) != 0) {
    uVar6 = *(uint *)(DAT_00002440 + 0xe0);
  }
  uVar2 = 1;
  uVar3 = DAT_00002444;
  if (param_2 == 9) {
    LPADC_SetConvCommandConfig(DAT_00002440,1,DAT_00002450);
    LPADC_SetConvCommandConfig(DAT_00002440,2,DAT_00002454);
    uVar2 = 3;
    uVar3 = DAT_00002458;
  }
  iVar7 = DAT_00002440;
  LPADC_SetConvCommandConfig(DAT_00002440,uVar2,uVar3);
  *(uint *)(iVar7 + 0x18) = *(uint *)(iVar7 + 0x18) & 0xfffffffe;
  *(undefined4 *)(iVar7 + 0xe0) = 0x20000;
  puVar5 = DAT_00002448;
  param_2 = param_3 * param_2;
  *(uint *)(iVar7 + 0x1c) = *(uint *)(iVar7 + 0x1c) | 1;
  configure_dma_ping_pong_transfer_with_callback(param_2,puVar5,0);
  configure_indexed_trigger_from_mask(iVar7,1,0);
  uVar3 = extraout_r1;
  if (param_3 != 0) {
    iVar7 = 0;
    do {
      shift_out_configuration_bit_via_gpio_toggle(iVar7);
      iVar7 = iVar7 + 1;
      attach_clock_then_configure_peripheral_descriptor(1);
      set_then_clear_bit1_and_set_bit0_at_offset4();
      uVar3 = extraout_r1_00;
    } while (param_3 != iVar7);
  }
  z_impl_k_sem_take(DAT_0000244c,uVar3,0xffffffff,0xffffffff);
  clear_bit0_in_u32_at_0x40009004();
  if (param_2 != 0) {
    piVar1 = (int *)(param_1 + -4);
    piVar4 = piVar1 + param_2;
    puVar5 = DAT_00002448;
    do {
      piVar1 = piVar1 + 1;
      *piVar1 = (int)((*puVar5 & 0xffff) * 0xce4) >> 0xf;
      puVar5 = puVar5 + 1;
    } while (piVar4 != piVar1);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000245c
 * name:     initialize_lpadc_with_dma_and_wait_ready
 * size:     148 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_lpadc_with_dma_and_wait_ready(undefined4 param_1)

{
  int iVar1;
  undefined4 extraout_r1;
  uint uVar2;
  int iVar3;
  
  iVar1 = DAT_000024f0;
  uVar2 = *(uint *)(DAT_000024f0 + 0xe0);
  while ((uVar2 & 0x1f) != 0) {
    uVar2 = *(uint *)(DAT_000024f0 + 0xe0);
  }
  LPADC_SetConvCommandConfig(DAT_000024f0,1,DAT_000024f4);
  LPADC_SetConvCommandConfig(iVar1,2,DAT_000024f8);
  LPADC_SetConvCommandConfig(iVar1,3,DAT_000024fc);
  iVar3 = 0;
  *(undefined4 *)(iVar1 + 0xe0) = 0x20000;
  *(uint *)(iVar1 + 0x1c) = *(uint *)(iVar1 + 0x1c) | 1;
  configure_dma_ping_pong_transfer_with_callback(0x48,param_1);
  configure_indexed_trigger_from_mask(iVar1,1,0,0);
  do {
    shift_out_configuration_bit_via_gpio_toggle(iVar3);
    iVar3 = iVar3 + 1;
    attach_clock_then_configure_peripheral_descriptor(1);
    set_then_clear_bit1_and_set_bit0_at_offset4();
  } while (iVar3 != 8);
  z_impl_k_sem_take(DAT_00002500,extraout_r1,0xffffffff,0xffffffff);
  clear_bit0_in_u32_at_0x40009004();
  return;
}

/* ============================================================================
 * address:  0x00002504
 * name:     interpolate_and_distribute_calibration_sample_correction
 * size:     1472 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void interpolate_and_distribute_calibration_sample_correction(int param_1)

{
  short sVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined *puVar5;
  undefined4 uVar6;
  int iVar7;
  ushort *puVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  uint uVar12;
  uint uVar13;
  int iVar14;
  int iVar15;
  uint uVar16;
  uint uVar17;
  uint uVar18;
  uint *puVar19;
  int iVar20;
  uint uVar21;
  int iVar22;
  ushort *puVar23;
  byte *pbVar24;
  uint uVar25;
  uint uVar26;
  int *local_164;
  int local_14c;
  short local_148 [142];
  int aiStack_2c [2];
  
  uVar21 = (uint)*(byte *)(DAT_000027d0 + param_1);
  local_14c = param_1;
  iVar2 = is_pending_slot_transition_armed();
  uVar6 = DAT_00002b1c;
  if ((iVar2 != 0) ||
     (iVar3 = is_global_state_byte_nonzero(), iVar2 = DAT_000027d4, uVar6 = DAT_00002b18, iVar3 != 0)) {
    write_c_string_and_lf_via_callback(uVar6);
    return;
  }
  initialize_lpadc_with_dma_and_wait_ready(local_148);
  fill_bytes_with_value(DAT_000027d8,0,0x120);
  iVar3 = iVar2;
  do {
    *(undefined4 *)(iVar3 + 4) = 0;
    iVar22 = DAT_00002804;
    iVar3 = iVar3 + 0x10;
  } while (iVar2 + 0x480 != iVar3);
  sVar1 = *(short *)PTR_DAT_000027dc;
  iVar3 = local_14c + 1;
  local_164 = &local_14c;
  iVar14 = uVar21 * 0x10;
  puVar19 = (uint *)PTR_DAT_000027e0;
  pbVar24 = DAT_00002800;
  do {
    local_164 = local_164 + 1;
    iVar15 = (int)(short)*local_164;
    iVar9 = (short)*local_164 * 0xce4 >> 0xf;
    if (sVar1 < iVar15) {
      if (iVar15 < *(short *)(PTR_DAT_000027dc + 0x10)) {
        iVar4 = (int)*(short *)(PTR_DAT_000027dc + 8);
        if (iVar4 < iVar15) {
          iVar10 = (int)*(short *)(PTR_DAT_00002b0c + 0xc);
          if (iVar10 < iVar15) {
            iVar4 = (int)*(short *)(PTR_DAT_00002b0c + 0xe);
            if (iVar4 < iVar15) {
              iVar7 = 7;
              iVar11 = iVar4;
              iVar10 = (int)*(short *)(PTR_DAT_000027dc + 0x10);
            }
            else {
              iVar7 = 6;
              iVar11 = iVar10;
              iVar10 = iVar4;
            }
          }
          else {
            iVar20 = (int)*(short *)(PTR_DAT_00002b0c + 10);
            if (iVar20 < iVar15) {
              iVar7 = 5;
              iVar11 = iVar20;
            }
            else {
              iVar7 = 4;
              iVar11 = iVar4;
              iVar10 = iVar20;
            }
          }
        }
        else {
          iVar10 = (int)*(short *)(PTR_DAT_000027dc + 4);
          if (iVar10 < iVar15) {
            iVar20 = (int)*(short *)(PTR_DAT_00002b0c + 6);
            if (iVar20 < iVar15) {
              iVar7 = 3;
              iVar11 = iVar20;
              iVar10 = iVar4;
            }
            else {
              iVar7 = 2;
              iVar11 = iVar10;
              iVar10 = iVar20;
            }
          }
          else {
            iVar4 = (int)*(short *)(PTR_DAT_000027dc + 2);
            if (iVar4 < iVar15) {
              iVar7 = 1;
              iVar11 = iVar4;
            }
            else {
              iVar7 = 0;
              iVar11 = (int)sVar1;
              iVar10 = iVar4;
            }
          }
        }
        iVar10 = iVar10 - iVar11;
        if (iVar10 == 0) {
          uVar25 = 0;
          uVar13 = 0;
        }
        else {
          uVar13 = (uint)(byte)PTR_DAT_00002b08[iVar7] +
                   ((iVar15 - iVar11) + (iVar10 >> 1)) / iVar10;
          uVar25 = (uint)(short)uVar13;
          uVar13 = uVar13 & 0xff;
        }
      }
      else {
        uVar25 = (uint)(byte)PTR_DAT_00002b08[8];
        uVar13 = uVar25;
      }
    }
    else {
      uVar25 = (uint)(byte)*PTR_DAT_00002b08;
      uVar13 = uVar25;
    }
    uVar16 = puVar19[2];
    uVar26 = *puVar19;
    uVar17 = (int)uVar16 / 2 - 9;
    if (uVar17 < 3) {
      iVar15 = iVar2 + uVar26 * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar17 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    uVar12 = (int)puVar19[5] / 2 - 9;
    if (uVar12 < 3) {
      iVar15 = iVar2 + puVar19[3] * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar12 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    uVar12 = (int)puVar19[8] / 2 - 9;
    if (uVar12 < 3) {
      iVar15 = iVar2 + puVar19[6] * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar12 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    uVar12 = (int)puVar19[0xb] / 2 - 9;
    if (uVar12 < 3) {
      iVar15 = iVar2 + puVar19[9] * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar12 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    uVar12 = (int)puVar19[0xe] / 2 - 9;
    if (uVar12 < 3) {
      iVar15 = iVar2 + puVar19[0xc] * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar12 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    uVar12 = (int)puVar19[0x11] / 2 - 9;
    if (uVar12 < 3) {
      iVar15 = iVar2 + puVar19[0xf] * 0x10;
      *(uint *)(iVar15 + 4) = *(int *)(iVar22 + uVar12 * 4) * (uVar25 & 0xff) + *(int *)(iVar15 + 4)
      ;
    }
    if ((uVar26 == uVar21) && (uVar17 < 3)) {
      uVar26 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
      format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                   uVar26,uVar26 * -10 + (uVar25 & 0xff),iVar9,uVar16,
                   *(undefined4 *)(iVar22 + uVar17 * 4));
      call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
    }
    if (puVar19[3] == uVar21) {
      uVar16 = (int)puVar19[5] / 2 - 9;
      if (uVar16 < 3) {
        uVar17 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
        format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                     uVar17,uVar17 * -10 + (uVar25 & 0xff),iVar9,puVar19[5],
                     *(undefined4 *)(iVar22 + uVar16 * 4));
        call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
      }
    }
    if (puVar19[6] == uVar21) {
      uVar16 = (int)puVar19[8] / 2 - 9;
      if (uVar16 < 3) {
        uVar17 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
        format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                     uVar17,uVar17 * -10 + (uVar25 & 0xff),iVar9,puVar19[8],
                     *(undefined4 *)(iVar22 + uVar16 * 4));
        call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
      }
    }
    if (puVar19[9] == uVar21) {
      uVar16 = (int)puVar19[0xb] / 2 - 9;
      if (uVar16 < 3) {
        uVar17 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
        format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                     uVar17,uVar17 * -10 + (uVar25 & 0xff),iVar9,puVar19[0xb],
                     *(undefined4 *)(iVar22 + uVar16 * 4));
        call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
      }
    }
    if (puVar19[0xc] == uVar21) {
      uVar16 = (int)puVar19[0xe] / 2 - 9;
      if (uVar16 < 3) {
        uVar17 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
        format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                     uVar17,uVar17 * -10 + (uVar25 & 0xff),iVar9,puVar19[0xe],
                     *(undefined4 *)(iVar22 + uVar16 * 4));
        call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
      }
    }
    if (puVar19[0xf] == uVar21) {
      uVar16 = (int)puVar19[0x11] / 2 - 9;
      if (uVar16 < 3) {
        uVar13 = (uint)((ulonglong)DAT_00002afc * (ulonglong)uVar13 >> 0x23);
        format_variadic_args_via_format_string(DAT_00002b00,iVar3,*(int *)(iVar2 + iVar14 + 4) * 0xce4 >> 0xf,*pbVar24 + 1,
                     uVar13,uVar13 * -10 + (uVar25 & 0xff),iVar9,puVar19[0x11],
                     *(undefined4 *)(iVar22 + uVar16 * 4));
        call_optional_callback_at_offset0c(*(undefined4 *)PTR_DAT_00002b04);
      }
    }
    puVar19 = puVar19 + 0x12;
    pbVar24 = pbVar24 + 1;
  } while (aiStack_2c != local_164);
  sVar1 = local_148[(*(int *)(PTR_DAT_000027e4 + local_14c * 4) * 9 +
                    *(int *)(PTR_DAT_000027e8 + local_14c * 4)) * 2];
  puVar23 = (ushort *)(uVar21 * 0x52 + DAT_000027ec);
  uVar21 = 0x29;
  uVar13 = 0;
  uVar16 = sVar1 * 0xce4 >> 0xf;
  uVar25 = 0xffffffff;
  puVar8 = puVar23;
  do {
    puVar8 = puVar8 + 1;
    uVar17 = (uint)*puVar8;
    if (uVar16 < uVar17) {
      uVar17 = uVar17 - uVar16;
    }
    else {
      uVar17 = uVar16 - uVar17;
    }
    if (uVar25 <= uVar17) goto LAB_0000273a;
    uVar21 = uVar13 & 0xff;
    uVar13 = uVar13 + 1;
    uVar25 = uVar17;
  } while (uVar13 != 0x29);
  uVar21 = 0x28;
LAB_0000273a:
  iVar2 = *(int *)(iVar2 + iVar14 + 4);
  if (uVar21 < 0x1f) {
    if (uVar21 < 0x15) {
      iVar22 = iVar2 * 0xce4 >> 0xf;
      goto LAB_0000275e;
    }
    iVar22 = iVar2;
    if (iVar2 < 0) {
      iVar22 = iVar2 + 3;
    }
    iVar22 = iVar22 >> 2;
    puVar5 = PTR_s_NEIGHBORING_OFFSET_25___boost__d_00002b10;
  }
  else {
    iVar22 = iVar2 / 2;
    puVar5 = DAT_00002b14;
  }
  iVar2 = iVar2 + iVar22;
  iVar22 = iVar2 * 0xce4 >> 0xf;
  format_variadic_args_via_format_string(puVar5,iVar22);
LAB_0000275e:
  uVar13 = DAT_000027f0;
  uVar25 = 0x29;
  uVar26 = 0;
  uVar12 = (sVar1 + iVar2) * 0xce4 >> 0xf;
  uVar17 = 0xffffffff;
  do {
    puVar23 = puVar23 + 1;
    uVar18 = (uint)*puVar23;
    if (uVar12 < uVar18) {
      uVar18 = uVar18 - uVar12;
    }
    else {
      uVar18 = uVar12 - uVar18;
    }
    if (uVar17 <= uVar18) goto LAB_00002794;
    uVar25 = uVar26 & 0xff;
    uVar26 = uVar26 + 1;
    uVar17 = uVar18;
  } while (uVar26 != 0x29);
  uVar25 = 0x28;
LAB_00002794:
  uVar17 = (uint)((ulonglong)DAT_000027f0 * (ulonglong)uVar21 >> 0x23);
  format_variadic_args_via_format_string(PTR_s_H_2d_pre_comp___4d_mV__>__d__d_m_000027f4,iVar3,uVar16,uVar17,
               uVar17 * -10 + uVar21);
  format_variadic_args_via_format_string(PTR_s___nbkey_offset___4d_mV_000027f8,iVar22);
  uVar21 = (uint)((ulonglong)uVar13 * (ulonglong)uVar25 >> 0x23);
  format_variadic_args_via_format_string(PTR_s___compensated___4d_mV__>__d__d_m_000027fc,uVar12,uVar21,uVar21 * -10 + uVar25);
  return;
}

/* ============================================================================
 * address:  0x00002ee4
 * name:     read_nine_scaled_lpadc_samples
 * size:     232 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_nine_scaled_lpadc_samples(undefined4 param_1,int *param_2)

{
  int iVar1;
  ushort *puVar2;
  undefined4 extraout_r1;
  uint uVar3;
  
  iVar1 = DAT_00002fcc;
  uVar3 = *(uint *)(DAT_00002fcc + 0xe0);
  while ((uVar3 & 0x1f) != 0) {
    uVar3 = *(uint *)(DAT_00002fcc + 0xe0);
  }
  LPADC_SetConvCommandConfig(DAT_00002fcc,1,DAT_00002fd0);
  *(uint *)(iVar1 + 0x18) = *(uint *)(iVar1 + 0x18) & 0xfffffffe;
  *(undefined4 *)(iVar1 + 0xe0) = 0x20000;
  puVar2 = DAT_00002fd4;
  *(uint *)(iVar1 + 0x1c) = *(uint *)(iVar1 + 0x1c) | 1;
  configure_dma_ping_pong_transfer_with_callback(10,puVar2,0);
  configure_indexed_trigger_from_mask(iVar1,1,0);
  shift_out_configuration_bit_via_gpio_toggle(param_1);
  attach_clock_then_configure_peripheral_descriptor(1);
  set_then_clear_bit1_and_set_bit0_at_offset4();
  z_impl_k_sem_take(DAT_00002fd8,extraout_r1,0xffffffff,0xffffffff);
  clear_bit0_in_u32_at_0x40009004();
  *param_2 = (int)((uint)*puVar2 * 0xce4) >> 0xf;
  param_2[1] = (int)((uint)puVar2[2] * 0xce4) >> 0xf;
  param_2[2] = (int)((uint)puVar2[4] * 0xce4) >> 0xf;
  param_2[3] = (int)((uint)puVar2[6] * 0xce4) >> 0xf;
  param_2[4] = (int)((uint)puVar2[8] * 0xce4) >> 0xf;
  param_2[5] = (int)((uint)puVar2[0xc] * 0xce4) >> 0xf;
  param_2[6] = (int)((uint)puVar2[0xe] * 0xce4) >> 0xf;
  param_2[7] = (int)((uint)puVar2[0x10] * 0xce4) >> 0xf;
  param_2[8] = (int)((uint)puVar2[0x12] * 0xce4) >> 0xf;
  return 0;
}

/* ============================================================================
 * address:  0x00002fdc
 * name:     read_lpadc_sample_format_and_log_or_resubmit_work
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_lpadc_sample_format_and_log_or_resubmit_work(void)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  int iVar4;
  undefined1 auStack_40 [20];
  undefined4 auStack_2c [10];
  
  uVar3 = *DAT_00003048;
  iVar4 = *DAT_0000304c;
  iVar1 = is_pending_slot_transition_armed();
  uVar2 = DAT_0000305c;
  if ((iVar1 == 0) && (iVar1 = is_global_state_byte_nonzero(), uVar2 = DAT_00003060, iVar1 == 0)) {
    iVar1 = read_nine_scaled_lpadc_samples(uVar3,auStack_2c);
    if ((iVar1 == 0) && (iVar1 = format_into_buffer_and_terminate_at_count(auStack_40,DAT_00003054,auStack_2c[iVar4]), 0 < iVar1)
       ) {
      format_variadic_args_via_format_string(DAT_00003058,auStack_40);
    }
  }
  else {
    write_c_string_and_lf_via_callback(uVar2);
  }
  z_impl_k_sleep(1000,0);
  k_work_submit(DAT_00003050);
  return;
}

/* ============================================================================
 * address:  0x00003064
 * name:     read_lpadc_sample_find_nearest_bucket_and_log
 * size:     186 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void read_lpadc_sample_find_nearest_bucket_and_log(void)

{
  uint *puVar1;
  int iVar2;
  undefined4 uVar3;
  uint uVar4;
  uint uVar5;
  undefined4 uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  ushort *puVar12;
  uint auStack_34 [10];
  
  uVar6 = *DAT_00003120;
  iVar2 = is_pending_slot_transition_armed();
  uVar3 = DAT_00003144;
  if ((iVar2 == 0) && (iVar2 = is_global_state_byte_nonzero(), uVar3 = DAT_00003148, iVar2 == 0)) {
    iVar2 = read_nine_scaled_lpadc_samples(uVar6,auStack_34);
    puVar1 = DAT_0000312c;
    if (iVar2 == 0) {
      uVar4 = auStack_34[*DAT_00003124];
      uVar5 = *DAT_00003128;
      *DAT_00003128 = uVar5 + uVar4;
      uVar7 = *puVar1 + 1;
      *puVar1 = uVar7;
      puVar12 = (ushort *)((uint)*DAT_00003130 * 0x52 + DAT_00003134);
      uVar10 = 0x29;
      uVar9 = 0;
      uVar8 = 0xffffffff;
      do {
        puVar12 = puVar12 + 1;
        uVar11 = (uint)*puVar12;
        if (uVar4 < uVar11) {
          uVar11 = uVar11 - uVar4;
        }
        else {
          uVar11 = uVar4 - uVar11;
        }
        if (uVar8 <= uVar11) goto LAB_000030de;
        uVar10 = uVar9 & 0xff;
        uVar9 = uVar9 + 1;
        uVar8 = uVar11;
      } while (uVar9 != 0x29);
      uVar10 = 0x28;
LAB_000030de:
      uVar9 = (uint)((ulonglong)DAT_00003138 * (ulonglong)uVar10 >> 0x23);
      format_variadic_args_via_format_string(DAT_0000313c,uVar4,(uVar5 + uVar4) / uVar7,uVar9,uVar9 * -10 + uVar10);
    }
  }
  else {
    write_c_string_and_lf_via_callback(uVar3);
  }
  z_impl_k_sleep(1000,0);
  k_work_submit(DAT_00003140);
  return;
}

/* ============================================================================
 * address:  0x0000314c
 * name:     read_nine_scaled_lpadc_samples_when_kscan_and_calibration_idle
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int read_nine_scaled_lpadc_samples_when_kscan_and_calibration_idle(undefined4 param_1,int *param_2)

{
  if (is_pending_slot_transition_armed()) {
    write_c_string_and_lf_via_callback((char *)0x0001ea40);
    return -22;
  }
  if (is_global_state_byte_nonzero()) {
    write_c_string_and_lf_via_callback((char *)0x0001ea6c);
    return -22;
  }
  return read_nine_scaled_lpadc_samples(param_1,param_2);
}

/* ============================================================================
 * address:  0x00003184
 * name:     cancel_all_pending_work_items_and_clear_flags
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void cancel_all_pending_work_items_and_clear_flags(void)

{
  undefined4 uVar1;

  k_work_cancel(_DAT_000031bc);
  k_work_cancel(_DAT_000031c0);
  k_work_cancel(_DAT_000031c4);
  k_work_cancel(_DAT_000031c8);
  k_work_cancel(_DAT_000031cc);
  cancel_delayable_async_locked(_DAT_000031d0);
  uVar1 = _DAT_000031d8;
  *_DAT_000031d4 = 0;
  cancel_delayable_async_locked(uVar1);
  *_DAT_000031dc = 0;
  return;
}

/* ============================================================================
 * address:  0x000031e0
 * name:     configure_and_start_dma_channel_transfer
 * size:     128 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_and_start_dma_channel_transfer(undefined4 param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined1 local_38 [2];
  undefined4 local_36;
  undefined1 auStack_30 [28];
  
  configure_dma_ping_pong_transfer_with_callback(param_1,DAT_00003260,1,0);
  uVar3 = DAT_0000326c;
  uVar2 = DAT_00003268;
  iVar1 = DAT_00003264;
  *(uint *)(DAT_00003264 + 0x20) = *(uint *)(DAT_00003264 + 0x20) | 2;
  DMA_CreateHandle(uVar2,iVar1,1);
  write_word_0x800_to_0x40000220(uVar3);
  store_masked_low20_value_with_high12_byte_offset_at_indexed_word(uVar3,1,DAT_00003270);
  uVar5 = DAT_0000327c;
  uVar4 = DAT_00003278;
  uVar3 = DAT_00003274;
  local_36 = 0;
  local_38[0] = 0x12;
  DMA_PrepareChannelTransfer(auStack_30,DAT_0000327c,DAT_00003278,0x20b,0,local_38,DAT_00003274);
  DMA_SubmitChannelTransfer(uVar2,auStack_30);
  DMA_SetupDescriptor(uVar3,0x20b,uVar5,uVar4,uVar3);
  DMA_StartTransfer(uVar2);
  return;
}

/* ============================================================================
 * address:  0x000032a8
 * name:     configure_lpadc_commands_and_enable_trigger
 * size:     112 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_lpadc_commands_and_enable_trigger(void)

{
  int iVar1;
  int iVar2;
  
  iVar2 = DAT_0000331c;
  iVar1 = DAT_00003318;
  LPADC_SetConvCommandConfig(DAT_00003318,1,DAT_0000331c);
  LPADC_SetConvCommandConfig(iVar1,2,iVar2 + 0x24);
  LPADC_SetConvCommandConfig(iVar1,3,iVar2 + 0x48);
  *(undefined4 *)(iVar1 + 0xe0) = 0x20000;
  iVar2 = DAT_00003320;
  *(uint *)(iVar1 + 0x1c) = *(uint *)(iVar1 + 0x1c) | 1;
  *(uint *)(iVar1 + 0x18) = *(uint *)(iVar1 + 0x18) & 0xfffffffe;
  *(undefined4 *)(iVar2 + 0x80) = 0x400000;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  *(undefined4 *)(iVar1 + 0x14) = 0x200;
  *(uint *)(iVar1 + 0x18) = *(uint *)(iVar1 + 0x18) | 0x100000;
  configure_indexed_trigger_from_mask(iVar1,1,0);
  return;
}

/* ============================================================================
 * address:  0x00003324
 * name:     configure_clock_and_pinmux_for_two_peripherals
 * size:     294 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_clock_and_pinmux_for_two_peripherals(void)

{
  int iVar1;
  int iVar2;
  code *UNRECOVERED_JUMPTABLE;
  uint *puVar3;
  undefined4 *puVar4;
  uint *puVar5;
  undefined4 *puVar6;
  
  iVar1 = DAT_0000344c;
  puVar3 = *(uint **)(DAT_0000344c + 0x10);
  puVar4 = *(undefined4 **)(DAT_0000344c + 8);
  *puVar3 = *puVar3 & 0xfeffffff;
  (*(code *)*puVar4)(iVar1,0x18,0x20000);
  iVar2 = DAT_00003450;
  puVar5 = *(uint **)(DAT_00003450 + 0x10);
  puVar6 = *(undefined4 **)(DAT_00003450 + 8);
  *puVar5 = *puVar5 & 0xfff7ffff;
  (*(code *)*puVar6)(iVar2,0x13,0x20000);
  *puVar3 = *puVar3 & 0x7fffffff;
  (*(code *)*puVar4)(iVar1,0x1f,0x20000);
  *puVar3 = *puVar3 & 0xffffffef;
  (*(code *)*puVar4)(iVar1,4,0x20000);
  *puVar3 = *puVar3 | 0x10000;
  (*(code *)*puVar4)(iVar1,0x10,DAT_00003454);
  *puVar5 = *puVar5 | 0x10;
  (*(code *)*puVar6)(iVar2,4,DAT_00003454);
  *puVar3 = *puVar3 | 0x8000000;
  (*(code *)*puVar4)(iVar1,0x1b,DAT_00003454);
  *puVar3 = *puVar3 | 0x8000;
  (*(code *)*puVar4)(iVar1,0xf,DAT_00003454);
  if ((int)(*puVar3 << 7) < 0) {
    UNRECOVERED_JUMPTABLE = (code *)puVar4[3];
  }
  else {
    UNRECOVERED_JUMPTABLE = (code *)puVar4[4];
  }
  (*UNRECOVERED_JUMPTABLE)(iVar1,0x1000000);
  if (**(int **)(iVar1 + 0x10) << 0x10 < 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0xc);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0x10);
  }
  (*UNRECOVERED_JUMPTABLE)(DAT_0000344c,0x8000);
  if (**(int **)(iVar1 + 0x10) << 4 < 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0xc);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0x10);
  }
  (*UNRECOVERED_JUMPTABLE)(DAT_0000344c,0x8000000);
  if (**(int **)(iVar2 + 0x10) << 0x1b < 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar2 + 8) + 0xc);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar2 + 8) + 0x10);
  }
  (*UNRECOVERED_JUMPTABLE)(DAT_00003450,0x10);
  if (**(int **)(iVar1 + 0x10) << 0xf < 0) {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0xc);
  }
  else {
    UNRECOVERED_JUMPTABLE = *(code **)(*(int *)(iVar1 + 8) + 0x10);
  }
                    /* WARNING: Could not recover jumptable at 0x00003448. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (*UNRECOVERED_JUMPTABLE)(DAT_0000344c,0x10000);
  return;
}

/* ============================================================================
 * address:  0x00003458
 * name:     clear_bit0_field_and_store_0x80000
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void clear_bit0_field_and_store_0x80000(void)

{
  int iVar1;
  
  configure_clock_and_pinmux_for_two_peripherals();
  iVar1 = DAT_00003478;
  *(uint *)(DAT_00003474 + 0x18) = *(uint *)(DAT_00003474 + 0x18) & 0xfffffffe;
  *(undefined4 *)(iVar1 + 200) = 0x80000;
  return;
}

/* ============================================================================
 * address:  0x0000347c
 * name:     populate_two_indexed_u16_outputs_for_72_records
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void populate_two_indexed_u16_outputs_for_72_records(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  int iVar9;
  
  iVar4 = DAT_000034d4;
  iVar3 = DAT_000034d0;
  iVar2 = DAT_000034cc;
  iVar6 = 0;
  iVar5 = 0;
  iVar9 = DAT_000034cc + -0xe;
  do {
    uVar8 = (uint)*(byte *)(iVar2 + iVar6 * 4);
    if (uVar8 < 2) {
      uVar8 = 2;
    }
    iVar7 = uVar8 - 3;
    if (iVar7 < 1) {
      iVar7 = 1;
    }
    iVar1 = iVar5 * 0x28;
    *(uint *)(iVar9 + iVar6 * 4) = (uint)*(ushort *)(iVar3 + ((uVar8 - 1) + iVar5 * 0x28) * 2);
    iVar5 = iVar5 + 1;
    *(uint *)(iVar4 + iVar6 * 4) = (uint)*(ushort *)(iVar3 + (iVar7 + -1 + iVar1) * 2);
    iVar6 = iVar6 + 4;
  } while (iVar5 != 0x48);
  return;
}

/* ============================================================================
 * address:  0x000034d8
 * name:     initialize_72_records_from_stride_41_u16_table
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_72_records_from_stride_41_u16_table(void)

{
  ushort uVar1;
  int iVar2;
  int iVar3;
  undefined4 *puVar4;
  
  iVar2 = DAT_0000350c;
  iVar3 = 0;
  puVar4 = DAT_00003508;
  do {
    uVar1 = *(ushort *)(iVar2 + iVar3 * 2);
    iVar3 = iVar3 + 0x29;
    *(undefined1 *)(puVar4 + 3) = *(undefined1 *)((int)puVar4 + 0xe);
    puVar4[1] = *puVar4;
    *(undefined1 *)((int)puVar4 + 0xd) = 0;
    puVar4[2] = (uint)uVar1;
    puVar4 = puVar4 + 4;
  } while (iVar3 != 0xb88);
  return;
}

/* ============================================================================
 * address:  0x000035e4
 * name:     average_lpadc_samples_over_interval_with_optional_logging
 * size:     136 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint average_lpadc_samples_over_interval_with_optional_logging(undefined4 param_1,int param_2,uint param_3,undefined4 param_4,undefined4 param_5,
                 undefined4 param_6,char param_7)

{
  uint uVar1;
  uint uVar2;
  int aiStack_4c [10];
  
  if (param_3 == 0) {
    return 0;
  }
  if (param_7 == '\0') {
    uVar1 = 0;
    uVar2 = 0;
    do {
      read_nine_scaled_lpadc_samples(param_1,aiStack_4c);
      uVar2 = uVar2 + 1;
      uVar1 = uVar1 + aiStack_4c[param_2];
      z_impl_k_sleep(param_5,param_6);
    } while (uVar2 != param_3);
  }
  else {
    uVar2 = 0;
    uVar1 = 0;
    do {
      read_nine_scaled_lpadc_samples(param_1,aiStack_4c);
      uVar2 = uVar2 + 1;
      uVar1 = uVar1 + aiStack_4c[param_2];
      format_variadic_args_via_format_string(DAT_0000366c,uVar2,param_3,aiStack_4c[param_2],uVar1 / uVar2);
      z_impl_k_sleep(param_5,param_6);
    } while (uVar2 != param_3);
  }
  return uVar1 / param_3;
}

/* ============================================================================
 * address:  0x00003670
 * name:     submit_work_if_precheck_nonzero
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 submit_work_if_precheck_nonzero(void)

{
  int iVar1;

  iVar1 = return_global_word_after_call_0x14f54_if_zero();
  if (iVar1 != 0) {
    k_work_submit(_DAT_00003688);
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x000036d4
 * name:     distribute_correction_delta_across_calibration_curve_segment
 * size:     86 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void distribute_correction_delta_across_calibration_curve_segment(void)

{
  int iVar1;
  int iVar2;
  int iVar3;
  short *psVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  uint uVar8;
  byte *pbVar9;
  
  iVar2 = DAT_00003734;
  iVar1 = DAT_00003730;
  iVar3 = 0;
  pbVar9 = DAT_0000372c;
  do {
    iVar7 = (uint)*pbVar9 * 0x52;
    iVar5 = iVar7 + iVar1;
    iVar7 = (uint)*(ushort *)(iVar5 + 2) - (uint)*(ushort *)(iVar1 + iVar7);
    uVar6 = iVar7 * 0x3c;
    *(int *)(iVar2 + (uint)*pbVar9 * 4) = iVar7 * 3;
    psVar4 = (short *)(iVar5 + -2);
    do {
      uVar8 = uVar6 / 0x14;
      psVar4 = psVar4 + 1;
      uVar6 = uVar6 + iVar7 * -3;
      *psVar4 = (short)uVar8 + *psVar4;
    } while ((short *)(iVar5 + 0x26) != psVar4);
    iVar3 = iVar3 + 1;
    pbVar9 = pbVar9 + 1;
  } while (iVar3 != 0x44);
  return;
}

/* ============================================================================
 * address:  0x00003738
 * name:     scale_41_u16_values_and_call_15c12
 * size:     54 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void scale_41_u16_values_and_call_15c12(int param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  
  iVar2 = DAT_00003774;
  iVar1 = DAT_00003770;
  iVar4 = 0;
  iVar3 = param_1 * 0x52;
  do {
    iVar4 = iVar4 + 1;
    *(short *)(iVar1 + iVar3) = (short)((int)((uint)*(ushort *)(iVar2 + iVar3) * 0xce4) >> 0xf);
    iVar3 = iVar3 + 2;
  } while (iVar4 != 0x29);
  average_adjacent_u16_pairs_41_into_40(iVar2 + param_1 * 0x52,param_1 * 0x50 + DAT_00003778);
  return;
}

/* ============================================================================
 * address:  0x0000377c
 * name:     process_68_indices_via_03738
 * size:     22 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void process_68_indices_via_03738(void)

{
  int iVar1;
  undefined1 *puVar2;
  
  iVar1 = 0;
  puVar2 = DAT_00003794;
  do {
    iVar1 = iVar1 + 1;
    scale_41_u16_values_and_call_15c12(*puVar2);
    puVar2 = puVar2 + 1;
  } while (iVar1 != 0x44);
  return;
}

/* ============================================================================
 * address:  0x00003798
 * name:     scan_calibration_table_and_log_new_maxima
 * size:     152 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 scan_calibration_table_and_log_new_maxima(void)

{
  short sVar1;
  char *pcVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  uint uVar7;
  short *psVar8;
  short *psVar9;
  uint auStack_150 [73];
  int local_2c;
  
  pcVar2 = DAT_00003840;
  if ((*DAT_00003840 == '\0') && (iVar6 = initialize_lpadc_with_dma_and_scale_samples(auStack_150,9,8), iVar6 != 0)) {
    uVar5 = 0xffffffff;
  }
  else {
    iVar4 = DAT_0000384c;
    iVar3 = DAT_00003848;
    iVar6 = DAT_00003844;
    local_2c = 0;
    psVar8 = DAT_00003830;
    psVar9 = DAT_00003834;
    do {
      uVar5 = DAT_0000383c;
      if (*pcVar2 == '\0') {
        uVar7 = auStack_150[*(int *)(iVar6 + local_2c * 4) * 9 + *(int *)(iVar3 + local_2c * 4)];
      }
      else {
        uVar7 = (int)((uint)*(ushort *)(iVar4 + (uint)*(byte *)(DAT_00003838 + local_2c) * 4) *
                     0xce4) >> 0xf;
      }
      local_2c = local_2c + 1;
      if ((uint)(int)*psVar8 < uVar7) {
        sVar1 = *psVar9;
        *psVar8 = (short)uVar7;
        format_variadic_args_via_format_string(uVar5,local_2c,(int)sVar1);
      }
      psVar8 = psVar8 + 1;
      psVar9 = psVar9 + 1;
    } while (local_2c != 0x44);
    uVar5 = 0;
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x00003884
 * name:     set_state2_zero_region_0x88_clear_status_byte
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_state2_zero_region_0x88_clear_status_byte(void)

{
  undefined1 *puVar1;
  undefined4 in_r3;
  
  puVar1 = DAT_000038a0;
  *DAT_000038a0 = 2;
  fill_bytes_with_value(DAT_000038a4,0,0x88,puVar1,in_r3);
  *DAT_000038a8 = 0;
  return;
}

/* ============================================================================
 * address:  0x000038ac
 * name:     initialize_work_items_and_zero_three_regions
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_work_items_and_zero_three_regions(void)

{
  k_work_init_delayable(DAT_000038e8,DAT_000038e4);
  k_work_init(DAT_000038f0,DAT_000038ec);
  fill_bytes_with_value(DAT_000038f4,0,0x88);
  fill_bytes_with_value(DAT_000038f8,0,0x88);
  fill_bytes_with_value(DAT_000038fc,0,0x558);
  return;
}

/* ============================================================================
 * address:  0x00003900
 * name:     run_periodic_calibration_update_tick
 * size:     112 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void run_periodic_calibration_update_tick(void)

{
  char cVar1;
  uint *puVar2;
  char *pcVar3;
  int iVar4;
  uint uVar5;
  undefined4 unaff_r4;
  undefined4 unaff_lr;
  
  pcVar3 = DAT_00003948;
  cVar1 = *DAT_00003948;
  if (cVar1 != '\0') {
    if ((cVar1 != '\x01') && (cVar1 != '\b')) {
      scan_calibration_table_and_log_new_maxima();
      puVar2 = DAT_00003878;
      uVar5 = *DAT_00003878;
      build_0604_record_and_submit(uVar5 + 1 & 0xff,*(undefined2 *)(DAT_00003880 + uVar5 * 2),
                   *(undefined2 *)(DAT_0000387c + uVar5 * 2),uVar5,unaff_r4,unaff_lr);
      uVar5 = *puVar2 + 1;
      if (0x43 < uVar5) {
        uVar5 = 0;
      }
      *puVar2 = uVar5;
      return;
    }
    *DAT_0000394c = 0;
    iVar4 = check_calibration_samples_within_tolerance();
    if (iVar4 == 0) {
      build_calibration_curves_for_all_keys(DAT_00003958,DAT_00003954,DAT_00003950,1);
      distribute_correction_delta_across_calibration_curve_segment();
      process_68_indices_via_03738();
      *DAT_0000395c = 1;
    }
    *pcVar3 = '\0';
  }
  return;
}

/* ============================================================================
 * address:  0x00003c28
 * name:     read_u32_at_0x20005e88
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 read_u32_at_0x20005e88(void)

{
  return *_DAT_00003c30;
}

/* ============================================================================
 * address:  0x00003c6c
 * name:     is_global_state_byte_nonzero
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool is_global_state_byte_nonzero(void)

{
  return *DAT_00003c78 != '\0';
}

/* ============================================================================
 * address:  0x00003c88
 * name:     dispatch_command11_cal
 * size:     402 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint dispatch_command11_cal(undefined4 param_1,short *param_2,uint param_3)

{
  byte *pbVar1;
  int iVar2;
  uint uVar3;
  undefined4 extraout_r1;
  undefined4 uVar4;
  byte bVar5;
  bool bVar6;
  undefined8 uVar7;
  
  switch(param_1) {
  case 0:
    goto switchD_00003c94_caseD_0;
  default:
    uVar7 = is_pending_slot_transition_armed();
    uVar4 = (undefined4)((ulonglong)uVar7 >> 0x20);
    if ((int)uVar7 != 0) {
      process_pending_slot_transition_and_sleep();
      uVar7 = poll_until_helper_clears_or_101_ticks();
      uVar4 = (undefined4)((ulonglong)uVar7 >> 0x20);
      if ((int)uVar7 == 0) {
        clear_second_pending_flag_and_release_paired_slots();
        return 0xff;
      }
    }
    break;
  case 4:
    goto switchD_00003c94_caseD_4;
  case 7:
    uVar3 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
    return uVar3;
  case 8:
  case 9:
  case 10:
  case 0xb:
    uVar7 = is_pending_slot_transition_armed();
    uVar4 = (undefined4)((ulonglong)uVar7 >> 0x20);
    if ((int)uVar7 == 0) {
      kscan_adc_init();
      uVar4 = extraout_r1;
    }
  }
  pbVar1 = DAT_00003e58;
  switch(param_1) {
  case 0:
switchD_00003c94_caseD_0:
    pbVar1 = DAT_00003e58;
    if ((*DAT_00003e58 == 0) && (iVar2 = test_u32_0x20007820_nonzero(), iVar2 != 0)) {
      atomic_store_u32_0_to_0x20007820_retry_until_success();
      *DAT_00003e5c = 0;
    }
    return (uint)*pbVar1;
  case 1:
    if (*DAT_00003e58 == 0) {
      *DAT_00003e58 = 1;
      return 0;
    }
    return 0xff;
  case 2:
    if (*DAT_00003e58 == 0) {
      if (*DAT_00003e60 != '\0') {
        set_state2_zero_region_0x88_clear_status_byte();
        return 0;
      }
      return 0xfe;
    }
    break;
  case 3:
    bVar6 = *DAT_00003e58 == 2;
    goto LAB_00003d4e;
  case 4:
switchD_00003c94_caseD_4:
    if (*DAT_00003e58 == 0) {
      if (*DAT_00003e68 == '\0') {
        return 0xfe;
      }
      if (*DAT_00003e60 != '\0') {
        k_work_submit(DAT_00003e6c);
        return 0;
      }
      return 0xfd;
    }
    break;
  case 5:
    if (*DAT_00003e58 != 0) {
      *DAT_00003e70 = '\0';
      return 0xfe;
    }
    if ((param_2 != (short *)0x0) && (1 < param_3)) {
      if (*DAT_00003e70 == '\0') {
        if (*param_2 != 0x5555) {
          return 0xff;
        }
        *DAT_00003e70 = '\x01';
        return 1;
      }
      if (*DAT_00003e70 != '\x01') {
        *DAT_00003e70 = '\0';
        return 0xfe;
      }
      if (*param_2 == -0x5556) {
        *DAT_00003e70 = '\0';
        iVar2 = settings_registry_id2_clear_on_erase_fail();
        if (iVar2 < 0) {
          return 0xff;
        }
        *DAT_00003e68 = '\0';
        return 2;
      }
    }
    *DAT_00003e70 = '\0';
    return 0xff;
  case 8:
    if (*DAT_00003e58 != 0) {
      return 0xff;
    }
    *DAT_00003e5c = 1;
    atomic_store_u32_1_to_0x20007820_retry_until_success();
    bVar5 = 8;
    goto LAB_00003dea;
  case 9:
    if (*DAT_00003e58 != 0) {
      return 0xff;
    }
    if (*DAT_00003e60 == '\0') {
      return 0xfe;
    }
    *DAT_00003e5c = 1;
    iVar2 = test_u32_0x20007820_nonzero();
    if (iVar2 == 0) {
      atomic_store_u32_1_to_0x20007820_retry_until_success();
    }
    set_state2_zero_region_0x88_clear_status_byte();
    bVar5 = 9;
LAB_00003dea:
    *pbVar1 = bVar5;
    return 0;
  case 10:
    bVar6 = *DAT_00003e58 == 9;
LAB_00003d4e:
    if (bVar6) {
      if (*DAT_00003e60 != '\0') {
        k_work_schedule(DAT_00003e64,uVar4,1000,0);
        return 0;
      }
      return 0xfe;
    }
    break;
  case 0xb:
    if (*DAT_00003e58 == 0) {
      iVar2 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
      if (iVar2 == 0) {
        return 0xfe;
      }
      iVar2 = is_pending_slot_transition_armed();
      if (iVar2 != 0) {
        atomic_store_u32_1_to_0x20007820_retry_until_success();
        z_impl_k_sleep(5,0);
        run_calibration_self_test_and_smooth_curve();
        process_68_indices_via_03738();
        populate_two_indexed_u16_outputs_for_72_records();
        atomic_store_u32_0_to_0x20007820_retry_until_success();
        return 0;
      }
      return 0xfd;
    }
  }
  return 0xff;
}

/* ============================================================================
 * address:  0x00003e74
 * name:     smooth_and_rescale_calibration_curve_row
 * size:     132 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void smooth_and_rescale_calibration_curve_row(int param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  byte bVar1;
  short sVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  short *psVar7;
  int iVar8;
  byte *pbVar9;
  int iVar10;
  
  iVar3 = DAT_00003ef8;
  psVar7 = (short *)(param_1 + -2);
  pbVar9 = DAT_00003f08;
  do {
    bVar1 = *pbVar9;
    iVar8 = 0;
    iVar4 = (uint)bVar1 * 0x52;
    psVar7 = psVar7 + 1;
    sVar2 = *psVar7;
    iVar5 = sVar2 * 0x28;
    iVar6 = iVar4;
    do {
      iVar10 = iVar5 / 0x28;
      iVar8 = iVar8 + 1;
      iVar5 = iVar5 - sVar2;
      iVar10 = (uint)*(ushort *)(DAT_00003efc + iVar6) + iVar10;
      if (0xfffe < iVar10) {
        iVar10 = 0xffff;
      }
      *(ushort *)(iVar3 + iVar6) = (ushort)iVar10 & ~(ushort)(iVar10 >> 0x1f);
      iVar10 = DAT_00003f00;
      iVar6 = iVar6 + 2;
    } while (iVar8 != 0x29);
    iVar6 = iVar4;
    do {
      iVar5 = (int)((uint)*(ushort *)(iVar3 + iVar6) * 0xce4) >> 0xf;
      *(short *)(iVar10 + iVar6) = (short)iVar5;
      iVar6 = iVar6 + 2;
    } while (iVar4 + 0x52 != iVar6);
    average_adjacent_u16_pairs_41_into_40(iVar4 + iVar3,(uint)bVar1 * 0x50 + DAT_00003f04,iVar5,DAT_00003f04,param_4);
    pbVar9 = pbVar9 + 1;
  } while ((short *)(param_1 + 0x86) != psVar7);
  return;
}

/* ============================================================================
 * address:  0x00003f0c
 * name:     average_calibration_samples_and_build_fault_record
 * size:     288 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int average_calibration_samples_and_build_fault_record(int param_1)

{
  byte bVar1;
  short sVar2;
  bool bVar3;
  char *pcVar4;
  int iVar5;
  uint uVar6;
  uint *puVar7;
  uint uVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  uint uVar12;
  uint uVar13;
  byte *pbVar14;
  uint *local_150;
  uint local_144 [72];
  
  fill_bytes_with_value(local_144 + 3,0,0x110);
  iVar10 = DAT_0000402c;
  iVar11 = 0x80;
  while( true ) {
    iVar5 = DAT_00004048;
    iVar9 = 0;
    puVar7 = local_144 + 3;
    pbVar14 = DAT_00004030;
    do {
      iVar9 = iVar9 + 1;
      *puVar7 = (uint)*(ushort *)(iVar10 + (uint)*pbVar14 * 4) + *puVar7;
      puVar7 = puVar7 + 1;
      pbVar14 = pbVar14 + 1;
    } while (iVar9 != 0x44);
    if (iVar11 == 1) break;
    z_impl_k_sleep(2,0);
    iVar11 = iVar11 + -1;
  }
  iVar10 = 0;
  uVar6 = 0;
  local_144[0] = 0;
  local_144[1] = 0;
  bVar1 = *DAT_00004034;
  local_144[2] = 0;
  pbVar14 = DAT_00004030;
  local_150 = local_144 + 3;
  do {
    uVar13 = (uint)*pbVar14;
    iVar11 = *(int *)(DAT_00004038 + uVar13 * 4);
    uVar12 = ((*local_150 & 0x7fffff) >> 7) + iVar11;
    if (uVar12 < 0xffff) {
      uVar8 = iVar11 + (*local_150 >> 7);
    }
    else {
      uVar8 = 0xffff;
    }
    if (uVar12 < 0xffff) {
      uVar8 = uVar8 & 0xffff;
    }
    sVar2 = (short)uVar8 - *(short *)(DAT_0000403c + uVar13 * 0x52);
    *(short *)(param_1 + uVar6 * 2) = sVar2;
    iVar10 = iVar10 + sVar2;
    uVar12 = (uint)*(ushort *)(iVar5 + uVar13 * 0x52);
    iVar11 = *(ushort *)(iVar5 + (uVar13 * 0x29 + (uint)bVar1) * 2) - uVar12;
    if (iVar11 < 0) {
      iVar11 = -iVar11;
    }
    if (iVar11 < (int)(uVar8 - uVar12)) {
      local_144[uVar6 >> 5] = 1 << (uVar6 & 0x1f) | local_144[uVar6 >> 5];
    }
    uVar6 = uVar6 + 1;
    pbVar14 = pbVar14 + 1;
    local_150 = local_150 + 1;
  } while (uVar6 != 0x44);
  *DAT_00004040 = iVar10 / 0x44;
  pcVar4 = DAT_00004044;
  *(short *)(DAT_00004044 + 2) = *(short *)(DAT_00004044 + 2) + 1;
  bVar3 = local_144[0] != 0 || local_144[1] != 0;
  if (bVar3 || local_144[2] != 0) {
    *(short *)(pcVar4 + 4) = *(short *)(pcVar4 + 4) + 1;
    *pcVar4 = -1;
    *(uint *)(pcVar4 + 8) = local_144[0];
    *(uint *)(pcVar4 + 0xc) = local_144[1];
  }
  else {
    *pcVar4 = '\0';
  }
  if (bVar3 || local_144[2] != 0) {
    *(uint *)(pcVar4 + 0x10) = local_144[2];
  }
  return (int)*pcVar4;
}

