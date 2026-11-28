#!/usr/bin/env python3
"""List Thumb-16 literal loads matching a pinned candidate's MMIO bases.

This is a heuristic sweep, not an instruction-boundary or code/data classifier.
Use bounded disassembly to validate any reported site before interpreting it.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
from collections import defaultdict
from pathlib import Path

EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
CANDIDATE_VALUES = {
    0x40020000, 0x40034000, 0x40082000, 0x40084000,
    0x40094000, 0x400A0000, 0x40100000,
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="hash-pinned raw firmware image")
    args = parser.parse_args()
    image = args.image.read_bytes()
    digest = hashlib.sha256(image).hexdigest()
    if digest != EXPECTED_SHA256:
        parser.error(f"unexpected SHA-256 {digest}; expected {EXPECTED_SHA256}")

    hits: dict[int, list[tuple[int, int]]] = defaultdict(list)
    # Thumb-1 LDR literal encoding: 01001 Rt imm8; PC is Align(site + 4, 4).
    for site in range(0, len(image) - 1, 2):
        halfword = struct.unpack_from("<H", image, site)[0]
        if halfword >> 12 != 0x4 or ((halfword >> 8) & 0xF) < 8:
            continue
        literal_offset = ((site + 4) & ~3) + ((halfword & 0xFF) * 4)
        if literal_offset + 4 > len(image):
            continue
        value = struct.unpack_from("<I", image, literal_offset)[0]
        if value in CANDIDATE_VALUES:
            hits[value].append((site, literal_offset))

    print(f"image_bytes={len(image)} sha256={digest}")
    print("CAUTION: every halfword was scanned; hits require instruction-boundary validation.")
    for value in sorted(hits):
        refs = ", ".join(f"site=0x{s:x}/literal=0x{l:x}" for s, l in hits[value])
        print(f"0x{value:08x}: {refs}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
