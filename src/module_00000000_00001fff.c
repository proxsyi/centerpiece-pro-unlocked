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
 * (bucket 0x00000000-0x00001fff). */

/* ============================================================================
 * address:  0x00000138
 * name:     __aeabi_dsub
 * size:     4 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_dsub: libgcc soft-fp double subtract -- exact 634B byte match, research/zmk-zephyr-library-matching-2026-12-02.md */
ulonglong __aeabi_dsub(uint param_1,uint param_2,uint param_3,uint param_4)

{
  int iVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  bool bVar13;
  bool bVar14;
  
  uVar5 = param_4 ^ 0x80000000;
  uVar8 = param_2 << 1;
  bVar13 = ((param_2 ^ uVar5) & 0x7fffffff) == 0;
  bVar14 = bVar13 && param_1 == param_3;
  if (!bVar13 || param_1 != param_3) {
    bVar14 = uVar8 == 0 && param_1 == 0;
  }
  if (!bVar14) {
    bVar14 = param_4 << 1 == 0 && param_3 == 0;
  }
  iVar7 = (int)uVar8 >> 0x15;
  if (!bVar14) {
    bVar14 = iVar7 == -1;
  }
  iVar1 = (int)(param_4 << 1) >> 0x15;
  if (!bVar14) {
    bVar14 = iVar1 == -1;
  }
  if (bVar14) {
    if (iVar7 == -1 || iVar1 == -1) {
      uVar8 = param_3;
      uVar11 = uVar5;
      if (iVar7 == -1) {
        uVar8 = param_1;
        uVar11 = param_2;
      }
      if (iVar7 != -1 || iVar1 != -1) {
        param_3 = uVar8;
        uVar5 = uVar11;
      }
      bVar14 = (uVar11 & 0xfffff) == 0;
      bVar13 = uVar8 == 0 && bVar14;
      if (uVar8 == 0 && bVar14) {
        bVar13 = param_3 == 0 && (uVar5 & 0xfffff) == 0;
      }
      if (!bVar13 || uVar11 != uVar5) {
        uVar11 = uVar11 | 0x80000;
      }
      return CONCAT44(uVar11,uVar8);
    }
    if (((param_2 ^ uVar5) & 0x7fffffff) != 0 || param_1 != param_3) {
      if (uVar8 == 0 && param_1 == 0) {
        param_1 = param_3;
        param_2 = uVar5;
      }
      return CONCAT44(param_2,param_1);
    }
    if (param_2 != uVar5) {
      return 0;
    }
    if ((param_2 & 0x7fffffff) >> 0x14 == 0) {
      bVar14 = (param_1 & 0x80000000) != 0;
      uVar5 = param_2 * 2 + (uint)bVar14;
      if (CARRY4(param_2,param_2) || CARRY4(param_2 * 2,(uint)bVar14)) {
        uVar5 = uVar5 | 0x80000000;
      }
      return CONCAT44(uVar5,param_1 << 1);
    }
    if (uVar8 < 0xffc00000) {
      return CONCAT44(param_2 + 0x100000,param_1);
    }
    param_2 = param_2 & 0x80000000;
LAB_0000037c:
    return (ulonglong)(param_2 | 0x7ff00000) << 0x20;
  }
  uVar9 = (param_2 & 0x7fffffff) >> 0x14;
  uVar8 = (uVar5 & 0x7fffffff) >> 0x14;
  uVar11 = uVar8 - uVar9;
  bVar14 = uVar11 != 0;
  if (uVar8 < uVar9) {
    uVar11 = -uVar11;
  }
  uVar10 = param_1;
  uVar6 = param_2;
  if (bVar14 && uVar9 <= uVar8) {
    uVar9 = uVar9 + uVar11;
    uVar10 = param_3;
    uVar6 = uVar5;
    param_3 = param_1;
    uVar5 = param_2;
  }
  if (0x36 < uVar11) {
    return CONCAT44(uVar6,uVar10);
  }
  uVar8 = uVar6 & 0xfffff | 0x100000;
  if ((uVar6 & 0x80000000) != 0) {
    bVar14 = uVar10 != 0;
    uVar10 = -uVar10;
    uVar8 = -uVar8 - (uint)bVar14;
  }
  uVar6 = uVar5 & 0xfffff | 0x100000;
  if ((uVar5 & 0x80000000) != 0) {
    bVar14 = param_3 != 0;
    param_3 = -param_3;
    uVar6 = -uVar6 - (uint)bVar14;
  }
  if (uVar9 == uVar11) {
    uVar6 = uVar6 ^ 0x100000;
    if (uVar9 == 0) {
      uVar8 = uVar8 ^ 0x100000;
      uVar9 = 1;
    }
    else {
      uVar11 = uVar11 - 1;
    }
  }
  uVar5 = -uVar11 + 0x20;
  if ((int)uVar11 < 0x21) {
    uVar12 = param_3 << (uVar5 & 0xff);
    param_3 = param_3 >> (uVar11 & 0xff);
    uVar3 = uVar10 + param_3;
    uVar4 = uVar6 << (uVar5 & 0xff);
    uVar5 = uVar3 + uVar4;
    uVar8 = uVar8 + CARRY4(uVar10,param_3) + ((int)uVar6 >> (uVar11 & 0xff)) +
            (uint)CARRY4(uVar3,uVar4);
  }
  else {
    uVar12 = uVar6 << (-uVar11 + 0x40 & 0xff);
    if (param_3 != 0) {
      uVar12 = uVar12 | 2;
    }
    uVar6 = (int)uVar6 >> (uVar11 - 0x20 & 0xff);
    uVar5 = uVar10 + uVar6;
    uVar8 = uVar8 + ((int)uVar6 >> 0x1f) + (uint)CARRY4(uVar10,uVar6);
  }
  param_2 = uVar8 & 0x80000000;
  uVar11 = uVar8;
  if ((int)uVar8 < 0) {
    bVar14 = uVar12 == 0;
    uVar12 = -uVar12;
    uVar11 = -uVar5;
    uVar5 = -(uint)!bVar14 - uVar5;
    uVar11 = -(uint)(bVar14 <= uVar11) - uVar8;
  }
  if (0xfffff < uVar11) {
    uVar10 = uVar9 - 1;
    if (0x1fffff < uVar11) {
      uVar8 = uVar11 & 1;
      uVar11 = uVar11 >> 1;
      bVar2 = (byte)uVar5;
      uVar5 = (uint)(uVar8 != 0) << 0x1f | uVar5 >> 1;
      uVar12 = (uint)(bVar2 & 1) << 0x1f | uVar12 >> 1;
      uVar10 = uVar9;
      if (0xffbfffff < uVar9 * 0x200000) goto LAB_0000037c;
    }
LAB_00000248:
    bVar14 = 0x7fffffff < uVar12;
    if (uVar12 == 0x80000000) {
      bVar14 = (uVar5 & 1) != 0;
    }
    return CONCAT44(uVar11 + uVar10 * 0x100000 + (uint)CARRY4(uVar5,(uint)bVar14) | param_2,
                    uVar5 + bVar14);
  }
  bVar13 = (uVar12 & 0x80000000) != 0;
  uVar12 = uVar12 << 1;
  uVar10 = uVar5 * 2;
  bVar14 = CARRY4(uVar5,uVar5);
  uVar5 = uVar5 * 2 + (uint)bVar13;
  uVar11 = uVar11 * 2 + (uint)(bVar14 || CARRY4(uVar10,(uint)bVar13));
  uVar10 = uVar9 - 2;
  if (uVar9 - 1 != 0 && 0xfffff < uVar11) goto LAB_00000248;
  uVar6 = uVar5;
  uVar9 = uVar11;
  if (uVar11 == 0) {
    uVar6 = 0;
    uVar9 = uVar5;
  }
  iVar7 = LZCOUNT(uVar9);
  if (uVar11 == 0) {
    iVar7 = iVar7 + 0x20;
  }
  uVar4 = iVar7 - 0xb;
  bVar13 = SBORROW4(uVar4,0x20);
  uVar3 = iVar7 - 0x2b;
  bVar14 = uVar3 == 0;
  uVar5 = uVar3;
  uVar11 = uVar3;
  if ((int)uVar4 < 0x20) {
    bVar13 = SCARRY4(uVar3,0xc);
    uVar11 = iVar7 - 0x1f;
    bVar14 = uVar11 == 0;
    uVar5 = uVar4;
    if (!bVar14 && -0xd < (int)uVar3) {
      uVar6 = uVar9 << (uVar4 & 0xff);
      uVar9 = uVar9 >> (0xc - uVar11 & 0xff);
      goto LAB_000002c0;
    }
  }
  if (bVar14 || (int)uVar11 < 0 != bVar13) {
    uVar12 = 0x20 - uVar5;
  }
  uVar9 = uVar9 << (uVar5 & 0xff);
  if (bVar14 || (int)uVar11 < 0 != bVar13) {
    uVar9 = uVar9 | uVar6 >> (uVar12 & 0xff);
    uVar6 = uVar6 << (uVar5 & 0xff);
  }
LAB_000002c0:
  if ((int)uVar4 <= (int)uVar10) {
    return CONCAT44(uVar9 + (uVar10 - uVar4) * 0x100000 | param_2,uVar6);
  }
  uVar5 = ~(uVar10 - uVar4);
  if ((int)uVar5 < 0x1f) {
    if (uVar5 - 0x13 != 0 && -0xd < (int)(uVar5 - 0x1f)) {
      uVar5 = 0xc - (uVar5 - 0x13);
      return CONCAT44(uVar8,uVar6 >> (0x20 - uVar5 & 0xff) | uVar9 << (uVar5 & 0xff)) &
             0x80000000ffffffff;
    }
    uVar5 = uVar5 + 1;
    return CONCAT44(param_2 | uVar9 >> (uVar5 & 0xff),
                    uVar6 >> (uVar5 & 0xff) | uVar9 << (0x20 - uVar5 & 0xff));
  }
  return CONCAT44(uVar8,uVar9 >> (uVar5 - 0x1f & 0xff)) & 0x80000000ffffffff;
}

/* ============================================================================
 * address:  0x0000013c
 * name:     __aeabi_dadd
 * size:     630 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_dadd: libgcc soft-fp double add -- exact 630B byte match, same report */
ulonglong __aeabi_dadd(uint param_1,uint param_2,uint param_3,uint param_4)

{
  int iVar1;
  byte bVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  bool bVar13;
  bool bVar14;
  
  uVar7 = param_2 << 1;
  bVar13 = ((param_2 ^ param_4) & 0x7fffffff) == 0;
  bVar14 = bVar13 && param_1 == param_3;
  if (!bVar13 || param_1 != param_3) {
    bVar14 = uVar7 == 0 && param_1 == 0;
  }
  if (!bVar14) {
    bVar14 = param_4 << 1 == 0 && param_3 == 0;
  }
  iVar6 = (int)uVar7 >> 0x15;
  if (!bVar14) {
    bVar14 = iVar6 == -1;
  }
  iVar1 = (int)(param_4 << 1) >> 0x15;
  if (!bVar14) {
    bVar14 = iVar1 == -1;
  }
  if (bVar14) {
    if (iVar6 == -1 || iVar1 == -1) {
      uVar7 = param_3;
      uVar10 = param_4;
      if (iVar6 == -1) {
        uVar7 = param_1;
        uVar10 = param_2;
      }
      if (iVar6 != -1 || iVar1 != -1) {
        param_3 = uVar7;
        param_4 = uVar10;
      }
      bVar14 = (uVar10 & 0xfffff) == 0;
      bVar13 = uVar7 == 0 && bVar14;
      if (uVar7 == 0 && bVar14) {
        bVar13 = param_3 == 0 && (param_4 & 0xfffff) == 0;
      }
      if (!bVar13 || uVar10 != param_4) {
        uVar10 = uVar10 | 0x80000;
      }
      return CONCAT44(uVar10,uVar7);
    }
    if (((param_2 ^ param_4) & 0x7fffffff) != 0 || param_1 != param_3) {
      if (uVar7 == 0 && param_1 == 0) {
        param_1 = param_3;
        param_2 = param_4;
      }
      return CONCAT44(param_2,param_1);
    }
    if (param_2 != param_4) {
      return 0;
    }
    if ((param_2 & 0x7fffffff) >> 0x14 == 0) {
      bVar14 = (param_1 & 0x80000000) != 0;
      uVar7 = param_2 * 2 + (uint)bVar14;
      if (CARRY4(param_2,param_2) || CARRY4(param_2 * 2,(uint)bVar14)) {
        uVar7 = uVar7 | 0x80000000;
      }
      return CONCAT44(uVar7,param_1 << 1);
    }
    if (uVar7 < 0xffc00000) {
      return CONCAT44(param_2 + 0x100000,param_1);
    }
    param_2 = param_2 & 0x80000000;
LAB_0000037c:
    return (ulonglong)(param_2 | 0x7ff00000) << 0x20;
  }
  uVar8 = (param_2 & 0x7fffffff) >> 0x14;
  uVar7 = (param_4 & 0x7fffffff) >> 0x14;
  uVar10 = uVar7 - uVar8;
  bVar14 = uVar10 != 0;
  if (uVar7 < uVar8) {
    uVar10 = -uVar10;
  }
  uVar9 = param_1;
  uVar5 = param_2;
  if (bVar14 && uVar8 <= uVar7) {
    uVar8 = uVar8 + uVar10;
    uVar9 = param_3;
    uVar5 = param_4;
    param_3 = param_1;
    param_4 = param_2;
  }
  if (0x36 < uVar10) {
    return CONCAT44(uVar5,uVar9);
  }
  uVar7 = uVar5 & 0xfffff | 0x100000;
  if ((uVar5 & 0x80000000) != 0) {
    bVar14 = uVar9 != 0;
    uVar9 = -uVar9;
    uVar7 = -uVar7 - (uint)bVar14;
  }
  uVar5 = param_4 & 0xfffff | 0x100000;
  if ((param_4 & 0x80000000) != 0) {
    bVar14 = param_3 != 0;
    param_3 = -param_3;
    uVar5 = -uVar5 - (uint)bVar14;
  }
  if (uVar8 == uVar10) {
    uVar5 = uVar5 ^ 0x100000;
    if (uVar8 == 0) {
      uVar7 = uVar7 ^ 0x100000;
      uVar8 = 1;
    }
    else {
      uVar10 = uVar10 - 1;
    }
  }
  uVar12 = -uVar10 + 0x20;
  if ((int)uVar10 < 0x21) {
    uVar11 = param_3 << (uVar12 & 0xff);
    param_3 = param_3 >> (uVar10 & 0xff);
    uVar3 = uVar9 + param_3;
    uVar4 = uVar5 << (uVar12 & 0xff);
    uVar12 = uVar3 + uVar4;
    uVar7 = uVar7 + CARRY4(uVar9,param_3) + ((int)uVar5 >> (uVar10 & 0xff)) +
            (uint)CARRY4(uVar3,uVar4);
  }
  else {
    uVar11 = uVar5 << (-uVar10 + 0x40 & 0xff);
    if (param_3 != 0) {
      uVar11 = uVar11 | 2;
    }
    uVar5 = (int)uVar5 >> (uVar10 - 0x20 & 0xff);
    uVar12 = uVar9 + uVar5;
    uVar7 = uVar7 + ((int)uVar5 >> 0x1f) + (uint)CARRY4(uVar9,uVar5);
  }
  param_2 = uVar7 & 0x80000000;
  uVar10 = uVar7;
  if ((int)uVar7 < 0) {
    bVar14 = uVar11 == 0;
    uVar11 = -uVar11;
    uVar10 = -uVar12;
    uVar12 = -(uint)!bVar14 - uVar12;
    uVar10 = -(uint)(bVar14 <= uVar10) - uVar7;
  }
  if (0xfffff < uVar10) {
    uVar9 = uVar8 - 1;
    if (0x1fffff < uVar10) {
      uVar7 = uVar10 & 1;
      uVar10 = uVar10 >> 1;
      bVar2 = (byte)uVar12;
      uVar12 = (uint)(uVar7 != 0) << 0x1f | uVar12 >> 1;
      uVar11 = (uint)(bVar2 & 1) << 0x1f | uVar11 >> 1;
      uVar9 = uVar8;
      if (0xffbfffff < uVar8 * 0x200000) goto LAB_0000037c;
    }
LAB_00000248:
    bVar14 = 0x7fffffff < uVar11;
    if (uVar11 == 0x80000000) {
      bVar14 = (uVar12 & 1) != 0;
    }
    return CONCAT44(uVar10 + uVar9 * 0x100000 + (uint)CARRY4(uVar12,(uint)bVar14) | param_2,
                    uVar12 + bVar14);
  }
  bVar13 = (uVar11 & 0x80000000) != 0;
  uVar11 = uVar11 << 1;
  uVar9 = uVar12 * 2;
  bVar14 = CARRY4(uVar12,uVar12);
  uVar12 = uVar12 * 2 + (uint)bVar13;
  uVar10 = uVar10 * 2 + (uint)(bVar14 || CARRY4(uVar9,(uint)bVar13));
  uVar9 = uVar8 - 2;
  if (uVar8 - 1 != 0 && 0xfffff < uVar10) goto LAB_00000248;
  uVar5 = uVar12;
  uVar8 = uVar10;
  if (uVar10 == 0) {
    uVar5 = 0;
    uVar8 = uVar12;
  }
  iVar6 = LZCOUNT(uVar8);
  if (uVar10 == 0) {
    iVar6 = iVar6 + 0x20;
  }
  uVar4 = iVar6 - 0xb;
  bVar13 = SBORROW4(uVar4,0x20);
  uVar3 = iVar6 - 0x2b;
  bVar14 = uVar3 == 0;
  uVar10 = uVar3;
  uVar12 = uVar3;
  if ((int)uVar4 < 0x20) {
    bVar13 = SCARRY4(uVar3,0xc);
    uVar12 = iVar6 - 0x1f;
    bVar14 = uVar12 == 0;
    uVar10 = uVar4;
    if (!bVar14 && -0xd < (int)uVar3) {
      uVar5 = uVar8 << (uVar4 & 0xff);
      uVar8 = uVar8 >> (0xc - uVar12 & 0xff);
      goto LAB_000002c0;
    }
  }
  if (bVar14 || (int)uVar12 < 0 != bVar13) {
    uVar11 = 0x20 - uVar10;
  }
  uVar8 = uVar8 << (uVar10 & 0xff);
  if (bVar14 || (int)uVar12 < 0 != bVar13) {
    uVar8 = uVar8 | uVar5 >> (uVar11 & 0xff);
    uVar5 = uVar5 << (uVar10 & 0xff);
  }
LAB_000002c0:
  if ((int)uVar4 <= (int)uVar9) {
    return CONCAT44(uVar8 + (uVar9 - uVar4) * 0x100000 | param_2,uVar5);
  }
  uVar10 = ~(uVar9 - uVar4);
  if ((int)uVar10 < 0x1f) {
    if (uVar10 - 0x13 != 0 && -0xd < (int)(uVar10 - 0x1f)) {
      uVar10 = 0xc - (uVar10 - 0x13);
      return CONCAT44(uVar7,uVar5 >> (0x20 - uVar10 & 0xff) | uVar8 << (uVar10 & 0xff)) &
             0x80000000ffffffff;
    }
    uVar10 = uVar10 + 1;
    return CONCAT44(param_2 | uVar8 >> (uVar10 & 0xff),
                    uVar5 >> (uVar10 & 0xff) | uVar8 << (0x20 - uVar10 & 0xff));
  }
  return CONCAT44(uVar7,uVar8 >> (uVar10 - 0x1f & 0xff)) & 0x80000000ffffffff;
}

/* ============================================================================
 * address:  0x000003b4
 * name:     __aeabi_ui2d
 * size:     30 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_ui2d: libgcc unsigned int -> double -- exact 30B byte match, same report */
ulonglong __aeabi_ui2d(uint param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  uint in_r12;
  bool bVar7;
  bool bVar8;
  
  if (param_1 == 0) {
    return 0;
  }
  uVar1 = 0;
  iVar4 = LZCOUNT(param_1);
  uVar5 = iVar4 + 0x15;
  bVar8 = SBORROW4(uVar5,0x20);
  uVar2 = iVar4 - 0xb;
  bVar7 = uVar2 == 0;
  uVar6 = uVar2;
  uVar3 = uVar2;
  if (uVar5 < 0x20) {
    bVar8 = SCARRY4(uVar2,0xc);
    uVar3 = iVar4 + 1;
    bVar7 = uVar3 == 0;
    uVar6 = uVar5;
    if (!bVar7 && -0xd < (int)uVar2) {
      uVar1 = param_1 << uVar5;
      param_1 = param_1 >> (0xc - uVar3 & 0xff);
      goto LAB_000002c0;
    }
  }
  if (bVar7 || (int)uVar3 < 0 != bVar8) {
    in_r12 = 0x20 - uVar6;
  }
  param_1 = param_1 << (uVar6 & 0xff);
  if (bVar7 || (int)uVar3 < 0 != bVar8) {
    param_1 = param_1 | 0U >> (in_r12 & 0xff);
    uVar1 = 0 << (uVar6 & 0xff);
  }
LAB_000002c0:
  if (uVar5 < 0x433) {
    return CONCAT44(param_1 + (0x432 - uVar5) * 0x100000,uVar1);
  }
  uVar6 = ~(0x432 - uVar5);
  if (0x1e < (int)uVar6) {
    return (ulonglong)(param_1 >> (uVar6 - 0x1f & 0xff));
  }
  if (uVar6 - 0x13 == 0 || (int)(uVar6 - 0x1f) < -0xc) {
    uVar6 = uVar6 + 1;
    return CONCAT44(param_1 >> (uVar6 & 0xff),
                    uVar1 >> (uVar6 & 0xff) | param_1 << (0x20 - uVar6 & 0xff));
  }
  uVar6 = 0xc - (uVar6 - 0x13);
  return (ulonglong)(uVar1 >> (0x20 - uVar6 & 0xff) | param_1 << (uVar6 & 0xff));
}

/* ============================================================================
 * address:  0x000003d4
 * name:     __aeabi_i2d
 * size:     34 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_i2d: libgcc signed int -> double -- exact 34B byte match, same report */
ulonglong __aeabi_i2d(uint param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint in_r12;
  bool bVar9;
  bool bVar10;
  
  if (param_1 == 0) {
    return 0;
  }
  uVar8 = param_1 & 0x80000000;
  uVar2 = param_1;
  if ((int)uVar8 < 0) {
    uVar2 = -param_1;
  }
  uVar1 = 0;
  iVar5 = LZCOUNT(uVar2);
  uVar6 = iVar5 + 0x15;
  bVar10 = SBORROW4(uVar6,0x20);
  uVar3 = iVar5 - 0xb;
  bVar9 = uVar3 == 0;
  uVar7 = uVar3;
  uVar4 = uVar3;
  if (uVar6 < 0x20) {
    bVar10 = SCARRY4(uVar3,0xc);
    uVar4 = iVar5 + 1;
    bVar9 = uVar4 == 0;
    uVar7 = uVar6;
    if (!bVar9 && -0xd < (int)uVar3) {
      uVar1 = uVar2 << uVar6;
      uVar2 = uVar2 >> (0xc - uVar4 & 0xff);
      goto LAB_000002c0;
    }
  }
  if (bVar9 || (int)uVar4 < 0 != bVar10) {
    in_r12 = 0x20 - uVar7;
  }
  uVar2 = uVar2 << (uVar7 & 0xff);
  if (bVar9 || (int)uVar4 < 0 != bVar10) {
    uVar2 = uVar2 | 0U >> (in_r12 & 0xff);
    uVar1 = 0 << (uVar7 & 0xff);
  }
LAB_000002c0:
  if (uVar6 < 0x433) {
    return CONCAT44(uVar2 + (0x432 - uVar6) * 0x100000 | uVar8,uVar1);
  }
  uVar7 = ~(0x432 - uVar6);
  if (0x1e < (int)uVar7) {
    return CONCAT44(param_1,uVar2 >> (uVar7 - 0x1f & 0xff)) & 0x80000000ffffffff;
  }
  if (uVar7 - 0x13 == 0 || (int)(uVar7 - 0x1f) < -0xc) {
    uVar7 = uVar7 + 1;
    return CONCAT44(uVar8 | uVar2 >> (uVar7 & 0xff),
                    uVar1 >> (uVar7 & 0xff) | uVar2 << (0x20 - uVar7 & 0xff));
  }
  uVar8 = 0xc - (uVar7 - 0x13);
  return CONCAT44(param_1,uVar1 >> (0x20 - uVar8 & 0xff) | uVar2 << (uVar8 & 0xff)) &
         0x80000000ffffffff;
}

/* ============================================================================
 * address:  0x000003f8
 * name:     __aeabi_f2d
 * size:     66 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_f2d: libgcc float -> double -- exact 66B byte match, same report */
ulonglong __aeabi_f2d(uint param_1)

{
  uint uVar1;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint param_4;
  uint in_r12;
  bool bVar10;
  bool bVar11;
  
  uVar5 = param_1 << 1;
  bVar10 = uVar5 == 0;
  uVar9 = (uint)((param_1 & 0x80000000) != 0) << 0x1f;
  uVar8 = (uint)((int)uVar5 >> 3) >> 1;
  uVar2 = uVar9 | uVar8;
  param_1 = param_1 << 0x1d;
  if (!bVar10) {
    param_4 = uVar5 & 0xff000000;
    bVar10 = param_4 == 0;
  }
  if (!bVar10) {
    bVar10 = param_4 == 0xff000000;
  }
  if (!bVar10) {
    return CONCAT44(uVar2,param_1) ^ 0x3800000000000000;
  }
  if ((uVar5 & 0xffffff) == 0) {
    return CONCAT44(uVar2,param_1);
  }
  if (param_4 == 0xff000000) {
    return CONCAT44(uVar2,param_1) | 0x8000000000000;
  }
  uVar1 = param_1;
  uVar5 = uVar8;
  if (uVar8 == 0) {
    uVar1 = 0;
    uVar5 = param_1;
  }
  iVar6 = LZCOUNT(uVar5);
  if (uVar8 == 0) {
    iVar6 = iVar6 + 0x20;
  }
  uVar7 = iVar6 - 0xb;
  bVar11 = SBORROW4(uVar7,0x20);
  uVar3 = iVar6 - 0x2b;
  bVar10 = uVar3 == 0;
  uVar8 = uVar3;
  uVar4 = uVar3;
  if ((int)uVar7 < 0x20) {
    bVar11 = SCARRY4(uVar3,0xc);
    uVar4 = iVar6 - 0x1f;
    bVar10 = uVar4 == 0;
    uVar8 = uVar7;
    if (!bVar10 && -0xd < (int)uVar3) {
      uVar1 = uVar5 << (uVar7 & 0xff);
      uVar5 = uVar5 >> (0xc - uVar4 & 0xff);
      goto LAB_000002c0;
    }
  }
  if (bVar10 || (int)uVar4 < 0 != bVar11) {
    in_r12 = 0x20 - uVar8;
  }
  uVar5 = uVar5 << (uVar8 & 0xff);
  if (bVar10 || (int)uVar4 < 0 != bVar11) {
    uVar5 = uVar5 | uVar1 >> (in_r12 & 0xff);
    uVar1 = uVar1 << (uVar8 & 0xff);
  }
LAB_000002c0:
  if ((int)uVar7 < 0x381) {
    return CONCAT44(uVar5 + (0x380 - uVar7) * 0x100000 | uVar9,uVar1);
  }
  uVar8 = ~(0x380 - uVar7);
  if (0x1e < (int)uVar8) {
    return CONCAT44(uVar2,uVar5 >> (uVar8 - 0x1f & 0xff)) & 0x80000000ffffffff;
  }
  if (uVar8 - 0x13 == 0 || (int)(uVar8 - 0x1f) < -0xc) {
    uVar8 = uVar8 + 1;
    return CONCAT44(uVar9 | uVar5 >> (uVar8 & 0xff),
                    uVar1 >> (uVar8 & 0xff) | uVar5 << (0x20 - uVar8 & 0xff));
  }
  uVar9 = 0xc - (uVar8 - 0x13);
  return CONCAT44(uVar2,uVar1 >> (0x20 - uVar9 & 0xff) | uVar5 << (uVar9 & 0xff)) &
         0x80000000ffffffff;
}

/* ============================================================================
 * address:  0x000004a8
 * name:     __aeabi_dmul
 * size:     412 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_dmul: libgcc soft-fp double multiply -- exact 596B byte match, same report */
ulonglong __aeabi_dmul(undefined4 param_1,uint param_2,uint param_3,uint param_4)

{
  ulonglong uVar1;
  longlong lVar2;
  uint uVar3;
  uint extraout_r2;
  uint extraout_r3;
  uint uVar4;
  int iVar5;
  uint uVar6;
  uint unaff_r5;
  uint uVar7;
  uint uVar8;
  uint extraout_r12;
  uint uVar9;
  bool bVar10;
  bool bVar11;
  bool bVar12;
  ulonglong uVar13;
  
  uVar13 = CONCAT44(param_2,param_1);
  uVar8 = 0x7ff;
  uVar4 = param_2 >> 0x14 & 0x7ff;
  bVar10 = uVar4 == 0;
  if (!bVar10) {
    unaff_r5 = param_4 >> 0x14 & 0x7ff;
    bVar10 = unaff_r5 == 0;
  }
  if (!bVar10) {
    bVar10 = uVar4 == 0x7ff;
  }
  if (!bVar10) {
    bVar10 = unaff_r5 == 0x7ff;
  }
  if (bVar10) {
    uVar13 = handle_double_multiply_special_cases(param_1,param_2,param_3,param_4);
    param_3 = extraout_r2;
    param_4 = extraout_r3;
    uVar8 = extraout_r12;
  }
  uVar3 = (uint)(uVar13 >> 0x20);
  uVar7 = (uint)uVar13;
  iVar5 = uVar4 + unaff_r5;
  uVar4 = uVar3 ^ param_4;
  uVar3 = uVar3 & ~(uVar8 << 0x15);
  param_4 = param_4 & ~(uVar8 << 0x15);
  bVar10 = (uVar3 & 0xfffff) == 0;
  bVar11 = uVar7 == 0 && bVar10;
  if (uVar7 != 0 || !bVar10) {
    bVar11 = param_3 == 0 && (param_4 & 0xfffff) == 0;
  }
  uVar3 = uVar3 | 0x100000;
  param_4 = param_4 | 0x100000;
  if (bVar11) {
    uVar7 = uVar7 | param_3;
    param_4 = (uVar4 & 0x80000000 | uVar3) ^ param_4;
    uVar4 = uVar8 >> 1;
    bVar11 = SBORROW4(iVar5,uVar4);
    uVar6 = iVar5 - uVar4;
    bVar10 = uVar6 == 0;
    uVar3 = uVar6;
    if (!bVar10 && (int)uVar4 <= iVar5) {
      bVar11 = SBORROW4(uVar8,uVar6);
      uVar3 = uVar8 - uVar6;
      bVar10 = uVar8 == uVar6;
    }
    if (!bVar10 && (int)uVar3 < 0 == bVar11) {
      return CONCAT44(param_4 | uVar6 * 0x100000,uVar7);
    }
    param_4 = param_4 | 0x100000;
    uVar4 = 0;
    bVar11 = SBORROW4(uVar6,1);
    uVar6 = uVar6 - 1;
    bVar10 = uVar6 == 0;
    uVar8 = uVar6;
  }
  else {
    uVar1 = (uVar13 & 0xffffffff) * (ulonglong)param_3;
    uVar13 = (uVar13 & 0xffffffff) * (ulonglong)param_4 +
             (ulonglong)uVar3 * (ulonglong)param_3 + (uVar1 >> 0x20);
    uVar9 = (uint)uVar13;
    lVar2 = (ulonglong)uVar3 * (ulonglong)param_4 + (uVar13 >> 0x20);
    uVar8 = (uint)lVar2;
    uVar7 = (uint)((ulonglong)lVar2 >> 0x20);
    if ((int)uVar1 != 0) {
      uVar9 = uVar9 | 1;
    }
    uVar6 = (iVar5 + -0x3ff) - (uint)(uVar7 < 0x200);
    if (uVar7 < 0x200) {
      bVar10 = (uVar9 & 0x80000000) != 0;
      uVar9 = uVar9 << 1;
      lVar2 = CONCAT44(uVar7 * 2 + (uint)(CARRY4(uVar8,uVar8) || CARRY4(uVar8 * 2,(uint)bVar10)),
                       uVar8 * 2 + (uint)bVar10);
    }
    param_4 = uVar4 & 0x80000000 | (int)((ulonglong)lVar2 >> 0x20) << 0xb | (uint)lVar2 >> 0x15;
    uVar7 = (uint)lVar2 << 0xb | uVar9 >> 0x15;
    uVar4 = uVar9 * 0x800;
    bVar12 = 0xfc < uVar6;
    bVar11 = SBORROW4(uVar6,0xfd);
    uVar3 = uVar6 - 0xfd;
    bVar10 = uVar3 == 0;
    uVar8 = uVar3;
    if (bVar12 && !bVar10) {
      bVar12 = 0x6ff < uVar3;
      bVar11 = SBORROW4(uVar3,0x700);
      uVar8 = uVar6 - 0x7fd;
      bVar10 = uVar3 == 0x700;
    }
    if (!bVar12 || bVar10) {
      bVar10 = 0x7fffffff < uVar4;
      if (uVar4 == 0x80000000) {
        bVar10 = (uVar9 >> 0x15 & 1) != 0;
      }
      return CONCAT44(param_4 + uVar6 * 0x100000 + (uint)CARRY4(uVar7,(uint)bVar10),uVar7 + bVar10);
    }
  }
  if (!bVar10 && (int)uVar8 < 0 == bVar11) {
    return (ulonglong)(param_4 & 0x80000000 | 0x7ff00000) << 0x20;
  }
  if (-0x36 < (int)uVar6) {
    uVar8 = -uVar6;
    uVar3 = uVar8 - 0x20;
    if (0x1f < (int)uVar8) {
      uVar6 = uVar7 >> (uVar3 & 0xff) | param_4 << (0x20 - uVar3 & 0xff);
      uVar8 = (param_4 >> (uVar3 & 0xff) & ~((param_4 & 0x80000000) >> (uVar3 & 0xff))) -
              ((int)uVar6 >> 0x1f);
      if ((uVar4 == 0 && uVar7 << (0x20 - uVar3 & 0xff) == 0) && (uVar6 & 0x7fffffff) == 0) {
        uVar8 = uVar8 & ~(uVar6 >> 0x1f);
      }
      return CONCAT44(param_4,uVar8) & 0x80000000ffffffff;
    }
    if (uVar8 - 0x14 != 0 && -0xd < (int)uVar3) {
      uVar8 = 0xc - (uVar8 - 0x14);
      uVar3 = uVar7 << (uVar8 & 0xff);
      uVar8 = uVar7 >> (0x20 - uVar8 & 0xff) | param_4 << (uVar8 & 0xff);
      uVar7 = uVar8 + -((int)uVar3 >> 0x1f);
      if (uVar4 == 0 && (uVar3 & 0x7fffffff) == 0) {
        uVar7 = uVar7 & ~(uVar3 >> 0x1f);
      }
      return CONCAT44((param_4 & 0x80000000) + (uint)CARRY4(uVar8,-((int)uVar3 >> 0x1f)),uVar7);
    }
    uVar9 = uVar7 << (uVar6 + 0x20 & 0xff);
    uVar7 = uVar7 >> (uVar8 & 0xff) | param_4 << (uVar6 + 0x20 & 0xff);
    uVar3 = uVar7 + -((int)uVar9 >> 0x1f);
    if (uVar4 == 0 && (uVar9 & 0x7fffffff) == 0) {
      uVar3 = uVar3 & ~(uVar9 >> 0x1f);
    }
    return CONCAT44((param_4 & 0x80000000) +
                    ((param_4 & 0x7fffffff) >> (uVar8 & 0xff)) +
                    (uint)CARRY4(uVar7,-((int)uVar9 >> 0x1f)),uVar3);
  }
  return (ulonglong)(param_4 & 0x80000000) << 0x20;
}

/* ============================================================================
 * address:  0x00000684
 * name:     handle_double_multiply_special_cases
 * size:     120 bytes
 * thunk:    false
 * status:   ok
 * note:     internal helper; special-result paths unwind the caller frame;
 *           subnormal operands use shared normalization code at 0x644.
 * ======================================================================== */

ulonglong handle_double_multiply_special_cases(uint param_1,uint param_2,uint param_3,uint param_4)

{
  bool bVar1;
  uint uVar2;
  uint uVar3;
  uint unaff_r4;
  uint uVar4;
  uint uVar5;
  uint in_r12;
  bool bVar6;
  
  uVar4 = in_r12 & param_4 >> 0x14;
  if (unaff_r4 == in_r12 || uVar4 == in_r12) {
    bVar1 = (param_2 & 0x7fffffff) == 0;
    bVar6 = param_1 == 0 && bVar1;
    uVar5 = param_4;
    uVar2 = param_3;
    if (param_1 != 0 || !bVar1) {
      bVar6 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
      uVar5 = param_2;
      uVar2 = param_1;
    }
    uVar3 = uVar5;
    if (((!bVar6) && ((unaff_r4 != in_r12 || (uVar2 == 0 && (uVar5 & 0xfffff) == 0)))) &&
       ((uVar4 != in_r12 ||
        (uVar2 = param_3, uVar3 = param_4, param_3 == 0 && (param_4 & 0xfffff) == 0)))) {
      return (ulonglong)((uVar5 ^ param_4) & 0x80000000 | 0x7ff00000) << 0x20;
    }
    return CONCAT44(uVar3,uVar2) | 0x7ff8000000000000;
  }
  bVar1 = (param_2 & 0x7fffffff) == 0;
  bVar6 = param_1 == 0 && bVar1;
  if (param_1 != 0 || !bVar1) {
    bVar6 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
  }
  if (bVar6) {
    return (ulonglong)((param_2 ^ param_4) & 0x80000000) << 0x20;
  }
  if (unaff_r4 == 0) {
    uVar5 = param_2 & 0x80000000;
    do {
      uVar2 = param_1 & 0x80000000;
      param_1 = param_1 << 1;
      param_2 = param_2 * 2 + (uint)(uVar2 != 0);
    } while ((param_2 & 0x100000) == 0);
    param_2 = param_2 | uVar5;
    if (uVar4 != 0) {
      return CONCAT44(param_2,param_1);
    }
  }
  do {
    uVar4 = param_3 & 0x80000000;
    param_3 = param_3 << 1;
    param_4 = param_4 * 2 + (uint)(uVar4 != 0);
  } while ((param_4 & 0x100000) == 0);
  return CONCAT44(param_2,param_1);
}

/* ============================================================================
 * address:  0x000006fc
 * name:     __aeabi_ddiv
 * size:     360 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_ddiv: libgcc soft-fp double divide -- exact 464B byte match, same report */
ulonglong __aeabi_ddiv(undefined4 param_1,uint param_2,uint param_3,uint param_4)

{
  uint extraout_r2;
  uint uVar1;
  uint extraout_r3;
  uint uVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  int iVar6;
  uint uVar7;
  uint unaff_r5;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint extraout_r12;
  bool bVar12;
  bool bVar13;
  bool bVar14;
  undefined8 uVar15;
  
  uVar15 = CONCAT44(param_2,param_1);
  uVar11 = 0x7ff;
  uVar5 = param_2 >> 0x14 & 0x7ff;
  bVar12 = uVar5 == 0;
  if (!bVar12) {
    unaff_r5 = param_4 >> 0x14 & 0x7ff;
    bVar12 = unaff_r5 == 0;
  }
  if (!bVar12) {
    bVar12 = uVar5 == 0x7ff;
  }
  if (!bVar12) {
    bVar12 = unaff_r5 == 0x7ff;
  }
  if (bVar12) {
    uVar15 = handle_double_divide_special_cases(param_1,param_2,param_3,param_4);
    param_3 = extraout_r2;
    param_4 = extraout_r3;
    uVar11 = extraout_r12;
  }
  uVar7 = (uint)((ulonglong)uVar15 >> 0x20);
  uVar9 = (uint)uVar15;
  iVar6 = uVar5 - unaff_r5;
  if (param_3 == 0 && (param_4 & 0xfffff) == 0) {
    uVar5 = (uVar7 ^ param_4) & 0x80000000 | uVar7 & 0xfffff;
    bVar13 = SCARRY4(iVar6,uVar11 >> 1);
    uVar7 = iVar6 + (uVar11 >> 1);
    bVar12 = (int)uVar7 < 0;
    bVar14 = uVar7 == 0;
    if (!bVar14 && bVar12 == bVar13) {
      bVar13 = SBORROW4(uVar11,uVar7);
      bVar12 = (int)(uVar11 - uVar7) < 0;
      bVar14 = uVar11 == uVar7;
    }
    if (!bVar14 && bVar12 == bVar13) {
      return CONCAT44(uVar5 | uVar7 * 0x100000,uVar9);
    }
    uVar5 = uVar5 | 0x100000;
    uVar11 = 0;
    bVar14 = SBORROW4(uVar7,1);
    uVar7 = uVar7 - 1;
    bVar12 = uVar7 == 0;
    uVar2 = uVar7;
  }
  else {
    uVar2 = (param_4 & 0xfffff) << 8 | 0x10000000 | param_3 >> 0x18;
    uVar11 = param_3 << 8;
    uVar8 = (uVar7 & 0xfffff) << 8 | 0x10000000 | uVar9 >> 0x18;
    uVar9 = uVar9 * 0x100;
    uVar5 = (uVar7 ^ param_4) & 0x80000000;
    bVar12 = uVar2 <= uVar8;
    if (uVar8 == uVar2) {
      bVar12 = uVar11 <= uVar9;
    }
    iVar6 = iVar6 + (uint)bVar12;
    uVar7 = iVar6 + 0x3fd;
    if (bVar12 == false) {
      uVar2 = uVar2 >> 1;
      uVar11 = (uint)((param_3 >> 0x18 & 1) != 0) << 0x1f | (param_3 & 0xffffff) << 7;
    }
    uVar10 = uVar9 - uVar11;
    uVar8 = (uVar8 - uVar2) - (uint)(uVar9 < uVar11);
    uVar3 = uVar2 >> 1;
    uVar1 = (uint)((uVar2 & 1) != 0) << 0x1f | uVar11 >> 1;
    uVar9 = 0x100000;
    uVar2 = 0x80000;
    while( true ) {
      bVar12 = uVar1 <= uVar10;
      if (uVar3 < uVar8 || uVar8 - uVar3 < (uint)bVar12) {
        uVar10 = uVar10 - uVar1;
        uVar9 = uVar9 | uVar2;
        uVar8 = (uVar8 - uVar3) - (uint)!bVar12;
      }
      uVar4 = uVar3 >> 1;
      uVar11 = (uint)((uVar3 & 1) != 0) << 0x1f | uVar1 >> 1;
      bVar12 = uVar11 <= uVar10;
      if (uVar4 < uVar8 || uVar8 - uVar4 < (uint)bVar12) {
        uVar10 = uVar10 - uVar11;
        uVar9 = uVar9 | uVar2 >> 1;
        uVar8 = (uVar8 - uVar4) - (uint)!bVar12;
      }
      uVar1 = uVar3 >> 2;
      uVar4 = (uint)((uVar4 & 1) != 0) << 0x1f | uVar11 >> 1;
      bVar12 = uVar4 <= uVar10;
      if (uVar1 < uVar8 || uVar8 - uVar1 < (uint)bVar12) {
        uVar10 = uVar10 - uVar4;
        uVar9 = uVar9 | uVar2 >> 2;
        uVar8 = (uVar8 - uVar1) - (uint)!bVar12;
      }
      uVar3 = uVar3 >> 3;
      uVar1 = (uint)((uVar1 & 1) != 0) << 0x1f | uVar4 >> 1;
      bVar12 = uVar1 <= uVar10;
      if (uVar3 < uVar8 || uVar8 - uVar3 < (uint)bVar12) {
        uVar10 = uVar10 - uVar1;
        uVar9 = uVar9 | uVar2 >> 3;
        uVar8 = (uVar8 - uVar3) - (uint)!bVar12;
      }
      uVar11 = uVar8 | uVar10;
      if (uVar11 == 0) break;
      uVar8 = uVar8 << 4 | uVar10 >> 0x1c;
      uVar10 = uVar10 << 4;
      uVar3 = uVar3 << 3 | uVar1 >> 0x1d;
      uVar1 = (uVar4 >> 1) << 3;
      uVar2 = uVar2 >> 4;
      if (uVar2 == 0) {
        if ((uVar5 & 0x100000) != 0) goto LAB_0000081a;
        uVar5 = uVar5 | uVar9;
        uVar9 = 0;
        uVar2 = 0x80000000;
      }
    }
    if ((uVar5 & 0x100000) == 0) {
      uVar5 = uVar5 | uVar9;
      uVar9 = 0;
    }
LAB_0000081a:
    bVar13 = 0xfc < uVar7;
    bVar14 = SBORROW4(uVar7,0xfd);
    uVar4 = iVar6 + 0x300;
    bVar12 = uVar4 == 0;
    uVar2 = uVar4;
    if (bVar13 && !bVar12) {
      bVar13 = 0x6ff < uVar4;
      bVar14 = SBORROW4(uVar4,0x700);
      uVar2 = iVar6 - 0x400;
      bVar12 = uVar4 == 0x700;
    }
    if (!bVar13 || bVar12) {
      bVar12 = uVar3 <= uVar8;
      if (uVar8 == uVar3) {
        bVar12 = uVar1 <= uVar10;
      }
      if (uVar8 == uVar3 && uVar10 == uVar1) {
        bVar12 = (uVar9 & 1) != 0;
      }
      return CONCAT44(uVar5 + uVar7 * 0x100000 + (uint)CARRY4(uVar9,(uint)bVar12),uVar9 + bVar12);
    }
  }
  if (!bVar12 && (int)uVar2 < 0 == bVar14) {
    return (ulonglong)(uVar5 & 0x80000000 | 0x7ff00000) << 0x20;
  }
  if ((int)uVar7 < -0x35) {
    return (ulonglong)(uVar5 & 0x80000000) << 0x20;
  }
  uVar2 = -uVar7;
  uVar8 = uVar2 - 0x20;
  if (0x1f < (int)uVar2) {
    uVar2 = uVar9 >> (uVar8 & 0xff) | uVar5 << (0x20 - uVar8 & 0xff);
    uVar7 = (uVar5 >> (uVar8 & 0xff) & ~((uVar5 & 0x80000000) >> (uVar8 & 0xff))) -
            ((int)uVar2 >> 0x1f);
    if ((uVar11 == 0 && uVar9 << (0x20 - uVar8 & 0xff) == 0) && (uVar2 & 0x7fffffff) == 0) {
      uVar7 = uVar7 & ~(uVar2 >> 0x1f);
    }
    return CONCAT44(uVar5,uVar7) & 0x80000000ffffffff;
  }
  if (uVar2 - 0x14 != 0 && -0xd < (int)uVar8) {
    uVar7 = 0xc - (uVar2 - 0x14);
    uVar2 = uVar9 << (uVar7 & 0xff);
    uVar9 = uVar9 >> (0x20 - uVar7 & 0xff) | uVar5 << (uVar7 & 0xff);
    uVar7 = uVar9 + -((int)uVar2 >> 0x1f);
    if (uVar11 == 0 && (uVar2 & 0x7fffffff) == 0) {
      uVar7 = uVar7 & ~(uVar2 >> 0x1f);
    }
    return CONCAT44((uVar5 & 0x80000000) + (uint)CARRY4(uVar9,-((int)uVar2 >> 0x1f)),uVar7);
  }
  uVar8 = uVar9 << (uVar7 + 0x20 & 0xff);
  uVar9 = uVar9 >> (uVar2 & 0xff) | uVar5 << (uVar7 + 0x20 & 0xff);
  uVar7 = uVar9 + -((int)uVar8 >> 0x1f);
  if (uVar11 == 0 && (uVar8 & 0x7fffffff) == 0) {
    uVar7 = uVar7 & ~(uVar8 >> 0x1f);
  }
  return CONCAT44((uVar5 & 0x80000000) +
                  ((uVar5 & 0x7fffffff) >> (uVar2 & 0xff)) +
                  (uint)CARRY4(uVar9,-((int)uVar8 >> 0x1f)),uVar7);
}

/* ============================================================================
 * address:  0x0000086a
 * name:     handle_double_divide_special_cases
 * size:     98 bytes
 * thunk:    false
 * status:   ok
 * note:     internal helper; special-result paths unwind the caller frame;
 *           subnormal operands use shared normalization code at 0x644.
 * ======================================================================== */

ulonglong handle_double_divide_special_cases(uint param_1,uint param_2,uint param_3,uint param_4)

{
  bool bVar1;
  uint uVar2;
  uint unaff_r4;
  uint uVar3;
  uint uVar4;
  uint in_r12;
  bool bVar5;
  
  uVar3 = in_r12 & param_4 >> 0x14;
  uVar4 = param_2;
  if (unaff_r4 != in_r12 || uVar3 != in_r12) {
    if (unaff_r4 == in_r12) {
      if ((param_1 == 0 && (param_2 & 0xfffff) == 0) &&
         (param_1 = param_3, uVar4 = param_4, uVar3 != in_r12)) {
LAB_000006dc:
        return (ulonglong)((param_2 ^ param_4) & 0x80000000 | 0x7ff00000) << 0x20;
      }
    }
    else if (uVar3 == in_r12) {
      param_1 = param_3;
      uVar4 = param_4;
      if (param_3 == 0 && (param_4 & 0xfffff) == 0) {
LAB_000006a0:
        return (ulonglong)((param_2 ^ param_4) & 0x80000000) << 0x20;
      }
    }
    else {
      bVar1 = (param_2 & 0x7fffffff) == 0;
      bVar5 = param_1 == 0 && bVar1;
      if (param_1 != 0 || !bVar1) {
        bVar5 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
      }
      if (!bVar5) {
        if (unaff_r4 == 0) {
          uVar4 = param_2 & 0x80000000;
          do {
            uVar2 = param_1 & 0x80000000;
            param_1 = param_1 << 1;
            param_2 = param_2 * 2 + (uint)(uVar2 != 0);
          } while ((param_2 & 0x100000) == 0);
          param_2 = param_2 | uVar4;
          if (uVar3 != 0) {
            return CONCAT44(param_2,param_1);
          }
        }
        do {
          uVar4 = param_3 & 0x80000000;
          param_3 = param_3 << 1;
          param_4 = param_4 * 2 + (uint)(uVar4 != 0);
        } while ((param_4 & 0x100000) == 0);
        return CONCAT44(param_2,param_1);
      }
      if (param_1 != 0 || (param_2 & 0x7fffffff) != 0) goto LAB_000006dc;
      if (param_3 != 0 || (param_4 & 0x7fffffff) != 0) goto LAB_000006a0;
    }
  }
  return CONCAT44(uVar4,param_1) | 0x7ff8000000000000;
}

/* ============================================================================
 * address:  0x000008dc
 * name:     __cmpdf2
 * size:     122 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __cmpdf2: libgcc soft-fp double 3-way compare (aliased __eqdf2/__nedf2) -- exact 122B byte match, same report */
uint __cmpdf2(uint param_1,uint param_2,uint param_3,uint param_4)

{
  uint uVar1;
  bool bVar2;
  bool bVar3;
  
  if (((int)(param_2 << 1) >> 0x15 == -1 || (int)(param_4 << 1) >> 0x15 == -1) &&
     ((((int)(param_2 << 1) >> 0x15 == -1 && (param_1 != 0 || (param_2 & 0xfffff) != 0)) ||
      (((int)(param_4 << 1) >> 0x15 == -1 && (param_3 != 0 || (param_4 & 0xfffff) != 0)))))) {
    return 1;
  }
  bVar2 = (param_2 & 0x7fffffff) == 0;
  bVar3 = param_1 == 0 && bVar2;
  if (param_1 == 0 && bVar2) {
    bVar3 = param_3 == 0 && (param_4 & 0x7fffffff) == 0;
  }
  if (!bVar3) {
    bVar3 = param_2 == param_4;
  }
  if (!bVar3 || param_1 != param_3) {
    uVar1 = param_2 ^ param_4;
    bVar2 = uVar1 == 0;
    if (-1 < (int)uVar1) {
      bVar2 = param_2 == param_4;
    }
    bVar3 = -1 < (int)uVar1 && param_4 <= param_2;
    if (bVar2) {
      bVar3 = param_3 <= param_1;
    }
    param_4 = (int)param_4 >> 0x1f;
    if (!bVar3) {
      param_4 = ~param_4;
    }
    return param_4 | 1;
  }
  return 0;
}

/* ============================================================================
 * address:  0x00000958
 * name:     __aeabi_cdrcmple
 * size:     14 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* __aeabi_cdrcmple: AAPCS reversed double compare helper -- exact 32B byte match, same report */
undefined4 __aeabi_cdrcmple(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  return double_compare_set_flags_preserve_r0(param_3,param_4,param_1,param_2);
}

/* ============================================================================
 * address:  0x00000968
 * name:     double_compare_set_flags_preserve_r0
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 double_compare_set_flags_preserve_r0(undefined4 param_1,undefined4 param_2,
                                                undefined4 param_3,undefined4 param_4)

{
  /* Raw code passes r0-r3 to __cmpdf2, compares its r0 result, and leaves
   * condition flags for its caller; pop restores the original r0. Portable C
   * cannot model this APSR result, so this is an ABI/evidence abstraction. */
  __cmpdf2(param_1,param_2,param_3,param_4);
  return param_1;
}

/* ============================================================================
 * address:  0x00000978
 * name:     __aeabi_dcmpeq
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool __aeabi_dcmpeq(undefined4 param_1,undefined4 param_2,
                    undefined4 param_3,undefined4 param_4)

{
  char in_ZR;
  
  double_compare_set_flags_preserve_r0(param_1,param_2,param_3,param_4);
  return in_ZR != '\0';
}

/* ============================================================================
 * address:  0x0000098c
 * name:     __aeabi_dcmplt
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool __aeabi_dcmplt(undefined4 param_1,undefined4 param_2,
                    undefined4 param_3,undefined4 param_4)

{
  char in_CY;
  
  double_compare_set_flags_preserve_r0(param_1,param_2,param_3,param_4);
  return in_CY == '\0';
}

/* ============================================================================
 * address:  0x000009a0
 * name:     __aeabi_dcmple
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool __aeabi_dcmple(undefined4 param_1,undefined4 param_2,
                    undefined4 param_3,undefined4 param_4)

{
  undefined1 in_ZR;
  undefined1 in_CY;
  
  double_compare_set_flags_preserve_r0(param_1,param_2,param_3,param_4);
  return !(bool)in_CY || (bool)in_ZR;
}

/* Raw Thumb reconstruction of a function boundary omitted by Ghidra. */
/* ============================================================================
 * address:  0x000009b4
 * name:     __aeabi_dcmpge
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool __aeabi_dcmpge(undefined4 param_1,undefined4 param_2,
                    undefined4 param_3,undefined4 param_4)

{
  undefined1 in_ZR;
  undefined1 in_CY;

  __aeabi_cdrcmple(param_1,param_2,param_3,param_4);
  return !(bool)in_CY || (bool)in_ZR;
}

/* ============================================================================
 * address:  0x000009c8
 * name:     __aeabi_dcmpgt
 * size:     18 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

bool __aeabi_dcmpgt(undefined4 param_1,undefined4 param_2,
                    undefined4 param_3,undefined4 param_4)

{
  char in_CY;
  
  __aeabi_cdrcmple(param_1,param_2,param_3,param_4);
  return in_CY == '\0';
}

/* ============================================================================
 * address:  0x000009dc
 * name:     double_to_i32_trunc_saturating
 * size:     78 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int double_to_i32_trunc_saturating(uint param_1,uint param_2)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  
  iVar2 = param_2 * 2 + 0x200000;
  if (param_2 * 2 < 0xffe00000) {
    if (-1 < iVar2) {
      return 0;
    }
    uVar1 = iVar2 >> 0x15;
    uVar3 = -uVar1 - 0x3e1;
    if (uVar1 < 0xfffffc20 && uVar3 != 0) {
      uVar1 = (param_2 << 0xb | 0x80000000 | param_1 >> 0x15) >> (uVar3 & 0xff);
      if ((param_2 & 0x80000000) != 0) {
        uVar1 = -uVar1;
      }
      return uVar1;
    }
  }
  else if (param_1 != 0 || (param_2 & 0xfffff) != 0) {
    return 0;
  }
  param_2 = param_2 & 0x80000000;
  if (param_2 == 0) {
    param_2 = 0x7fffffff;
  }
  return param_2;
}

/* ============================================================================
 * address:  0x00000a2c
 * name:     double_to_u32_trunc_saturating
 * size:     64 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint double_to_u32_trunc_saturating(uint param_1,uint param_2)

{
  int iVar1;
  uint uVar2;
  
  if ((param_2 & 0x80000000) != 0) {
    return 0;
  }
  iVar1 = param_2 * 2 + 0x200000;
  if (param_2 * 2 < 0xffe00000) {
    if (-1 < iVar1) {
      return 0;
    }
    uVar2 = -(iVar1 >> 0x15) - 0x3e1;
    if (-1 < (int)uVar2) {
      return (param_2 << 0xb | 0x80000000 | param_1 >> 0x15) >> (uVar2 & 0xff);
    }
  }
  else if (param_1 != 0 || (param_2 & 0xfffff) != 0) {
    return 0;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x00000a6c
 * name:     __aeabi_uldivmod
 * size:     48 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined8 __aeabi_uldivmod(int param_1,int param_2,int param_3,int param_4)

{
  undefined8 uVar1;
  
  if ((param_4 == 0) && (param_3 == 0)) {
    if (param_2 != 0 || param_1 != 0) {
      param_2 = -1;
      param_1 = -1;
    }
    return CONCAT44(param_2,param_1);
  }
  uVar1 = divide_64_by_32_with_remainder_core();
  return uVar1;
}

/* ============================================================================
 * address:  0x00000a9c
 * name:     float_bits_to_u64_trunc_saturating
 * size:     56 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

ulonglong float_bits_to_u64_trunc_saturating(uint param_1)

{
  undefined4 uVar1;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined8 uVar2;
  undefined8 uVar3;
  
  uVar2 = __aeabi_f2d(param_1);
  uVar1 = (undefined4)((ulonglong)uVar2 >> 0x20);
  uVar3 = __aeabi_dmul((int)uVar2,uVar1,0,DAT_00000ad4);
  uVar4 = double_to_u32_trunc_saturating((uint)uVar3,(uint)(uVar3 >> 0x20));
  uVar3 = __aeabi_ui2d(uVar4);
  uVar3 = __aeabi_dmul((int)uVar3,(int)((ulonglong)uVar3 >> 0x20),0,DAT_00000ad8);
  uVar3 = __aeabi_dsub((int)uVar2,uVar1,(int)uVar3,(int)((ulonglong)uVar3 >> 0x20));
  uVar5 = double_to_u32_trunc_saturating((uint)uVar3,(uint)(uVar3 >> 0x20));
  return CONCAT44(uVar4,uVar5);
}

/* ============================================================================
 * address:  0x00000ae0
 * name:     lfs_popc
 * size:     38 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* lfs_popc: byte-for-byte match to the LFS_NO_INTRINSICS SWAR popcount
 * fallback in refs/littlefs lfs_util.h (pinned 6cb4e86540eca0d9ba62500a2
 * 98385c9d863c8be, confirmed identical across all 38 local LittleFS
 * v2.0-alpha..v2.11.3 tags): a=a-((a>>1)&0x55555555);
 * a=(a&0x33333333)+((a>>2)&0x33333333);
 * return(((a+(a>>4))&0xf0f0f0f)*0x1010101)>>24. Sole caller
 * (module_0001c000_0001dfff.c, lfs_ctz_index body) calls it twice with a
 * single uint32_t argument and uses the result in the standard
 * lfs_ctz_index off/0x1f-shift formula, consistent with lfs_popc's ABI
 * and usage in lfs.c. */
uint lfs_popc(uint param_1)

{
  uint uVar1;
  
  param_1 = param_1 - (param_1 >> 1 & 0x55555555);
  uVar1 = (param_1 >> 2 & 0x33333333) + (param_1 & 0x33333333);
  return (uVar1 + (uVar1 >> 4) & 0xf0f0f0f) * 0x1010101 >> 0x18;
}

/* ============================================================================
 * address:  0x00000b06
 * name:     divide_64_by_32_with_remainder_core
 * size:     668 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Removing unreachable block (ram,0x00000d6c) */

undefined8 divide_64_by_32_with_remainder_core(uint param_1,uint param_2,uint param_3,uint param_4,uint *param_5)

{
  ulonglong uVar1;
  uint uVar2;
  int iVar3;
  uint uVar4;
  uint uVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  uint uVar9;
  uint uVar10;
  uint uVar11;
  uint uVar12;
  bool bVar13;
  
  if (param_4 == 0) {
    iVar3 = LZCOUNT(param_3);
    if (param_2 < param_3) {
      uVar6 = param_1;
      if (iVar3 != 0) {
        param_3 = param_3 << iVar3;
        uVar6 = param_1 << iVar3;
        param_2 = param_1 >> (0x20U - iVar3 & 0xff) | param_2 << iVar3;
      }
      uVar11 = param_3 >> 0x10;
      uVar7 = param_2 / uVar11;
      uVar8 = uVar7 * (param_3 & 0xffff);
      uVar4 = uVar6 >> 0x10 | (param_2 - uVar11 * uVar7) * 0x10000;
      uVar5 = uVar7;
      if (uVar4 <= uVar8 && uVar8 - uVar4 != 0) {
        bVar13 = CARRY4(param_3,uVar4);
        uVar4 = param_3 + uVar4;
        uVar5 = uVar7 - 1;
        if ((!bVar13) && (uVar4 <= uVar8 && uVar8 - uVar4 != 0)) {
          uVar4 = uVar4 + param_3;
          uVar5 = uVar7 - 2;
        }
      }
      uVar9 = (uVar4 - uVar8) / uVar11;
      uVar2 = uVar9 * (param_3 & 0xffff);
      uVar7 = uVar6 & 0xffff | ((uVar4 - uVar8) - uVar11 * uVar9) * 0x10000;
      uVar4 = uVar9;
      if (uVar7 <= uVar2 && uVar2 - uVar7 != 0) {
        bVar13 = CARRY4(param_3,uVar7);
        uVar7 = param_3 + uVar7;
        uVar4 = uVar9 - 1;
        if ((!bVar13) && (uVar7 <= uVar2 && uVar2 - uVar7 != 0)) {
          uVar7 = uVar7 + param_3;
          uVar4 = uVar9 - 2;
        }
      }
      uVar7 = uVar7 - uVar2;
      uVar4 = uVar4 | uVar5 << 0x10;
      uVar6 = 0;
    }
    else {
      if (iVar3 == 0) {
        param_2 = param_2 - param_3;
        uVar6 = 1;
        uVar7 = param_1;
      }
      else {
        param_3 = param_3 << iVar3;
        uVar7 = param_1 << iVar3;
        uVar6 = param_2 >> (0x20U - iVar3 & 0xff);
        uVar2 = param_3 >> 0x10;
        uVar5 = param_1 >> (0x20U - iVar3 & 0xff) | param_2 << iVar3;
        uVar11 = uVar6 / uVar2;
        uVar8 = uVar11 * (param_3 & 0xffff);
        uVar6 = uVar5 >> 0x10 | (uVar6 - uVar2 * uVar11) * 0x10000;
        uVar4 = uVar11;
        if (uVar6 <= uVar8 && uVar8 - uVar6 != 0) {
          bVar13 = CARRY4(param_3,uVar6);
          uVar6 = param_3 + uVar6;
          uVar4 = uVar11 - 1;
          if ((!bVar13) && (uVar6 <= uVar8 && uVar8 - uVar6 != 0)) {
            uVar6 = uVar6 + param_3;
            uVar4 = uVar11 - 2;
          }
        }
        uVar9 = (uVar6 - uVar8) / uVar2;
        uVar11 = uVar9 * (param_3 & 0xffff);
        param_2 = uVar5 & 0xffff | ((uVar6 - uVar8) - uVar2 * uVar9) * 0x10000;
        uVar6 = uVar9;
        if (param_2 <= uVar11 && uVar11 - param_2 != 0) {
          bVar13 = CARRY4(param_3,param_2);
          param_2 = param_3 + param_2;
          uVar6 = uVar9 - 1;
          if ((!bVar13) && (param_2 <= uVar11 && uVar11 - param_2 != 0)) {
            param_2 = param_2 + param_3;
            uVar6 = uVar9 - 2;
          }
        }
        param_2 = param_2 - uVar11;
        uVar6 = uVar6 | uVar4 << 0x10;
      }
      uVar2 = param_3 >> 0x10;
      uVar11 = param_2 / uVar2;
      uVar8 = uVar11 * (param_3 & 0xffff);
      uVar4 = uVar7 >> 0x10 | (param_2 - uVar2 * uVar11) * 0x10000;
      uVar5 = uVar11;
      if (uVar4 <= uVar8 && uVar8 - uVar4 != 0) {
        bVar13 = CARRY4(param_3,uVar4);
        uVar4 = param_3 + uVar4;
        uVar5 = uVar11 - 1;
        if ((!bVar13) && (uVar4 <= uVar8 && uVar8 - uVar4 != 0)) {
          uVar4 = uVar4 + param_3;
          uVar5 = uVar11 - 2;
        }
      }
      uVar9 = (uVar4 - uVar8) / uVar2;
      uVar11 = uVar9 * (param_3 & 0xffff);
      uVar7 = uVar7 & 0xffff | ((uVar4 - uVar8) - uVar2 * uVar9) * 0x10000;
      uVar4 = uVar9;
      if (uVar7 <= uVar11 && uVar11 - uVar7 != 0) {
        bVar13 = CARRY4(param_3,uVar7);
        uVar7 = param_3 + uVar7;
        uVar4 = uVar9 - 1;
        if ((!bVar13) && (uVar7 <= uVar11 && uVar11 - uVar7 != 0)) {
          uVar7 = uVar7 + param_3;
          uVar4 = uVar9 - 2;
        }
      }
      uVar7 = uVar7 - uVar11;
      uVar4 = uVar4 | uVar5 << 0x10;
    }
    if (param_5 != (uint *)0x0) {
      *param_5 = uVar7 >> iVar3;
      param_5[1] = 0;
    }
  }
  else if (param_2 < param_4) {
    if (param_5 != (uint *)0x0) {
      *param_5 = param_1;
      param_5[1] = param_2;
    }
    uVar4 = 0;
    uVar6 = uVar4;
  }
  else {
    iVar3 = LZCOUNT(param_4);
    if (iVar3 == 0) {
      if ((param_4 < param_2) || (param_3 <= param_1)) {
        bVar13 = param_1 < param_3;
        param_1 = param_1 - param_3;
        param_2 = (param_2 - param_4) - (uint)bVar13;
        uVar4 = 1;
      }
      else {
        uVar4 = 0;
      }
      if (param_5 != (uint *)0x0) {
        *param_5 = param_1;
        param_5[1] = param_2;
      }
    }
    else {
      uVar10 = 0x20 - iVar3;
      uVar8 = param_1 << iVar3;
      uVar5 = param_3 >> (uVar10 & 0xff) | param_4 << iVar3;
      uVar6 = param_2 >> (uVar10 & 0xff);
      uVar2 = uVar5 >> 0x10;
      uVar4 = param_1 >> (uVar10 & 0xff) | param_2 << iVar3;
      uVar11 = uVar6 / uVar2;
      uVar9 = uVar11 * (uVar5 & 0xffff);
      uVar7 = uVar4 >> 0x10 | (uVar6 - uVar2 * uVar11) * 0x10000;
      uVar6 = uVar11;
      if (uVar7 <= uVar9 && uVar9 - uVar7 != 0) {
        bVar13 = CARRY4(uVar5,uVar7);
        uVar7 = uVar5 + uVar7;
        uVar6 = uVar11 - 1;
        if ((!bVar13) && (uVar7 <= uVar9 && uVar9 - uVar7 != 0)) {
          uVar7 = uVar7 + uVar5;
          uVar6 = uVar11 - 2;
        }
      }
      uVar11 = (uVar7 - uVar9) / uVar2;
      uVar12 = uVar11 * (uVar5 & 0xffff);
      uVar7 = uVar4 & 0xffff | ((uVar7 - uVar9) - uVar2 * uVar11) * 0x10000;
      uVar4 = uVar11;
      if (uVar7 <= uVar12 && uVar12 - uVar7 != 0) {
        bVar13 = CARRY4(uVar5,uVar7);
        uVar7 = uVar5 + uVar7;
        uVar4 = uVar11 - 1;
        if ((!bVar13) && (uVar7 <= uVar12 && uVar12 - uVar7 != 0)) {
          uVar7 = uVar7 + uVar5;
          uVar4 = uVar11 - 2;
        }
      }
      uVar4 = uVar4 | uVar6 << 0x10;
      uVar1 = (ulonglong)uVar4 * (ulonglong)(param_3 << iVar3);
      if (CONCAT44(uVar7 - uVar12,uVar8) < uVar1) {
        uVar4 = uVar4 - 1;
        uVar1 = uVar1 - CONCAT44(uVar5,param_3 << iVar3);
      }
      if (param_5 != (uint *)0x0) {
        uVar6 = ((uVar7 - uVar12) - (int)(uVar1 >> 0x20)) - (uint)(uVar8 < (uint)uVar1);
        *param_5 = uVar6 << (uVar10 & 0xff) | uVar8 - (uint)uVar1 >> iVar3;
        param_5[1] = uVar6 >> iVar3;
      }
    }
    uVar6 = 0;
  }
  return CONCAT44(uVar6,uVar4);
}

/* ============================================================================
 * address:  0x00000da2
 * name:     compare_strings
 * size:     20 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int compare_strings(byte *param_1,byte *param_2)

{
  byte bVar1;
  uint uVar2;
  bool bVar3;
  
  do {
    uVar2 = (uint)*param_1;
    bVar1 = *param_2;
    bVar3 = uVar2 == 1;
    if (uVar2 != 0) {
      bVar3 = uVar2 == bVar1;
    }
    param_1 = param_1 + 1;
    param_2 = param_2 + 1;
  } while (bVar3);
  return (int)uVar2 - (int)bVar1;
}

/* ============================================================================
 * address:  0x00000db6
 * name:     string_length
 * size:     16 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

uint string_length(char *param_1)

{
  char cVar1;
  char *pcVar2;
  char *pcVar3;
  
  pcVar3 = param_1;
  do {
    pcVar2 = pcVar3 + 1;
    cVar1 = *pcVar3;
    pcVar3 = pcVar2;
  } while (cVar1 != '\0');
  return (uint)(pcVar2 - param_1 - 1);
}

/* ============================================================================
 * address:  0x00000dc8
 * name:     compute_quadratic_root_distance_metric
 * size:     196 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 compute_quadratic_root_distance_metric(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 extraout_s1;
  undefined8 in_d1;
  undefined4 in_s4;
  undefined4 in_s5;
  undefined8 uVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined4 local_30;
  undefined4 uStack_2c;
  
  uVar5 = __aeabi_dadd();
  uVar3 = (undefined4)((ulonglong)uVar5 >> 0x20);
  uVar2 = (undefined4)uVar5;
  uVar5 = __aeabi_dmul(uVar2,uVar3,uVar2,uVar3);
  uVar1 = __aeabi_dadd((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),DAT_00000e98,DAT_00000e9c);
  uVar4 = compute_double_precision_square_root(uVar1);
  uVar5 = __aeabi_dmul();
  uVar1 = __aeabi_dadd((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),DAT_00000e98,DAT_00000e9c);
  compute_double_precision_square_root(uVar1);
  local_30 = (undefined4)in_d1;
  uStack_2c = (undefined4)((ulonglong)in_d1 >> 0x20);
  uVar5 = __aeabi_dsub(local_30,uStack_2c,in_s4,in_s5);
  uVar5 = __aeabi_ddiv((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),DAT_00000ea0,DAT_00000ea4);
  uVar1 = (undefined4)((ulonglong)uVar5 >> 0x20);
  uVar5 = __aeabi_dadd((int)uVar5,uVar1,(int)uVar5,uVar1);
  uVar6 = __aeabi_ddiv(uVar2,uVar3,uVar4,extraout_s1);
  uVar7 = __aeabi_ddiv();
  uVar6 = __aeabi_dsub((int)uVar6,(int)((ulonglong)uVar6 >> 0x20),(int)uVar7,
                       (int)((ulonglong)uVar7 >> 0x20));
  uVar2 = __aeabi_ddiv((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),(int)uVar6,
                       (int)((ulonglong)uVar6 >> 0x20));
  return uVar2;
}

/* ============================================================================
 * address:  0x00000ea8
 * name:     iteratively_refine_distance_metric_until_convergence
 * size:     262 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Heritage AFTER dead removal. Example location: s1 : 0x00000f6e */
/* WARNING: Restarted to delay deadcode elimination for space: register */

undefined4
iteratively_refine_distance_metric_until_convergence(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
            undefined8 *param_5,int param_6,int param_7,int param_8)

{
  undefined4 uVar1;
  undefined4 uVar2;
  int iVar3;
  undefined8 in_d0;
  undefined4 extraout_s1;
  ulonglong uVar4;
  undefined8 uVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  undefined8 local_60;
  
  uVar1 = DAT_00000fc8;
  local_60 = DAT_00000fb0;
  uVar4 = DAT_00000fb8;
  while( true ) {
    if (param_8 <= param_7) break;
    uVar5 = __aeabi_i2d(param_7);
    uVar6 = __aeabi_ddiv((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),0,uVar1);
    uVar5 = __aeabi_i2d(param_3);
    uVar5 = __aeabi_ddiv((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),0,uVar1);
    uVar2 = __aeabi_dsub(DAT_00000fc0,DAT_00000fc4,(int)uVar5,(int)((ulonglong)uVar5 >> 0x20));
    compute_quadratic_root_distance_metric(uVar2);
    extraout_s1 = (undefined4)((ulonglong)in_d0 >> 0x20);
    uVar5 = __aeabi_i2d(param_4);
    uVar5 = __aeabi_ddiv((int)uVar5,(int)((ulonglong)uVar5 >> 0x20),0,uVar1);
    uVar2 = __aeabi_dsub(DAT_00000fc0,DAT_00000fc4,(int)uVar5,(int)((ulonglong)uVar5 >> 0x20));
    compute_quadratic_root_distance_metric(uVar2,extraout_s1,param_1,param_2,(int)uVar6,(int)(uVar6 >> 0x20));
    uVar7 = __aeabi_dsub((int)in_d0,extraout_s1,(int)in_d0,extraout_s1);
    iVar3 = __aeabi_dcmpgt((undefined4)local_60,local_60._4_4_,(int)uVar7,
                         (uint)(uVar7 >> 0x20) & 0x7fffffff);
    if (iVar3 == 0) break;
    if (param_5 != (undefined8 *)0x0) {
      *param_5 = in_d0;
    }
    local_60 = uVar7 & 0x7fffffffffffffff;
    param_7 = param_7 + param_6;
    uVar4 = uVar6;
  }
  return (int)uVar4;
}

/* ============================================================================
 * address:  0x00000fd0
 * name:     validate_and_refine_calibration_distance_metric
 * size:     274 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Heritage AFTER dead removal. Example location: s1 : 0x00001066 */
/* WARNING: Restarted to delay deadcode elimination for space: register */

undefined4
validate_and_refine_calibration_distance_metric(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
            undefined4 param_5,undefined4 param_6,undefined8 *param_7)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined8 uVar4;
  undefined4 uVar5;
  undefined8 uVar6;
  /* Raw callers provide VFP double inputs in d0 and d1; decompiler omitted
   * them from the displayed prototype. */
  undefined8 in_d0;
  undefined8 in_d1;
  
  uVar4 = __aeabi_dadd((uint)in_d0,(uint)(in_d0 >> 0x20),0,0x407f4000);
  iVar1 = __aeabi_dcmpgt((uint)uVar4,(uint)(uVar4 >> 0x20),
                         (uint)in_d1,(uint)(in_d1 >> 0x20));
  uVar2 = DAT_000010f4;
  if (iVar1 == 0) {
    iVar1 = __aeabi_dcmple((uint)in_d0,(uint)(in_d0 >> 0x20),0,0x4082c000);
    uVar2 = DAT_000010fc;
    if ((iVar1 != 0) ||
        (iVar1 = __aeabi_dcmple((uint)in_d1,(uint)(in_d1 >> 0x20),0,0x409db000),
         uVar2 = DAT_00001100, iVar1 != 0)) {
      format_variadic_args_via_format_string(uVar2);
      return 0xffffffff;
    }
    call_0xa6c_with_0x14c58_result_and_10_return_u64();
    uVar5 = 2000;
    iteratively_refine_distance_metric_until_convergence(param_1,param_2,param_3,param_4,param_5,param_6,10,2000,8000);
    call_0xa6c_with_0x14c58_result_and_10_return_u64();
    call_0xa6c_with_0x14c58_result_and_10_return_u64();
    uVar4 = __aeabi_dmul(param_1,param_2,0,DAT_00001104);
    uVar3 = (undefined4)((ulonglong)uVar4 >> 0x20);
    uVar6 = __aeabi_dadd((int)uVar4,uVar3,0,DAT_00001104);
    uVar2 = double_to_i32_trunc_saturating((uint)uVar6,(uint)(uVar6 >> 0x20));
    uVar6 = __aeabi_dsub((int)uVar4,uVar3,0,DAT_00001104);
    uVar2 = double_to_i32_trunc_saturating((uint)uVar6,(uint)(uVar6 >> 0x20));
    iteratively_refine_distance_metric_until_convergence(param_1,param_2,param_3,param_4,param_5,param_6,1,uVar2);
    *param_7 = CONCAT44(param_2,param_1);
    call_0xa6c_with_0x14c58_result_and_10_return_u64();
    iVar1 = __aeabi_dcmpeq(*(undefined4 *)param_7,*(undefined4 *)((int)param_7 + 4),0,0);
    uVar2 = DAT_00001108;
    if (iVar1 == 0) {
      return 0;
    }
  }
  format_variadic_args_via_format_string(uVar2);
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x00001110
 * name:     generate_calibration_distance_table_unsigned
 * size:     324 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void generate_calibration_distance_table_unsigned(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,int param_6)

{
  undefined2 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  int iVar7;
  undefined4 uVar8;
  undefined4 extraout_s1;
  undefined4 extraout_s1_00;
  undefined8 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  undefined2 uStack_e;
  
  uStack_e = (ushort)(param_1 >> 0x10);
  if (((param_1 & 0xffff) < 100) || (uStack_e < 100)) {
    format_variadic_args_via_format_string(DAT_00001278);
    return;
  }
  uVar9 = __aeabi_dcmplt(param_4,param_5,0,DAT_0000127c);
  uVar4 = (undefined4)((ulonglong)uVar9 >> 0x20);
  if (((int)uVar9 == 0) &&
     (uVar9 = __aeabi_dcmplt(param_2,param_3,0,DAT_0000127c),
     uVar4 = (undefined4)((ulonglong)uVar9 >> 0x20), (int)uVar9 == 0)) {
    uVar9 = __aeabi_dmul(param_2,param_3,0,DAT_00001284);
    iVar7 = 0;
    do {
      uVar10 = __aeabi_i2d(iVar7);
      uVar10 = __aeabi_ddiv((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),0,DAT_00001288);
      uVar10 = __aeabi_dsub(DAT_00001258,DAT_0000125c,(int)uVar10,(int)((ulonglong)uVar10 >> 0x20));
      uVar5 = (undefined4)((ulonglong)uVar10 >> 0x20);
      uVar4 = (undefined4)uVar10;
      uVar10 = __aeabi_dadd(uVar4,uVar5,DAT_00001260,DAT_00001264);
      uVar6 = (undefined4)((ulonglong)uVar10 >> 0x20);
      uVar2 = (undefined4)uVar10;
      uVar10 = __aeabi_dmul(uVar2,uVar6,uVar2,uVar6);
      uVar3 = __aeabi_dadd((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),DAT_00001268,DAT_0000126c);
      uVar8 = compute_double_precision_square_root(uVar3);
      uVar10 = __aeabi_dmul(uVar4,uVar5,uVar4,uVar5);
      uVar3 = __aeabi_dadd((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),DAT_00001268,DAT_0000126c);
      uVar3 = compute_double_precision_square_root(uVar3);
      uVar10 = __aeabi_ddiv(uVar2,uVar6,uVar8,extraout_s1);
      uVar11 = __aeabi_ddiv(uVar4,uVar5,uVar3,extraout_s1_00);
      uVar10 = __aeabi_dsub((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),(int)uVar11,
                            (int)((ulonglong)uVar11 >> 0x20));
      uVar10 = __aeabi_dmul((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),(int)uVar9,
                            (int)((ulonglong)uVar9 >> 0x20));
      uVar10 = __aeabi_dmul((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),DAT_00001270,DAT_00001274);
      uVar10 = __aeabi_dadd((int)uVar10,(int)((ulonglong)uVar10 >> 0x20),param_4,param_5);
      uVar1 = (undefined2)double_to_u32_trunc_saturating((uint)uVar10,(uint)(uVar10 >> 0x20));
      *(undefined2 *)(param_6 + iVar7 * 2) = uVar1;
      iVar7 = iVar7 + 1;
    } while (iVar7 != 0x29);
    return;
  }
  format_variadic_args_via_format_string(DAT_00001280,uVar4,param_4,param_5);
  return;
}

/* ============================================================================
 * address:  0x00001290
 * name:     generate_calibration_distance_table
 * size:     252 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void generate_calibration_distance_table(undefined4 param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4,
                 undefined4 param_5,int param_6)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  int iVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  int iVar9;
  undefined4 uVar10;
  undefined4 extraout_s1;
  undefined4 extraout_s1_00;
  undefined8 uVar11;
  undefined8 uVar12;
  undefined8 uVar13;
  
  uVar2 = DAT_000013b4;
  uVar1 = DAT_000013b0;
  iVar9 = 0;
  do {
    uVar11 = __aeabi_i2d(iVar9);
    uVar11 = __aeabi_ddiv((int)uVar11,(int)((ulonglong)uVar11 >> 0x20),0,DAT_000013a8);
    uVar11 = __aeabi_dsub(DAT_00001390,DAT_00001394,(int)uVar11,(int)((ulonglong)uVar11 >> 0x20));
    uVar7 = (undefined4)((ulonglong)uVar11 >> 0x20);
    uVar3 = (undefined4)uVar11;
    uVar11 = __aeabi_dmul(param_2,param_3,0,DAT_000013ac);
    uVar12 = __aeabi_dadd(uVar3,uVar7,DAT_00001398,DAT_0000139c);
    uVar8 = (undefined4)((ulonglong)uVar12 >> 0x20);
    uVar4 = (undefined4)uVar12;
    uVar12 = __aeabi_dmul(uVar4,uVar8,uVar4,uVar8);
    uVar5 = __aeabi_dadd((int)uVar12,(int)((ulonglong)uVar12 >> 0x20),uVar1,uVar2);
    uVar10 = compute_double_precision_square_root(uVar5);
    uVar12 = __aeabi_dmul(uVar3,uVar7,uVar3,uVar7);
    uVar5 = __aeabi_dadd((int)uVar12,(int)((ulonglong)uVar12 >> 0x20),uVar1,uVar2);
    uVar5 = compute_double_precision_square_root(uVar5);
    uVar12 = __aeabi_ddiv(uVar4,uVar8,uVar10,extraout_s1);
    uVar13 = __aeabi_ddiv(uVar3,uVar7,uVar5,extraout_s1_00);
    uVar12 = __aeabi_dsub((int)uVar12,(int)((ulonglong)uVar12 >> 0x20),(int)uVar13,
                          (int)((ulonglong)uVar13 >> 0x20));
    uVar11 = __aeabi_dmul((int)uVar12,(int)((ulonglong)uVar12 >> 0x20),(int)uVar11,
                          (int)((ulonglong)uVar11 >> 0x20));
    uVar11 = __aeabi_dmul((int)uVar11,(int)((ulonglong)uVar11 >> 0x20),DAT_000013a0,DAT_000013a4);
    uVar11 = __aeabi_dadd((int)uVar11,(int)((ulonglong)uVar11 >> 0x20),param_4,param_5);
    iVar6 = double_to_i32_trunc_saturating((uint)uVar11,(uint)(uVar11 >> 0x20));
    *(short *)(param_6 + iVar9 * 2) = (short)((iVar6 << 0xf) / 0xce4);
    iVar9 = iVar9 + 1;
  } while (iVar9 != 0x29);
  return;
}

/* ============================================================================
 * address:  0x000013b8
 * name:     check_calibration_samples_within_tolerance
 * size:     262 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 check_calibration_samples_within_tolerance(int param_1)

{
  undefined8 uVar1;
  char *pcVar2;
  ushort uVar3;
  uint *puVar4;
  undefined4 uVar5;
  ushort *puVar6;
  int iVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  byte *pbVar11;
  undefined4 *puVar12;
  int *piVar13;
  uint local_138 [68];
  
  pcVar2 = DAT_000014c8;
  if (*DAT_000014c8 == '\0') {
    iVar8 = is_pending_slot_transition_armed();
    iVar10 = DAT_000014e8;
    iVar7 = DAT_000014e4;
    uVar1 = DAT_000014c0;
    if (iVar8 != 0) {
      return 0xffffffea;
    }
    if (*pcVar2 == '\0') {
      iVar8 = 0;
      puVar6 = DAT_000014d4;
      puVar12 = DAT_000014d0;
      piVar13 = DAT_000014e0;
      do {
        iVar9 = *(int *)(iVar10 + *piVar13 * 4);
        uVar3 = average_lpadc_samples_over_interval_with_optional_logging(*puVar12,*(undefined4 *)(iVar7 + iVar9 * 4),10,iVar9,uVar1,0);
        iVar8 = iVar8 + 1;
        *puVar6 = uVar3;
        puVar6 = puVar6 + 1;
        puVar12 = puVar12 + 1;
        piVar13 = piVar13 + 1;
      } while (iVar8 != 0x44);
      goto LAB_00001474;
    }
  }
  fill_bytes_with_value(local_138,0,0x110);
  iVar7 = DAT_000014dc;
  iVar10 = 0x80;
  while( true ) {
    iVar8 = 0;
    puVar4 = local_138;
    pbVar11 = DAT_000014cc;
    do {
      iVar8 = iVar8 + 1;
      *puVar4 = (uint)*(ushort *)(iVar7 + (uint)*pbVar11 * 4) + *puVar4;
      puVar4 = puVar4 + 1;
      pbVar11 = pbVar11 + 1;
    } while (iVar8 != 0x44);
    if (iVar10 == 1) break;
    z_impl_k_sleep(2,0);
    iVar10 = iVar10 + -1;
  }
  iVar7 = 0;
  puVar4 = local_138;
  puVar6 = DAT_000014d4;
  do {
    iVar7 = iVar7 + 1;
    *puVar6 = (ushort)((int)((*puVar4 >> 7) * 0xce4) >> 0xf);
    puVar4 = puVar4 + 1;
    puVar6 = puVar6 + 1;
  } while (iVar7 != 0x44);
LAB_00001474:
  if (param_1 == 0) {
    uVar5 = 0;
  }
  else {
    uVar5 = 0;
    iVar7 = 0;
    iVar10 = *DAT_000014d8;
    puVar6 = DAT_000014d4;
    do {
      uVar3 = *(ushort *)(iVar7 * 0x14 + iVar10 + 4);
      iVar8 = (int)(short)*puVar6 - (uint)uVar3;
      if (iVar8 < 0) {
        iVar8 = -iVar8;
      }
      iVar7 = iVar7 + 1;
      if (99 < iVar8) {
        uVar5 = 0xffffffff;
        *puVar6 = uVar3;
      }
      puVar6 = puVar6 + 1;
    } while (iVar7 != 0x44);
  }
  return uVar5;
}

/* ============================================================================
 * address:  0x000014f0
 * name:     build_calibration_curves_for_all_keys
 * size:     668 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Heritage AFTER dead removal. Example location: s1 : 0x00001702 */
/* WARNING: Restarted to delay deadcode elimination for space: register */

undefined4
build_calibration_curves_for_all_keys(undefined4 param_1,undefined4 param_2,undefined2 *param_3,int param_4,int param_5,
            uint param_6)

{
  undefined2 uVar1;
  byte bVar2;
  undefined8 uVar3;
  undefined4 uVar4;
  int iVar5;
  uint uVar6;
  int iVar7;
  undefined4 uVar8;
  int iVar9;
  ushort *puVar10;
  undefined8 uVar11;
  undefined1 *local_5c;
  ushort *local_54;
  byte *local_50;
  undefined8 local_48;
  undefined8 local_40;
  
  uVar3 = DAT_00001790;
  iVar7 = 0;
  uVar8 = 1;
  call_0xa6c_with_0x14c58_result_and_10_return_u64();
  puVar10 = (ushort *)(param_4 + -2);
  local_50 = DAT_00001798;
  local_5c = DAT_0000179c;
  local_54 = DAT_000017a0;
  do {
    puVar10 = puVar10 + 1;
    uVar6 = param_6;
    if (param_6 == 0) {
      local_48 = uVar3;
      local_40 = uVar3;
      uVar11 = __aeabi_ui2d();
      uVar4 = __aeabi_ui2d(*param_3);
      iVar5 = validate_and_refine_calibration_distance_metric(uVar4,param_2,(int)uVar11,(int)((ulonglong)uVar11 >> 0x20),0,0x28,
                           &local_48,&local_40);
      iVar9 = iVar7 * 0x14 + param_5;
      if (iVar5 < 0) {
        *(undefined1 *)(iVar9 + 8) = 0x50;
        *(undefined1 *)(iVar9 + 9) = 0x8d;
        *(undefined1 *)(iVar9 + 0x10) = 0xd5;
        *(undefined1 *)(iVar9 + 10) = 0x97;
        *(undefined1 *)(iVar9 + 0x11) = 0x78;
        *(undefined1 *)(iVar9 + 0xb) = 0x6e;
        *(undefined1 *)(iVar9 + 0x12) = 0xe9;
        *(undefined1 *)(iVar9 + 0xc) = 0x12;
        *(undefined1 *)(iVar9 + 0x13) = 0x26;
        *(undefined1 *)(iVar9 + 0xd) = 0xd0;
        *(undefined1 *)(iVar9 + 0x14) = 0x31;
        *(undefined1 *)(iVar9 + 0xe) = 0x8b;
        *(undefined1 *)(iVar9 + 0x15) = 0x6b;
        *(undefined2 *)(iVar9 + 6) = 0xa9f;
        *(undefined1 *)(iVar9 + 0xf) = 0x40;
        *(undefined1 *)(iVar9 + 0x16) = 0x83;
        *(undefined1 *)(iVar9 + 0x17) = 0x40;
        *(undefined2 *)(iVar9 + 4) = 0x43f;
        uVar8 = 0;
      }
      else {
        *(undefined4 *)(iVar9 + 0x10) = (undefined4)local_40;
        *(undefined4 *)(iVar9 + 8) = (undefined4)local_48;
        *(undefined4 *)(iVar9 + 0xc) = local_48._4_4_;
        *(undefined4 *)(iVar9 + 0x14) = local_40._4_4_;
        *(ushort *)(iVar9 + 6) = *puVar10;
        *(undefined2 *)(iVar9 + 4) = *param_3;
        uVar6 = (uint)*DAT_000017b0;
      }
LAB_000016b6:
      *local_5c = (char)uVar6;
    }
    else {
      if (*local_54 <= *puVar10) {
        if (*puVar10 <= local_54[1]) {
          local_48 = uVar3;
          local_40 = uVar3;
          uVar11 = __aeabi_ui2d();
          uVar4 = __aeabi_ui2d(*param_3);
          iVar5 = validate_and_refine_calibration_distance_metric(uVar4,param_2,(int)uVar11,(int)((ulonglong)uVar11 >> 0x20),0,0x28,
                               &local_48,&local_40);
          iVar9 = iVar7 * 0x14 + param_5;
          if (iVar5 < 0) {
            *(undefined1 *)(iVar9 + 8) = 0x50;
            *(undefined1 *)(iVar9 + 0x10) = 0xd5;
            *(undefined1 *)(iVar9 + 9) = 0x8d;
            *(undefined1 *)(iVar9 + 0x11) = 0x78;
            *(undefined1 *)(iVar9 + 10) = 0x97;
            *(undefined1 *)(iVar9 + 0x12) = 0xe9;
            *(undefined1 *)(iVar9 + 0xb) = 0x6e;
            *(undefined1 *)(iVar9 + 0x13) = 0x26;
            *(undefined1 *)(iVar9 + 0xc) = 0x12;
            *(undefined1 *)(iVar9 + 0x14) = 0x31;
            *(undefined1 *)(iVar9 + 0xd) = 0xd0;
            *(undefined1 *)(iVar9 + 0x15) = 0x6b;
            uVar8 = 0;
            *(undefined1 *)(iVar9 + 0xe) = 0x8b;
            *(undefined1 *)(iVar9 + 0xf) = 0x40;
            *(undefined1 *)(iVar9 + 0x16) = 0x83;
            *(undefined1 *)(iVar9 + 0x17) = 0x40;
            *(ushort *)(iVar9 + 6) = *puVar10;
            uVar1 = *param_3;
            uVar6 = 0;
          }
          else {
            *(undefined4 *)(iVar9 + 0x10) = (undefined4)local_40;
            *(undefined4 *)(iVar9 + 8) = (undefined4)local_48;
            *(undefined4 *)(iVar9 + 0xc) = local_48._4_4_;
            *(undefined4 *)(iVar9 + 0x14) = local_40._4_4_;
            *(ushort *)(iVar9 + 6) = *puVar10;
            uVar1 = *param_3;
          }
          *(undefined2 *)(iVar7 * 0x14 + param_5 + 4) = uVar1;
          goto LAB_000016b6;
        }
      }
      iVar5 = iVar7 * 0x14 + param_5;
      *(undefined1 *)(iVar5 + 8) = 0x50;
      *(undefined1 *)(iVar5 + 0x10) = 0xd5;
      *(undefined1 *)(iVar5 + 9) = 0x8d;
      *(undefined1 *)(iVar5 + 0x11) = 0x78;
      *(undefined1 *)(iVar5 + 10) = 0x97;
      *(undefined1 *)(iVar5 + 0x12) = 0xe9;
      *(undefined1 *)(iVar5 + 0xb) = 0x6e;
      *(undefined1 *)(iVar5 + 0x13) = 0x26;
      *(undefined1 *)(iVar5 + 0xc) = 0x12;
      *(undefined1 *)(iVar5 + 0x14) = 0x31;
      *(undefined1 *)(iVar5 + 0xd) = 0xd0;
      *(undefined1 *)(iVar5 + 0x15) = 0x6b;
      uVar8 = 0;
      *(undefined1 *)(iVar5 + 0xe) = 0x8b;
      *(undefined1 *)(iVar5 + 0xf) = 0x40;
      *(undefined1 *)(iVar5 + 0x16) = 0x83;
      *(undefined1 *)(iVar5 + 0x17) = 0x40;
      *(ushort *)(iVar5 + 6) = *puVar10;
      *(undefined2 *)(iVar5 + 4) = *param_3;
      *local_5c = 0;
    }
    iVar5 = iVar7 * 0x14 + param_5;
    bVar2 = *local_50;
    iVar7 = iVar7 + 1;
    iVar9 = (uint)bVar2 * 0x52;
    param_3 = param_3 + 1;
    generate_calibration_distance_table_unsigned(*(undefined4 *)(iVar5 + 4),*(undefined4 *)(iVar5 + 8),*(undefined4 *)(iVar5 + 0xc),
                 *(undefined4 *)(iVar5 + 0x10),*(undefined4 *)(iVar5 + 0x14),DAT_000017a4 + iVar9);
    iVar9 = iVar9 + DAT_000017a8;
    generate_calibration_distance_table(*(undefined4 *)(iVar5 + 4),*(undefined4 *)(iVar5 + 8),*(undefined4 *)(iVar5 + 0xc),
                 *(undefined4 *)(iVar5 + 0x10),*(undefined4 *)(iVar5 + 0x14),iVar9);
    average_adjacent_u16_pairs_41_into_40(iVar9,(uint)bVar2 * 0x50 + DAT_000017ac);
    local_5c = local_5c + 1;
    local_54 = local_54 + 2;
    local_50 = local_50 + 1;
    if (iVar7 == 0x44) {
      call_0xa6c_with_0x14c58_result_and_10_return_u64();
      return uVar8;
    }
  } while( true );
}

/* ============================================================================
 * address:  0x000017b8
 * name:     initialize_key_context_slots_or_log_error
 * size:     118 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

/* WARNING: Heritage AFTER dead removal. Example location: s1 : 0x000017e2 */
/* WARNING: Restarted to delay deadcode elimination for space: register */

void initialize_key_context_slots_or_log_error(undefined4 param_1,undefined4 param_2,int param_3)

{
  int iVar1;
  undefined4 uVar2;
  int iVar3;
  undefined4 local_28;
  undefined4 uStack_24;
  undefined4 local_20;
  undefined4 uStack_1c;
  
  local_28 = DAT_00001848;
  uStack_24 = DAT_0000184c;
  local_20 = DAT_00001850;
  uStack_1c = DAT_00001854;
  iVar1 = validate_and_refine_calibration_distance_metric((int)DAT_00001838,param_2,(int)DAT_00001830,0,0x28,&local_28,&local_20);
  uVar2 = DAT_00001840;
  if ((-1 < iVar1) && (uVar2 = DAT_00001844, param_3 != 0)) {
    iVar1 = 0;
    do {
      iVar3 = iVar1 * 0x14 + param_3;
      iVar1 = iVar1 + 1;
      *(undefined4 *)(iVar3 + 8) = local_28;
      *(undefined4 *)(iVar3 + 0xc) = uStack_24;
      *(undefined4 *)(iVar3 + 0x10) = local_20;
      *(undefined4 *)(iVar3 + 0x14) = uStack_1c;
      *(undefined2 *)(iVar3 + 6) = 0xa9f;
      *(undefined2 *)(iVar3 + 4) = 0x43f;
    } while (iVar1 != 0x44);
    return;
  }
  write_c_string_and_lf_via_callback(uVar2);
  return;
}

/* ============================================================================
 * address:  0x00001858
 * name:     convert_period_pulse_to_cycles_and_program_timer
 * size:     144 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

int convert_period_pulse_to_cycles_and_program_timer(int param_1,undefined4 param_2,uint param_3,uint param_4,undefined2 param_5)

{
  uint uVar1;
  int iVar2;
  uint uVar3;
  uint uVar4;
  uint uVar5;
  uint local_30;
  int iStack_2c;
  
  iVar2 = (**(code **)(*(int *)(param_1 + 8) + 4))(param_1,param_2,&local_30);
  if (-1 < iVar2) {
    uVar5 = param_3 * iStack_2c + (int)((ulonglong)param_3 * (ulonglong)local_30 >> 0x20);
    uVar3 = __aeabi_uldivmod((int)((ulonglong)param_3 * (ulonglong)local_30),uVar5,DAT_000018e8,
                         DAT_000018ec);
    uVar1 = DAT_000018f0;
    if ((DAT_000018f0 < uVar5) ||
       (uVar4 = param_4 * iStack_2c + (int)((ulonglong)param_4 * (ulonglong)local_30 >> 0x20),
       uVar5 = __aeabi_uldivmod((int)((ulonglong)param_4 * (ulonglong)local_30),uVar4,DAT_000018e8,
                            DAT_000018ec), uVar1 < uVar4)) {
      iVar2 = -0x86;
    }
    else if (uVar3 < uVar5) {
      iVar2 = -0x16;
    }
    else {
      iVar2 = (*(code *)**(undefined4 **)(param_1 + 8))(param_1,param_2,uVar3,uVar5,param_5);
    }
  }
  return iVar2;
}

/* ============================================================================
 * address:  0x00001a50
 * name:     configure_dma_ping_pong_transfer_with_callback
 * size:     214 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void configure_dma_ping_pong_transfer_with_callback(uint param_1,int param_2,uint param_3,int param_4)

{
  int iVar1;
  int iVar2;
  undefined4 uVar3;
  int iVar4;
  uint uVar5;
  uint uVar6;
  int iVar7;
  undefined1 auStack_40 [28];
  
  iVar1 = DAT_00001b28;
  uVar6 = (param_1 & 0x1f) >> 3;
  iVar4 = (param_1 - 2) - uVar6;
  DMA_Deinit(DAT_00001b28);
  DMA_Init(iVar1);
  iVar2 = DAT_00001b3c;
  iVar7 = DAT_00001b3c + 0x10;
  uVar5 = DAT_00001b2c & iVar4 * 0x10000 - 0x10000U | 0x4203;
  DMA_SetupDescriptor(DAT_00001b3c,uVar5,DAT_00001b30,param_2,iVar7);
  DMA_SetupDescriptor(iVar7,param_4 << 4 | (uVar6 + 1) * 0x10000 | param_3 << 1 | (param_3 ^ 1) << 3 |
                     0x4201,DAT_00001b30,param_2 + iVar4 * 4,iVar2);
  uVar3 = DAT_00001b34;
  *(uint *)(iVar1 + 0x20) = *(uint *)(iVar1 + 0x20) | 0x200000;
  DMA_CreateHandle(uVar3,iVar1,0x15);
  uVar3 = DAT_00001b38;
  if (param_4 == 0) {
    uVar3 = 0;
  }
  DMA_SetCallback(DAT_00001b34,uVar3,0);
  DMA_PrepareChannelTransfer(auStack_40,DAT_00001b30,param_2,uVar5,1,0,iVar7);
  DMA_SubmitChannelTransfer(DAT_00001b34,auStack_40);
  DMA_StartTransfer(DAT_00001b34);
  return;
}

/* ============================================================================
 * address:  0x00001b40
 * name:     print_diagnostic_record_dump
 * size:     436 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 print_diagnostic_record_dump(undefined4 *param_1)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  int iVar4;
  
  uVar1 = DAT_00001cd8;
  write_c_string_and_lf_via_callback(DAT_00001cd8);
  uVar3 = DAT_00001ce0;
  uVar2 = DAT_00001cdc;
  format_variadic_args_via_format_string(DAT_00001cdc,param_1[0x46],param_1[0x34],param_1[2],param_1[0x42],param_1[0x39],
               param_1[0x30],param_1[4],param_1[0xd],param_1[0x16],param_1[0x1f],param_1[0x43],
               param_1[0x3a],param_1[0x31],param_1[0x28],param_1[0xe],param_1[0x17]);
  write_c_string_and_lf_via_callback(uVar1);
  format_variadic_args_via_format_string(uVar2,param_1[0x3f],param_1[0x36],param_1[0x2d],param_1[0xb],param_1[0x14],
               param_1[0x41],param_1[0x38],param_1[0x2f],param_1[0x26],param_1[3],param_1[0xc],
               param_1[0x15],param_1[0x1e],param_1[0x27],param_1[5],param_1[0x20]);
  write_c_string_and_lf_via_callback(uVar1);
  format_variadic_args_via_format_string(DAT_00001ce4,param_1[0x18],param_1[0x21],param_1[0x45],param_1[0x3c],param_1[0x33],
               param_1[0x2a],param_1[9],param_1[0x12],param_1[0x1b],param_1[0x24],param_1[7],
               param_1[0x19],param_1[0x1d]);
  write_c_string_and_lf_via_callback(DAT_00001ce8);
  format_variadic_args_via_format_string(DAT_00001cec,param_1[0x2c],param_1[1],param_1[10],param_1[0x13],param_1[0x1c],
               param_1[0xf],param_1[6],param_1[0x40],param_1[0x37],param_1[0x2e],param_1[0x25],
               *param_1,param_1[0x29]);
  write_c_string_and_lf_via_callback(uVar3);
  format_variadic_args_via_format_string(DAT_00001cf0,param_1[0x35],param_1[0x3e],param_1[0x47],param_1[8],param_1[0x11],
               param_1[0x1a],param_1[0x23],param_1[0x44],param_1[0x3b],param_1[0x32]);
  write_c_string_and_lf_via_callback(uVar3);
  if (((int)((uint)*(byte *)(*DAT_00014f50 + 2) << 0x1e) < 0) &&
     (iVar4 = (**(code **)(*DAT_00014f50 + 4))(10), -1 < iVar4)) {
    return 10;
  }
  return 0xffffffff;
}

/* ============================================================================
 * address:  0x00001cf4
 * name:     dma_callback_give_semaphore_when_r2_nonzero
 * size:     16 bytes
 * thunk:    false
 * status:   raw-reconstructed
 * ======================================================================== */

/* Raw span [0x1cf4,0x1cfe): zero r2 returns directly with entry r0 unchanged;
 * nonzero r2 loads the callback's semaphore pointer from literal 0x1d00 and
 * tail-branches to z_impl_k_sem_give at 0x14098. The 16-byte catalog extent
 * includes the alignment NOP and referenced literal through 0x1d04. Preserve
 * the raw r0 passthrough; the nonzero tail target's residual r0 is unresolved
 * by its existing void source model and is represented as extraout_r0. The
 * three DMA_IRQHandle call sites discard callback r0; runtime invocation is
 * unproven. */
undefined4 dma_callback_give_semaphore_when_r2_nonzero(undefined4 in_r0,undefined4 in_r1,undefined4 in_r2,undefined4 in_r3)

{
  undefined4 extraout_r0;

  if (in_r2 != 0) {
    z_impl_k_sem_give(0x20001650);
    return extraout_r0;
  }
  return in_r0;
}

/* ============================================================================
 * address:  0x00001d04
 * name:     log_and_configure_gpio_direction_via_vtable
 * size:     84 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void log_and_configure_gpio_direction_via_vtable(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  undefined4 *puVar2;
  uint *puVar3;
  uint uVar4;
  
  format_variadic_args_via_format_string(DAT_00001d58,param_1,param_3,param_4,param_4);
  iVar1 = DAT_00001d5c;
  puVar3 = *(uint **)(DAT_00001d5c + 0x10);
  puVar2 = *(undefined4 **)(DAT_00001d5c + 8);
  *puVar3 = *puVar3 & 0xffffffbf;
  (*(code *)*puVar2)(iVar1,6,0x20000);
  uVar4 = param_1;
  if ((int)(*puVar3 << 0x19) < 0) {
    uVar4 = param_1 ^ 1;
  }
  if (uVar4 != 0) {
    (**(code **)(*(int *)(iVar1 + 8) + 0xc))(DAT_00001d5c,0x40);
    *DAT_00001d60 = (char)param_1;
    return;
  }
  (**(code **)(*(int *)(iVar1 + 8) + 0x10))(DAT_00001d5c,0x40);
  *DAT_00001d60 = (char)param_1;
  return;
}

/* ============================================================================
 * address:  0x00001d70
 * name:     set_gpio_output_bit_by_index_and_cache_state
 * size:     196 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

void set_gpio_output_bit_by_index_and_cache_state(undefined4 param_1,uint param_2)

{
  undefined1 uVar1;
  code *pcVar2;
  
  uVar1 = (undefined1)param_2;
  switch(param_1) {
  case 0:
    if (**(int **)(DAT_00001e40 + 0x10) << 0x10 < 0) {
      param_2 = param_2 ^ 1;
    }
    if (param_2 == 0) {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0x10);
    }
    else {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0xc);
    }
    (*pcVar2)(DAT_00001e40,0x8000);
    *DAT_00001e3c = uVar1;
    return;
  case 1:
    if (**(int **)(DAT_00001e40 + 0x10) << 4 < 0) {
      param_2 = param_2 ^ 1;
    }
    if (param_2 == 0) {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0x10);
    }
    else {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0xc);
    }
    (*pcVar2)(DAT_00001e40,0x8000000);
    DAT_00001e3c[1] = uVar1;
    return;
  case 2:
    if (**(int **)(DAT_00001e38 + 0x10) << 0x1b < 0) {
      param_2 = param_2 ^ 1;
    }
    if (param_2 == 0) {
      pcVar2 = *(code **)(*(int *)(DAT_00001e38 + 8) + 0x10);
    }
    else {
      pcVar2 = *(code **)(*(int *)(DAT_00001e38 + 8) + 0xc);
    }
    (*pcVar2)(DAT_00001e38,0x10);
    DAT_00001e3c[2] = uVar1;
    break;
  case 3:
    if (**(int **)(DAT_00001e40 + 0x10) << 0xf < 0) {
      param_2 = param_2 ^ 1;
    }
    if (param_2 == 0) {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0x10);
    }
    else {
      pcVar2 = *(code **)(*(int *)(DAT_00001e40 + 8) + 0xc);
    }
    (*pcVar2)(DAT_00001e40,0x10000);
    DAT_00001e3c[3] = uVar1;
    return;
  }
  return;
}

/* ============================================================================
 * address:  0x00001ed0
 * name:     shift_out_configuration_bit_via_gpio_toggle
 * size:     198 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 shift_out_configuration_bit_via_gpio_toggle(uint param_1,undefined4 param_2,undefined4 param_3,undefined4 param_4)

{
  int iVar1;
  uint *puVar2;
  int iVar3;
  code *pcVar4;
  uint uVar5;
  
  puVar2 = DAT_00001f9c;
  iVar1 = DAT_00001f98;
  if (param_1 < 8) {
    iVar3 = **(int **)(DAT_00001f98 + 0x10);
    *DAT_00001f9c = param_1;
    if (iVar3 << 7 < 0) {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0xc);
    }
    else {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0x10);
    }
    (*pcVar4)(iVar1,0x1000000,puVar2,pcVar4,param_4);
    uVar5 = param_1;
    if (**(int **)(DAT_00001fa0 + 0x10) << 0xc < 0) {
      uVar5 = ~param_1;
    }
    if ((uVar5 & 1) == 0) {
      pcVar4 = *(code **)(*(int *)(DAT_00001fa0 + 8) + 0x10);
    }
    else {
      pcVar4 = *(code **)(*(int *)(DAT_00001fa0 + 8) + 0xc);
    }
    (*pcVar4)(DAT_00001fa0,0x80000);
    uVar5 = param_1 >> 1;
    if (**(int **)(iVar1 + 0x10) < 0) {
      uVar5 = ~uVar5;
    }
    if ((uVar5 & 1) == 0) {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0x10);
    }
    else {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0xc);
    }
    (*pcVar4)(DAT_00001f98,0x80000000);
    param_1 = param_1 >> 2;
    if (**(int **)(iVar1 + 0x10) << 0x1b < 0) {
      param_1 = param_1 ^ 1;
    }
    if (param_1 == 0) {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0x10);
    }
    else {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0xc);
    }
    (*pcVar4)(DAT_00001f98,0x10);
    if (**(int **)(iVar1 + 0x10) << 7 < 0) {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0x10);
    }
    else {
      pcVar4 = *(code **)(*(int *)(iVar1 + 8) + 0xc);
    }
    (*pcVar4)(DAT_00001f98,0x1000000);
    z_impl_k_sleep(1,0);
    return 0;
  }
  return 0xffffffea;
}

/* ============================================================================
 * address:  0x00001fa4
 * name:     initialize_lpadc_with_dma_fixed_channels_and_scale
 * size:     190 bytes
 * thunk:    false
 * status:   ok
 * ======================================================================== */

undefined4 initialize_lpadc_with_dma_fixed_channels_and_scale(int param_1)

{
  int iVar1;
  undefined4 uVar2;
  int *piVar3;
  undefined4 extraout_r1;
  uint *puVar4;
  uint uVar5;
  uint *puVar6;
  int iVar7;
  
  iVar1 = DAT_00002064;
  uVar5 = *(uint *)(DAT_00002064 + 0xe0);
  while ((uVar5 & 0x1f) != 0) {
    uVar5 = *(uint *)(DAT_00002064 + 0xe0);
  }
  LPADC_SetConvCommandConfig(DAT_00002064,1,DAT_00002068);
  LPADC_SetConvCommandConfig(iVar1,2,DAT_0000206c);
  LPADC_SetConvCommandConfig(iVar1,3,DAT_00002070);
  *(uint *)(iVar1 + 0x18) = *(uint *)(iVar1 + 0x18) & 0xfffffffe;
  iVar7 = 0;
  *(undefined4 *)(iVar1 + 0xe0) = 0x20000;
  uVar2 = DAT_00002074;
  *(uint *)(iVar1 + 0x1c) = *(uint *)(iVar1 + 0x1c) | 1;
  configure_dma_ping_pong_transfer_with_callback(0x48,uVar2);
  configure_indexed_trigger_from_mask(iVar1,1,0,0);
  do {
    shift_out_configuration_bit_via_gpio_toggle(iVar7);
    iVar7 = iVar7 + 1;
    attach_clock_then_configure_peripheral_descriptor(1);
    set_then_clear_bit1_and_set_bit0_at_offset4();
  } while (iVar7 != 8);
  z_impl_k_sem_take(DAT_00002078,extraout_r1,0xffffffff,0xffffffff);
  clear_bit0_in_u32_at_0x40009004();
  piVar3 = (int *)(param_1 + -4);
  puVar4 = DAT_0000207c + 0x48;
  puVar6 = DAT_0000207c;
  do {
    puVar6 = puVar6 + 1;
    piVar3 = piVar3 + 1;
    *piVar3 = (int)((*puVar6 & 0xffff) * 0xce4) >> 0xf;
  } while (puVar6 != puVar4);
  return 0;
}

