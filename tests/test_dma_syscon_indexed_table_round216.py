import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(FIRMWARE),
        ],
        text=True,
    )


def full_candidate_listing():
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE),
        ],
        text=True,
    )


class DmaSysconIndexedTableRound216Tests(unittest.TestCase):
    def test_only_two_direct_transfers_target_helper_in_listing(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        targets = [
            line.strip()
            for line in full_candidate_listing().splitlines()
            if re.search(r"\b(?:bl|b\.w)\s+0x10384\b", line)
        ]
        self.assertEqual(len(targets), 2)
        self.assertRegex(targets[0], r"d1ac:\s+f003 f8ea\s+bl\s+0x10384")
        self.assertRegex(targets[1], r"d1ec:\s+f003 b8ca\s+b\.w\s+0x10384")

    def test_indexed_record_path_passes_syscon_base_to_helper(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        caller = disassemble(0xd1c8, 0xd1f0)
        self.assertRegex(caller, r"d1d8:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000")
        self.assertRegex(caller, r"d1ec:\s+f003 b8ca\s+b\.w\s+0x10384")

    def test_regular_call_sets_base_and_forwards_index_and_mode(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        caller = disassemble(0xd1a2, 0xd1b0)
        expected = [
            r"d1a2:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000",
            r"d1a6:\s+2300\s+movs\s+r3, #0",
            r"d1a8:\s+4632\s+mov\s+r2, r6",
            r"d1aa:\s+4621\s+mov\s+r1, r4",
            r"d1ac:\s+f003 f8ea\s+bl\s+0x10384",
        ]
        for pattern in expected:
            with self.subTest(pattern=pattern):
                self.assertRegex(caller, pattern)

    def test_helper_accesses_only_small_fixed_offsets_from_passed_base(self):
        helper = disassemble(0x10384, 0x103c6)
        expected = [
            r"10388:\s+f1b0 2f40\s+cmp\.w\s+r0, #1073758208\s+@ 0x40004000",
            r"10398:\s+61c4\s+str\s+r4, \[r0, #28\]",
            r"1039a:\s+6204\s+str\s+r4, \[r0, #32\]",
            r"103a6:\s+6803\s+ldr\s+r3, \[r0, #0\]",
            r"103b4:\s+6003\s+str\s+r3, \[r0, #0\]",
            r"103b8:\s+6084\s+strne\s+r4, \[r0, #8\]",
            r"103ba:\s+60c4\s+streq\s+r4, \[r0, #12\]",
            r"103c0:\s+6144\s+strmi\s+r4, \[r0, #20\]",
            r"103c2:\s+6184\s+strpl\s+r4, \[r0, #24\]",
        ]
        for pattern in expected:
            with self.subTest(pattern=pattern):
                self.assertRegex(helper, pattern)
        self.assertNotRegex(helper, r"\[r0, #(?:1904|0x770)\]")


if __name__ == "__main__":
    unittest.main()
