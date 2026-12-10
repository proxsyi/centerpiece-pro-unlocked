import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x1A788
END = 0x1A78A
NEXT = 0x1A78A
NAME = "pass_through_r0"
OLD_NAME = "FUN_0001a788"
CALLER = 0xFFB4
CALLER_END = 0xFFFA
CALL_SITE = 0xFFF4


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


class R0PassthroughRound160Tests(unittest.TestCase):
    def test_raw_leaf_and_adjacent_entry_boundary(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[ADDRESS:END], bytes.fromhex("7047"))
        self.assertEqual(image[NEXT:NEXT + 4], bytes.fromhex("4ff08043"))

        raw = objdump(ADDRESS, NEXT + 4)
        self.assertIn("bx\tlr", raw)
        self.assertIn("mov.w\tr3, #1073741824", raw)

    def test_manifest_and_source_preserve_the_r0_return(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        index = next(i for i, row in enumerate(rows) if int(row["address"], 16) == ADDRESS)
        self.assertEqual((rows[index]["name"], int(rows[index]["size_bytes"])), (NAME, 2))
        self.assertEqual(int(rows[index + 1]["address"], 16), NEXT)

        entry, all_source = bounded_entry(ROOT / "src/module_0001a000_0001bfff.c", ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"uint\s+{NAME}\(uint incoming_r0\)")
        self.assertIn("return incoming_r0;", entry)
        self.assertNotIn(OLD_NAME, all_source)

    def test_full_image_has_one_cataloged_systeminit_caller(self):
        raw = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
                raw,
                re.M,
            )
        )
        self.assertEqual(sites, [CALL_SITE])

        owner = [
            row for row in manifest_rows()
            if int(row["address"], 16) <= CALL_SITE <
            int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owner), 1)
        self.assertEqual((int(owner[0]["address"], 16), owner[0]["name"]), (CALLER, "SystemInit"))

        caller_raw = objdump(CALLER, CALLER_END)
        self.assertIn("bl\t0x1a788", caller_raw)
        self.assertIn("pop\t{r3, pc}", caller_raw)

    def test_systeminit_uses_only_a_documented_neutral_placeholder(self):
        entry, _ = bounded_entry(ROOT / "src/module_0000e000_0000ffff.c", CALLER)
        self.assertIn("pass_through_r0(0U);", entry)
        self.assertIn("raw r0 is ignored by this caller", entry)
        self.assertNotIn(OLD_NAME, entry)


if __name__ == "__main__":
    unittest.main()
