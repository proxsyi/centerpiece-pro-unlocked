import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as stream:
        return {int(row["address"], 16): row for row in csv.DictReader(stream)}


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


class SystickDisableTests(unittest.TestCase):
    def test_199c2_raw_extent_disables_systick(self):
        raw = disassemble(0x199C2, 0x199D0)
        self.assertIn("mov.w\tr2, #3758153728", raw)  # 0xe000e000, SysTick base
        self.assertIn("ldr\tr3, [r2, #16]", raw)       # CTRL register
        self.assertIn("bic.w\tr3, r3, #1", raw)        # clear ENABLE bit
        self.assertIn("str\tr3, [r2, #16]", raw)
        self.assertIn("bx\tlr", raw)
        self.assertNotIn("199d0:", raw)

    def test_199c2_catalog_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[0x199C2]["name"], int(rows[0x199C2]["size_bytes"])), ("disable_systick_timer", 14))
        module = (ROOT / "src/module_00018000_00019fff.c").read_text()
        self.assertIn("void disable_systick_timer(void)", module)
        self.assertNotIn("FUN_000199c2", module)


if __name__ == "__main__":
    unittest.main()
