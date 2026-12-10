extern unsigned int set_or_clear_indexed_bit_and_tailcall_handler(int *);
extern unsigned int write_r0_r1_r2_r3_low_byte_to_0x20007578_return_r0(unsigned int, unsigned int, unsigned int, unsigned int);
extern int stat_and_create_missing_directory_prefixes(char *);
extern int write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22(int, int, unsigned int, unsigned int *);
extern int clear_flag_bit2_and_follow_chain_until_unset_or_check_fails(int);
extern int release_reference_chain_recursively_and_run_callback_or_schedule_work(int);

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
 * name:     configure_pin_muxes_for_analog_function
 * size:     68 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void configure_pin_muxes_for_analog_function(void)

{
  _DAT_40000220 = 0x2000;
  _DAT_4000104c = _DAT_4000104c & DAT_000060dc | 0x104;
  _DAT_400010fc = _DAT_400010fc & DAT_000060dc | 0x104;
  _DAT_40001090 = _DAT_40001090 & DAT_000060dc | 0x104;
  _DAT_40001068 = _DAT_40001068 & DAT_000060dc | 0x104;
  return;
}

/* ============================================================================
 * address:  0x00006154
 * name:     configure_sctimer_channels_for_kscan_adc
 * size:     632 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 configure_sctimer_channels_for_kscan_adc(void)

{
  int iVar1;
  undefined4 *puVar2;
  uint *puVar3;
  uint *puVar4;
  undefined4 uVar5;
  int iVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  undefined4 local_58;
  undefined1 auStack_54 [4];
  undefined1 auStack_50 [4];
  undefined1 auStack_4c [4];
  uint local_48;
  undefined1 auStack_44 [4];
  undefined1 auStack_40 [4];
  undefined1 auStack_3c [4];
  uint local_38;
  undefined1 auStack_34 [16];

  uVar5 = CLOCK_GetFreq(1);
  shift_out_configuration_bit_via_gpio_toggle(0);
  configure_pin_muxes_for_analog_function(DAT_000063a4);
  write_c_string_and_lf_via_callback();
  puVar2 = DAT_000063c0;
  DAT_000063c0[0x20] = 0x1000;
  iVar1 = DAT_000063a8;
  DataSynchronizationBarrier(0xf);
  InstructionSynchronizationBarrier(0xf);
  SCTIMER_GetDefaultConfig(auStack_34);
  SCTIMER_Init(iVar1,auStack_34);
  write_word_0x800_to_0x40000220(DAT_000063ac);
  store_masked_low20_value_with_high12_byte_offset_at_indexed_word(DAT_000063ac,1,0x10);
  store_masked_low20_value_with_high12_byte_offset_at_indexed_word(DAT_000063ac,2,0xd);
  iVar6 = read_u32_at_0x200079ec(iVar1);
  puVar3 = DAT_000063c4;
  iVar7 = SCTIMER_CreateAndScheduleEvent(iVar1,0x2400,0,1,0,DAT_000063c4);
  puVar4 = DAT_000063c8;
  if ((iVar7 == 0) && (iVar7 = SCTIMER_CreateAndScheduleEvent(iVar1,&DAT_00002800,0,1,0,DAT_000063c8), iVar7 == 0)) {
    schedule_two_events_and_link_masks(iVar1,9,8,2,uVar5,&local_58);
    uVar8 = 1 << (*puVar3 & 0xff);
    *(uint *)(iVar1 + 0x504) = *(uint *)(iVar1 + 0x504) | uVar8;
    *(uint *)(iVar1 + 0x534) = *(uint *)(iVar1 + 0x534) | uVar8;
    *(uint *)(iVar1 + 0x514) = *(uint *)(iVar1 + 0x514) | uVar8;
    uVar9 = 1 << (*puVar4 & 0xff);
    *(uint *)(iVar1 + 0x504) = *(uint *)(iVar1 + 0x504) | uVar9;
    *(uint *)(iVar1 + 0x534) = *(uint *)(iVar1 + 0x534) | uVar9;
    *(uint *)(iVar1 + 0x514) = *(uint *)(iVar1 + 0x514) | uVar9;
    *(uint *)(iVar1 + 0x528) = *(uint *)(iVar1 + 0x528) | uVar8;
    *(uint *)(iVar1 + 0x528) = *(uint *)(iVar1 + 0x528) | uVar9;
    *(uint *)(iVar1 + 8) = *(uint *)(iVar1 + 8) | uVar8 & 0xffff;
    *(uint *)(iVar1 + 0x14) = uVar8 & 0xffff | *(uint *)(iVar1 + 0x14);
    *(uint *)(iVar1 + 8) = *(uint *)(iVar1 + 8) | uVar9 & 0xffff;
    *(uint *)(iVar1 + 0x14) = uVar9 & 0xffff | *(uint *)(iVar1 + 0x14);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 1,auStack_54,0,0,1);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 2,auStack_50,0,1,0);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 3,auStack_4c,0,1,1);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 4,&local_48,1,0,0);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 5,auStack_44,1,0,1);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 6,auStack_40,1,1,0);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6 + 7,auStack_3c,1,1,1);
    SCTIMER_IncreaseState(iVar1);
    configure_sctimer_pwm_edge_event_and_outputs(local_58,iVar6,&local_38,0,0,0);
    uVar8 = 1 << (local_38 & 0xff);
    *(uint *)(iVar1 + 0x14) = *(uint *)(iVar1 + 0x14) & ~(uVar8 & 0xffff);
    *(uint *)(iVar1 + 0xf0) = 1 << (local_48 & 0xff) | *(uint *)(iVar1 + 0xf0);
    *(uint *)(iVar1 + 0x52c) = uVar8 | *(uint *)(iVar1 + 0x52c);
    *DAT_000063b0 = *(undefined4 *)(iVar1 + (*puVar3 + 0x60) * 8);
    *DAT_000063b4 = *(undefined4 *)(iVar1 + (*puVar4 + 0x60) * 8);
    store_word_pair_and_write_irq_priority_from_value_plus_one(0xc,0,DAT_000063bc,DAT_000063b8,0);
    *puVar2 = 0x1000;
    *(uint *)(iVar1 + 4) = *(uint *)(iVar1 + 4) & 0xfffffffb;
    *(undefined4 *)(iVar1 + 0xf4) = 0xffffffff;
    return 0;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x000063cc
 * name:     set_or_clear_pair_of_8_byte_slots_from_0x60
 * size:     44 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_or_clear_pair_of_8_byte_slots_from_0x60(int param_1)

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

/* Forward declaration: real body lives in the 0xc000-0xdfff bucket
 * (module_0000c000_0000dfff.c), matching its true address. */
extern void write_record_field8_and_set_flag_bit0(undefined4 param_1);

/* ============================================================================
 * address:  0x0000640c
 * name:     tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Round 179: boundary correction. Real raw extent is just 6 bytes
 * (`ldr r0,[pc,#4]; b.w 0xc578`); the old 20-byte claim had the tail-call
 * target's body (0xc578) inlined underneath it. Sole external caller is
 * at 0x6dba. */

void tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value(void)

{
  write_record_field8_and_set_flag_bit0(DAT_00006414);
  return;
}

/* ============================================================================
 * address:  0x000064e4
 * name:     set_gpio_pin_13_and_cache_state
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_pin_13_and_cache_state(undefined4 param_1)

{
  gpio_pin_set(DAT_000064f8,0xd,param_1);
  *DAT_000064fc = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x0000650c
 * name:     clamp_3_to_100_store_byte_and_invoke_callback
 * size:     36 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 clamp_3_to_100_store_byte_and_invoke_callback(uint param_1)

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
 * name:     check_deadline_then_clamp_and_invoke_callback_or_fail
 * size:     42 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 check_deadline_then_clamp_and_invoke_callback_or_fail(undefined4 param_1)

{
  undefined4 uVar1;
  int iVar2;
  undefined4 extraout_r2;
  bool bVar3;
  undefined8 uVar4;
  
  uVar4 = thunk_sys_clock_tick_get();
  iVar2 = (int)((ulonglong)uVar4 >> 0x20);
  bVar3 = (uint)uVar4 <= DAT_0000658c;
  if ((uint)bVar3 <= (uint)-iVar2) {
    clamp_3_to_100_store_byte_and_call_helper_7(param_1,iVar2,extraout_r2,-(uint)!bVar3 - iVar2);
    uVar1 = clamp_3_to_100_store_byte_and_invoke_callback(param_1);
    return uVar1;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x000065c0
 * name:     set_gpio_pin_23_and_cache_state
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_pin_23_and_cache_state(undefined4 param_1)

{
  gpio_pin_set(DAT_000065d4,0x17,param_1);
  *DAT_000065d8 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x000065dc
 * name:     read_byte_from_0x200098e9
 * size:     12 bytes
 * thunk:    false
 * status:   ok
 * note:     LDRB through the literal at 0x65e4 (0x200098e9); returns the
 *           zero-extended byte in r0. Extent includes the NOP at 0x65e2
 *           and the four-byte literal at 0x65e4.
 * ======================================================================== */

uint read_byte_from_0x200098e9(void)

{
  return (uint)*(undefined1 *)0x200098e9;
}

/* ============================================================================
 * address:  0x000065e8
 * name:     clear_indexed_state_bits_13_and_23_then_dispatch
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

unsigned int clear_indexed_state_bits_13_and_23_then_dispatch(void)

{
  set_or_clear_indexed_bit_and_tailcall_handler(DAT_000065fc);
  return set_or_clear_indexed_bit_and_tailcall_handler(DAT_00006600);
}

/* ============================================================================
 * address:  0x00006604
 * name:     ramp_value_by_5_until_0x400380d0_bit3_clear_or_100
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

char ramp_value_by_5_until_0x400380d0_bit3_clear_or_100(void)

{
  int iVar1;
  uint uVar2;
  char cVar3;
  char cVar4;
  
  store_value_low3_and_marker7(7);
  iVar1 = DAT_00006668;
  cVar3 = '\x05';
  do {
    cVar4 = cVar3 + '\x05';
    clamp_3_to_100_store_byte_and_invoke_callback(cVar4);
    z_impl_k_sleep(200,0);
    if ((*(uint *)(iVar1 + 0xd0) & 8U) == 0U) {
      *DAT_0000666c = cVar3;
      clamp_3_to_100_store_byte_and_invoke_callback(cVar3);
      cVar4 = cVar3;
      break;
    }
    cVar3 = cVar4;
  } while (cVar4 != 'd');
  bucket_value_by_20_50_75_thresholds(cVar4);
  uVar2 = read_u8_at_0x20001217();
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
  store_value_low3_and_marker7(1);
  return cVar4;
}

/* ============================================================================
 * address:  0x00006670
 * name:     sequence_gpio_13_23_ramp_and_start_timer_if_storage_valid_return_ramp_value
 * size:     114 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int sequence_gpio_13_23_ramp_and_start_timer_if_storage_valid_return_ramp_value(void)

{
  int iVar4;
  uint uVar2;
  int iVar3;
  undefined4 extraout_r1;
  
  set_gpio_pin_23_and_cache_state(0);
  set_gpio_pin_13_and_cache_state(0);
  clear_indexed_state_bits_13_and_23_then_dispatch();
  clamp_3_to_100_store_byte_and_invoke_callback(3);
  set_gpio_pin_23_and_cache_state(1);
  set_gpio_pin_13_and_cache_state(1);
  iVar4 = ramp_value_by_5_until_0x400380d0_bit3_clear_or_100();
  *DAT_000066e4 = (char)iVar4;
  uVar2 = read_u8_at_0x20001217();
  if (uVar2 < 2) {
    set_gpio_pin_23_and_cache_state(0);
    set_gpio_pin_13_and_cache_state(0);
  }
  iVar3 = storage_device_pointer_valid(DAT_000066e8);
  if (iVar3 != 0) {
    k_timer_init(DAT_000066f0,DAT_000066ec,0);
    z_impl_k_timer_start(DAT_000066f0,extraout_r1,DAT_000066f4,0,0,0);
  }
  return iVar4;
}

/* ============================================================================
 * address:  0x000066f8
 * name:     build_and_emit_68_action_codes_for_selector
 * size:     488 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint build_and_emit_68_action_codes_for_selector(byte *param_1,int param_2)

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
    return (uint)param_1;
  }
  uVar10 = 0;
  *DAT_000068e0 = bVar1;
  pbVar9[1] = 0x44;
  do {
    piVar5 = (int *)get_indexed_table_entry_address_12b_stride(bVar1,uVar10 & 0xff);
    if ((piVar5 == (int *)0x0) || (iVar11 = *piVar5, iVar11 == 0)) {
LAB_000068d6:
      pbVar9[2] = 0;
LAB_0000677e:
      bVar7 = 0;
    }
    else {
      iVar6 = compare_strings(iVar11,uVar2);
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
        iVar6 = compare_strings(iVar11,uVar3);
        if (iVar6 == 0) {
          bVar7 = 0x29;
          pbVar9[2] = 0;
        }
        else {
          iVar6 = compare_strings(iVar11,uVar4);
          if (iVar6 == 0) {
            bVar7 = 1;
          }
          else {
            iVar6 = compare_strings(iVar11,DAT_000068e8);
            if (iVar6 != 0) {
              iVar6 = compare_strings(iVar11,DAT_000068ec);
              if (iVar6 == 0) {
                pbVar9[2] = 0xff;
                bVar7 = 1;
              }
              else {
                iVar6 = compare_strings(iVar11,DAT_000068f0);
                if (iVar6 == 0) {
                  pbVar9[2] = 0xff;
                  bVar7 = 2;
                }
                else {
                  iVar6 = compare_strings(iVar11,DAT_000068f4);
                  if (iVar6 == 0) {
                    pbVar9[2] = 0xff;
                    bVar7 = 3;
                  }
                  else {
                    iVar6 = compare_strings(iVar11,DAT_000068f8);
                    if (iVar6 == 0) {
                      pbVar9[2] = 0xff;
                      bVar7 = 5;
                    }
                    else {
                      iVar6 = compare_strings(iVar11,DAT_000068fc);
                      if (iVar6 == 0) {
                        pbVar9[2] = 0xff;
                        bVar7 = 6;
                      }
                      else {
                        iVar6 = compare_strings(iVar11,DAT_00006900);
                        if (iVar6 == 0) {
                          pbVar9[2] = 0xff;
                          bVar7 = 7;
                        }
                        else {
                          iVar6 = compare_strings(iVar11,DAT_00006904);
                          if (iVar6 == 0) {
                            pbVar9[2] = 0xff;
                            bVar7 = 9;
                          }
                          else {
                            iVar6 = compare_strings(iVar11,DAT_00006908);
                            if (iVar6 == 0) {
                              pbVar9[2] = 0xff;
                              bVar7 = 10;
                            }
                            else {
                              iVar6 = compare_strings(iVar11,DAT_0000690c);
                              if (iVar6 == 0) {
                                pbVar9[2] = 0xff;
                                bVar7 = 0xb;
                              }
                              else {
                                iVar6 = compare_strings(iVar11,DAT_00006910);
                                if (iVar6 == 0) {
                                  pbVar9[2] = 0xff;
                                  bVar7 = 0xc;
                                }
                                else {
                                  iVar6 = compare_strings(iVar11,DAT_00006914);
                                  if (iVar6 == 0) {
                                    pbVar9[2] = 0xff;
                                    bVar7 = 0xd;
                                  }
                                  else {
                                    iVar6 = compare_strings(iVar11,DAT_00006918);
                                    if (iVar6 == 0) {
                                      pbVar9[2] = 0xff;
                                      bVar7 = 0xe;
                                    }
                                    else {
                                      iVar6 = compare_strings(iVar11,DAT_0000691c);
                                      if (iVar6 == 0) {
                                        pbVar9[2] = 0xff;
                                        bVar7 = 0xf;
                                      }
                                      else {
                                        iVar6 = compare_strings(iVar11,DAT_00006920);
                                        if (iVar6 == 0) {
                                          pbVar9[2] = 0xff;
                                          bVar7 = (byte)piVar5[1] & 0xf | 0x10;
                                        }
                                        else {
                                          iVar11 = compare_strings(iVar11,DAT_00006924);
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
      return build_and_emit_escaped_crc16_framed_packet(0x1a,DAT_000068e0,0x8a);
    }
  } while( true );
}

/* ============================================================================
 * address:  0x00006930
 * name:     store_first_u16_when_length_is_3n_plus_1
 * size:     46 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_first_u16_when_length_is_3n_plus_1(byte *param_1,int param_2)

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
 * name:     set_gpio_dt_spec_0x20510_and_cache_state
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_dt_spec_0x20510_and_cache_state(undefined4 param_1)

{
  gpio_pin_set_dt(DAT_000069a0,param_1);
  *DAT_000069a4 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x000069b4
 * name:     set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(int param_1)

{
  undefined8 uVar1;
  
  gpio_pin_set_dt(DAT_000069dc,param_1);
  *DAT_000069e0 = (char)param_1;
  if (param_1 != 0) {
    uVar1 = thunk_sys_clock_tick_get();
    uVar1 = __aeabi_uldivmod((int)uVar1,(int)((ulonglong)uVar1 >> 0x20),10,0);
    *DAT_000069e4 = uVar1;
  }
  return;
}

/* ============================================================================
 * address:  0x000069e8
 * name:     read_byte_from_0x20009978
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * note:     LDRB through the literal at 0x69f0 (0x20009978); returns the
 *           zero-extended byte in r0. The NOP at 0x69ee and literal are
 *           outside this code extent.
 * ======================================================================== */

uint read_byte_from_0x20009978(void)

{
  return (uint)*(undefined1 *)0x20009978;
}

/* ============================================================================
 * address:  0x000069f4
 * name:     get_cached_sys_clock_ticks_divided_by_10
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 get_cached_sys_clock_ticks_divided_by_10(void)

{
  return *DAT_000069fc;
}

/* ============================================================================
 * address:  0x00006a00
 * name:     set_gpio_dt_spec_0x20508_and_cache_state
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_dt_spec_0x20508_and_cache_state(undefined4 param_1)

{
  gpio_pin_set_dt(DAT_00006a14,param_1);
  *DAT_00006a18 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x00006a1c
 * name:     initialize_gpio_pins_and_configure_devices
 * size:     140 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void initialize_gpio_pins_and_configure_devices(void)

{
  int iVar1;
  int iVar2;
  code *pcVar3;
  
  set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero(
      set_or_clear_bit_then_invoke_callback_with_config(DAT_00006aa8,0x20000));
  set_or_clear_bit_then_invoke_callback_with_config(DAT_00006aac,0x20000);
  gpio_pin_set_dt(DAT_00006aac,1);
  set_or_clear_bit_then_invoke_callback_with_config(DAT_00006ab0,0x20000);
  set_gpio_dt_spec_0x20510_and_cache_state(0);
  set_or_clear_bit_then_invoke_callback_with_config(DAT_00006ab4,0x20000);
  set_gpio_dt_spec_0x20508_and_cache_state(0);
  set_or_clear_bit_then_invoke_callback_with_config(DAT_00006ab8,0x10000);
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
  k_work_init(DAT_00006acc,DAT_00006ac8);
  k_work_init_delayable(DAT_00006ad4,DAT_00006ad0);
  return;
}

/* ============================================================================
 * address:  0x00006ae4
 * name:     store_input_if_less_than_7_then_call_0x162d4
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_input_if_less_than_7_then_call_0x162d4(uint param_1)

{
  undefined4 uVar1;
  
  if (param_1 < 7) {
    *DAT_00006afc = param_1;
    call_0x6c3c_with_first_arg_9_and_r0_as_4_byte_payload_return_r0(param_1);
    uVar1 = 0;
  }
  else {
    uVar1 = 0xffffffea;
  }
  return uVar1;
}

/* ============================================================================
 * address:  0x00006b48
 * name:     poll_uart_driver_and_forward_bytes_to_msgq
 * size:     106 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void poll_uart_driver_and_forward_bytes_to_msgq(int param_1)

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
    k_work_cancel(DAT_00006bb8);
    k_work_submit(DAT_00006bb8);
  }
  return;
}

/* ============================================================================
 * address:  0x00006bbc
 * name:     initialize_driver_record_and_notify_callbacks
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_driver_record_and_notify_callbacks(void)

{
  int iVar1;
  code *pcVar2;
  
  initialize_record_if_two_inputs_nonzero(DAT_00006c04,DAT_00006c00,0x100);
  k_work_init(DAT_00006c0c,DAT_00006c08);
  iVar1 = DAT_00006c10;
  tailcall_if_table_slot_2c_present(DAT_00006c10);
  invoke_nested_0x20_callback_if_nonnull(iVar1);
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
 * name:     invoke_callback_with_each_buffer_byte
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int invoke_callback_with_each_buffer_byte(undefined1 *param_1,int param_2,undefined4 param_3)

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
    (*pcVar1)(DAT_00006c38,*puVar3,param_3);
    puVar3 = puVar2;
    param_3 = extraout_r2;
  } while (puVar2 != param_1 + param_2);
  return param_2;
}

/* ============================================================================
 * address:  0x00006c3c
 * name:     build_and_emit_escaped_crc16_framed_packet
 * size:     130 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint build_and_emit_escaped_crc16_framed_packet(undefined4 param_1,undefined1 *param_2,uint param_3)

{
  uint uVar1;
  undefined1 *puVar2;
  undefined1 *puVar3;
  undefined4 local_14;
  
  if ((*DAT_00006cc0 != '\0') && (param_3 < 0xfd)) {
    local_14 = 0;
    initialize_delimited_buffer(DAT_00006cc4,&local_14,param_3,0,param_1);
    append_escaped_byte_and_return_zero(DAT_00006cc4,&local_14,param_1);
    uVar1 = update_crc16_state_with_byte(0xffff,param_1);
    if ((param_3 != 0) && (param_2 != (undefined1 *)0x0)) {
      append_escaped_byte_sequence(DAT_00006cc4,&local_14,param_2,param_3);
      puVar2 = param_2;
      do {
        puVar3 = puVar2 + 1;
        uVar1 = update_crc16_state_with_byte(uVar1,*puVar2);
        puVar2 = puVar3;
      } while (param_2 + param_3 != puVar3);
    }
    append_escaped_byte_and_return_zero(DAT_00006cc4,&local_14,uVar1 & 0xff);
    append_escaped_byte_and_return_zero(DAT_00006cc4,&local_14,(uVar1 & 0xffff) >> 8);
    append_frame_delimiter(DAT_00006cc4,&local_14);
    return (uint)invoke_callback_with_each_buffer_byte(DAT_00006cc4,local_14,0xc0);
  }
  return (uint)param_1;
}

/* ============================================================================
 * address:  0x00006cc8
 * name:     write_u8_to_0x20001216
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_u8_to_0x20001216(undefined1 param_1)

{
  *DAT_00006cd0 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00006cd4
 * name:     store_two_return_words_from_0x1629e
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_two_return_words_from_0x1629e(void)

{
  undefined8 uVar1;
  
  uVar1 = get_sys_clock_ticks_divided_by_10();
  *DAT_00006ce4 = uVar1;
  return;
}

/* ============================================================================
 * address:  0x00006ce8
 * name:     toggle_gpio13_if_elapsed_time_exceeds_threshold
 * size:     72 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void toggle_gpio13_if_elapsed_time_exceeds_threshold(void)

{
  int *piVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  
  if (*DAT_00006d30 != '\0') {
    lVar3 = get_sys_clock_ticks_divided_by_10();
    lVar4 = get_cached_sys_clock_ticks_divided_by_10();
    if ((int)(uint)((uint)(lVar3 - lVar4) < 60000) <= (int)((ulonglong)(lVar3 - lVar4) >> 0x20)) {
      iVar2 = get_sys_clock_ticks_divided_by_10();
      piVar1 = DAT_00006d34;
      if (5000 < iVar2 - *DAT_00006d34) {
        set_gpio_pin_13_and_cache_state(1);
        uVar5 = get_sys_clock_ticks_divided_by_10();
        *(undefined8 *)piVar1 = uVar5;
      }
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00006d38
 * name:     record_scaled_sys_clock_ticks_and_flag
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void record_scaled_sys_clock_ticks_and_flag(undefined1 param_1)

{
  undefined8 uVar1;
  
  uVar1 = get_sys_clock_ticks_divided_by_10();
  *DAT_00006d4c = uVar1;
  *DAT_00006d50 = param_1;
  return;
}

/* ============================================================================
 * address:  0x00006d88
 * name:     main
 * size:     442 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 main(void)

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
  k_work_submit(DAT_00006f44);
  z_impl_k_sem_take(DAT_00006f48,extraout_r1,0xffffffff,0xffffffff,in_r3);
  BOARD_BootClockPLL150M();
  SystemCoreClockUpdate();
  update_and_dispatch_indexed_flags_for_three_regions();
  return_constant_0x03050000();
  return_constant_0x03050000();
  return_constant_0x03050000();
  tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value();
  iVar4 = mount_fs_if_needed_then_get_statvfs();
  if (iVar4 == 0) {
    initialize_settings_and_restore_record_state();
  }
  initialize_driver_record_and_notify_callbacks();
  clear_indexed_state_bits_13_and_23_then_dispatch();
  initialize_gpio_pins_and_configure_devices();
  initialize_work_items_and_zero_three_regions();
  iVar4 = invoke_callback_and_test_bit18_mismatch();
  if (iVar4 != 0) {
    clear_bit0_field_and_store_0x80000();
    populate_two_indexed_u16_outputs_for_72_records();
    resolve_index_then_configure_and_enqueue_context(DAT_00006f68);
    return 0;
  }
  run_gpio_ramp_sequence_and_clamp_result();
  iVar4 = settings_registry_id2_read_verify();
  if (iVar4 == 0) {
    initialize_key_context_slots_or_log_error(DAT_00006f4c,0);
  }
  else {
    copy_bytes(DAT_00006f4c,iVar4,0x558);
    write_u8_to_0x200094b4(1);
  }
  piVar1 = DAT_00006f50;
  iVar4 = DAT_00006f4c;
  *DAT_00006f50 = DAT_00006f4c;
  clear_bit0_field_and_store_0x80000();
  log_and_configure_gpio_direction_via_vtable(1);
  z_impl_k_sleep(0x32,0);
  set_gpio_output_bit_by_index_and_cache_state(0,1);
  set_gpio_output_bit_by_index_and_cache_state(1);
  set_gpio_output_bit_by_index_and_cache_state(2,1);
  set_gpio_output_bit_by_index_and_cache_state(3,1);
  z_impl_k_sleep(200,0);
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
  build_calibration_curves_for_all_keys(DAT_00006f54,DAT_00006f58,*piVar1,0);
  distribute_correction_delta_across_calibration_curve_segment();
  iVar4 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
  if (iVar4 != 0) {
    copy_0x1710_bytes_from_0x4001680_to_0x20007d50();
    atomic_store_u32_1_to_0x20007820_retry_until_success();
    kscan_adc_init();
    do {
      z_impl_k_sleep(10,0);
      iVar4 = is_pending_slot_transition_armed();
    } while (iVar4 == 0);
    run_calibration_self_test_and_smooth_curve();
  }
  process_68_indices_via_03738();
  init_and_schedule_delayed_work();
  uVar3 = read_u8_at_0x200094fb();
  load_record_fields_into_runtime_state(uVar3);
  atomic_store_u32_0_to_0x20007820_retry_until_success();
  iVar4 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
  if ((iVar4 != 0) && (iVar4 = is_pending_slot_transition_armed(), iVar4 == 0)) {
    kscan_adc_init();
  }
  iVar4 = check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero();
  piVar1 = DAT_00006f64;
  piVar2 = DAT_00006f60;
  if (iVar4 == 0) {
    resolve_index_then_configure_and_enqueue_context(DAT_00006f5c);
    piVar1 = DAT_00006f64;
    piVar2 = DAT_00006f60;
  }
  do {
    iVar4 = is_pending_slot_transition_armed();
    if (((iVar4 != 0) && (*piVar2 == 0)) && (iVar4 = readiness_bit_if_scaled_counter_below_limit(), iVar4 != 0)) {
      binary_search_bucket_and_forward_scaled_event();
    }
    *piVar2 = (*piVar2 + 1) % 10;
    if (*piVar1 == 0) {
      set_state4_when_state3_and_field_bit3_clear();
    }
    *piVar1 = (*piVar1 + 1) % 0x1e;
    run_periodic_calibration_update_tick();
    toggle_gpio13_if_elapsed_time_exceeds_threshold();
    z_impl_k_sleep(100,0);
  } while( true );
}

/* ============================================================================
 * address:  0x00007068
 * name:     store_value_low3_and_marker7
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_value_low3_and_marker7(uint param_1)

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
 * name:     bucket_value_by_20_50_75_thresholds
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void bucket_value_by_20_50_75_thresholds(uint param_1)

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
 * name:     read_u8_at_0x20001217
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined1 read_u8_at_0x20001217(void)

{
  return *DAT_000070b0;
}

/* ============================================================================
 * address:  0x000070b4
 * name:     set_state4_when_state3_and_field_bit3_clear
 * size:     28 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_state4_when_state3_and_field_bit3_clear(void)

{
  if ((*DAT_000070d4 == '\x03') && (-1 < *(int *)(DAT_000070d0 + 0xd0) << 0x1c)) {
    *DAT_000070d4 = '\x04';
  }
  return;
}

/* ============================================================================
 * address:  0x000073b4
 * name:     register_settings_source_if_context_ready
 * size:     24 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 register_settings_source_if_context_ready(int param_1)

{
  undefined4 uVar1;
  
  if (*(int *)(param_1 + 8) == 0) {
    uVar1 = 0xffffffea;
  }
  else {
    *(undefined4 *)(param_1 + 4) = DAT_000073cc;
    settings_src_register();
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
 * name:     initialize_0x20007578_from_literals_return_r0
 * size:     12 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

unsigned int initialize_0x20007578_from_literals_return_r0(void)

{
  return write_r0_r1_r2_r3_low_byte_to_0x20007578_return_r0(
      DAT_00007400,DAT_000073fc,DAT_000073f8,1);
}

/* ============================================================================
 * address:  0x00007404
 * name:     register_storage_backend_and_ensure_path_directories
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int register_storage_backend_and_ensure_path_directories(void)

{
  int iVar1;
  int iVar3;
  
  iVar3 = DAT_0000742c;
  iVar1 = register_settings_source_if_context_ready(DAT_0000742c);
  if ((iVar1 != 0) || (iVar1 = storage_backend_register_vtable(iVar3), iVar1 != 0)) {
    return iVar1;
  }
  initialize_0x20007578_from_literals_return_r0();
  return stat_and_create_missing_directory_prefixes(*(char **)(iVar3 + 8));
}

/* ============================================================================
 * address:  0x00007430
 * name:     poll_event_queue_and_dispatch_timestamped_record
 * size:     126 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void poll_event_queue_and_dispatch_timestamped_record(void)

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
      uVar7 = thunk_sys_clock_tick_get();
      uVar7 = __aeabi_uldivmod((int)uVar7,(int)((ulonglong)uVar7 >> 0x20),10,0);
      local_20 = uVar7;
      build_tagged_record_and_dispatch_to_0x16c38_variant_b(local_30,local_2c,local_28,uStack_24,uVar7);
      dispatch_code_4_minus_param_with_packed_args(*(char *)(iVar4 + iVar6) + '\x01',bVar1);
    }
  }
  return;
}

/* ============================================================================
 * address:  0x00007520
 * name:     store_u32_0x20006428_to_output_return_0x44
 * size:     8 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 store_u32_0x20006428_to_output_return_0x44(undefined4 *param_1)

{
  *param_1 = DAT_00007528;
  return 0x44;
}

/* ============================================================================
 * address:  0x0000752c
 * name:     check_global_value_matches_0x20878
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 check_global_value_matches_0x20878(void)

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
 * name:     check_byte_sign_then_compare_against_global_value
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 check_byte_sign_then_compare_against_global_value(void)

{
  byte bVar1;
  undefined4 uVar2;
  uint extraout_r1;
  
  if (*DAT_00007568 < '\0') {
    uVar2 = 0;
  }
  else {
    bVar1 = check_global_value_matches_0x20878();
    uVar2 = 0;
    if (bVar1 != extraout_r1) {
      uVar2 = 1;
    }
  }
  return uVar2;
}

/* ============================================================================
 * address:  0x0000756c
 * name:     write_global_status_byte_to_kv_0x236aa
 * size:     26 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void write_global_status_byte_to_kv_0x236aa(void)

{
  undefined1 local_5;

  local_5 = check_global_value_matches_0x20878();
  storage_kv_write_dispatch(0x236aa,&local_5,1);
  return;
}

/* ============================================================================
 * address:  0x0000758c
 * name:     replace_global_pointer_0x20006548_with_0x20878
 * size:     110 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int replace_global_pointer_0x20006548_with_0x20878(void *param_1)

{
  int iVar1;
  void *pvVar2;
  void *pvVar3;
  void *pvVar4;
  code *pcVar5;
  uint extraout_r1_at_old_hook;
  uint extraout_r2_at_old_hook;
  uint extraout_r2_after_release;
  uint extraout_r1_after_first_new_hook;
  uint extraout_r2_after_first_new_hook;

  if (param_1 == (void *)0x0) {
    return -0x13;
  }
  pvVar2 = *(void **)0x20006548;
  if (pvVar2 == param_1) {
    return 0;
  }
  if (pvVar2 != (void *)0x0) {
    pvVar3 = *(void **)((int)pvVar2 + 8);
    if (pvVar3 != (void *)0x0) {
      pvVar4 = *(void **)((int)pvVar3 + 8);
      pcVar5 = *(code **)((int)pvVar4 + 4);
      if (pcVar5 != (code *)0x0) {
        (*pcVar5)(pvVar3,extraout_r1_at_old_hook,extraout_r2_at_old_hook);
      }
      pvVar2 = *(void **)0x20006548;
      pvVar3 = *(void **)((int)pvVar2 + 8);
      clear_flag_bit2_and_follow_chain_until_unset_or_check_fails((int)pvVar3);
    }
  }
  iVar1 = write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22(
              0,(param_1 == (void *)0x20878) ? 0 : 0xed,0x44,(unsigned int *)0x20006428);
  if (iVar1 < 0) {
    return iVar1;
  }
  pvVar3 = *(void **)((int)param_1 + 8);
  *(void **)0x20006548 = param_1;
  if (pvVar3 == (void *)0x0) {
    return 0;
  }
  iVar1 = release_reference_chain_recursively_and_run_callback_or_schedule_work((int)pvVar3);
  if (iVar1 < 0) {
    return iVar1;
  }
  pvVar2 = *(void **)0x20006548;
  pvVar3 = *(void **)((int)pvVar2 + 8);
  pvVar4 = *(void **)((int)pvVar3 + 8);
  pcVar5 = *(code **)pvVar4;
  (*pcVar5)(pvVar3,0x74bd,extraout_r2_after_release);
  pvVar2 = *(void **)0x20006548;
  pvVar3 = *(void **)((int)pvVar2 + 8);
  pvVar4 = *(void **)((int)pvVar3 + 8);
  pcVar5 = *(code **)((int)pvVar4 + 8);
  if (pcVar5 != (code *)0x0) {
    (*pcVar5)(pvVar3,extraout_r1_after_first_new_hook,extraout_r2_after_first_new_hook);
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000760c
 * name:     initialize_global_state_if_argument_is_zero
 * size:     32 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int initialize_global_state_if_argument_is_zero(int param_1)

{
  int iVar1;

  if (param_1 != 0) {
    return -0x16;
  }
  iVar1 = replace_global_pointer_0x20006548_with_0x20878((void *)0x20878);
  if (iVar1 >= 0) {
    FUN_000074f4(0);
  }
  return iVar1;
}

/* ============================================================================
 * address:  0x00007630
 * name:     handle_selected_setting_exact_name_match
 * size:     60 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code compares the supplied settings name with the literal "selected".
 * It skips names with a parsed slash-suffix, returns -22 when the mode is not
 * 1, otherwise calls the supplied callback with (param_4, 0x20001218, 1).
 * When that callback returns positive, the byte at 0x20001218 is passed to
 * initialize_global_state_if_argument_is_zero and its return is propagated.
 * A Thumb-tagged word at file offset 0x1e6b0 references this entry; this is
 * evidence of a pointer reference only, not proof of registration or dispatch. */

undefined4 handle_selected_setting_exact_name_match
              (char *param_1,int param_2,code *param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 *puVar2;

  puVar2 = (undefined4 *)0x0;
  iVar1 = settings_name_steq(param_1,(int)"selected",&puVar2);
  if (iVar1 == 0) {
    return 0;
  }
  if (puVar2 != (undefined4 *)0x0) {
    return 0;
  }
  if (param_2 != 1) {
    return -0x16;
  }
  iVar1 = (*param_3)(param_4,0x20001218,1);
  if (iVar1 < 1) {
    return 0;
  }
  return initialize_global_state_if_argument_is_zero(*(undefined1 *)0x20001218);
}

/* ============================================================================
 * address:  0x00007674
 * name:     load_0x20878_literal_and_tailcall_758c
 * size:     6 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

int load_0x20878_literal_and_tailcall_758c(void)

{
  return replace_global_pointer_0x20006548_with_0x20878((void *)0x20878);
}

/* ============================================================================
 * address:  0x00007680
 * name:     zero_fill_0x20006428_table_init_work_and_tailcall_7674
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code initializes a work item at 0x20006538 with handler 0x7431, then
 * calls test_context_offset14_atomic_bit3(0x1e5f0); if that result is
 * nonzero, it calls set_or_clear_context_offset14_atomic_bit4(0x1e5f0,1).
 * Afterward it zero-fills 68 words starting at 0x20006428 (the same base
 * address indexed by
 * write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22
 * in a different call context) before tail-calling 0x7674. The handler
 * literal 0x7431 is not inferred here. */

int zero_fill_0x20006428_table_init_work_and_tailcall_7674(void)

{
  uint uVar1;
  undefined4 *puVar2;

  k_work_init((void *)0x20006538,(code *)0x7431);
  if (test_context_offset14_atomic_bit3((int)(void *)0x1e5f0) != 0) {
    set_or_clear_context_offset14_atomic_bit4((int)(void *)0x1e5f0,1);
  }
  puVar2 = (undefined4 *)0x20006428;
  for (uVar1 = 0; uVar1 < 0x44; uVar1 = uVar1 + 1) {
    *puVar2 = 0;
    puVar2 = puVar2 + 1;
  }
  return load_0x20878_literal_and_tailcall_758c();
}

/* ============================================================================
 * address:  0x0000772c
 * name:     serialize_table_entries_as_nested_messages
 * size:     108 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 serialize_table_entries_as_nested_messages(undefined4 param_1,undefined4 param_2,int *param_3)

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
    iVar2 = write_mapped_u16_field_as_varint(param_1,param_2);
    if (iVar2 == 0) break;
    fill_bytes_with_value(&local_3c,0,0x1c);
    local_3c = (int)*(short *)(iVar6 + uVar3 * 8);
    local_38 = (int)*(short *)(iVar4 + 2);
    local_34 = (int)*(short *)(iVar4 + 4);
    local_30 = (int)*(short *)(iVar4 + 6);
    iVar2 = write_length_prefixed_nested_message(param_1,uVar1,&local_3c);
    if (iVar2 == 0) {
      return 0;
    }
    uVar3 = uVar3 + 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x0000779c
 * name:     write_table_entry_name_field_via_12b_stride_lookup
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int write_table_entry_name_field_via_12b_stride_lookup(undefined4 param_1,undefined4 param_2,undefined4 *param_3,int param_4)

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
    piVar3 = (int *)get_indexed_table_entry_address_12b_stride(uVar1,uVar5 & 0xff);
    local_2c = 0;
    local_28 = (undefined4 *)0x0;
    local_24 = 0;
    if ((piVar3 != (int *)0x0) && (*piVar3 != 0)) {
      local_2c = lookup_valid_entry_word_by_name();
      local_28 = (undefined4 *)piVar3[1];
      local_24 = piVar3[2];
    }
    iVar4 = write_mapped_u16_field_as_varint(param_1,param_2);
    if ((iVar4 == 0) || (iVar4 = write_length_prefixed_nested_message(param_1,uVar2,&local_2c), iVar4 == 0)) break;
    uVar5 = uVar5 + 1;
    if (uVar5 == 0x44) {
      return iVar4;
    }
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007ca0
 * name:     build_selected_setting_status_record_and_emit_telemetry
 * size:     132 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code builds a 20-byte local metadata block (leading u16=1, then a
 * zeroed region whose low word is overwritten with the literal 0x76c1 and
 * passed to initialize_keymap_root_callback_metadata), compares the status
 * byte returned by check_global_value_matches_0x20878 against the byte at
 * *param_2+12; on mismatch it calls initialize_global_state_if_argument_is_zero
 * with the residual r0 from the metadata call (an extraout_r0 pattern, not an
 * explicitly set argument) and, on a negative result, marks the metadata
 * block's error flag. It then emits a tagged record via dispatch_tagged_event_0x22208 using
 * the literal tag 0x10005 and a second 8-byte local block, zero-fills bytes
 * [2,0x30) of the output object, writes fixed header fields 1/5/7 at offsets
 * 0/8/12, and copies the 20-byte metadata block into the output object at
 * offset 16. The roles of the 0x76c1 callback value and the emitted record
 * are not inferred beyond this raw data flow. */

int build_selected_setting_status_record_and_emit_telemetry(int *param_1,uint *param_2)

{
  uint uVar1;
  int iVar2;
  undefined4 extraout_r0;
  undefined1 local_30 [8];
  undefined1 local_28;
  undefined4 local_27;
  undefined2 local_23;
  undefined2 local_1e;
  undefined4 local_1c;
  undefined4 local_18;
  undefined2 local_14;

  local_1e = 0;
  local_1c = 0;
  local_18 = 0;
  local_14 = 0;
  local_1e = 1;
  local_1c = 0x76c1;
  initialize_keymap_root_callback_metadata(&local_1c);
  uVar1 = (uint)(byte)param_2[3];
  if ((byte)check_global_value_matches_0x20878() != uVar1) {
    iVar2 = initialize_global_state_if_argument_is_zero(extraout_r0);
    if (iVar2 < 0) {
      local_1e = 2;
    }
    local_28 = 1;
    local_27 = 0x10005;
    if (iVar2 < 0) {
      *(byte *)&local_1c = 1;
    }
    dispatch_tagged_event_0x22208(0x10005,local_30);
  }
  fill_bytes_with_value((undefined4 *)(param_1 + 2),0,0x2e);
  *(undefined2 *)param_1 = 1;
  *(undefined2 *)((int)param_1 + 8) = 5;
  *(undefined2 *)((int)param_1 + 12) = 7;
  *(undefined4 *)((int)param_1 + 16) = local_1c;
  *(undefined4 *)((int)param_1 + 20) = local_18;
  *(undefined2 *)((int)param_1 + 24) = local_14;
  *(undefined2 *)((int)param_1 + 26) = local_1e;
  return 0;
}

/* ============================================================================
 * address:  0x00007d2c
 * name:     build_keymap_metadata_status_record
 * size:     58 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code builds a 16-byte local metadata block (leading word 0x76c1,
 * second word 0, trailing two words left to the callee), passes its address
 * to the already-cataloged initialize_keymap_root_callback_metadata, then
 * zero-fills bytes [2,0x30) of the output object, writes fixed header
 * fields 1/5/1 at offsets 0/8/12, and copies the 16-byte metadata block into
 * the output object at offset 16. This mirrors the metadata construction in
 * build_selected_setting_status_record_and_emit_telemetry but omits that
 * function's status comparison and telemetry emission. */

int build_keymap_metadata_status_record(int *param_1)

{
  undefined4 local_10;
  undefined4 local_c;
  undefined4 local_8;
  undefined4 local_4;

  local_10 = 0x76c1;
  local_c = 0;
  initialize_keymap_root_callback_metadata(&local_10);
  fill_bytes_with_value((undefined4 *)(param_1 + 2),0,0x2e);
  *(undefined2 *)param_1 = 1;
  *(undefined2 *)((int)param_1 + 8) = 5;
  *(undefined2 *)((int)param_1 + 12) = 1;
  *(undefined4 *)((int)param_1 + 16) = local_10;
  *(undefined4 *)((int)param_1 + 20) = local_c;
  *(undefined4 *)((int)param_1 + 24) = local_8;
  *(undefined4 *)((int)param_1 + 28) = local_4;
  return (int)param_1;
}

/* ============================================================================
 * address:  0x00007d6c
 * name:     wait_for_kscan_stop_then_flush_keymap_bindings_and_emit_action_table
 * size:     164 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code: if is_pending_slot_transition_armed() is false, proceeds
 * directly; otherwise it calls process_pending_slot_transition_and_sleep,
 * records a start tick via thunk_sys_clock_tick_get/__aeabi_uldivmod(.,.,10,0),
 * and loops calling is_pending_slot_transition_armed again. Each loop
 * iteration re-checks elapsed time (same tick/__aeabi_uldivmod conversion) and
 * aborts with the "Timeout waiting for kscan to stop" / "Failed to stop
 * kscan, aborting settings" messages (string literals confirmed at
 * 0x22e58/0x22e7a) once elapsed exceeds 100 time units; otherwise it calls
 * z_impl_k_sleep(10,0) and retries. Once no longer armed, it calls
 * validate_binding_flags_and_slot_pairs, write_global_status_byte_to_kv_0x236aa,
 * keymap_flush_dirty_bindings, and dispatch_tagged_event_0x22208 with tag 0x10005 and a
 * status byte. If validate_binding_flags_and_slot_pairs returned nonzero, it
 * emits four action-table records via build_and_emit_68_action_codes_for_selector
 * for selectors 0..3. The function tail-calls clear_second_pending_flag_and_release_paired_slots only when it
 * reaches this point after the timeout-free wait loop (i.e. the initial
 * armed-check was true); otherwise it returns normally. */

void wait_for_kscan_stop_then_flush_keymap_bindings_and_emit_action_table(void)

{
  undefined4 uVar1;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined8 uVar5;
  undefined1 local_c;
  int local_10;
  int local_14;
  undefined1 local_18;

  local_10 = is_pending_slot_transition_armed();
  if (local_10 != 0) {
    process_pending_slot_transition_and_sleep();
    uVar5 = thunk_sys_clock_tick_get();
    uVar5 = __aeabi_uldivmod((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),10,0);
    iVar3 = (int)uVar5;
    iVar4 = (int)((ulonglong)uVar5 >> 0x20);
    while (is_pending_slot_transition_armed() != 0) {
      uVar5 = thunk_sys_clock_tick_get();
      uVar5 = __aeabi_uldivmod((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),10,0);
      uVar2 = (uint)uVar5 - iVar3;
      if (100 < (int)uVar2) {
        write_c_string_and_lf_via_callback(0x22e58);
        return write_c_string_and_lf_via_callback(0x22e7a);
      }
      z_impl_k_sleep(10,0);
    }
  }
  local_14 = validate_binding_flags_and_slot_pairs();
  local_18 = 0;
  write_global_status_byte_to_kv_0x236aa();
  keymap_flush_dirty_bindings();
  local_c = local_18;
  uVar1 = (undefined4)0x10005;
  dispatch_tagged_event_0x22208(0x10005,uVar1);
  if (local_14 != 0) {
    for (local_18 = 0; local_18 < 4; local_18 = local_18 + 1) {
      local_c = local_18;
      build_and_emit_68_action_codes_for_selector(&local_c,1);
    }
  }
  if (local_10 == 0) {
    return;
  }
  clear_second_pending_flag_and_release_paired_slots();
  return;
}

/* ============================================================================
 * address:  0x00007e1c
 * name:     store_r1_byte_to_0x20001219
 * size:     6 bytes
 * thunk:    true
 * status:   ok
 * ======================================================================== */

/* Distinct from the existing store_byte_to_0x20001219 (which stores its r0
 * argument); this raw entry stores the byte passed in r1 instead. */

void store_r1_byte_to_0x20001219(undefined4 param_1,byte param_2)

{
  *(byte *)0x20001219 = param_2;
  return;
}

/* ============================================================================
 * address:  0x00007e28
 * name:     resolve_keymap_table_address_and_stride_by_selector
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* Raw code reads a u16 "kind" field at *(param_2+2); if its high byte is not
 * 0x01, returns -0x85. Otherwise it dispatches on the low byte: 1 selects
 * between the already-cataloged expand_scan_code_masks_to_indices (stride 8)
 * and return_address_0x20001228 (stride 0x10), chosen by the mode byte at
 * the shared global 0x20001219; 2 selects return_address_0x2000121b
 * (stride 0xd); any other value returns -0x16. On a selected path, the
 * sub-call's return value is stored through param_4 and the stride through
 * param_3, and the function returns 0. */

int resolve_keymap_table_address_and_stride_by_selector
              (undefined4 param_1,ushort *param_2,int *param_3,int *param_4)

{
  byte bVar1;
  undefined4 uVar2;

  if ((param_2[1] & 0xff00) != 0x100) {
    return -0x85;
  }
  bVar1 = (byte)param_2[1];
  if (bVar1 == 1) {
    if (*(byte *)0x20001219 == 1) {
      uVar2 = return_address_0x20001228();
      *param_3 = 0x10;
    }
    else {
      uVar2 = (undefined4)expand_scan_code_masks_to_indices();
      *param_3 = 8;
    }
  }
  else {
    if (bVar1 != 2) {
      return -0x16;
    }
    uVar2 = return_address_0x2000121b();
    *param_3 = 0xd;
  }
  *param_4 = (int)uVar2;
  return 0;
}

/* ============================================================================
 * address:  0x00007e7c
 * name:     bind_device_and_initialize_nested_fields
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 bind_device_and_initialize_nested_fields(void)

{
  int *piVar1;
  int iVar2;
  undefined4 uVar3;
  
  iVar2 = device_get_binding(DAT_00007eac);
  piVar1 = DAT_00007eb0;
  *DAT_00007eb0 = iVar2;
  if (iVar2 == 0) {
    uVar3 = 0xffffffea;
  }
  else {
    enqueue_request_record(iVar2,DAT_00007eb8,0x98,DAT_00007eb4);
    store_byte_at_nested_pointer_offset_7(*piVar1,1);
    copy_nested_u16_to_bytes_at_16(*piVar1);
    uVar3 = 0;
  }
  return uVar3;
}

/* ============================================================================
 * address:  0x00007ec8
 * name:     store_byte_to_0x20001219
 * size:     6 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void store_byte_to_0x20001219(undefined4 param_1)

{
  *(byte *)0x20001219 = (byte)param_1;
  return;
}

/* ============================================================================
 * address:  0x00007ed4
 * name:     handle_mode_transition_with_semaphore_guard
 * size:     170 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int handle_mode_transition_with_semaphore_guard(undefined4 param_1,undefined4 param_2,int param_3)

{
  byte *pbVar1;
  int iVar2;
  undefined4 extraout_r1;
  undefined4 uVar3;
  undefined4 unaff_r4;
  undefined4 unaff_lr;
  undefined8 uVar4;
  
  uVar4 = read_u8_at_0x2000123a();
  pbVar1 = DAT_00007f50;
  uVar3 = (undefined4)((ulonglong)uVar4 >> 0x20);
  iVar2 = (int)uVar4;
  if (((*DAT_00007f50 & 0xfb) == 1) && ((iVar2 == 6 || (iVar2 == 3)))) {
    zero_15_bytes_at_0x20001229();
    clear_three_word_global_state();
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
    z_impl_k_sem_give(DAT_00007f54);
    return -0xb;
  }
  iVar2 = call_0x17c4c_with_byte_if_flags_allow(*DAT_00007f58,param_1,param_2,0);
  if (iVar2 != 0) {
    z_impl_k_sem_give(DAT_00007f54);
    return iVar2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007fa8
 * name:     compute_crc16_for_each_table_entry
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 compute_crc16_for_each_table_entry(void)

{
  undefined4 *puVar1;
  undefined2 uVar2;
  undefined4 uVar3;
  undefined4 *puVar4;
  undefined4 uVar5;
  
  puVar1 = DAT_00007fdc;
  for (puVar4 = DAT_00007fd8; puVar4 < puVar1; puVar4 = puVar4 + 2) {
    uVar5 = *(undefined4 *)*puVar4;
    uVar3 = string_length(uVar5);
    uVar2 = crc16_reflect(0xa001,0xffff,uVar5,uVar3);
    *(undefined2 *)(puVar4 + 1) = uVar2;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00007fe0
 * name:     find_storage_device_by_pointer_or_name
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 * find_storage_device_by_pointer_or_name(char *param_1)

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
        iVar2 = compare_strings(*puVar3,param_1);
        if (iVar2 == 0) {
          return puVar3;
        }
      }
    }
  }
  return (undefined4 *)0x0;
}

