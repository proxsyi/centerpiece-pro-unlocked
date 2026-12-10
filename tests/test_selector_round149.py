import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x10988
END = 0x109B2
NAME = "select_0x40038000_for_u32_low_byte_2_6_or_10_else_zero"
CALLER = 0x1AF58


def disassemble(start=None, stop=None):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


class Round149SelectorTests(unittest.TestCase):
    def test_manifest_and_source_name_match_verified_selector(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as f:
            rows = list(csv.DictReader(f))
        row = next((r for r in rows if int(r["address"], 16) == ADDRESS), None)
        if row is None:
            self.fail("verified selector at 0x10988 is not cataloged yet")
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next source header not found after selector")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, re.compile(
            rf"uint {NAME}\(uint param_1\).*?"
            r"low_byte = param_1 & 0xffU;.*?return 0x40038000U;.*?return 0;", re.S
        ))
        caller_source = (ROOT / "src/module_0001a000_0001bfff.c").read_text()
        self.assertRegex(caller_source, re.compile(rf"{NAME}\(param_1\)", re.S))
        self.assertNotRegex(caller_source, rf"{NAME}\([^)]*,")
        caller_start = caller_source.index("address:  0x0001af54")
        caller_end = re.search(r"\* address:  +0x[0-9a-f]+", caller_source[caller_start + 1:])
        if caller_end is None:
            self.fail("next caller header not found")
        caller_entry = caller_source[caller_start:caller_start + 1 + caller_end.start()]
        self.assertIn("uint uVar4;", caller_entry)
        self.assertIn("iVar3 = (int)param_1;", caller_entry)
        self.assertNotIn("ulonglong)uVar4", caller_entry)

    def test_raw_body_extent_literal_and_all_value_branches(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[ADDRESS:END], bytes.fromhex(
            "012810d9831edbb2012b07d9831fdbb2012b03d90a38c3b2012b04d8002b034818bf0020704700207047"
        ))
        self.assertEqual(image[0x109B4:0x109B8], bytes.fromhex("00800340"))
        raw = disassemble(ADDRESS, END + 8)
        for fragment in (
            "cmp\tr0, #1", "subs\tr3, r0, #2", "uxtb\tr3, r3",
            "subs\tr3, r0, #6", "subs\tr0, #10", "uxtb\tr3, r0",
            "ldr\tr0, [pc, #12]", "movne\tr0, #0", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_only_cataloged_direct_caller_passes_one_argument_and_uses_return(self):
        full = disassemble()
        sites = [
            int(m.group(1), 16)
            for line in full.splitlines()
            if (m := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x10988\b", line))
        ]
        self.assertEqual(sites, [CALLER])
        caller = disassemble(0x1AF54, 0x1AF62)
        self.assertIn("mov\tr1, r0", caller)
        self.assertIn("bl\t0x10988", caller)
        self.assertIn("cbz\tr0, 0x1afbc", caller)


if __name__ == "__main__":
    unittest.main()
