import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
FUNCTION_START = 0xDAE4
FUNCTION_END = 0xDE9C


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class DmaDynamicMuxCallOperandTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.raw = objdump(FUNCTION_START, FUNCTION_END)

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)

    def test_manifest_extent_matches_the_bounded_function_range(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == FUNCTION_START)
        self.assertEqual(int(row["size_bytes"]), FUNCTION_END - FUNCTION_START)

    def test_entry_registers_anchor_the_three_abi_inputs(self):
        # Candidate-static ABI evidence; this does not establish invocation.
        self.assertRegex(self.raw, r"(?m)^\s*dae8:.*\bmov\s+r9,\s*r1\b")
        self.assertRegex(self.raw, r"(?m)^\s*daea:.*\bmov\s+r5,\s*r2\b")
        self.assertRegex(self.raw, r"(?m)^\s*daec:.*\bmov\s+r6,\s*r0\b")
        self.assertRegex(self.raw, r"(?m)^\s*db0a:.*\bldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(self.raw, r"(?m)^\s*db86:.*\bstr\s+r3,\s*\[sp,\s*#28\]")
        self.assertRegex(self.raw, r"(?m)^\s*dbbe:.*\bldr\s+r3,\s*\[sp,\s*#28\]")
        self.assertRegex(self.raw, r"(?m)^\s*dc02:.*\bbne\.n\s+0xdc7a\b")
        self.assertRegex(self.raw, r"(?m)^\s*dc7a:.*\bldr\s+r2,\s*\[r3,\s*#4\]")
        self.assertRegex(self.raw, r"(?m)^\s*dc7e:.*\bldr\s+r2,\s*\[r3,\s*#8\]")
        self.assertRegex(self.raw, r"(?m)^\s*dcea:.*\bstr\s+r3,\s*\[sp,\s*#44\]")
        self.assertRegex(self.raw, r"(?m)^\s*dcfa:.*\bldr\s+r3,\s*\[sp,\s*#44\]")

    def test_first_inputmux_call_uses_context_offset_four_and_argument_two(self):
        self.assertRegex(self.raw, r"(?m)^\s*dd1e:.*\bstr\s+r3,\s*\[sp,\s*#40\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd4a:.*\bldr\s+r2,\s*\[r3,\s*#4\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd4c:.*\bmov\s+r1,\s*sl\b")
        self.assertRegex(self.raw, r"(?m)^\s*dd50:.*\badd\s+r2,\s*r9\b")
        self.assertRegex(self.raw, r"dd52:.*\bbl\s+0x1ac06\b")

    def test_second_inputmux_call_uses_context_offset_eight_and_config_word(self):
        self.assertRegex(self.raw, r"(?m)^\s*dd56:.*\bldr\s+r3,\s*\[sp,\s*#40\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd58:.*\bldrh\s+r1,\s*\[r5,\s*#2\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd5a:.*\bldr\s+r2,\s*\[r3,\s*#8\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd5e:.*\badd\s+r2,\s*sl\b")
        self.assertRegex(self.raw, r"(?m)^\s*dd60:.*\bubfx\s+r1,\s*r1,\s*#5,\s*#7")
        self.assertRegex(self.raw, r"dd64:.*\bbl\s+0x1ac06\b")

    def test_both_calls_resolve_to_inputmux_base_literal(self):
        self.assertRegex(self.raw, r"(?m)^\s*dd4e:.*\bldr\s+r0,\s*\[pc,\s*#352\].*@\s*\(0xdeb0\)")
        self.assertRegex(self.raw, r"(?m)^\s*dd5c:.*\bldr\s+r0,\s*\[pc,\s*#336\].*@\s*\(0xdeb0\)")
        self.assertEqual(int.from_bytes(self.image[0xDEB0:0xDEB4], "little"), 0x40006000)


if __name__ == "__main__":
    unittest.main()
