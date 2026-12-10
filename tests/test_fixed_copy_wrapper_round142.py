import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ADDRESS = 0x40FC
NAME = "copy_0x1710_bytes_from_0x4001680_to_0x20007d50"
OLD_NAME = "FUN_000040fc"
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SOURCE = ROOT / "src/module_00004000_00005fff.c"


class FixedCopyWrapperRound142Tests(unittest.TestCase):
    def test_manifest_and_source_name_and_return_model(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 16))
        source = SOURCE.read_text()
        self.assertIn(f"* name:     {NAME}", source)
        self.assertTrue(
            re.search(
                rf"unsigned char \*{NAME}\(void\).*?return \(unsigned char \*\)0x20007d50;",
                source,
                re.S,
            )
        )
        self.assertNotIn(OLD_NAME, source)

    def test_raw_literal_arguments_and_copy_call_are_exact(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[0x410C:0x4110], bytes.fromhex("80160004"))
        self.assertEqual(image[0x4110:0x4114], bytes.fromhex("507d0020"))
        result = subprocess.run(
            [
                "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
                "-M", "force-thumb", "--adjust-vma=0",
                f"--start-address={ADDRESS:#x}", f"--stop-address={ADDRESS + 16:#x}",
                str(FIRMWARE),
            ],
            check=True, capture_output=True, text=True,
        )
        for fragment in (
            "movw\tr2, #5904", "ldr\tr1, [pc, #8]", "ldr\tr0, [pc, #8]",
            "bl\t0x1de88", "pop\t{r3, pc}",
        ):
            self.assertIn(fragment, result.stdout)

    def test_single_direct_caller_is_inside_cataloged_entry(self):
        result = subprocess.run(
            [
                "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
                "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE),
            ],
            check=True, capture_output=True, text=True,
        )
        sites = re.findall(r"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x40fc\b", result.stdout, re.M)
        self.assertEqual(sites, ["6e84"])
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = sorted(list(csv.DictReader(handle)), key=lambda row: int(row["address"], 16))
        owner = next(row for row in rows if int(row["address"], 16) <= 0x6E84 < int(row["address"], 16) + int(row["size_bytes"]))
        self.assertEqual(int(owner["address"], 16), 0x6D88)
        self.assertGreaterEqual(int(owner["address"], 16) + int(owner["size_bytes"], 10), 0x6E86)


if __name__ == "__main__":
    unittest.main()
