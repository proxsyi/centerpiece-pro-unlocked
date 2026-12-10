import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x10B48
END = 0x10B9A
NAME = "reset_r0_plus_0x160_fields_and_release_three_64_byte_buffers"
DEALLOCATOR = 0x10A38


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


class Round152ContextReleaseTests(unittest.TestCase):
    def test_raw_extent_literal_and_context_release_paths(self):
        image = FIRMWARE.read_bytes()
        body = image[ADDRESS:END]
        self.assertEqual(len(body), 82)
        self.assertEqual(hashlib.sha256(body).hexdigest(),
                         "3404384e8b07fea2a301b9a0d79831e2e862e373278fb81eb0cb7926d13bd676")
        self.assertEqual(image[0x10B9C:0x10BA0], bytes.fromhex("ffff00c0"))
        self.assertEqual(image[0x22344:0x22348], bytes.fromhex("490b0100"))  # tagged reference only
        raw = disassemble(ADDRESS, 0x10BA0)
        for fragment in (
            "push\t{r3, r4, r5, lr}", "cbz\tr0, 0x10b96",
            "ldr\tr2, [pc, #68]", "str\tr2, [r3, #32]",
            "str\tr5, [r3, #36]", "bic.w\tr3, r3, #127",
            "bic.w\tr3, r3, #66048", "bic.w\tr3, r3, #128",
            "bl\t0x10a38", "mov\tr0, r5", "movs\tr0, #3",
            "pop\t{r3, r4, r5, pc}",
        ):
            self.assertIn(fragment, raw)
        full = disassemble()
        sites = [
            int(match.group(1), 16)
            for line in full.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x10a38\b", line))
        ]
        self.assertEqual(sites, [0x10B7E, 0x10B86, 0x10B8E, 0x1B560])
        entry_calls = [
            int(match.group(1), 16)
            for line in full.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x10b48\b", line))
        ]
        self.assertEqual(entry_calls, [])  # pointer reference does not prove dispatch

    def test_catalog_entry_and_source_capture_three_fixed_size_releases(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next((item for item in rows if int(item["address"], 16) == ADDRESS), None)
        if row is None:
            self.fail("reference-supported entry at 0x10b48 is not cataloged yet")
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next source header was not found after context release helper")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertEqual(entry.count("clear_64_byte_bitmap_run_for_pointer_and_size("), 3)
        self.assertIn("0x40", entry)
        self.assertIn("return 3;", entry)
        self.assertIn("return 0;", entry)


if __name__ == "__main__":
    unittest.main()
