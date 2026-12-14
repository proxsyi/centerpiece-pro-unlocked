from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
RAM_COPY_SOURCE = 0x23C3C
RAM_BASE = 0x20000000


def words(image: bytes, offset: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, offset + 4 * index)[0] for index in range(count))


def disassemble(start: int, stop: int) -> str:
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
            str(IMAGE),
        ],
        text=True,
    )


def assert_in_order(test: unittest.TestCase, text: str, patterns: tuple[str, ...]) -> None:
    offset = 0
    for pattern in patterns:
        match = re.search(pattern, text[offset:])
        test.assertIsNotNone(match, f"missing or out-of-order candidate instruction: {pattern}")
        assert match is not None
        offset += match.end()


class UsbConfigurationTemplatePhaseOrderRound292Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_phase_four_orders_usb_enable_before_hid_template_updates(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        # Each phase row is {Thumb callback pointer, zero argument word}.
        self.assertEqual(words(self.image, 0x1E1D8, 2), (0x00009671, 0))
        self.assertEqual(words(self.image, 0x1E1E0, 2), (0x00007E7D, 0))
        self.assertLess(0x1E1D8, 0x1E1E0)

        entry = disassemble(0x13A08, 0x13A34)
        assert_in_order(
            self,
            entry,
            (
                r"13a0e:.*movs\s+r0, #3",
                r"13a12:.*bl\s+0x139a4",
                r"13a1a:.*movs\s+r0, #4",
                r"13a1c:.*bl\s+0x139a4",
            ),
        )
        enable_wrapper = disassemble(0x9670, 0x9684)
        self.assertRegex(enable_wrapper, r"9674:.*bl\s+0xa9cc")
        binding = disassemble(0x7E7C, 0x7EAC)
        assert_in_order(
            self,
            binding,
            (
                r"7e90:.*bl\s+0xd044",
                r"7e98:.*bl\s+0x187ce",
                r"7e9e:.*bl\s+0x187d8",
            ),
        )
        byte_helper = disassemble(0x187CE, 0x187D8)
        self.assertRegex(byte_helper, r"187d4:.*strb\s+r1, \[r3, #7\]")
        length_helper = disassemble(0x187D8, 0x187EC)
        assert_in_order(
            self,
            length_helper,
            (
                r"187e2:.*strb\s+r3, \[r2, #16\]",
                r"187e8:.*strb\s+r3, \[r2, #17\]",
            ),
        )

    def test_ep0_configuration_response_uses_the_walked_descriptor_pointer_and_length(self) -> None:
        installer = disassemble(0xA978, 0xA990)
        assert_in_order(
            self,
            installer,
            (r"a97c:.*str\s+r0, \[r3, #36\]", r"a98c:.*str\s+r2, \[r3, #24\]"),
        )
        handler = disassemble(0xA540, 0xA5E0) + disassemble(0xA604, 0xA7D8) + disassemble(0xA7E0, 0xA822)
        assert_in_order(
            self,
            handler,
            (
                r"a5a4:.*ldr\s+r1, \[r6, #36\]",
                r"a5a8:.*ldrb\s+r4, \[r1, #0\]",
                r"a7ca:.*str\s+r1, \[r5, #0\]",
                r"a7d0:.*ldrh\s+r3, \[r1, #2\]",
                r"a7d2:.*str\s+r3, \[r7, #0\]",
            ),
        )
        callback = disassemble(0xA884, 0xA95C)
        assert_in_order(
            self,
            callback,
            (
                r"a8f2:.*ldrh\s+r2, \[r4, #6\]",
                r"a8f4:.*ldr\s+r3, \[r4, #16\]",
                r"a8f6:.*cmp\s+r2, r3",
                r"a8fa:.*strle\s+r2, \[r4, #12\]",
                r"a8fc:.*strgt\s+r3, \[r4, #12\]",
            ),
        )
        sender = disassemble(0xA824, 0xA87E)
        assert_in_order(
            self,
            sender,
            (r"a832:.*ldr\s+r1, \[r4, #8\]", r"a836:.*bl\s+0x17c4c"),
        )

        interface_ram = 0x20001725
        interface_image = RAM_COPY_SOURCE + interface_ram - RAM_BASE
        self.assertEqual(interface_image, 0x25361)
        self.assertEqual(self.image[interface_image : interface_image + 9], bytes.fromhex("09 04 00 00 01 03 01 00 00"))
        self.assertEqual(self.image[interface_image + 7], 0)  # template bInterfaceProtocol
        self.assertEqual(self.image[interface_image + 8], 0)  # template iInterface
        self.assertEqual(self.image[interface_image + 16 : interface_image + 18], b"\x00\x00")

    def test_round_292_record_limits_the_phase_order_result_to_candidate_static_evidence(self) -> None:
        capture = ROOT / "research/source-captures/keyboard-candidate-usb-config-template-phase-order-round292-2026-12-14.md"
        text = capture.read_text()
        self.assertIn("candidate-static", text)
        self.assertIn("before the `HID_0` registration callback", text)
        self.assertIn("does not establish", text)
        self.assertIn("race", text)
        self.assertIn("final SRAM", text)


if __name__ == "__main__":
    unittest.main()
