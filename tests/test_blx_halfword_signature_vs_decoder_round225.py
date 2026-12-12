import hashlib
import re
import struct
import subprocess
import unittest
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
EXPECTED_REGISTER_COUNTS = {
    "r2": 3,
    "r3": 162,
    "r4": 11,
    "r5": 20,
    "r6": 11,
    "r7": 8,
    "r8": 3,
    "r9": 4,
    "fp": 1,
    "sl": 2,
    "sp": 1,
}
EXPECTED_EMBEDDED_HALFWORD_OFFSETS = (
    0x0B08,
    0x13BA,
    0x18FA,
    0x3326,
    0x343E,
    0x36D6,
    0x4CAA,
    0x6F6E,
    0x772E,
    0x7996,
    0x88A4,
    0x88DE,
    0x8CB0,
    0x8D40,
    0x8D52,
    0x9566,
    0xA286,
    0xA2C2,
    0xA542,
    0xB916,
    0xDA4E,
    0x111FE,
    0x125E6,
    0x12D6E,
    0x14D7C,
    0x14DBC,
    0x17F84,
    0x19010,
    0x1AD06,
    0x1B484,
)


def decode_whole_image(image_path):
    output = subprocess.check_output(
        [
            "arm-none-eabi-objdump",
            "-D",
            "-b",
            "binary",
            "-m",
            "arm",
            "-M",
            "force-thumb",
            "--adjust-vma=0",
            str(image_path),
        ],
        text=True,
    )
    pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2,8}\s+)+)"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*)$"
    )
    decoded = {}
    for line in output.splitlines():
        match = pattern.match(line)
        if not match:
            continue
        address = int(match.group(1), 16)
        encoded = match.group(2).split()
        decoded[address] = (
            sum(len(group) // 2 for group in encoded),
            match.group(3).lower(),
            match.group(4).strip().lower(),
        )
    return decoded


class BlxHalfwordSignatureVsDecoderRound225Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.decoded = decode_whole_image(FIRMWARE)
        cls.blx = {
            address: row for address, row in cls.decoded.items() if row[1] == "blx"
        }
        cls.raw_signatures = {
            offset
            for offset in range(0, len(cls.image) - 1, 2)
            if struct.unpack_from("<H", cls.image, offset)[0] & 0xFF87 == 0x4780
        }

    def test_forced_thumb_instruction_listing_reproduces_226_blx_starts(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(len(self.image), 153296)
        self.assertEqual(len(self.blx), 226)
        self.assertEqual(
            Counter(operands for _, _, operands in self.blx.values()),
            EXPECTED_REGISTER_COUNTS,
        )

    def test_halfword_bitmask_finds_30_signatures_inside_wide_instructions(self):
        self.assertEqual(len(self.raw_signatures), 256)
        self.assertEqual(set(self.blx), self.raw_signatures & set(self.decoded))
        embedded = self.raw_signatures - set(self.decoded)
        self.assertEqual(tuple(sorted(embedded)), EXPECTED_EMBEDDED_HALFWORD_OFFSETS)
        for offset in embedded:
            with self.subTest(offset=hex(offset)):
                owner = self.decoded[offset - 2]
                self.assertEqual(owner[0], 4)
                self.assertEqual(offset - 2 + owner[0], offset + 2)


if __name__ == "__main__":
    unittest.main()
