import hashlib
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


class DmaSysconHelperPointerWordsRound217Tests(unittest.TestCase):
    def test_candidate_contains_no_exact_helper_or_thumb_entry_word(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        for value in (0x10384, 0x10385):
            with self.subTest(value=hex(value)):
                self.assertNotIn(struct.pack("<I", value), image)


if __name__ == "__main__":
    unittest.main()
