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
DIVISOR_LITERAL_POOL = 0x132C4
DIVISOR_CONSTANT = 0x024B76A0


def disassemble(start: int, stop: int) -> str:
    command = [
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
    ]
    return subprocess.check_output(command, text=True)


def assert_in_order(test: unittest.TestCase, text: str, patterns: tuple[str, ...]) -> None:
    offset = 0
    for pattern in patterns:
        match = re.search(pattern, text[offset:])
        test.assertIsNotNone(match, f"missing or out-of-order candidate instruction: {pattern}")
        assert match is not None
        offset += match.end()


class UsbhsdConfiguratorHelperBodyRound295Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_divisor_literal_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            struct.unpack_from("<I", self.image, DIVISOR_LITERAL_POOL)[0],
            DIVISOR_CONSTANT,
        )

    def test_entry_loads_slot_pointer_cell_and_argument_bytes(self) -> None:
        body = disassemble(0x1316C, 0x13190)
        assert_in_order(
            self,
            body,
            (
                r"1316c:.*sub\s+sp, #16",
                r"1316e:.*stmdb\s+sp!, \{r0, r1, r4, r5, r6, r7, r8, lr\}",
                r"13172:.*mov\s+r5, r0",
                r"1317a:.*ldrb\.w\s+r3, \[sp, #36\]",
                r"1317e:.*ldr\s+r7, \[sp, #48\]",
                r"13180:.*cmp\s+r3, #1",
                r"1318a:.*ldr\s+r4, \[r5, #4\]",
                r"1318c:.*bhi\.w\s+0x132b6",
            ),
        )

    def test_both_pointer_words_are_validated_through_storage_device_pointer_valid(self) -> None:
        body = disassemble(0x13190, 0x131B4)
        assert_in_order(
            self,
            body,
            (
                r"13192:.*ldr\s+r0, \[r4, #0\]",
                r"13194:.*bl\s+0x1d220",
                r"13198:.*cbnz\s+r0, 0x131aa",
                r"1319a:.*mvn\.w\s+r6, #18",
                r"131aa:.*ldr\s+r0, \[r4, #4\]",
                r"131ac:.*bl\s+0x1d220",
                r"131b0:.*cmp\s+r0, #0",
                r"131b2:.*beq\.n\s+0x1319a",
            ),
        )

    def test_conditional_divisor_computation_matches_the_pinned_constant(self) -> None:
        body = disassemble(0x13208, 0x13274)
        assert_in_order(
            self,
            body,
            (
                r"13208:.*ldrd\s+r3, r0, \[r4\]",
                r"1320c:.*cmp\s+r3, r0",
                r"1320e:.*bne\.n\s+0x1325a",
                r"13210:.*cmp\.w\s+r7, #38400",
                r"13214:.*bls\.n\s+0x1326c",
                r"13216:.*movw\s+r3, #1002",
                r"1321a:.*str\s+r3, \[r4, #8\]",
                r"1326c:.*ldr\s+r3, \[pc, #84\]\s*@ \(0x132c4\)",
                r"1326e:.*udiv\s+r3, r3, r7",
                r"13272:.*b\.n\s+0x1321a",
            ),
        )

    def test_confirmed_pointer_field_writes_match_round_286(self) -> None:
        body = disassemble(0x1322E, 0x13252)
        assert_in_order(
            self,
            body,
            (
                r"1322e:.*add\.w\s+r3, r4, #82",
                r"13232:.*str\s+r3, \[r4, #12\]",
                r"13250:.*str\s+r5, \[r4, #76\]",
            ),
        )

    def test_mode_greater_than_one_returns_the_error_code(self) -> None:
        body = disassemble(0x132B6, 0x132BC)
        self.assertIn("mvn.w\tr6, #133", body)

    def test_capture_records_the_helper_body_trace_without_overclaiming(self) -> None:
        capture = (
            ROOT
            / "research/source-captures/keyboard-candidate-usbhsd-configurator-helper-body-round295-2026-12-14.md"
        )
        text = capture.read_text()
        self.assertIn("matches Round 286 exactly", text)
        self.assertIn("not traced", text)
        self.assertIn("does **not** establish", text)
        self.assertIn("resemble", text)


if __name__ == "__main__":
    unittest.main()
