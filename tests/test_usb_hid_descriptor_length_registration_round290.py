from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE_PATH = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
IMAGE_COPY_SOURCE = 0x23C3C
RAM_BASE = 0x20000000

SPANS = {
    "device_get_binding": (0x13920, 0x1396C, "e46f6127aea223c4469e148e4b4c6212b7c78575f1924c3207220350c9718fb9"),
    "device_get_binding_literals": (0x1396C, 0x13974, "c3cbb541de349bc950d6042ce62ce054e0495aa8f05f78ee947470171c1e2b1e"),
    "hid_0_binding": (0x7E7C, 0x7EAC, "9a59993207e8fc5a7f51d441cb4de0a725165f0b62fde3ccdcd837255d85a573"),
    "hid_0_literals": (0x7EAC, 0x7EBC, "2d1932ba3e4e29a30dcaf33b417a315cabc02c4b99b77cbce175e14518a3ad90"),
    "enqueue_request_record": (0xD044, 0xD06A, "b2c1eac35cefd6cecc5aac754d23e43ce50395e8f911d3c7a6e886f232c5ad2b"),
    "nested_byte_helper": (0x187CE, 0x187D8, "f8283e72049a46e5583903271b219b8bf2bf1c5ea3ed3081f93df02c6e09b928"),
    "nested_u16_helper": (0x187D8, 0x187EC, "a0e834c920366c975b3749c6a65517149f7a97a48705ddfb72354e49e829f02b"),
    "hid_0_device_row": (0x1E578, 0x1E590, "8c1df4b57e5518ec05a5519cb990ba7dd063cdc4b232764ac3b1938302490467"),
    "hid_interface_row": (0x2540C, 0x25430, "acc1f2e81e96d5371d8767259bf1eb554a9c3f3f3fab33fa760177fd4b5e963a"),
    "hid_descriptor_block": (0x25361, 0x2537C, "6bd1d8730ececada75ddc37b75c3bc228ec2543e335e5d07d2391a098c125bc6"),
    "candidate_report_descriptor": (0x23701, 0x23799, "b3beed1d550105197072d7e45935657fbd07787c6e7e07258222a2db075f3677"),
}


def disassemble(image: Path, start: int, end: int) -> dict[int, str]:
    text = subprocess.check_output(
        [
            "arm-none-eabi-objdump",
            "-D",
            "-b",
            "binary",
            "-m",
            "arm",
            "-M",
            "force-thumb",
            "--adjust-vma=0x0",
            f"--start-address=0x{start:x}",
            f"--stop-address=0x{end:x}",
            str(image),
        ],
        text=True,
    )
    instructions: dict[int, str] = {}
    for line in text.splitlines():
        match = re.match(r"\s*([0-9a-f]+):\s+[0-9a-f ]+\s+(.+)$", line, re.I)
        if match:
            instructions[int(match.group(1), 16)] = " ".join(match.group(2).split())
    return instructions


def copied_image_offset(ram_address: int) -> int:
    return IMAGE_COPY_SOURCE + (ram_address - RAM_BASE)


class HidDescriptorLengthRegistrationRound290Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE_PATH.read_bytes()

    def test_candidate_image_and_all_cited_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, expected_hash) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), expected_hash)

    def test_hid_0_name_resolves_to_the_descriptor_interface_row(self) -> None:
        device_table_start = struct.unpack_from("<I", self.image, 0x1396C)[0]
        device_table_end = struct.unpack_from("<I", self.image, 0x13970)[0]
        hid_name = struct.unpack_from("<I", self.image, 0x7EAC)[0]
        device_row = 0x1E578
        self.assertEqual((device_table_start, device_table_end), (0x1E1E8, 0x1E620))
        self.assertEqual((device_table_end - device_table_start) % 24, 0)
        self.assertEqual((device_row - device_table_start) % 24, 0)
        self.assertEqual((device_row - device_table_start) // 24, 38)
        self.assertEqual(struct.unpack_from("<I", self.image, device_row)[0], hid_name)
        self.assertEqual(self.image[hid_name : hid_name + 6], b"HID_0\0")

        lookup = disassemble(IMAGE_PATH, 0x13920, 0x1396C)
        self.assertIn("bl 0x1d220", lookup[0x13940])  # validity gate
        self.assertIn("cmp r3, r5", lookup[0x13948])  # exact name-pointer match
        self.assertIn("beq.n 0x1393a", lookup[0x1394A])
        self.assertIn("adds r4, #24", lookup[0x1394C])  # six-word device rows

    def test_hid_0_binding_enqueues_the_candidate_report_descriptor_length(self) -> None:
        bind = disassemble(IMAGE_PATH, 0x7E7C, 0x7EAC)
        self.assertIn("bl 0x13920", bind[0x7E80])
        self.assertIn("cbz r0, 0x7ea6", bind[0x7E88])
        self.assertIn("movs r2, #152", bind[0x7E8A])
        self.assertIn("bl 0xd044", bind[0x7E90])
        self.assertIn("movs r1, #1", bind[0x7E94])
        self.assertIn("bl 0x187ce", bind[0x7E98])
        self.assertIn("bl 0x187d8", bind[0x7E9E])
        self.assertEqual(struct.unpack_from("<I", self.image, 0x7EB4)[0], 0x20890)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x7EB8)[0], 0x23701)

        enqueue = disassemble(IMAGE_PATH, 0xD044, 0xD06A)
        self.assertIn("ldr r4, [r0, #16]", enqueue[0xD046])
        self.assertIn("strd r1, r2, [r4]", enqueue[0xD04C])
        self.assertIn("str r3, [r4, #8]", enqueue[0xD048])
        self.assertIn("str r0, [r4, #24]", enqueue[0xD054])

    def test_nested_helpers_target_the_hid_interface_fields_via_bounded_pointers(self) -> None:
        device_row = 0x1E578
        self.assertEqual(struct.unpack_from("<I", self.image, device_row + 4)[0], 0x200017D0)
        self.assertEqual(struct.unpack_from("<I", self.image, device_row + 16)[0], 0x200075EC)
        interface_row_file_offset = copied_image_offset(0x200017D0)
        self.assertEqual(interface_row_file_offset, 0x2540C)
        self.assertEqual(struct.unpack_from("<I", self.image, interface_row_file_offset + 4)[0], 0x20001725)
        self.assertEqual(struct.unpack_from("<I", self.image, interface_row_file_offset + 8)[0], 0x00018781)
        descriptor_file_offset = copied_image_offset(0x20001725)
        self.assertEqual(descriptor_file_offset, 0x25361)

        byte_helper = disassemble(IMAGE_PATH, 0x187CE, 0x187D8)
        self.assertIn("ldr r3, [r0, #4]", byte_helper[0x187CE])
        self.assertIn("ldr r3, [r3, #4]", byte_helper[0x187D2])
        self.assertIn("strb r1, [r3, #7]", byte_helper[0x187D4])

        u16_helper = disassemble(IMAGE_PATH, 0x187D8, 0x187EC)
        self.assertIn("ldr r3, [r0, #16]", u16_helper[0x187D8])
        self.assertIn("ldr r2, [r0, #4]", u16_helper[0x187DA])
        self.assertIn("ldr r3, [r3, #4]", u16_helper[0x187DC])
        self.assertIn("ldr r2, [r2, #4]", u16_helper[0x187DE])
        self.assertIn("strb r3, [r2, #16]", u16_helper[0x187E2])
        self.assertIn("strb r3, [r2, #17]", u16_helper[0x187E8])

    def test_conditional_hid_descriptor_fields_match_the_enqueued_report_descriptor(self) -> None:
        descriptor = bytearray(self.image[0x25361:0x2537C])
        self.assertEqual(len(descriptor), 27)
        self.assertEqual(descriptor[7], 0)  # bInterfaceProtocol template byte
        self.assertEqual(descriptor[8], 0)  # iInterface template byte
        self.assertEqual(descriptor[16:18], b"\x00\x00")  # HID wDescriptorLength template

        report_descriptor = self.image[0x23701:0x23799]
        self.assertEqual(len(report_descriptor), 152)
        live_capture = (ROOT / "research/source-captures/keyboard-live-usb-hid-enumeration-2026-12-01.txt").read_text()
        live_hex = re.search(
            r"Raw HID report descriptor \(hex, as returned by IOKit, [^)]+\):\n((?:[0-9a-fA-F]+\n)+)",
            live_capture,
        )
        if live_hex is None:
            self.fail("raw HID report descriptor hex was not found in the passive capture")
        live_bytes = bytes.fromhex("".join(live_hex.group(1).split()))
        self.assertEqual(len(live_bytes), 152)  # the capture's prose label says 126
        self.assertEqual(report_descriptor, live_bytes)

        rust_source = (ROOT / "keyboard-firmware/crates/kb-core/src/descriptor.rs").read_text()
        array = re.search(r"pub const RAW_REPORT_DESCRIPTOR: \[u8; 152\] = \[(.*?)\];", rust_source, re.S)
        if array is None:
            self.fail("RAW_REPORT_DESCRIPTOR byte array was not found")
        rust_bytes = bytes(int(value, 16) for value in re.findall(r"0x([0-9A-Fa-f]{2})", array.group(1)))
        self.assertEqual(report_descriptor, rust_bytes)

        # Model only the stores proven in the bounded phase-4 path.
        descriptor[7] = 1  # conditional bInterfaceProtocol store
        descriptor[16:18] = len(report_descriptor).to_bytes(2, "little")
        self.assertEqual(descriptor[7], 1)
        self.assertEqual(descriptor[8], 0)  # helper does not target iInterface
        self.assertEqual(descriptor[16:18], b"\x98\x00")
        self.assertEqual(descriptor[9:18], bytes.fromhex("09 21 11 01 00 01 22 98 00"))
        # This conditional static reconstruction is not a live USB descriptor capture.


if __name__ == "__main__":
    unittest.main()
