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
TBH_ADDRESS = 0x1B5A2
TBH_PC_BASE = TBH_ADDRESS + 4
TABLE_ENTRIES = 21
SPANS = {
    "manifest_control_span": (
        0x1B590,
        0x1B92C,
        "2405a33df342fef287a4004576914985f09cd7e3478aecd9a2db0c85a0219366",
    ),
    "control_dispatch_table": (
        0x1B5A6,
        0x1B5D0,
        "4abf0e3ec7da869cfbee167b7670bd11b212b22bae05688ca37a7b8bc3f9a0e9",
    ),
    "selector_14_block": (
        0x1B902,
        0x1B928,
        "9da0b031d6c6f4f16a8bc24d5cddd8bfe8ef8b076fba233bff5f3061f9b47de8",
    ),
    "selector_15_gate": (
        0x1B928,
        0x1B92E,
        "ccaec3c089e79aa6bc5dcd98179cc06e043ef36b78095132809619f3441a99ad",
    ),
    "method_table": (
        0x22340,
        0x22358,
        "7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf",
    ),
    "shared_status_one_exit": (
        0x1B5E8,
        0x1B5EC,
        "8a9bcab3062fb4d8d98e195431b2d332e0dc41cf3fc6527fb8bc6fce83c1bd89",
    ),
    "null_context_error_exit": (
        0x1B936,
        0x1B93A,
        "a0060637b9596f3c41a7865691719b90157f295552e9f4aba96f2a641e230623",
    ),
    "shared_return_epilogue": (
        0x1B6CE,
        0x1B6D2,
        "763963ceb4a940b740e64c490b085eb4548dcadd9d4c332dbcc5356e757ba0cf",
    ),
}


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


class CandidateUsbhsdControlDispatchRound281Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_control_dispatch_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

    def test_selector_14_is_in_range_and_tbh_routes_to_the_second_call_block(self) -> None:
        dispatcher = disassemble(0x1B590, 0x1B5D0)
        assert_in_order(
            self,
            dispatcher,
            (
                r"1b592:.*mov\s+r4, r0",
                r"1b594:.*cmp\s+r0, #0",
                r"1b596:.*beq\.w\s+0x1b936",
                r"1b59a:.*ldr\.w\s+r3, \[r0, #348\]",
                r"1b59e:.*cmp\s+r1, #20",
                r"1b5a0:.*bhi\.n\s+0x1b5e8",
                r"1b5a2:.*tbh\s+\[pc, r1, lsl #1\]",
            ),
        )
        offsets = struct.unpack_from(f"<{TABLE_ENTRIES}H", self.image, TBH_PC_BASE)
        targets = tuple(TBH_PC_BASE + 2 * offset for offset in offsets)
        self.assertEqual(offsets[14], 0x01AE)
        self.assertEqual(targets[14], 0x1B902)
        self.assertEqual(targets[15], 0x1B928)
        self.assertEqual(tuple(i for i, target in enumerate(targets) if target == 0x1B902), (14,))
        self.assertEqual(
            tuple(i for i, target in enumerate(targets) if target == 0x1B5E8),
            (9, 11, 12, 13, 16, 17, 18),
        )
        # The bounded table span pins all 21 entries; selector 15 targets a
        # guard whose branch crosses the manifest-declared extent end.

    def test_selector_14_sends_six_encoded_pairs_then_calls_default_state(self) -> None:
        block = disassemble(0x1B902, 0x1B928)
        assert_in_order(
            self,
            block,
            (
                r"1b902:.*movs\s+r5, #0",
                r"1b904:.*orn\s+r1, r5, #127",
                r"1b908:.*uxtb\s+r6, r5",
                r"1b90a:.*uxtb\s+r1, r1",
                r"1b90c:.*mov\s+r0, r4",
                r"1b90e:.*bl\s+0x1b522",
                r"1b912:.*adds\s+r5, #1",
                r"1b914:.*mov\s+r1, r6",
                r"1b916:.*mov\s+r0, r4",
                r"1b918:.*bl\s+0x1b522",
                r"1b91c:.*cmp\s+r5, #6",
                r"1b91e:.*bne\.n\s+0x1b904",
                r"1b920:.*mov\s+r0, r4",
                r"1b922:.*bl\s+0x1b0da",
                r"1b926:.*b\.n\s+0x1b6ce",
            ),
        )
        epilogue = disassemble(0x1B6CE, 0x1B6D2)
        assert_in_order(
            self,
            epilogue,
            (
                r"1b6ce:.*movs\s+r0, #0",
                r"1b6d0:.*pop\s+\{r3, r4, r5, r6, r7, pc\}",
            ),
        )
        # Static selector-14 flow only: the runtime caller and incoming context
        # contents, including context+0x16b, are not established here.

    def test_selector_15_gate_crosses_manifest_declared_end(self) -> None:
        gate = disassemble(0x1B928, 0x1B92E)
        assert_in_order(
            self,
            gate,
            (
                r"1b928:.*cmp\s+r2, #0",
                r"1b92a:.*beq\.w\s+0x1b5e8",
            ),
        )

    def test_shared_status_one_exit_returns_one(self) -> None:
        path = disassemble(0x1B5E8, 0x1B5EC)
        assert_in_order(
            self,
            path,
            (
                r"1b5e8:.*movs\s+r0, #1",
                r"1b5ea:.*b\.n\s+0x1b6d0",
            ),
        )

    def test_null_context_error_returns_three(self) -> None:
        dispatcher = disassemble(0x1B590, 0x1B59A)
        assert_in_order(
            self,
            dispatcher,
            (
                r"1b594:.*cmp\s+r0, #0",
                r"1b596:.*beq\.w\s+0x1b936",
            ),
        )
        path = disassemble(0x1B936, 0x1B93A)
        assert_in_order(
            self,
            path,
            (
                r"1b936:.*movs\s+r0, #3",
                r"1b938:.*b\.n\s+0x1b6d0",
            ),
        )

    def test_control_method_pointer_is_present_but_does_not_prove_invocation(self) -> None:
        pointer = struct.unpack_from("<I", self.image, 0x22354)[0]
        self.assertEqual(pointer, 0x0001B591)
        self.assertEqual(pointer & ~1, 0x1B590)
        # Static table membership is not a traced indirect call or execution.


if __name__ == "__main__":
    unittest.main()
