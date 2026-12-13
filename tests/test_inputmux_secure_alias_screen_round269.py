import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SECURE_INPUTMUX_BASE = 0x50006000
NONSECURE_INPUTMUX_BASE = 0x40006000
DMA0_REQUEST_ENABLE_OFFSET = 0x748
SECURE_ALIAS_WORDS = (
    SECURE_INPUTMUX_BASE,
    SECURE_INPUTMUX_BASE + 0x740,
    SECURE_INPUTMUX_BASE + 0x744,
    SECURE_INPUTMUX_BASE + DMA0_REQUEST_ENABLE_OFFSET,
)
MOVW_ADDRESS_COMPONENTS = {0x5000, 0x6000, 0x6740, 0x6744, 0x6748}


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


class InputmuxSecureAliasScreenRound269Tests(unittest.TestCase):
    def test_exact_part_header_defines_both_aliases_and_request_offset(self):
        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(common, r"#define INPUTMUX_BASE\s+\(0x50006000u\)")
        self.assertRegex(common, r"#define INPUTMUX_BASE_NS\s+\(0x40006000u\)")
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")
        self.assertEqual(SECURE_INPUTMUX_BASE + DMA0_REQUEST_ENABLE_OFFSET, 0x50006748)
        self.assertEqual(NONSECURE_INPUTMUX_BASE + DMA0_REQUEST_ENABLE_OFFSET, 0x40006748)

    def test_pinned_candidate_has_no_exact_secure_alias_words(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153_296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        for address in SECURE_ALIAS_WORDS:
            with self.subTest(address=hex(address)):
                self.assertNotIn(struct.pack("<I", address), image)

    def test_forced_thumb_literal_and_immediate_screen_has_no_secure_alias_lead(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        listing = full_candidate_listing()
        literal_values = []
        instruction_lines = [
            line
            for line in listing.splitlines()
            if re.match(r"\s*[0-9a-fA-F]+:\s+[0-9a-fA-F]{4}", line)
        ]
        mnemonics = []
        movw_values = []

        for line in instruction_lines:
            match = re.match(
                r"\s*[0-9a-fA-F]+:\s+(?:[0-9a-fA-F]{4}\s+)+"
                r"([a-z][a-z0-9.]*)\b",
                line,
            )
            if not match:
                continue
            mnemonic = match.group(1).lower()
            mnemonics.append(mnemonic)
            if mnemonic == "movw":
                immediate = re.search(r"@\s*0x([0-9a-fA-F]+)", line)
                if immediate is None:
                    self.fail(f"MOVW immediate annotation missing: {line}")
                movw_values.append(int(immediate.group(1), 16))

            literal = re.match(
                r"\s*[0-9a-fA-F]+:.*\bldr(?:\.w)?\s+r\d+,\s*"
                r"\[pc,.*@\s*\(0x([0-9a-fA-F]+)",
                line,
            )
            if literal:
                offset = int(literal.group(1), 16)
                self.assertGreaterEqual(offset, 0)
                self.assertLessEqual(offset + 4, len(image))
                literal_values.append(struct.unpack_from("<I", image, offset)[0])

        self.assertGreater(len(instruction_lines), 50_000)
        self.assertEqual(mnemonics.count("movw"), 158)
        self.assertEqual(mnemonics.count("movt"), 0)
        self.assertEqual(
            [value for value in literal_values if 0x50000000 <= value < 0x50010000],
            [],
        )
        self.assertFalse(MOVW_ADDRESS_COMPONENTS.intersection(movw_values))
        # This is a forced-Thumb exact-word/literal/MOVW-MOVT screen only.
        # It does not exclude arithmetic, split, aliased, dynamic, or indirect
        # construction, nor validate instruction boundaries or runtime use.


if __name__ == "__main__":
    unittest.main()
