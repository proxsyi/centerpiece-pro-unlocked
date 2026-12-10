import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

A_ADDR, A_END = 0x1ABF8, 0x1AC06
A_NAME = "write_word_0x800_to_0x40000220"
A_OLD = "FUN_0001abf8"
A_CALL_SITES = [0x3206, 0x6198, 0xD18C, 0xD9C0]

B_ADDR, B_END = 0x1AC06, 0x1AC14
B_NAME = "store_masked_low20_value_with_high12_byte_offset_at_indexed_word"
B_OLD = "FUN_0001ac06"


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


class FixedWordWritersRound166Tests(unittest.TestCase):
    def test_raw_bytes_match_fixed_word_write_and_packed_store(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[A_ADDR:A_END],
            bytes.fromhex("4ff08043" + "4ff40062" + "c3f82022" + "7047"),
        )
        a_raw = objdump(A_ADDR, A_END)
        self.assertIn("mov.w\tr3, #1073741824", a_raw)
        self.assertIn("mov.w\tr2, #2048", a_raw)
        self.assertIn("str.w\tr2, [r3, #544]", a_raw)

        b_raw = objdump(B_ADDR, B_END)
        self.assertIn("ubfx\tr3, r2, #0, #20", b_raw)
        self.assertIn("add.w\tr0, r0, r1, lsl #2", b_raw)
        self.assertIn("lsrs\tr2, r2, #20", b_raw)
        self.assertIn("str\tr3, [r0, r2]", b_raw)

    def test_full_image_direct_callers_of_a(self):
        raw = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{A_ADDR:x}\b", raw, re.M,
            )
        )
        self.assertEqual(sites, A_CALL_SITES)

    def test_manifest_renamed_and_boundaries_unchanged(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        by_addr = {int(row["address"], 16): row for row in rows}
        self.assertEqual((by_addr[A_ADDR]["name"], int(by_addr[A_ADDR]["size_bytes"])),
                          (A_NAME, A_END - A_ADDR))
        self.assertEqual((by_addr[B_ADDR]["name"], int(by_addr[B_ADDR]["size_bytes"])),
                          (B_NAME, B_END - B_ADDR))
        self.assertEqual(by_addr[0x1AC14]["name"], "write_word_0x800_to_0x40000240")

    def test_source_bodies_and_old_names_removed(self):
        path = ROOT / "src/module_0001a000_0001bfff.c"
        a_entry, all_source = bounded_entry(path, A_ADDR)
        self.assertIn(f"* name:     {A_NAME}", a_entry)
        self.assertIn("_DAT_40000220 = 0x800;", a_entry)

        b_entry, _ = bounded_entry(path, B_ADDR)
        self.assertIn(f"* name:     {B_NAME}", b_entry)
        self.assertIn("param_3 >> 0x14", b_entry)
        self.assertIn("param_3 & 0xfffff", b_entry)

        self.assertNotIn(A_OLD, all_source)
        self.assertNotIn(B_OLD, all_source)


if __name__ == "__main__":
    unittest.main()
