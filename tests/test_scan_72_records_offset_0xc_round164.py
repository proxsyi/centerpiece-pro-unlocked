import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0xEAEC
END = 0xEB08
NAME = "scan_72_records_offset_0xc_return_first_nonzero_or_zero"
OLD_NAME = "FUN_0000eaec"
OLD_SIZE = 22

CALLER_ADDRESS = 0x4068
CALLER_OWNER = 0x404C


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


class ScanRecordsOffset0xcRound164Tests(unittest.TestCase):
    def test_raw_extent_includes_literal_pool_up_to_next_entry(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("054b03f5906201e0934203d0187b10330028f9d0704700bff4590020"),
        )
        self.assertEqual(struct.unpack_from("<I", image, 0xEB04)[0], 0x200059F4)

        raw = objdump(ADDRESS, END)
        self.assertIn("add.w\tr2, r3, #1152", raw)
        self.assertIn("ldrb\tr0, [r3, #12]", raw)
        self.assertIn("adds\tr3, #16", raw)
        self.assertIn("bx\tlr", raw)

    def test_full_image_has_one_direct_caller(self):
        raw = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b", raw, re.M,
            )
        )
        self.assertEqual(sites, [CALLER_ADDRESS])

        rows = manifest_rows()
        owner = [
            row for row in rows
            if int(row["address"], 16) <= CALLER_ADDRESS <
            int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owner), 1)
        self.assertEqual(int(owner[0]["address"], 16), CALLER_OWNER)

    def test_manifest_extent_corrected_to_include_literal_pool(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        by_addr = {int(row["address"], 16): row for row in rows}
        self.assertEqual(
            (by_addr[ADDRESS]["name"], int(by_addr[ADDRESS]["size_bytes"])),
            (NAME, END - ADDRESS),
        )
        self.assertNotEqual(int(by_addr[ADDRESS]["size_bytes"]), OLD_SIZE)
        self.assertIn(END, by_addr)
        self.assertEqual(by_addr[END]["name"], "read_u32_at_0x2000781c")

    def test_source_models_the_return_value_and_caller_uses_it(self):
        path = ROOT / "src/module_0000e000_0000ffff.c"
        entry, all_source = bounded_entry(path, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"undefined4\s+{NAME}\(void\)")
        self.assertIn("return", entry)
        self.assertNotIn(OLD_NAME, all_source)

        caller_path = ROOT / "src/module_00004000_00005fff.c"
        caller_text = caller_path.read_text()
        self.assertIn(f"{NAME}()", caller_text)
        self.assertNotIn(f"{OLD_NAME}()", caller_text)


if __name__ == "__main__":
    unittest.main()
