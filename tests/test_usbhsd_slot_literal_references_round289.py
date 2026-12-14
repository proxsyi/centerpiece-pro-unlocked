from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
EXPECTED_INSTRUCTION_LINES = 57_940
SLOT_BASE = 0x20000D00
SLOT_BASE_LITERAL_POOLS = {
    0x13034: (0x13022, "r2", "[pc, #16]"),
    0x13054: (0x13038, "r3", "[pc, #24]"),
    0x1307C: (0x1305A, "r5", "[pc, #32]"),
    0x13164: (0x130BE, "r4", "[pc, #164]"),
}
INSTRUCTION = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
    r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
    re.MULTILINE,
)
LITERAL_ANNOTATION = re.compile(r"@\s*\(0x([0-9a-fA-F]+)\)")


def disassemble() -> str:
    command = [
        "arm-none-eabi-objdump",
        "-D",
        "-b",
        "binary",
        "-m",
        "arm",
        "-M",
        "force-thumb",
        "--adjust-vma=0",
        str(IMAGE),
    ]
    return subprocess.check_output(command, text=True)


def exact_word_offsets(image: bytes, value: int) -> list[int]:
    encoded = struct.pack("<I", value)
    offsets = []
    start = 0
    while True:
        offset = image.find(encoded, start)
        if offset < 0:
            return offsets
        offsets.append(offset)
        start = offset + 1


class CandidateIndexedSlotLiteralReferenceRound289Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_slot_base_literal_words_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            exact_word_offsets(self.image, SLOT_BASE),
            sorted(SLOT_BASE_LITERAL_POOLS),
        )
        self.assertEqual(exact_word_offsets(self.image, 0x20000F80), [])
        self.assertEqual(exact_word_offsets(self.image, 0x20000D04), [])
        self.assertEqual(exact_word_offsets(self.image, 0x20000F84), [])
        for pool in SLOT_BASE_LITERAL_POOLS:
            self.assertEqual(
                int.from_bytes(self.image[pool : pool + 4], "little"), SLOT_BASE
            )

    def test_full_image_literal_loads_reference_only_the_four_slot_base_pools(self) -> None:
        parsed = list(INSTRUCTION.finditer(disassemble()))
        self.assertEqual(len(parsed), EXPECTED_INSTRUCTION_LINES)

        references = []
        for match in parsed:
            address = int(match.group(1), 16)
            mnemonic = match.group(2).lower()
            operands = match.group(3)
            annotation = LITERAL_ANNOTATION.search(operands)
            if not mnemonic.startswith("ldr") or annotation is None:
                continue
            pool = int(annotation.group(1), 16)
            if pool in SLOT_BASE_LITERAL_POOLS:
                references.append(
                    (pool, address, mnemonic, operands.split("\t")[0].strip())
                )

        expected = [
            (pool, details[0], "ldr", f"{details[1]}, {details[2]}")
            for pool, details in sorted(SLOT_BASE_LITERAL_POOLS.items())
        ]
        self.assertEqual(references, expected)

        # This is a direct PC-relative literal-load screen in a forced-Thumb
        # decode, not a census of computed, indirect, or runtime references.


if __name__ == "__main__":
    unittest.main()
