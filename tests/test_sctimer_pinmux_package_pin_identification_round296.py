"""Round 296: image-pinned characterization of the candidate pin-mux
function's register-level writes, plus its IOCON-decode and the capture's
hedging.

`configure_pin_muxes_for_analog_function` (0x6098) is the function called
immediately before SCTIMER_Init/GetDefaultConfig inside the
configure_sctimer_channels_for_kscan_adc body (0x6154). It writes FUNC=4
into exactly four IOCON registers. This test pins the exact raw bytes and
the IOCON offset -> PIO port/pin decode; the FUNC=4 -> signal (SCT0_OUT?)
cross-reference is against NXP's public LPC55S2x/LPC552x data sheet and is
checked only as text presence in the capture, not re-derived here.
"""

import hashlib
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMG = ROOT / "firmware" / "cp-pro-mcu-0.6.2-362dfdd.bin"
CAPTURE = (
    ROOT
    / "research/source-captures/keyboard-candidate-sctimer-pinmux-package-pin-identification-round296-2026-12-14.md"
)

EXPECTED_LEN = 153296
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"

FUNC_ADDR = 0x6098
FUNC_STOP = 0x60DA
MASK_POOL_ADDR = 0x60DC
CALLER_ADDR = 0x616A


def _image() -> bytes:
    return IMG.read_bytes()


def _disasm(start: int, stop: int) -> str:
    out = subprocess.run(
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
            f"--start-address={hex(start)}",
            f"--stop-address={hex(stop)}",
            str(IMG),
        ],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    return out


class TestCandidateIdentity(unittest.TestCase):
    def test_image_length_and_hash(self):
        data = _image()
        self.assertEqual(len(data), EXPECTED_LEN)
        self.assertEqual(hashlib.sha256(data).hexdigest(), EXPECTED_SHA256)


class TestPinMuxFunctionRawInstructions(unittest.TestCase):
    def test_full_instruction_sequence(self):
        text = _disasm(FUNC_ADDR, FUNC_STOP)
        for needle in [
            "mov.w\tr3, #1073741824",
            "mov.w\tr2, #8192",
            "str.w\tr2, [r3, #544]",
            "add.w\tr3, r3, #4096",
            "ldr\tr2, [r3, #76]",
            "ldr\tr1, [pc, #48]\t@ (0x60dc)",
            "ands\tr2, r1",
            "orr.w\tr2, r2, #260",
            "str\tr2, [r3, #76]",
            "ldr.w\tr2, [r3, #252]",
            "str.w\tr2, [r3, #252]",
            "ldr.w\tr2, [r3, #144]",
            "str.w\tr2, [r3, #144]",
            "ldr\tr2, [r3, #104]",
            "str\tr2, [r3, #104]",
        ]:
            self.assertIn(needle, text)
        self.assertEqual(text.count("orr.w\tr2, r2, #260"), 4)
        self.assertEqual(text.count("ands\tr2, r1"), 4)

    def test_mask_literal_pool_word(self):
        data = _image()
        val = struct.unpack_from("<I", data, MASK_POOL_ADDR)[0]
        self.assertEqual(val, 0xFFFFFEF0)

    def test_mask_and_or_semantics(self):
        mask = 0xFFFFFEF0
        self.assertEqual(mask & 0x10F, 0)  # FUNC bits [3:0] and DIGIMODE bit 8 cleared
        self.assertEqual((~mask) & 0xFFFF, 0x10F)
        # OR value 0x104: FUNC=4, DIGIMODE(bit 8)=1
        self.assertEqual(0x104 & 0xF, 4)
        self.assertEqual((0x104 >> 8) & 1, 1)


class TestIoconOffsetDecode(unittest.TestCase):
    def test_offsets_decode_to_named_pins(self):
        def decode(off: int) -> tuple[int, int]:
            port = off // 0x80
            pin = (off % 0x80) // 4
            return port, pin

        self.assertEqual(decode(0x4C), (0, 19))
        self.assertEqual(decode(0xFC), (1, 31))
        self.assertEqual(decode(0x90), (1, 4))
        self.assertEqual(decode(0x68), (0, 26))


class TestCallerOrdering(unittest.TestCase):
    def test_caller_calls_pinmux_before_sctimer_init(self):
        text = _disasm(0x6154, 0x6196)
        self.assertIn("bl\t0x6098", text)
        self.assertIn("bl\t0xf884", text)  # CLOCK_GetFreq catalogued call
        self.assertIn("bl\t0x1ac36", text)  # SCTIMER_GetDefaultConfig catalogued call

    def test_call_site_is_inside_caller_body(self):
        self.assertGreaterEqual(CALLER_ADDR, 0x6154)
        self.assertLess(CALLER_ADDR, 0x6196)
        text = _disasm(CALLER_ADDR, CALLER_ADDR + 4)
        self.assertRegex(text, r"bl\s+0x6098")


class TestCaptureHedging(unittest.TestCase):
    def test_capture_exists_and_states_limits(self):
        text = CAPTURE.read_text()
        self.assertIn("SCT0_OUT0", text)
        self.assertIn("SCT0_OUT2", text)
        self.assertIn("SCT0_OUT5", text)
        self.assertIn("SCT0_OUT6", text)
        self.assertIn("package pin", text.lower())
        self.assertIn("does not establish", text.lower())
        self.assertIn("candidate-static only", text.lower())


if __name__ == "__main__":
    unittest.main()
