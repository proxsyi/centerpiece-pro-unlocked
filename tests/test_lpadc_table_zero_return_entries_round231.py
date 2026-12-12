import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
SOURCE = ROOT / "src/module_00018000_00019fff.c"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
TABLE_START = 0x223B0
ENTRIES = (
    (0x18C02, 0x223BC, 0x18C03, "return_zero_0x18c02"),
    (0x18CA4, 0x223C0, 0x18CA5, "return_zero_0x18ca4"),
)


def manifest_rows():
    with MANIFEST.open(newline="") as stream:
        return [
            {
                "start": int(row["address"], 0),
                "end": int(row["address"], 0) + int(row["size_bytes"], 0),
                "name": row["name"],
                "status": row["decompile_status"],
            }
            for row in csv.DictReader(stream)
        ]


def disassemble_span(start, end):
    return subprocess.check_output(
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
            f"--start-address={start:#x}",
            f"--stop-address={end:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


class LpadcTableZeroReturnEntriesRound231Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.rows = manifest_rows()
        cls.source = SOURCE.read_text()

    def test_candidate_image_and_table_words_pin_two_thumb_entries(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x1E598)[0], TABLE_START)
        for entry, literal, tagged_pointer, _ in ENTRIES:
            with self.subTest(entry=hex(entry)):
                self.assertEqual(
                    struct.unpack_from("<I", self.image, literal)[0], tagged_pointer
                )
                self.assertEqual(tagged_pointer & ~1, entry)
                self.assertEqual(self.image[entry : entry + 4], bytes.fromhex("00207047"))

    def test_forced_thumb_decode_confirms_exact_four_byte_leaf_extents(self):
        for entry, _, _, _ in ENTRIES:
            with self.subTest(entry=hex(entry)):
                output = disassemble_span(entry, entry + 4)
                expected_start = rf"{entry:05x}:\s+2000\s+movs\s+r0,\s*#0"
                expected_return = rf"{entry + 2:05x}:\s+4770\s+bx\s+lr"
                self.assertRegex(output, expected_start)
                self.assertRegex(output, expected_return)

    def test_manifest_and_source_catalog_both_entries_without_runtime_claims(self):
        for entry, _, _, name in ENTRIES:
            with self.subTest(entry=hex(entry)):
                matches = [row for row in self.rows if row["start"] == entry]
                self.assertEqual(
                    matches,
                    [
                        {
                            "start": entry,
                            "end": entry + 4,
                            "name": name,
                            "status": "raw-reconstructed",
                        }
                    ],
                )
                self.assertRegex(
                    self.source,
                    rf"undefined4 {name}\(void\)\s*\{{\s*return 0;\s*\}}",
                )


if __name__ == "__main__":
    unittest.main()
