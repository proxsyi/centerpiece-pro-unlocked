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
SPANS = {
    "mode_initializer": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "initializer_literals": (
        0x10B32,
        0x10B48,
        "7d36ee0fdc4f27f18bec06eb325f8f22ba15c4e8ac7254be76dec11fc4ed173f",
    ),
    "default_state": (
        0x1B0DA,
        0x1B15C,
        "73464411e9949a865c49ec215646909e2b6c9d940b5a86a7fb9efda1946af6f2",
    ),
    "buffer_selector": (
        0x1B15C,
        0x1B240,
        "42175aea22291738b16c91937b2a5ffc687a50e53047731c04d18898f28149a7",
    ),
    "second_callsite": (
        0x1B902,
        0x1B926,
        "feca662420de69648bfde6f2622fb44abe9440faa0e01bd8058dfbf5bb351d3c",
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


class CandidateUsbhsdDatabufstartDefaultStateRound280Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_target_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

    def test_mode6_initializer_sets_usbhsd_base_and_speed_before_default_state(self) -> None:
        self.assertEqual(words(self.image, 0x10B3C, 1), (0x40094000,))
        self.assertEqual(words(self.image, 0x10B44, 1), (0x40084000,))

        initializer = disassemble(0x10AA0, 0x10B32)
        assert_in_order(
            self,
            initializer,
            (
                r"10aac:.*cmp\s+r0, #6",
                r"10aae:.*bne\.n\s+0x10b2e",
                r"10abc:.*ldr\s+r3, \[pc, #124\]",
                r"10ac2:.*str\.w\s+r3, \[r4, #352\]",
                r"10ac6:.*movs\s+r3, #1",
                r"10ac8:.*strb\.w\s+r3, \[r4, #363\]",
                r"10aea:.*mov\s+r0, r4",
                r"10af6:.*bl\s+0x1b0da",
            ),
        )
        # The mode-6 branch supplies USBHSD_BASE_NS and speed=1 to the
        # candidate default-state routine. This does not prove execution.

    def test_default_state_writes_databufstart_only_on_zero_speed_branch(self) -> None:
        body = disassemble(0x1B0DA, 0x1B15C)
        assert_in_order(
            self,
            body,
            (
                r"1b0dc:.*ldr\.w\s+r2, \[r0, #356\]",
                r"1b0f6:.*str\s+r3, \[r2, #12\]",
                r"1b106:.*ldr\.w\s+r2, \[r0, #352\]",
                r"1b112:.*ldrd\s+r3, r2, \[r0, #352\]",
                r"1b116:.*str\s+r2, \[r3, #8\]",
                r"1b118:.*ldrb\.w\s+r2, \[r0, #363\]",
                r"1b11c:.*ldr\.w\s+r3, \[r0, #352\]",
                r"1b120:.*cbz\s+r2, 0x1b156",
                r"1b122:.*ldr\s+r3, \[r3, #12\]",
                r"1b124:.*movs\s+r3, #0",
                r"1b150:.*strb\.w\s+r3, \[r0, #361\]",
                r"1b154:.*bx\s+lr",
                r"1b156:.*ldr\s+r2, \[r0, #4\]",
                r"1b158:.*str\s+r2, \[r3, #12\]",
                r"1b15a:.*b\.n\s+0x1b124",
            ),
        )
        stores_to_offset_12 = re.findall(
            r"(?m)^\s*[0-9a-f]+:\s+\S+\s+str\w*\s+[^\n]*\[r3, #12\]",
            body,
        )
        self.assertEqual(len(stores_to_offset_12), 1)
        self.assertIn("1b158:", stores_to_offset_12[0])
        # With mode-6 speed byte 1, CBZ is not taken; 0x1b122 is a load,
        # and 0x1b124 replaces its result before the common register stores.

    def test_second_direct_candidate_callsite_uses_same_default_state_routine(self) -> None:
        callsite = disassemble(0x1B902, 0x1B926)
        assert_in_order(
            self,
            callsite,
            (
                r"1b902:.*movs\s+r5, #0",
                r"1b90e:.*bl\s+0x1b522",
                r"1b918:.*bl\s+0x1b522",
                r"1b920:.*mov\s+r0, r4",
                r"1b922:.*bl\s+0x1b0da",
            ),
        )
        # This is a second candidate-static caller. Its runtime reachability
        # and the effective speed byte at that call remain unverified.

    def test_buffer_selection_later_reads_databufstart_for_window_check(self) -> None:
        selector = disassemble(0x1B15C, 0x1B240)
        assert_in_order(
            self,
            selector,
            (
                r"1b1aa:.*ldr\.w\s+r2, \[r6, #352\]",
                r"1b1ae:.*ldr\s+r2, \[r2, #12\]",
                r"1b1b2:.*cmp\.w\s+r2, #4194304",
            ),
        )
        # In this code, base+0x0c is read before the candidate 4 MiB software
        # window check; this does not resolve who programmed the register.


if __name__ == "__main__":
    unittest.main()
