import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
HELPERS = (0x1ABF8, 0x1AC06, 0x1AC14)
POINTER_FORMS = {
    0x1ABF8: "f8ab0100",
    0x1ABF9: "f9ab0100",
    0x1AC06: "06ac0100",
    0x1AC07: "07ac0100",
    0x1AC14: "14ac0100",
    0x1AC15: "15ac0100",
}
DIRECT_TRANSFERS = {
    0x3206: ("f017 fcf7", "bl", 0x1ABF8),
    0x3210: ("f017 fcf9", "bl", 0x1AC06),
    0x6198: ("f014 fd2e", "bl", 0x1ABF8),
    0x61A2: ("f014 fd30", "bl", 0x1AC06),
    0x61AC: ("f014 fd2b", "bl", 0x1AC06),
    0xD18C: ("f00d fd34", "bl", 0x1ABF8),
    0xD198: ("f00d fd35", "bl", 0x1AC06),
    0xD19E: ("f00d fd39", "bl", 0x1AC14),
    0xD9C0: ("f00d f91a", "bl", 0x1ABF8),
    0xDD52: ("f00c ff58", "bl", 0x1AC06),
    0xDD64: ("f00c ff4f", "bl", 0x1AC06),
}


def objdump(start, stop):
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
            f"--stop-address={stop:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


class PackedInputmuxHelperTransferCensusRound222Tests(unittest.TestCase):
    def test_exact_helper_pointer_words_are_absent_at_every_byte_offset(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        for value, expected_bytes in POINTER_FORMS.items():
            with self.subTest(pointer=hex(value)):
                word = struct.pack("<I", value)
                self.assertEqual(word.hex(), expected_bytes)
                offsets = tuple(
                    offset
                    for offset in range(len(image) - 3)
                    if image[offset : offset + 4] == word
                )
                self.assertEqual(offsets, ())

    def test_full_image_direct_transfer_decodings_to_helpers(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        listing = objdump(0, len(image))
        transfers = {}
        pattern = re.compile(
            r"\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2,8}\s+)+)"
            r"(bl(?:\.w)?|b(?:\.n|\.w)?)\s+0x([0-9a-fA-F]+)\b"
        )
        for line in listing.splitlines():
            match = pattern.match(line)
            if not match or int(match.group(4), 16) not in HELPERS:
                continue
            address = int(match.group(1), 16)
            transfers[address] = (
                match.group(2).strip(),
                match.group(3).lower(),
                int(match.group(4), 16),
            )

        self.assertEqual(transfers, DIRECT_TRANSFERS)
        self.assertTrue(all(mnemonic == "bl" for _, mnemonic, _ in transfers.values()))
        # This forced-Thumb decoding census does not prove boundaries, reachability,
        # indirect dispatch, or a complete MMIO writer set.


if __name__ == "__main__":
    unittest.main()
