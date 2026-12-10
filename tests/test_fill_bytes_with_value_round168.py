import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0x1DED6
END = 0x1DEE6
NAME = "fill_bytes_with_value"
OLD_NAME = "FUN_0001ded6"

THUNK_ADDRESS = 0x1D24E
THUNK_NAME = "thunk_fill_bytes_with_value"
THUNK_OLD = "thunk_FUN_0001ded6"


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


def bounded_entry(path, address):
    source = path.read_text()
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        return source[start:], source
    return source[start:start + 1 + next_header.start()], source


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return list(csv.DictReader(handle))


def all_source_text():
    text = ""
    for path in (ROOT / "src").rglob("*.c"):
        text += path.read_text()
    return text


class FillBytesWithValueRound168Tests(unittest.TestCase):
    def test_raw_extent_is_a_byte_fill_loop(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("02440346934200d1704703f8011bf9e7"),
        )
        raw = objdump(ADDRESS, END)
        self.assertIn("add\tr2, r0", raw)
        self.assertIn("cmp\tr3, r2", raw)
        self.assertIn("strb.w\tr1, [r3], #1", raw)
        self.assertIn("bx\tlr", raw)

    def test_thunk_is_an_exact_four_byte_branch_to_the_fill_helper(self):
        raw = objdump(THUNK_ADDRESS, THUNK_ADDRESS + 4)
        self.assertIn(f"b.w\t{ADDRESS:#x}", raw)

    def test_manifest_renamed_for_helper_and_thunk(self):
        rows = {int(r["address"], 16): r for r in manifest_rows()}
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, END - ADDRESS))
        self.assertEqual(rows[THUNK_ADDRESS]["name"], THUNK_NAME)
        self.assertEqual(int(rows[THUNK_ADDRESS]["size_bytes"]), 4)

    def test_source_bodies_and_old_names_removed(self):
        path = ROOT / "src/response_builder.c"
        entry, _ = bounded_entry(path, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(
            entry,
            rf"void\s+{NAME}\(undefined1 \*param_1,undefined1 param_2,int param_3\)",
        )
        self.assertIn("*param_1 = param_2;", entry)

        thunk_path = ROOT / "src/module_0001c000_0001dfff.c"
        thunk_entry, _ = bounded_entry(thunk_path, THUNK_ADDRESS)
        self.assertIn(f"* name:     {THUNK_NAME}", thunk_entry)

        text = all_source_text()
        self.assertNotIn(OLD_NAME, text)
        self.assertNotIn(THUNK_OLD, text)
        self.assertGreater(text.count(f"{NAME}("), 70)


if __name__ == "__main__":
    unittest.main()
