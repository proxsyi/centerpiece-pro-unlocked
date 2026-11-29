#!/usr/bin/env python3
"""Bounded static scan for direct references to the candidate setup-pointer table.

This is a byte-level heuristic, not a complete Thumb disassembler or proof of
unreachability. It intentionally scans the whole hash-pinned image, including
data, so any nonzero hit requires instruction-boundary validation.
"""
from __future__ import annotations

import hashlib
import struct
from pathlib import Path

IMAGE = Path(__file__).resolve().parents[2] / "firmware" / "cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
TABLE_START = 0x1E100
TABLE_END = 0x1E180
TABLE_SHA256 = "4631083633a3cdafad2f182a537d625e910447495899bac486fddb155c8de78c"


def u16(data: bytes, at: int) -> int:
    return struct.unpack_from("<H", data, at)[0]


def u32(data: bytes, at: int) -> int:
    return struct.unpack_from("<I", data, at)[0]


def thumb16_ldr_literal_target(at: int, h: int) -> int | None:
    if h & 0xF800 != 0x4800:
        return None
    return ((at + 4) & ~3) + ((h & 0xFF) << 2)


def thumb16_adr_target(at: int, h: int) -> int | None:
    if h & 0xF800 != 0xA000:
        return None
    return ((at + 4) & ~3) + ((h & 0xFF) << 2)


def thumb32_ldr_literal_target(at: int, h1: int, h2: int) -> int | None:
    if h1 not in (0xF8DF, 0xF85F):
        return None
    base = (at + 4) & ~3
    imm = h2 & 0x0FFF
    return base + imm if h1 == 0xF8DF else base - imm


def thumb32_pc_addsub_target(at: int, h1: int, h2: int) -> int | None:
    masked = h1 & 0xFBF0
    if masked not in (0xF200, 0xF2A0) or (h1 & 0xF) != 0xF:
        return None
    imm = (((h1 >> 10) & 1) << 11) | (((h2 >> 12) & 7) << 8) | (h2 & 0xFF)
    base = (at + 4) & ~3
    return base + imm if masked == 0xF200 else base - imm


def main() -> None:
    data = IMAGE.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    assert digest == IMAGE_SHA256, f"candidate SHA-256 mismatch: {digest}"
    table = data[TABLE_START:TABLE_END]
    assert len(table) == 128
    table_digest = hashlib.sha256(table).hexdigest()
    assert table_digest == TABLE_SHA256, f"table SHA-256 mismatch: {table_digest}"

    # Small decoder sanity checks against hand-constructed Thumb encodings.
    assert thumb16_ldr_literal_target(0x1E0FC, 0x4800) == TABLE_START
    assert thumb16_adr_target(0x1E0F0, 0xA003) == TABLE_START
    assert thumb32_ldr_literal_target(0x1E0FC, 0xF8DF, 0x0000) == TABLE_START
    assert thumb32_pc_addsub_target(0x1E0FC, 0xF20F, 0x0000) == TABLE_START

    print(f"IMAGE_SHA256={digest}")
    print(f"TABLE_RANGE=[0x{TABLE_START:x},0x{TABLE_END:x}) TABLE_SHA256={table_digest}")
    print("TABLE_ROWS=index,offset,word0,word1 (little-endian 8-byte rows)")
    for i in range(16):
        a = TABLE_START + i * 8
        x, y = struct.unpack_from("<II", data, a)
        print(f"TABLE_ROW={i:02d},0x{a:06x},0x{x:08x},0x{y:08x}")

    raw_pointer_hits = []
    for at in range(0, len(data) - 3):
        value = u32(data, at)
        if TABLE_START <= (value & ~1) < TABLE_END:
            raw_pointer_hits.append((at, value))

    t16_ldr_hits = []
    t16_adr_hits = []
    t32_ldr_hits = []
    t32_pc_hits = []
    for at in range(0, len(data) - 1, 2):
        h = u16(data, at)
        lit = thumb16_ldr_literal_target(at, h)
        if lit is not None and 0 <= lit <= len(data) - 4:
            value = u32(data, lit)
            if TABLE_START <= (value & ~1) < TABLE_END:
                t16_ldr_hits.append((at, lit, value))
        target = thumb16_adr_target(at, h)
        if target is not None and TABLE_START <= target < TABLE_END:
            t16_adr_hits.append((at, target))

        if at + 4 <= len(data):
            h1, h2 = struct.unpack_from("<HH", data, at)
            lit = thumb32_ldr_literal_target(at, h1, h2)
            if lit is not None and 0 <= lit <= len(data) - 4:
                value = u32(data, lit)
                if TABLE_START <= (value & ~1) < TABLE_END:
                    t32_ldr_hits.append((at, lit, value))
            target = thumb32_pc_addsub_target(at, h1, h2)
            if target is not None and TABLE_START <= target < TABLE_END:
                t32_pc_hits.append((at, target))

    print(f"RAW_UNALIGNED_POINTER_HITS={len(raw_pointer_hits)} {raw_pointer_hits}")
    print(f"THUMB16_LDR_LITERAL_POINTER_HITS={len(t16_ldr_hits)} {t16_ldr_hits}")
    print(f"THUMB16_ADR_TARGET_HITS={len(t16_adr_hits)} {t16_adr_hits}")
    print(f"THUMB32_LDR_LITERAL_POINTER_HITS={len(t32_ldr_hits)} {t32_ldr_hits}")
    print(f"THUMB32_PC_ADD_SUB_TARGET_HITS={len(t32_pc_hits)} {t32_pc_hits}")
    print("LIMIT=whole-image byte scan; code/data boundaries are not inferred; indirect/computed/runtime access is not excluded")


if __name__ == "__main__":
    main()
