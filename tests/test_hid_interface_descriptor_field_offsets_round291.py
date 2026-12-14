from __future__ import annotations

import hashlib
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE_PATH = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"

SECTIONS = {
    "CHANGELOG.md": ("**Round 290:", "**Round 289:"),
    "keyboard-firmware/BUILD-LOG.md": ("## Round 291 — correct HID interface descriptor field semantics", None),
    "keyboard-firmware/REBUILD-ROADMAP.md": ("## Round 290", None),
    "docs/PROTOCOL.md": (
        "Candidate HID report-length registration",
        "- **Outgoing report shape**",
    ),
    "research/source-captures/keyboard-candidate-hid-descriptor-length-registration-round290-2026-12-14.md": (
        None,
        None,
    ),
}


def relevant_section(relative_path: str, start_marker: str | None, end_marker: str | None) -> str:
    text = (ROOT / relative_path).read_text()
    if start_marker is not None and start_marker not in text:
        raise AssertionError(f"{relative_path} is missing the expected correction section")
    start = text.index(start_marker) if start_marker is not None else 0
    if end_marker is not None and end_marker not in text[start:]:
        raise AssertionError(f"{relative_path} is missing the expected section boundary")
    end = text.index(end_marker, start) if end_marker is not None else len(text)
    return text[start:end]


class HidInterfaceDescriptorFieldOffsetsRound291Tests(unittest.TestCase):
    def test_pinned_template_bytes_place_protocol_at_seven_and_string_index_at_eight(self) -> None:
        image = IMAGE_PATH.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        block = bytearray(image[0x25361:0x2537C])
        self.assertEqual(block[:9], bytes.fromhex("09 04 00 00 01 03 01 00 00"))
        self.assertEqual(block[9:18], bytes.fromhex("09 21 11 01 00 01 22 00 00"))

        # The bounded callback stores 1 at interface-descriptor byte +7.
        block[7] = 1
        block[16:18] = (152).to_bytes(2, "little")
        self.assertEqual(block[7], 1)  # bInterfaceProtocol: boot-keyboard protocol
        self.assertEqual(block[8], 0)  # iInterface: unchanged string index
        self.assertEqual(block[16:18], b"\x98\x00")  # HID descriptor +7/+8

    def test_current_evidence_records_correct_interface_field_offsets(self) -> None:
        for relative_path, (start, end) in SECTIONS.items():
            section = relevant_section(relative_path, start, end)
            with self.subTest(path=relative_path):
                self.assertIn(
                    "bInterfaceProtocol",
                    section,
                    f"{relative_path} lacks the corrected descriptor field label",
                )
                self.assertRegex(
                    section,
                    r"(?:(?:bInterfaceProtocol.{0,120})(?:\+7|offset 7|byte \+?7)|(?:\+7|offset 7|byte \+?7).{0,120}bInterfaceProtocol)",
                    f"{relative_path} does not map bInterfaceProtocol to byte +7",
                )
                self.assertRegex(
                    section,
                    r"(?:(?:iInterface.{0,120})(?:\+8|offset 8|byte \+?8)|(?:\+8|offset 8|byte \+?8).{0,120}iInterface)",
                    f"{relative_path} does not map iInterface to byte +8",
                )
                self.assertNotIn(
                    "interface string index",
                    section,
                    f"{relative_path} still labels byte +7 as the interface string index",
                )
                self.assertNotIn(
                    "iInterface=1",
                    section,
                    f"{relative_path} still claims iInterface is set to 1",
                )

    def test_capture_cites_the_usb_if_hid_field_definition(self) -> None:
        capture = relevant_section(
            "research/source-captures/keyboard-candidate-hid-descriptor-length-registration-round290-2026-12-14.md",
            None,
            None,
        )
        self.assertIn("https://www.usb.org/sites/default/files/documents/hid1_11.pdf", capture)
        self.assertIn("Appendix E.7", capture)
        self.assertIn("§4.3", capture)
        self.assertIn("§6.2.1", capture)


if __name__ == "__main__":
    unittest.main()
