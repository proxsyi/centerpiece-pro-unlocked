from __future__ import annotations

import csv
import hashlib
import re
import struct
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE_PATH = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
WRAPPER_NAME = "zero_36_bytes_at_pointer_return_pointer_plus_1"


def source_entry(path: Path, address: int) -> str:
    text = path.read_text()
    marker = f"* address:  0x{address:08x}"
    marker_at = text.find(marker)
    if marker_at < 0:
        raise AssertionError(f"source header missing for {address:#x}")
    start = text.rfind("/*", 0, marker_at)
    if start < 0:
        raise AssertionError(f"source comment missing for {address:#x}")
    next_start = text.find("\n/* ============================================================================", marker_at)
    return text[start:] if next_start < 0 else text[start:next_start]


def direct_thumb_bl_sites(image: bytes, target: int) -> list[int]:
    sites = []
    for offset in range(0, len(image) - 3, 2):
        first, second = struct.unpack_from("<HH", image, offset)
        if first & 0xF800 != 0xF000 or second & 0xD000 != 0xD000:
            continue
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
        if offset + 4 + immediate == target:
            sites.append(offset)
    return sites


class Zero36ByteResetRound154Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE_PATH.read_bytes()

    def test_raw_extents_and_direct_caller_are_exact(self) -> None:
        wrapper = self.image[0x1A94A:0x1A95E]
        fill_helper = self.image[0x1DED6:0x1DEE6]
        self.assertEqual(len(wrapper), 20)
        self.assertEqual(
            hashlib.sha256(wrapper).hexdigest(),
            "0610a315be14b1847819f96a04c0e6781e2e88798e4563b60c0e450d7ca17f68",
        )
        self.assertEqual(
            wrapper.hex(),
            "10b5232204460021013003f0bffa0023237010bd",
        )
        self.assertEqual(len(fill_helper), 16)
        self.assertEqual(
            hashlib.sha256(fill_helper).hexdigest(),
            "9b992ee6e518ade6aeccbcc2f9595e3383491ddd472d229742a9aba1ea9f673f",
        )
        self.assertEqual(
            fill_helper.hex(),
            "02440346934200d1704703f8011bf9e7",
        )
        self.assertEqual(direct_thumb_bl_sites(self.image, 0x1A94A), [0x188CC])
        self.assertEqual(
            self.image[0x188CC:0x188D0].hex(),
            "02f03df8",
        )

    def test_manifest_and_source_model_name_the_full_zeroing_effect(self) -> None:
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next(row for row in rows if int(row["address"], 16) == 0x1A94A)
        self.assertEqual(row["name"], WRAPPER_NAME)
        self.assertEqual(int(row["size_bytes"]), 20)

        source = ROOT / "src/module_0001a000_0001bfff.c"
        entry = source_entry(source, 0x1A94A)
        self.assertIn(f"uint {WRAPPER_NAME}(uint param_1)", entry)
        self.assertIn("fill_bytes_with_value((undefined1 *)(param_1 + 1U),0,0x23);", entry)
        self.assertIn("*(undefined1 *)param_1 = 0;", entry)
        self.assertIn("return param_1 + 1U;", entry)
        all_source = "\n".join(path.read_text() for path in (ROOT / "src").rglob("*.c"))
        self.assertNotIn("FUN_0001a94a", all_source)

    def test_only_cataloged_caller_passes_the_base_pointer_and_discards_return(self) -> None:
        caller = source_entry(ROOT / "src/endpoint_dispatch.c", 0x1889E)
        self.assertRegex(
            caller,
            re.compile(
                rf"{WRAPPER_NAME}\(\s*uVar4 \* 0x24 \+ 0xb4 \+ iVar3\s*\);",
                re.S,
            ),
        )
        self.assertEqual(caller.count(WRAPPER_NAME + "("), 1)
        self.assertEqual(self.image[0x188C2:0x188D0].hex(), "05f1b400304491f8059002f03df8")


if __name__ == "__main__":
    unittest.main()
