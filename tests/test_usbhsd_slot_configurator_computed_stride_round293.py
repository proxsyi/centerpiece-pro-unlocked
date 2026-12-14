from __future__ import annotations

import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SLOT_BASE_POOL = 0x13164
SLOT_BASE_VALUE = 0x20000D00
SLOT_STRIDE = 640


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


class UsbhsdSlotConfiguratorComputedStrideRound293Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_slot_base_pool_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            int.from_bytes(self.image[SLOT_BASE_POOL : SLOT_BASE_POOL + 4], "little"),
            SLOT_BASE_VALUE,
        )

    def test_configurator_computes_the_record_address_from_index_times_stride_plus_base(self) -> None:
        # First computed form: r5 = index * 640 (r7); r10 = r5 + base(r4);
        # the lock word at base+index*640+24 is acquired with LDAEX/STLEX.
        first_form = disassemble(0x130B0, 0x130D6)
        assert_in_order(
            self,
            first_form,
            (
                r"130b8:.*mov\.w\s+r5, #640",
                r"130bc:.*muls\s+r5, r7",
                r"130be:.*ldr\s+r4, \[pc, #164\]\s*@ \(0x13164\)",
                r"130c0:.*add\.w\s+r6, r5, #24",
                r"130c4:.*add\.w\s+sl, r5, r4",
                r"130c8:.*add\s+r6, r4",
                r"130ca:.*ldaex\s+r8, \[r6\]",
                r"130ce:.*orr\.w\s+r2, r8, #1",
                r"130d2:.*stlex\s+r1, r2, \[r6\]",
            ),
        )

        # Second, independent computed form later in the same routine:
        # r4 = (640 * r7) + r4, an MLA recomputation of the same address.
        second_form = disassemble(0x13140, 0x13154)
        assert_in_order(
            self,
            second_form,
            (
                r"13140:.*mov\.w\s+r3, #640",
                r"13144:.*mla\s+r4, r3, r7, r4",
                r"1314c:.*strb\.w\s+r3, \[r4, #636\]",
                r"13150:.*str\.w\s+fp, \[r4, #20\]",
            ),
        )

    def test_configurator_touches_record_offsets_consistent_with_computed_stride(self) -> None:
        body = disassemble(0x13080, 0x13164)
        for offset_text in ("#13]", "#20]", "r6, r5, #24", "#628]", "#636]"):
            self.assertIn(offset_text, body)
        self.assertIn("strd\tr8, r8, [sl, #628]", body)

    def test_capture_records_the_computed_stride_confirmation_without_overclaiming(self) -> None:
        capture = (
            ROOT
            / "research/source-captures/keyboard-candidate-usbhsd-slot-configurator-computed-stride-round293-2026-12-14.md"
        )
        text = capture.read_text()
        self.assertIn("computed", text)
        self.assertIn(f"{SLOT_STRIDE}", text)
        self.assertIn("does **not** establish", text)
        self.assertIn("complete writer/reader census", text)


if __name__ == "__main__":
    unittest.main()
