#!/usr/bin/env python3
"""Bounded raw-byte scan for candidate handler-pointer data references.

This is a heuristic over the hash-pinned image, not a complete Thumb disassembler:
all hits need instruction-boundary validation, and negative results do not prove
unreachability.
"""
from __future__ import annotations

import hashlib
import struct
from pathlib import Path

IMAGE = Path(__file__).resolve().parents[2] / "firmware" / "cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
TABLES = {
    "handler_pointer_words": (0x22240, 0x222A0, "6fcce378e10cbeaa4b82b150656193a0fc6324a91ff00c442a077ed19e53f76c"),
    "registry_pointer_pair_block": (0x1E000, 0x1E060, "0be4f3c9630d58ecf7a527b9f95cd01e1ff0e61d3599d8cc08b77a98a8b0777d"),
}
HANDLERS = {
    0xB08C: "function b08c",
    0xB0AC: "function b0ac",
    0xB0CC: "function b0cc (+0x250 read)",
    0xB104: "function b104 (+0x250 read)",
    0xB168: "function b168 (+0x24c read)",
    0xB2AC: "code block b2ac",
    0x17DBC: "function 17dbc",
}


def u16(data: bytes, at: int) -> int:
    return struct.unpack_from("<H", data, at)[0]


def u32(data: bytes, at: int) -> int:
    return struct.unpack_from("<I", data, at)[0]


def in_table(address: int) -> str | None:
    for name, (start, end, _) in TABLES.items():
        if start <= address < end:
            return name
    return None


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
    print(f"IMAGE_SIZE={len(data)} IMAGE_SHA256={digest}")

    for name, (start, end, expected) in TABLES.items():
        chunk = data[start:end]
        actual = hashlib.sha256(chunk).hexdigest()
        assert actual == expected, f"{name} hash mismatch: {actual}"
        print(f"TABLE={name} RANGE=[0x{start:x},0x{end:x}) SIZE={len(chunk)} SHA256={actual}")
        for at in range(start, end - 3, 4):
            value = u32(data, at)
            target = value & ~1
            label = HANDLERS.get(target, "")
            if label:
                print(f"TABLE_HANDLER={name} SLOT=0x{at:x} WORD=0x{value:08x} TARGET=0x{target:x} LABEL={label}")

    raw_hits: list[tuple[int, int]] = []
    for at in range(len(data) - 3):
        value = u32(data, at)
        if (value & ~1) in HANDLERS:
            raw_hits.append((at, value))
    print(f"RAW_HANDLER_POINTER_HITS={len(raw_hits)}")
    for at, value in raw_hits:
        print(f"RAW_HANDLER_POINTER=0x{at:x}:0x{value:08x}:{HANDLERS[value & ~1]}")

    raw_table_refs: list[tuple[int, int, str]] = []
    for at in range(len(data) - 3):
        value = u32(data, at) & ~1
        name = in_table(value)
        if name:
            raw_table_refs.append((at, value, name))
    print(f"RAW_TABLE_POINTER_HITS={len(raw_table_refs)}")
    for at, value, name in raw_table_refs:
        print(f"RAW_TABLE_POINTER=0x{at:x}:0x{value:x}:{name}")

    ldr_hits: list[tuple[int, int, int, str]] = []
    adr_hits: list[tuple[int, int, str]] = []
    wide_add_hits: list[tuple[int, int, str]] = []
    for at in range(0, len(data) - 1, 2):
        h = u16(data, at)
        literal = thumb16_ldr_literal_target(at, h)
        if literal is not None and 0 <= literal <= len(data) - 4:
            value = u32(data, literal)
            table = in_table(value & ~1)
            if table or (value & ~1) in HANDLERS:
                ldr_hits.append((at, literal, value, table or HANDLERS[value & ~1]))
        target = thumb16_adr_target(at, h)
        if target is not None:
            table = in_table(target)
            if table is not None:
                adr_hits.append((at, target, table))
        if at + 4 <= len(data):
            h1, h2 = struct.unpack_from("<HH", data, at)
            literal = thumb32_ldr_literal_target(at, h1, h2)
            if literal is not None and 0 <= literal <= len(data) - 4:
                value = u32(data, literal)
                table = in_table(value & ~1)
                if table or (value & ~1) in HANDLERS:
                    ldr_hits.append((at, literal, value, table or HANDLERS[value & ~1]))
            target = thumb32_pc_addsub_target(at, h1, h2)
            if target is not None:
                table = in_table(target)
                if table is not None:
                    wide_add_hits.append((at, target, table))

    print(f"THUMB_LITERAL_LOAD_POINTER_HITS={len(ldr_hits)}")
    for at, literal, value, label in ldr_hits:
        print(f"LDR_LITERAL=0x{at:x} SLOT=0x{literal:x} VALUE=0x{value:08x} TARGET={label}")
    print(f"THUMB16_ADR_TABLE_HITS={len(adr_hits)} {adr_hits}")
    print(f"THUMB32_PC_ADD_SUB_TABLE_HITS={len(wide_add_hits)} {wide_add_hits}")
    print("LIMIT=whole-image halfword scan including data; candidate instruction boundaries are not inferred; computed/indirect/runtime references are not excluded")


if __name__ == "__main__":
    main()
