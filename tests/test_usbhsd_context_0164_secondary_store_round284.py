from __future__ import annotations

import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
    "dispatcher_candidate": (
        0x132CC,
        0x13920,
        "f26dc563ae0e6caf4a9a3d112a34f71f3408a8c827dc810dd57f8655c7d0b201",
    ),
    "caller": (
        0x1CE2C,
        0x1CE88,
        "6550ff43be99dafdf903356b002b3826b1d28b24c38cfcdeef7474becd55d50d",
    ),
    "mode4_initializer_tail": (
        0x10B10,
        0x10B32,
        "366fb598524ad5f4b5a912ac2ba4c9ffcf8454e790c789bfca8f04d14dd9d892",
    ),
}
INSTRUCTION = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
    r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
    re.MULTILINE,
)


def disassemble(image: Path, start: int = 0, stop: int | None = None) -> str:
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
    ]
    if start:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(image))
    return subprocess.check_output(command, text=True)


class CandidateUsbhsdContext0164SecondaryStoreRound284Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_exact_spans(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, stop, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(
                    hashlib.sha256(self.image[start:stop]).hexdigest(), digest
                )

    def test_full_image_direct_immediate_offset_0164_store_screen(self) -> None:
        hits = []
        for match in INSTRUCTION.finditer(disassemble(IMAGE)):
            address = int(match.group(1), 16)
            mnemonic = match.group(2).lower()
            operands = match.group(3)
            if mnemonic.startswith("str") and re.search(
                r",\s*\[r\d+,\s*#(?:356|0x164)\]", operands
            ):
                hits.append((address, mnemonic, operands.split("\t")[0].strip()))
        self.assertEqual(
            hits,
            [
                (0x10B1C, "str.w", "r3, [r4, #356]"),
                (0x13342, "strb.w", "r5, [r4, #356]"),
            ],
        )
        # This forced-Thumb immediate-form screen does not exclude aliases,
        # indexed/computed addressing, stores through helpers, or indirect calls.

    def test_secondary_context_byte_store_and_bounded_argument_provenance(self) -> None:
        image = self.image
        self.assertEqual(struct.unpack_from("<I", image, 0x10B40)[0], 0x40100100)
        mode4 = disassemble(IMAGE, 0x10B10, 0x10B32)
        self.assertRegex(mode4, r"(?m)^\s*10b1c:.*str\.w\s+r3,\s*\[r4,\s*#356\]")

        caller = disassemble(IMAGE, 0x1CE2C, 0x1CE88)
        patterns = (
            r"1ce2c:.*push",
            r"1ce32:.*mov\s+r4,\s*r0",
            r"1ce36:.*sub\.w\s+r5,\s*r0,\s*#72",
            r"1ce64:.*mov\s+r0,\s*r5",
            r"1ce66:.*bl\s+0x132cc",
        )
        cursor = 0
        for pattern in patterns:
            found = re.search(pattern, caller[cursor:])
            self.assertIsNotNone(found, pattern)
            assert found is not None
            cursor += found.end()

        body = disassemble(IMAGE, 0x132CC, 0x13358)
        self.assertRegex(body, r"(?m)^\s*132dc:.*mov\s+r4,\s*r0")
        self.assertRegex(body, r"(?m)^\s*132de:.*ldrb\.w\s+r5,\s*\[r0,\s*#94\]")
        self.assertRegex(body, r"(?m)^\s*132e2:.*ldrb\.w\s+r8,\s*\[r0,\s*#95\]")
        self.assertRegex(body, r"(?m)^\s*13342:.*strb\.w\s+r5,\s*\[r4,\s*#356\]")
        self.assertRegex(body, r"(?m)^\s*13346:.*strb\.w\s+r8,\s*\[r4,\s*#357\]")

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        self.assertFalse(
            any(
                int(row["address"], 16) <= 0x132CC
                and int(row["address"], 16) + int(row["size_bytes"]) >= 0x13920
                for row in rows
            ),
            "the selected dispatcher candidate remains a manifest gap",
        )
        # The caller proves an argument relation only for this bounded path;
        # it does not establish that the argument aliases the mode-6 USB state.

    def test_direct_call_census_to_dispatcher_candidate(self) -> None:
        calls = []
        for match in INSTRUCTION.finditer(disassemble(IMAGE)):
            address = int(match.group(1), 16)
            mnemonic = match.group(2).lower()
            operands = match.group(3)
            if mnemonic.startswith("bl") and re.search(r"\b0x132cc\b", operands):
                calls.append(address)
        self.assertEqual(calls, [0x1CE66])
        # Direct-transfer decoding is not a census of computed/indirect callers.


if __name__ == "__main__":
    unittest.main()
