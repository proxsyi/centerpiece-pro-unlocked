import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SOURCE = ROOT / "src/module_00010000_00011fff.c"


def disassemble(start, stop):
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
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def function_body(source, address):
    marker = f" * address:  0x{address:08x}"
    start = source.find(marker)
    if start < 0:
        return None
    end = source.find("/* ============================================================================", start + len(marker))
    if end < 0:
        end = len(source)
    return source[start:end]


class DmaIrqCallbackBranchesRound208Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = disassemble(0x10220, 0x102E8)
        cls.source = SOURCE.read_text()
        cls.body = function_body(cls.source, 0x10220)

    def test_all_three_callback_sites_load_their_four_register_arguments(self):
        expected = {
            0x10280: r"movs\s+r3,\s*#2",
            0x10282: r"movs\s+r2,\s*#0",
            0x10284: r"mov\s+r0,\s*r4",
            0x10286: r"ldr\s+r1,\s*\[r4,\s*#4\]",
            0x10288: r"blx\s+r5",
            0x102AE: r"movs\s+r3,\s*#0",
            0x102B0: r"movs\s+r2,\s*#1",
            0x102B2: r"mov\s+r0,\s*r4",
            0x102B4: r"ldr\s+r1,\s*\[r4,\s*#4\]",
            0x102B6: r"blx\s+r9",
            0x102DC: r"movs\s+r3,\s*#1",
            0x102DE: r"mov\s+r0,\s*r4",
            0x102E0: r"mov\s+r2,\s*r3",
            0x102E2: r"ldr\s+r1,\s*\[r4,\s*#4\]",
            0x102E4: r"blx\s+r9",
        }
        for address, instruction in expected.items():
            with self.subTest(address=hex(address)):
                self.assertRegex(self.raw, rf"(?m)^\s*{address:05x}:.*{instruction}")

    def test_entry_r3_is_still_the_fifth_argument_at_every_callback_site(self):
        self.assertRegex(
            self.raw,
            r"(?m)^\s*10220:.*stmdb\s+sp!,\s*\{r3,\s*r4,\s*r5,\s*r6,\s*r7,\s*r8,\s*r9,\s*lr\}",
        )
        self.assertNotRegex(self.raw, r"(?m)^\s*102[0-9a-f]{2}:.*\b(?:add|sub)(?:\.w)?\s+sp\b")
        self.assertIsNotNone(self.body)
        body = self.body or ""
        normalized = [
            re.sub(r"\s+", "", call)
            for call in re.findall(r"\(\*\(code \*\)\*puVar3\)\((.*?)\);", body, re.S)
        ]
        expected = [
            "puVar3,puVar3[1],0,2,in_r3",
            "puVar3,puVar3[1],1,0,in_r3",
            "puVar3,puVar3[1],1,1,in_r3",
        ]
        self.assertCountEqual(normalized, expected)


if __name__ == "__main__":
    unittest.main()
