import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0xA978
END = 0xA990
NAME = "write_5_words_at_0x20007370_from_r0_and_literals_return_zero"
OLD_NAME = "FUN_0000a978"
CALLER = 0xA9A4
CALLER_END = 0xA9C8


def objdump(start=None, stop=None):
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


def bounded_entry(source, address):
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        raise AssertionError(f"next source header not found after {address:#x}")
    return source[start + 1:start + 1 + next_header.start()]


class FixedBlockWordsRound158Tests(unittest.TestCase):
    def test_manifest_and_source_name_match_the_raw_entry(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 24))

        source = (ROOT / "src/module_0000a000_0000bfff.c").read_text()
        entry = bounded_entry(source, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"undefined4\s+{NAME}\(undefined4 param_1\)")
        self.assertIn("*(undefined4 *)(DAT_0000a990 + 0x24) = param_1;", entry)
        self.assertIn("*(undefined **)(iVar1 + 0x28) = puVar2;", entry)
        self.assertIn("*(undefined **)(iVar1 + 0x2c) = PTR_LAB_0000a244_1_0000a998;", entry)
        self.assertIn("*(undefined **)(iVar1 + 0x30) = PTR_FUN_0000a2e4_1_0000a99c;", entry)
        self.assertIn("*(undefined **)(iVar1 + 0x18) = PTR_FUN_0000a284_1_0000a9a0;", entry)
        self.assertIn("return 0;", entry)
        self.assertNotIn(OLD_NAME, source)

    def test_raw_entry_extent_stores_five_words_and_returns_zero(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("054b064a58629a62054a0020da62054a1a63054a9a617047"),
        )
        expected_literals = {
            0xA990: 0x20007370,
            0xA994: 0x0000A541,
            0xA998: 0x0000A245,
            0xA99C: 0x0000A2E5,
            0xA9A0: 0x0000A285,
        }
        for address, expected in expected_literals.items():
            self.assertEqual(struct.unpack_from("<I", image, address)[0], expected)

        raw = objdump(ADDRESS, END)
        for fragment in (
            "ldr\tr3, [pc, #20]", "ldr\tr2, [pc, #24]",
            "str\tr0, [r3, #36]", "str\tr2, [r3, #40]",
            "movs\tr0, #0", "str\tr2, [r3, #44]",
            "str\tr2, [r3, #48]", "str\tr2, [r3, #24]", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_only_direct_caller_forwards_ab78_result_and_ignores_return(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["a9b4"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual(int(owners[0]["address"], 16), CALLER)

        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[CALLER:CALLER_END],
            bytes.fromhex("10b5084b93f8b84034b900f0e3f830b1fff7e0ff204610bd6ff07700fbe74ff0ff30f8e7"),
        )
        caller_raw = objdump(CALLER, CALLER_END)
        self.assertIn("bl\t0xab78", caller_raw)
        self.assertIn("cbz\tr0, 0xa9c2", caller_raw)
        self.assertIn(f"bl\t{ADDRESS:#x}", caller_raw)
        self.assertIn("mov\tr0, r4", caller_raw)

        caller_source = (ROOT / "src/module_0000a000_0000bfff.c").read_text()
        caller_entry = bounded_entry(caller_source, CALLER)
        self.assertIn(f"{NAME}(iVar1);", caller_entry)
        self.assertNotIn(OLD_NAME, caller_source)


if __name__ == "__main__":
    unittest.main()
