import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def objdump(start: int, stop: int) -> str:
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
            str(FIRMWARE),
        ],
        text=True,
    )


class CandidateLpadcCommandRecordRound204Tests(unittest.TestCase):
    def test_candidate_image_identity_is_pinned(self):
        digest = hashlib.sha256(FIRMWARE.read_bytes()).hexdigest()
        self.assertEqual(digest, EXPECTED_SHA256)

    def test_nine_sample_branch_selects_three_command_records(self):
        body = objdump(0x2368, 0x2440)
        for pattern in (
            r"238a:\s+2e09\s+cmp\s+r6,\s*#9",
            r"2390:\s+d04a\s+beq\.n\s+0x2428",
            r"2428:\s+4a09\s+ldr\s+r2,\s*\[pc,\s*#36\].*@\s*\(0x2450\)",
            r"242c:\s+f018 fa4f\s+bl\s+0x1a8ce",
            r"2430:\s+2102\s+movs\s+r1,\s*#2",
            r"2432:\s+4a08\s+ldr\s+r2,\s*\[pc,\s*#32\].*@\s*\(0x2454\)",
            r"2436:\s+f018 fa4a\s+bl\s+0x1a8ce",
            r"243a:\s+2103\s+movs\s+r1,\s*#3",
            r"243c:\s+4a06\s+ldr\s+r2,\s*\[pc,\s*#24\].*@\s*\(0x2458\)",
            r"243e:\s+e7a9\s+b\.n\s+0x2394",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)

        image = FIRMWARE.read_bytes()
        self.assertEqual(int.from_bytes(image[0x2440:0x2444], "little"), 0x400A0000)
        self.assertEqual(int.from_bytes(image[0x2450:0x2454], "little"), 0x20000990)
        self.assertEqual(int.from_bytes(image[0x2454:0x2458], "little"), 0x200009B4)
        self.assertEqual(int.from_bytes(image[0x2458:0x245C], "little"), 0x200009D8)

    def test_non_nine_branch_uses_one_different_command_record(self):
        body = objdump(0x2368, 0x2440)
        for pattern in (
            r"238c:\s+f04f 0101\s+mov\.w\s+r1,\s*#1",
            r"2392:\s+4a2c\s+ldr\s+r2,\s*\[pc,\s*#176\].*@\s*\(0x2444\)",
            r"2394:\s+4c2a\s+ldr\s+r4,\s*\[pc,\s*#168\].*@\s*\(0x2440\)",
            r"2398:\s+f018 fa99\s+bl\s+0x1a8ce",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)
        image = FIRMWARE.read_bytes()
        self.assertEqual(int.from_bytes(image[0x2444:0x2448], "little"), 0x200009FC)

    def test_fixed_three_record_setup_uses_same_slots_and_addresses(self):
        sites = (
            (
                0x1FA4,
                0x2062,
                0x2064,
                (0x2068, 0x206C, 0x2070),
                (
                    r"1fc4:\s+2101\s+movs\s+r1,\s*#1",
                    r"1fc8:\s+4a27\s+ldr\s+r2,\s*\[pc,\s*#156\].*@\s*\(0x2068\)",
                    r"1fca:\s+f018 fc80\s+bl\s+0x1a8ce",
                    r"1fce:\s+2102\s+movs\s+r1,\s*#2",
                    r"1fd2:\s+4a26\s+ldr\s+r2,\s*\[pc,\s*#152\].*@\s*\(0x206c\)",
                    r"1fd4:\s+f018 fc7b\s+bl\s+0x1a8ce",
                    r"1fd8:\s+2103\s+movs\s+r1,\s*#3",
                    r"1fdc:\s+4a24\s+ldr\s+r2,\s*\[pc,\s*#144\].*@\s*\(0x2070\)",
                    r"1fde:\s+f018 fc76\s+bl\s+0x1a8ce",
                ),
            ),
            (
                0x245C,
                0x24F0,
                0x24F0,
                (0x24F4, 0x24F8, 0x24FC),
                (
                    r"247c:\s+2101\s+movs\s+r1,\s*#1",
                    r"2480:\s+4a1c\s+ldr\s+r2,\s*\[pc,\s*#112\].*@\s*\(0x24f4\)",
                    r"2482:\s+f018 fa24\s+bl\s+0x1a8ce",
                    r"2486:\s+2102\s+movs\s+r1,\s*#2",
                    r"248a:\s+4a1b\s+ldr\s+r2,\s*\[pc,\s*#108\].*@\s*\(0x24f8\)",
                    r"248c:\s+f018 fa1f\s+bl\s+0x1a8ce",
                    r"2490:\s+2103\s+movs\s+r1,\s*#3",
                    r"2494:\s+4a19\s+ldr\s+r2,\s*\[pc,\s*#100\].*@\s*\(0x24fc\)",
                    r"2496:\s+f018 fa1a\s+bl\s+0x1a8ce",
                ),
            ),
        )
        for start, stop, base_literal, record_literals, patterns in sites:
            body = objdump(start, stop)
            for pattern in patterns:
                with self.subTest(start=start, pattern=pattern):
                    self.assertRegex(body, pattern)
            self.assertEqual(len(re.findall(r"\bbl\s+0x1a8ce\b", body)), 3)
            image = FIRMWARE.read_bytes()
            self.assertEqual(int.from_bytes(image[base_literal:base_literal + 4], "little"), 0x400A0000)
            self.assertEqual(
                [int.from_bytes(image[o:o + 4], "little") for o in record_literals],
                [0x20000990, 0x200009B4, 0x200009D8],
            )


if __name__ == "__main__":
    unittest.main()
