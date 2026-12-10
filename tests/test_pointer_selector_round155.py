import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x9BE0
END = 0x9BEE
NAME = "select_r0_plus_8_if_first_word_is_0x2220c_else_zero"
OLD_NAME = "FUN_00009be0"
CALLER = 0x17516
CALLER_END = 0x17536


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


class PointerSelectorRound155Tests(unittest.TestCase):
    def test_manifest_and_source_name_match_the_literal_pointer_selector(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 14))

        source_path = ROOT / "src/rpc_registry.c"
        source = source_path.read_text()
        entry = bounded_entry(source, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"int \*\s*{NAME}\(int \*param_1\)")
        self.assertTrue(
            re.search(
                r"\*param_1 == DAT_00009bf0.*?param_1 = param_1 \+ 2",
                entry,
                re.S,
            )
        )
        self.assertNotIn(OLD_NAME, source)

    def test_raw_extent_and_literal_prove_the_exact_comparison(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("0268034b9a420cbf083000207047"),
        )
        self.assertEqual(
            struct.unpack_from("<I", image, 0x9BF0)[0],
            0x0002220C,
        )
        raw = objdump(ADDRESS, END)
        for fragment in (
            "ldr\tr2, [r0, #0]", "ldr\tr3, [pc, #12]",
            "cmp\tr2, r3", "addeq\tr0, #8", "movne\tr0, #0", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_only_raw_caller_preserves_r0_and_source_forwards_param_1(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["1751a"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual((int(owners[0]["address"], 16), owners[0]["name"]), (CALLER, "read_single_byte_attribute_0x2220c_into_response"))

        image = FIRMWARE.read_bytes()
        self.assertEqual(image[CALLER:CALLER + 4], bytes.fromhex("10b50c46"))
        self.assertEqual(image[CALLER + 4:CALLER + 8], bytes.fromhex("f2f761fb"))
        caller_raw = objdump(CALLER, CALLER_END)
        self.assertIn("mov\tr4, r1", caller_raw)
        self.assertIn("bl\t0x9be0", caller_raw)
        self.assertIn("cbz\tr0", caller_raw)

        caller_path = ROOT / "src/module_00016000_00017fff.c"
        caller_source = caller_path.read_text()
        caller_entry = bounded_entry(caller_source, CALLER)
        self.assertRegex(caller_entry, r"read_single_byte_attribute_0x2220c_into_response\([^)]*param_1[^)]*param_2[^)]*\)")
        self.assertIn(f"{NAME}(param_1)", caller_entry)
        self.assertNotIn(OLD_NAME, caller_source)


if __name__ == "__main__":
    unittest.main()
