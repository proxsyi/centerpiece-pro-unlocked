from __future__ import annotations

import csv
import hashlib
import re
import struct
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE_PATH = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
WRAPPERS = (
    (
        0x192C4,
        0x192CA,
        100,
        "set_pwm_duty_cycle_percent_to_100",
        "a884d761f9d7e105f20432c77d8a73b6ef81f731ce587634bc1592dd19ef23d0",
    ),
    (
        0x192CA,
        0x192D0,
        0,
        "set_pwm_duty_cycle_percent_to_0",
        "cdda5f901a3b292af521cd59abeb08dff4ef2e13c83dfb636903e7f549568d79",
    ),
)


def _word(image: bytes, address: int) -> int:
    return struct.unpack_from("<I", image, address)[0]


def _decode_thumb_bw_target(image: bytes, address: int) -> int:
    first, second = struct.unpack_from("<HH", image, address)
    if first & 0xF800 != 0xF000 or second & 0xD000 != 0x9000:
        raise AssertionError(f"{address:#x} is not an unconditional Thumb B.W")
    sign = (first >> 10) & 1
    j1 = (second >> 13) & 1
    j2 = (second >> 11) & 1
    i1 = 1 ^ (j1 ^ sign)
    i2 = 1 ^ (j2 ^ sign)
    immediate = (
        (sign << 24)
        | (i1 << 23)
        | (i2 << 22)
        | ((first & 0x03FF) << 12)
        | ((second & 0x07FF) << 1)
    )
    if immediate & (1 << 24):
        immediate -= 1 << 25
    return address + 4 + immediate


def _source_block(source: str, address: int) -> str:
    marker = f" * address:  0x{address:08x}"
    start = source.index(marker)
    next_header = source.find("/* ============================================================================", start + len(marker))
    return source[start : next_header if next_header >= 0 else len(source)]


class PwmDutyCycleConstantWrappersRound255Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE_PATH.read_bytes()
        cls.source = (ROOT / "src/module_00018000_00019fff.c").read_text()
        with (ROOT / "MANIFEST.csv").open(newline="") as manifest_file:
            cls.manifest = {
                int(row["address"], 16): row
                for row in csv.DictReader(manifest_file)
            }

    def test_method_table_points_at_the_two_thumb_entry_points(self) -> None:
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        name_pointer = _word(self.image, 0x1E608)
        self.assertEqual(name_pointer, 0x23B49)
        self.assertEqual(self.image[name_pointer : name_pointer + 8], b"pwmleds\0")
        self.assertEqual(_word(self.image, 0x1E610), 0x224AC)
        self.assertEqual(_word(self.image, 0x224AC), 0x192C5)
        self.assertEqual(_word(self.image, 0x224B0), 0x192CB)
        self.assertEqual(_word(self.image, 0x224B4), 0x19239)
        self.assertEqual(_word(self.image, 0x224B8), 0)
        self.assertEqual(_word(self.image, 0x224BC), 0x1927D)
        self.assertEqual(0x192C5 & 1, 1)
        self.assertEqual(0x192CB & 1, 1)

    def test_raw_wrapper_spans_are_adjacent_to_cataloged_entries(self) -> None:
        previous = self.manifest[0x1927C]
        following = self.manifest[0x192D0]
        self.assertEqual(int(previous["size_bytes"]), 72)
        self.assertEqual(0x1927C + int(previous["size_bytes"]), 0x192C4)
        self.assertEqual(0x192C4 + 6, 0x192CA)
        self.assertEqual(0x192CA + 6, 0x192D0)
        self.assertEqual(self.image[0x192C2:0x192C4], bytes.fromhex("f9e7"))
        self.assertEqual(following["name"], "storage_dispatch_to_all_devices")
        self.assertEqual(int(following["size_bytes"]), 34)
        self.assertEqual(self.image[0x192D0:0x192D2], bytes.fromhex("70b5"))

    def test_raw_spans_set_fixed_percentages_and_tail_branch_to_existing_method(self) -> None:
        for start, end, percentage, _name, expected_hash in WRAPPERS:
            with self.subTest(address=hex(start)):
                raw = self.image[start:end]
                self.assertEqual(len(raw), 6)
                self.assertEqual(hashlib.sha256(raw).hexdigest(), expected_hash)
                self.assertEqual(raw[:2], bytes((percentage & 0xFF, 0x22)))
                self.assertEqual(_decode_thumb_bw_target(self.image, start + 2), 0x1927C)

    def test_manifest_and_source_cover_two_ordered_six_byte_tail_wrappers(self) -> None:
        expected = (
            (0x192C4, 100, "set_pwm_duty_cycle_percent_to_100"),
            (0x192CA, 0, "set_pwm_duty_cycle_percent_to_0"),
        )
        source_addresses = [
            int(value, 16)
            for value in re.findall(r" \* address:\s+0x([0-9a-fA-F]{8})", self.source)
        ]
        for address, percentage, name in expected:
            with self.subTest(address=hex(address)):
                row = self.manifest[address]
                self.assertEqual(row["name"], name)
                self.assertEqual(int(row["size_bytes"]), 6)
                self.assertEqual(row["decompile_status"], "raw-reconstructed")
                block = _source_block(self.source, address)
                self.assertIn(f"* name:     {name}", block)
                self.assertIn("* size:     6 bytes", block)
                self.assertIn("* status:   raw-reconstructed", block)
                self.assertRegex(
                    block,
                    rf"undefined4 {name}\(int param_1,uint param_2\)",
                )
                self.assertIn(
                    f"return set_pwm_duty_cycle_percent(param_1,param_2,{percentage});",
                    block,
                )
        self.assertLess(source_addresses.index(0x1927C), source_addresses.index(0x192C4))
        self.assertEqual(source_addresses.index(0x192CA), source_addresses.index(0x192C4) + 1)
        self.assertLess(source_addresses.index(0x192CA), source_addresses.index(0x192D0))
        manifest_addresses = list(self.manifest)
        self.assertLess(manifest_addresses.index(0x1927C), manifest_addresses.index(0x192C4))
        self.assertEqual(manifest_addresses.index(0x192CA), manifest_addresses.index(0x192C4) + 1)
        self.assertLess(manifest_addresses.index(0x192CA), manifest_addresses.index(0x192D0))


if __name__ == "__main__":
    unittest.main()
