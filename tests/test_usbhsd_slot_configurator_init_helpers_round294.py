from __future__ import annotations

import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
LITERAL_POOL_13168 = 0x13168
LITERAL_VALUE_13168 = 0x1CE2D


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


class UsbhsdSlotConfiguratorInitHelpersRound294Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_literal_pool_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            int.from_bytes(
                self.image[LITERAL_POOL_13168 : LITERAL_POOL_13168 + 4], "little"
            ),
            LITERAL_VALUE_13168,
        )

    def test_configurator_call_sites_pass_computed_record_offsets(self) -> None:
        sites = disassemble(0x130E0, 0x13104)
        assert_in_order(
            self,
            sites,
            (
                r"130e0:.*add\.w\s+r0, r5, #28",
                r"130e4:.*add\s+r0, r4",
                r"130e6:.*bl\s+0x1d3f4",
                r"130ea:.*add\.w\s+r0, r5, #48",
                r"130ee:.*movs\s+r2, #1",
                r"130f0:.*mov\s+r1, r8",
                r"130f2:.*add\s+r0, r4",
                r"130f4:.*bl\s+0x1d402",
                r"130f8:.*add\.w\s+r0, r5, #72",
                r"130fc:.*ldr\s+r1, \[pc, #104\]\s*@ \(0x13168\)",
                r"130fe:.*add\s+r0, r4",
                r"13100:.*bl\s+0x1d508",
            ),
        )

    def test_helper_1d3f4_initializes_a_self_referential_sentinel_pair(self) -> None:
        body = disassemble(0x1D3F4, 0x1D402)
        assert_in_order(
            self,
            body,
            (
                r"1d3f4:.*mov\s+r3, r0",
                r"1d3f6:.*movs\s+r0, #0",
                r"1d3f8:.*strd\s+r3, r3, \[r3\]",
                r"1d3fc:.*strd\s+r0, r0, \[r3, #8\]",
                r"1d400:.*bx\s+lr",
            ),
        )

    def test_helper_1d402_writes_two_sentinel_pairs_and_a_value_limit_pair(self) -> None:
        body = disassemble(0x1D402, 0x1D422)
        assert_in_order(
            self,
            body,
            (
                r"1d402:.*cbz\s+r2, 0x1d41c",
                r"1d404:.*cmp\s+r2, r1",
                r"1d406:.*bcc\.n\s+0x1d41c",
                r"1d408:.*add\.w\s+r3, r0, #16",
                r"1d40c:.*strd\s+r1, r2, \[r0, #8\]",
                r"1d410:.*strd\s+r0, r0, \[r0\]",
                r"1d414:.*strd\s+r3, r3, \[r0, #16\]",
                r"1d418:.*movs\s+r0, #0",
                r"1d41a:.*bx\s+lr",
                r"1d41c:.*mvn\.w\s+r0, #21",
            ),
        )

    def test_helper_1d508_memsets_sixteen_bytes_then_stores_the_literal_pointer(self) -> None:
        body = disassemble(0x1D508, 0x1D51A)
        assert_in_order(
            self,
            body,
            (
                r"1d508:.*push\s+\{r3, r4, r5, lr\}",
                r"1d50a:.*mov\s+r4, r0",
                r"1d50c:.*mov\s+r5, r1",
                r"1d50e:.*movs\s+r2, #16",
                r"1d510:.*movs\s+r1, #0",
                r"1d512:.*bl\s+0x1ded6",
                r"1d516:.*str\s+r5, \[r4, #4\]",
                r"1d518:.*pop\s+\{r3, r4, r5, pc\}",
            ),
        )

    def test_helper_1ded6_is_a_byte_fill_loop(self) -> None:
        body = disassemble(0x1DED6, 0x1DEE6)
        assert_in_order(
            self,
            body,
            (
                r"1ded6:.*add\s+r2, r0",
                r"1ded8:.*mov\s+r3, r0",
                r"1deda:.*cmp\s+r3, r2",
                r"1dedc:.*bne\.n\s+0x1dee0",
                r"1dede:.*bx\s+lr",
                r"1dee0:.*strb\.w\s+r1, \[r3\], #1",
                r"1dee4:.*b\.n\s+0x1deda",
            ),
        )

    def test_literal_pointer_target_is_code_not_a_string(self) -> None:
        # 0x1ce2d has the Thumb bit set; the aligned instruction stream
        # starts at 0x1ce2c and is clearly code, not string data.
        body = disassemble(0x1CE2C, 0x1CE3A)
        assert_in_order(
            self,
            body,
            (
                r"1ce2c:.*push\s+\{r3, r4, r5, lr\}",
                r"1ce2e:.*ldrb\.w\s+r3, \[r0, #-60\]",
            ),
        )

    def test_capture_records_the_init_helper_trace_without_overclaiming(self) -> None:
        capture = (
            ROOT
            / "research/source-captures/keyboard-candidate-usbhsd-slot-configurator-init-helpers-round294-2026-12-14.md"
        )
        text = capture.read_text()
        self.assertIn("self-referential", text)
        self.assertIn("not proven identical", text)
        self.assertIn("does **not** establish", text)
        self.assertIn("out of scope", text)


if __name__ == "__main__":
    unittest.main()
