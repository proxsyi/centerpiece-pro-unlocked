import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x1AC14
NAME = "write_word_0x800_to_0x40000240"
OLD_NAME = "FUN_0001ac14"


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


class FixedMmioWriteRound146Tests(unittest.TestCase):
    def test_manifest_and_source_name_match_the_fixed_word_write(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 14))

        source = (ROOT / "src/module_0001a000_0001bfff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        match = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        end = start + 1 + match.start() if match else len(source)
        entry = source[start:end]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertTrue(
            re.search(
                rf"void {NAME}\(void\).*?_DAT_40000240 = 0x800;",
                entry,
                re.S,
            )
        )
        self.assertNotIn(OLD_NAME, source)

    def test_raw_body_writes_exact_word_to_absolute_address(self):
        raw = objdump(ADDRESS, ADDRESS + 14)
        for fragment in (
            "mov.w\tr3, #1073741824", "mov.w\tr2, #2048",
            "str.w\tr2, [r3, #576]", "bx\tlr",
        ):
            self.assertIn(fragment, raw)
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:ADDRESS + 14],
            bytes.fromhex("4ff080434ff40062c3f840227047"),
        )

    def test_only_raw_caller_is_cataloged_and_ignores_return(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["d19e"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = sorted(list(csv.DictReader(handle)), key=lambda row: int(row["address"], 16))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual(owners[0]["name"], "configure_sctimer_output_channel")
        caller = objdump(0xD19C, 0xD1A4)
        self.assertIn("bl\t0x1ac14", caller)
        self.assertIn("mov.w\tr0, #1073758208", caller)

        source = (ROOT / "src/module_0000c000_0000dfff.c").read_text()
        start = source.index("address:  0x0000d140")
        end = source.index("address:  0x0000d1c8", start)
        caller = source[start:end]
        self.assertIn(f"{NAME}();", caller)
        self.assertNotIn(OLD_NAME, source)


if __name__ == "__main__":
    unittest.main()
