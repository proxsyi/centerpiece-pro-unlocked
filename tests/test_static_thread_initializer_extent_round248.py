import csv
import hashlib
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
START = 0x13D24
STOP = 0x13DBC
BOUNDARY_SHA256 = "76c3abb00260bf66c498e939f08e17cfb18e98bbb7310a4575809892a4df89d3"


class StaticThreadInitializerExtentRound248Tests(unittest.TestCase):
    def test_static_thread_initializer_extent_ends_at_adjacent_catalog_row(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_IMAGE_SHA256)
        self.assertEqual(STOP - START, 152)
        self.assertEqual(hashlib.sha256(image[START:STOP]).hexdigest(), BOUNDARY_SHA256)
        self.assertEqual(image[0x13DAE:0x13DB0].hex(), "00bf")
        self.assertEqual(image[0x13DB0:0x13DBC].hex(), "20e6010080e60100dfd60100")
        self.assertEqual(image[STOP : STOP + 8].hex(), "0048704700000503")
        self.assertEqual(image[STOP + 8 : STOP + 12].hex(), "2de9f341")

        with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
            rows = list(csv.DictReader(handle))
        by_address = {int(row["address"], 16): row for row in rows}
        initializer = by_address[START]
        self.assertEqual(initializer["name"], "z_init_static_threads")
        self.assertEqual(initializer["size_bytes"], str(STOP - START))
        self.assertEqual(
            (by_address[STOP]["name"], by_address[STOP]["size_bytes"]),
            ("return_constant_0x03050000", "4"),
        )
        self.assertEqual(START + int(initializer["size_bytes"]), STOP)

        source = (ROOT / "src/queue_scheduler.c").read_text(encoding="utf-8")
        marker = " * address:  0x00013d24"
        start = source.index(marker)
        next_marker = " * address:  0x00013dbc"
        end = source.index(next_marker, start + len(marker))
        definition = source[start:end]
        self.assertRegex(definition, re.compile(r"\* size:\s+152 bytes"))
        self.assertIn("void z_init_static_threads(void)", definition)


if __name__ == "__main__":
    unittest.main()
