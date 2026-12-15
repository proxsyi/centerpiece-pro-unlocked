"""Round 297: image-pinned characterization of the full body of
configure_sctimer_channels_for_kscan_adc (0x6154), beyond the pin-mux call
already covered by Round 296.

Covers: the two INPUTMUX_NS indexed-helper calls, the two
SCTIMER_CreateAndScheduleEvent calls and the shared success/failure
return, the 8-iteration index loop, the two fixed-RAM table-lookup
stores, and the generic-writer call's immediate argument literals.
SCT0-base-relative offsets are checked only numerically -- no register
names are asserted, since no vendored SCT field header was found.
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
    / "research/source-captures/keyboard-candidate-sctimer-configurator-full-body-round297-2026-12-14.md"
)

EXPECTED_LEN = 153296
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"

BODY_START = 0x6154
BODY_CODE_END = 0x63A4
BODY_END = 0x63CC


def _image() -> bytes:
    return IMG.read_bytes()


def _disasm(start: int, stop: int) -> str:
    return subprocess.run(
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


class TestCandidateIdentity(unittest.TestCase):
    def test_image_length_and_hash(self):
        data = _image()
        self.assertEqual(len(data), EXPECTED_LEN)
        self.assertEqual(hashlib.sha256(data).hexdigest(), EXPECTED_SHA256)


class TestInputmuxCallsPrecedeEventSetup(unittest.TestCase):
    def test_two_inputmux_indexed_helper_calls(self):
        text = _disasm(0x6196, 0x61b0)
        self.assertIn("bl\t0x1abf8", text)
        self.assertEqual(text.count("bl\t0x1ac06"), 2)
        # arguments: (r1=1, r2=16) then (r1=2, r2=13)
        self.assertIn("movs\tr2, #16", text)
        self.assertIn("movs\tr1, #1", text)
        self.assertIn("movs\tr2, #13", text)
        self.assertIn("movs\tr1, #2", text)


class TestCreateAndScheduleEventPair(unittest.TestCase):
    def test_two_calls_with_masks_and_shared_failure_path(self):
        text = _disasm(0x61c0, 0x6200)
        self.assertEqual(text.count("bl\t0x104c4"), 2)
        self.assertIn("mov.w\tr1, #9216", text)  # 0x2400
        self.assertIn("mov.w\tr1, #10240", text)  # 0x2800
        self.assertIn("cbz\tr0, 0x61e0", text)
        self.assertIn("bne.n\t0x61d4", text)
        self.assertIn("mov.w\tr6, #4294967295", text)  # 0xFFFFFFFF failure return


class TestEightIterationLoop(unittest.TestCase):
    def test_index_pattern_and_call_targets(self):
        text = _disasm(0x627e, 0x6338)
        self.assertEqual(text.count("bl\t0x5f70"), 8)
        self.assertEqual(text.count("bl\t0x10750"), 7)
        self.assertIn("adds\tr1, r7, r5", text)  # first iteration: r1 = r7 + 1
        for off in (2, 3, 4, 5, 6, 7):
            self.assertIn(f"adds\tr1, r7, #{off}", text)
        self.assertIn("mov\tr1, r7", text)  # last iteration: r1 = r7 + 0


class TestFixedRamTableLookupStores(unittest.TestCase):
    def test_two_table_lookup_stores_to_fixed_ram(self):
        text = _disasm(0x6362, 0x6386)
        self.assertIn("adds\tr3, #96", text)
        self.assertEqual(text.count("adds\tr3, #96"), 2)
        self.assertIn("ldr.w\tr2, [r4, r3, lsl #3]", text)
        data = _image()
        self.assertEqual(struct.unpack_from("<I", data, 0x63B0)[0], 0x200063E4)
        self.assertEqual(struct.unpack_from("<I", data, 0x63B4)[0], 0x200063E0)

    def test_generic_writer_call_arguments(self):
        data = _image()
        self.assertEqual(struct.unpack_from("<I", data, 0x63B8)[0], 0x1E5C0)
        self.assertEqual(struct.unpack_from("<I", data, 0x63BC)[0], 0x5F35)
        text = _disasm(0x6380, 0x638A)
        self.assertIn("bl\t0x18024", text)


class TestSharedReturnAndFinalWrites(unittest.TestCase):
    def test_final_writes_and_branch_back_to_shared_return(self):
        text = _disasm(0x638a, 0x63a4)
        self.assertIn("mov.w\tr3, #4096", text)  # 0x1000
        self.assertIn("bic.w\tr3, r3, #4", text)
        self.assertIn("mov.w\tr3, #4294967295", text)
        self.assertIn("b.n\t0x61d8", text)


class TestCaptureHedging(unittest.TestCase):
    def test_capture_exists_and_hedges_offsets(self):
        text = CAPTURE.read_text()
        self.assertIn("not named/confirmed register fields", text) or self.assertIn(
            "not asserted as named SCT registers", text
        )
        self.assertIn("does not establish", text.lower())
        self.assertIn("0x5f70", text)
        self.assertIn("0x10768", text)


if __name__ == "__main__":
    unittest.main()
