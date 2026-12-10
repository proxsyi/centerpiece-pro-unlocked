import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x17A6A
NAME = "lock_interrupts_then_report_fault_and_idle_forever"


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


class FaultReportIdleLoopTests(unittest.TestCase):
    def test_raw_extent_and_irq_lock_prologue(self):
        raw = disassemble(ADDRESS, 0x17A90)
        self.assertIn("mov\tr4, r0", raw)
        self.assertIn("push\t{r3, lr}", raw)
        self.assertIn("mov.w\tr2, #32", raw)
        self.assertIn("mrs\tr3, BASEPRI", raw)
        self.assertIn("msr\tBASEPRI_MAX, r2", raw)
        self.assertIn("isb\tsy", raw)
        self.assertIn("bl\t0x199c2", raw)
        self.assertIn("mov\tr0, r4", raw)
        self.assertIn("bl\t0xbebc", raw)
        self.assertIn("bl\t0xc17c", raw)
        self.assertIn("b.n\t0x17a88", raw)
        # trailing bx lr at 0x17a8e is unreachable dead code after the
        # infinite self-branch loop
        self.assertIn("17a8e:\t4770      \tbx\tlr", raw)
        self.assertNotIn("17a90:", raw)

    def test_catalog_extent_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 38))
        module = (ROOT / "src/module_00016000_00017fff.c").read_text()
        start = module.index("address:  0x00017a6a")
        end = module.index("address:  0x00017a90", start)
        body = module[start:end]
        self.assertIn(f"void {NAME}(undefined4 param_1)", body)
        self.assertIn("arch_cpu_idle();", body)
        self.assertIn("/* unreachable */", body)
        self.assertNotIn("FUN_00017a6a", module)


if __name__ == "__main__":
    unittest.main()
