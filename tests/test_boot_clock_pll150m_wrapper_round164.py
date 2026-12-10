import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0x15C4A
END = 0x15C58
NAME = "boot_clock_pll150m_then_update_core_clock"
OLD_NAME = "FUN_00015c4a"

CALLER_SITES = [
    0x3B18, 0x3B66, 0x3BEC, 0x3BF8, 0x4FF8,
    0x720E, 0x733A, 0x734A, 0x7350, 0x739C, 0x168A2,
]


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


class BootClockPll150mWrapperRound164Tests(unittest.TestCase):
    def test_raw_extent_calls_boot_clock_then_tailcalls_clock_update(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("08b5eef776fabde80840faf766b8"),
        )
        raw = objdump(ADDRESS, END)
        self.assertIn("push\t{r3, lr}", raw)
        self.assertIn("bl\t0x413c", raw)
        self.assertIn("ldmia.w\tsp!, {r3, lr}", raw)
        self.assertIn("b.w\t0xfd24", raw)

    def test_boot_clock_target_is_cataloged_and_tail_target_is_systemcoreclockupdate(self):
        rows = manifest_rows()
        by_addr = {int(row["address"], 16): row for row in rows}
        self.assertEqual(by_addr[0x413C]["name"], "BOARD_BootClockPLL150M")
        self.assertIn(0xFD24, by_addr)
        self.assertEqual(by_addr[0xFD24]["name"], "SystemCoreClockUpdate")

    def test_full_image_direct_caller_census(self):
        raw = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b", raw, re.M,
            )
        )
        self.assertEqual(sites, CALLER_SITES)

    def test_manifest_and_source_renamed_consistently(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        by_addr = {int(row["address"], 16): row for row in rows}
        self.assertEqual(
            (by_addr[ADDRESS]["name"], int(by_addr[ADDRESS]["size_bytes"])),
            (NAME, END - ADDRESS),
        )

        path = ROOT / "src/response_builder.c"
        entry, all_source = bounded_entry(path, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"void\s+{NAME}\(void\)")
        self.assertIn("BOARD_BootClockPLL150M();", entry)
        self.assertIn("SystemCoreClockUpdate();", entry)
        self.assertNotIn(OLD_NAME, all_source)


if __name__ == "__main__":
    unittest.main()
