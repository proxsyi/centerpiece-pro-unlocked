import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def full_candidate_listing():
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
            str(FIRMWARE),
        ],
        text=True,
    )


class DmaMmioMovtScanRound215Tests(unittest.TestCase):
    def test_candidate_has_no_forced_thumb_movt_decodings(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        listing = full_candidate_listing()
        instruction_lines = [
            line
            for line in listing.splitlines()
            if re.match(r"\s*[0-9a-fA-F]+:\s+[0-9a-fA-F]{4}", line)
        ]
        mnemonics = [
            match.group(1).lower()
            for line in instruction_lines
            if (match := re.match(
                r"\s*[0-9a-fA-F]+:\s+(?:[0-9a-fA-F]{4}\s+)+"
                r"([a-z][a-z0-9.]*)\b",
                line,
            ))
        ]
        self.assertGreater(len(instruction_lines), 50_000)
        self.assertEqual(mnemonics.count("movw"), 158)
        self.assertEqual(mnemonics.count("movt"), 0)

        # The zero-MOVT result bounds only this forced-Thumb whole-image
        # decoding. It does not rule out other computed, aliased, or indirect
        # constructions of INPUTMUX addresses, nor validate code boundaries.


if __name__ == "__main__":
    unittest.main()
