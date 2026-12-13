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
LPC5526_COMMON = (
    ROOT
    / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h"
)
SPANS = {
    "endpoint_prime": (
        0x1AFC0,
        0x1B080,
        "b47dd757f0afa6f6b532bdc2aaae782d21b2908f60b39aca55eb314fd732c96c",
    ),
    "get_actual_buffer_and_prime": (
        0x1B15C,
        0x1B240,
        "42175aea22291738b16c91937b2a5ffc687a50e53047731c04d18898f28149a7",
    ),
    "transaction": (
        0x1B240,
        0x1B2EA,
        "6b2e6b7fdbb793485db6ab86cfdd62058d162398e45fb495de7aedae69dc67f3",
    ),
    "selected_controller_method": (
        0x1B336,
        0x1B378,
        "c7cca8f04dc69ed912df05a2ea8f92a3946300aa477a3a151eb7052be9d85fb2",
    ),
    "endpoint_completion": (
        0x1B37C,
        0x1B522,
        "7e63b21a6f1a2afd2393b74a70061e6c6ed26f542fbd35ee9bbacb071dd4414c",
    ),
    "usb_isr_candidate": (
        0x1B956,
        0x1BCF0,
        "4afdf90b6e90e99b7244e0f3f2b798939fffd5f948f5de77d766b50129ffc246",
    ),
    "context_initializer": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "context_initializer_literals": (
        0x10B32,
        0x10B48,
        "7d36ee0fdc4f27f18bec06eb325f8f22ba15c4e8ac7254be76dec11fc4ed173f",
    ),
    "controller_operation_table": (
        0x22340,
        0x22358,
        "7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf",
    ),
    "isr_tail_branch": (
        0xD22A,
        0xD230,
        "09d1923b22a0ae737c18ec2ed47139f4e0580e9189e2762a39966bcf50459cd8",
    ),
}


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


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
        test.assertIsNotNone(match, f"missing or out-of-order pattern: {pattern}")
        assert match is not None
        offset += match.end()


class CandidateUsbhsdEndpointPrimeCompletionRound279Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_each_span_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

    def test_selected_method_stores_request_and_branches_to_transaction(self) -> None:
        self.assertEqual(words(self.image, 0x22348, 1), (0x0001B337,))
        self.assertEqual(0x0001B337 & ~1, 0x1B336)

        endpoint = 0x80  # EP0-IN, as selected by the Round 278 sender.
        internal_row = ((endpoint & 0xF) << 1 | (endpoint >> 7)) & 0xFF
        self.assertEqual(internal_row, 1)
        self.assertLessEqual(internal_row, 12)

        method = disassemble(0x1B336, 0x1B378)
        assert_in_order(
            self,
            method,
            (
                r"1b344:.*cmp\s+r2, #12",
                r"1b35e:.*strd\s+r6, r3, \[r4, #12\]",
                r"1b368:.*b\.w\s+0x1b240",
            ),
        )

    def test_transaction_sends_control_endpoint_to_get_actual_buffer(self) -> None:
        transaction = disassemble(0x1B240, 0x1B2EA)
        assert_in_order(
            self,
            transaction,
            (
                r"1b25a:.*ldrb\s+r3, \[r1, #21\]",
                r"1b25c:.*ands\.w\s+r0, r3, #16",
                r"1b282:.*ldr\s+r3, \[r1, #4\]",
                r"1b284:.*ldr\s+r2, \[r1, #12\]",
                r"1b28e:.*lsrs\s+r3, r5, #1",
                r"1b290:.*beq\.n\s+0x1b2dc",
                r"1b2e6:.*b\.w\s+0x1b15c",
            ),
        )
        # Transaction receives the internal row index computed by 0x1b336:
        # EP0-OUT row 0 and EP0-IN row 1 both satisfy index>>1 == 0 (the
        # candidate's control-endpoint test). Non-control endpoints instead
        # loop through BL 0x1b15c at 0x1b2ae/0x1b2c4.
        for internal_index in (0, 1):
            self.assertEqual(internal_index >> 1, 0)
        self.assertGreater(2 >> 1, 0)
        self.assertRegex(transaction, r"1b2ae:.*bl\s+0x1b15c")

    def test_get_actual_buffer_checks_databufstart_and_calls_endpoint_prime(self) -> None:
        get_actual = disassemble(0x1B15C, 0x1B240)
        assert_in_order(
            self,
            get_actual,
            (
                r"1b174:.*sub\.w\s+r9, r0, r2",
                r"1b178:.*ubfx\s+r4, r4, #0, #12",
                r"1b1aa:.*ldr\.w\s+r2, \[r6, #352\]",
                r"1b1ae:.*ldr\s+r2, \[r2, #12\]",
                r"1b1b2:.*cmp\.w\s+r2, #4194304",
                r"1b204:.*bl\s+0x1afc0",
            ),
        )
        # [r6,#352] is context+0x160 (mode-6 base+0x2cc); +12 is DATABUFSTART.
        # The 0x400000 bound is the candidate's 4 MiB direct-buffer range test.

    def test_endpoint_prime_writes_active_command_with_speed_dependent_shift(self) -> None:
        prime = disassemble(0x1AFC0, 0x1B080)
        assert_in_order(
            self,
            prime,
            (
                r"1afd4:.*ldrb\s+r4, \[r1, #21\]",
                r"1afdc:.*ldr\s+r4, \[r1, #12\]",
                r"1b044:.*ldr\.w\s+r0, \[r0, #356\]",
                r"1b04a:.*orr\.w\s+r2, r0, r2, lsl #3",
                r"1b04e:.*orr\.w\s+r2, r2, r4, lsl #2",
                r"1b052:.*orr\.w\s+r3, r3, #2147483648",
                r"1b056:.*str\s+r3, \[r2, #0\]",
            ),
        )
        # Speed byte at context+0x16b selects the length shift: zero (FS)
        # reaches 0x1b078 (length<<16); nonzero (HS) uses length<<11 with an
        # 11-bit buffer-address field at 0x1b03c/0x1b040.
        self.assertRegex(prime, r"1b03a:.*beq\.n\s+0x1b078")
        self.assertRegex(prime, r"1b03c:.*ubfx\s+r3, r3, #0, #11")
        self.assertRegex(prime, r"1b040:.*orr\.w\s+r3, r3, r7, lsl #11")
        self.assertRegex(prime, r"1b078:.*uxth\s+r3, r3")
        self.assertRegex(prime, r"1b07a:.*orr\.w\s+r3, r3, r7, lsl #16")
        # [r0,#356] is context+0x164, the epCommandStatusList pointer;
        # index is list_base | endpointIndex<<3 | odd<<2; ACTIVE is bit 31.

    def test_completion_clears_epinuse_and_writes_intstat_through_same_pointers(self) -> None:
        completion = disassemble(0x1B37C, 0x1B522)
        assert_in_order(
            self,
            completion,
            (
                r"1b3b0:.*ldr\.w\s+r5, \[r0, #356\]",
                r"1b3f0:.*ldr\.w\s+r2, \[r0, #352\]",
                r"1b410:.*ldr\.w\s+r7, \[r9, #24\]",
                r"1b428:.*str\.w\s+r5, \[r9, #20\]",
                r"1b4d2:.*str\s+r2, \[r7, #32\]",
            ),
        )
        # +0x160=float controller base (mode-6 base+0x2cc), +0x164=list pointer.
        # Register offsets +0x14/+0x18/+0x20 are EPSKIP/EPINUSE/INTSTAT in both
        # LPC5526 USB0 and USBHSD layouts; see the initializer test below.

    def test_mode6_initializer_stores_usbhsd_base_while_mode4_stores_usb0(self) -> None:
        self.assertEqual(
            words(self.image, 0x10B34, 5),
            (0x20007A34, 0x40100000, 0x40094000, 0x40100100, 0x40084000),
        )
        initializer = disassemble(0x10AA0, 0x10B32)
        assert_in_order(
            self,
            initializer,
            (
                r"10aae:.*bne\.n\s+0x10b2e",
                r"10ab0:.*ldr\s+r4, \[pc, #128\]",
                r"10abc:.*ldr\s+r3, \[pc, #124\]",
                r"10abe:.*add\.w\s+r4, r4, #364",
                r"10ac2:.*str\.w\s+r3, \[r4, #352\]",
                r"10ac8:.*strb\.w\s+r3, \[r4, #363\]",
            ),
        )
        self.assertRegex(initializer, r"10b22:.*str\.w\s+r3, \[r4, #352\]")
        self.assertRegex(initializer, r"10b28:.*strb\.w\s+r3, \[r4, #363\]")

        # Mode 6: (base+0x16c)+0x160 = base+0x2cc holds 0x40094000 and
        # (base+0x16c)+0x16b = base+0x2d7 speed byte is 1. Mode 4 stores the
        # same context-relative fields at base+0x160/base+0x16b with
        # 0x40084000 and speed 0. Method/prime/completion code addresses
        # context+0x160/+0x164/+0x16b, which resolves to the mode-6 fields
        # when the mode-6 context pointer (base+0x16c) is the argument.
        self.assertEqual(0x16C + 0x160, 0x2CC)
        self.assertEqual(0x16C + 0x164, 0x2D0)
        self.assertEqual(0x16C + 0x16B, 0x2D7)

        common = LPC5526_COMMON.read_text()
        self.assertIn("#define USB0_BASE_NS                             (0x40084000u)", common)
        self.assertIn("#define USBHSD_BASE_NS                           (0x40094000u)", common)
        self.assertIn("USB0_IRQn                    = 28", common)
        self.assertIn("USB1_IRQn                    = 47", common)

        # Both are device-capable LPC5526 controllers, but the USBHSD address
        # resolves to USB1's high-speed device block (not a host-only block).
        # Their same-offset registers have different field layouts; the
        # candidate's 4 MiB software range check alone does not prove mismatch.
        usb0 = (ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/periph/PERI_USB.h").read_text()
        usbhsd = (ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/periph/PERI_USBHSD.h").read_text()
        self.assertIn("#define USB_DATABUFSTART_DA_BUF_MASK             (0xFFC00000U)", usb0)
        self.assertIn("#define USBHSD_DATABUFSTART_DA_BUF_MASK          (0xFFFFFFFFU)", usbhsd)
        self.assertIn("#define USB_EPLISTSTART_EP_LIST_MASK             (0xFFFFFF00U)", usb0)
        self.assertIn("#define USBHSD_EPLISTSTART_EP_LIST_PRG_MASK      (0xFFF00U)", usbhsd)
        self.assertIn("#define USBHSD_EPLISTSTART_EP_LIST_FIXED_MASK    (0xFFF00000U)", usbhsd)
        self.assertEqual(0x000FFF00 | 0xFFF00000, 0xFFFFFF00)

        # Static register-layout comparison only. The candidate mode-6 base
        # matches LPC5526 USB1 high-speed device; startup and register-level
        # compatibility remain unproved.


if __name__ == "__main__":
    unittest.main()
