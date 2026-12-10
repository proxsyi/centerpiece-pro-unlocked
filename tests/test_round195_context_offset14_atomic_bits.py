import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SETTER = 0x17A90
SETTER_NAME = "set_or_clear_context_offset14_atomic_bit4"
TESTER = 0x17AC8
TESTER_NAME = "test_context_offset14_atomic_bit3"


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


class ContextOffset14AtomicBitTests(unittest.TestCase):
    def test_17a90_raw_extent_and_atomic_retry_loop(self):
        raw = disassemble(SETTER, 0x17AC8)
        self.assertIn("ldr\tr3, [r0, #20]", raw)
        self.assertIn("cbnz\tr3, 0x17a98", raw)
        self.assertIn("adds\tr3, #100", raw)
        self.assertIn("lda\tr2, [r3]", raw)
        self.assertIn("lsls\tr0, r2, #28", raw)
        self.assertIn("cbz\tr1, 0x17ac2", raw)
        self.assertIn("orr.w\tr1, r2, #16", raw)
        self.assertIn("ldaex\tr0, [r3]", raw)
        self.assertIn("stlex\tip, r1, [r3]", raw)
        self.assertIn("bic.w\tr1, r2, #16", raw)
        self.assertIn("bx\tlr", raw)
        self.assertNotIn("17ac8:", raw)

    def test_17ac8_raw_extent_and_bit_test(self):
        raw = disassemble(TESTER, 0x17AD8)
        self.assertIn("ldr\tr0, [r0, #20]", raw)
        self.assertIn("cbz\tr0, 0x17ad6", raw)
        self.assertIn("adds\tr0, #100", raw)
        self.assertIn("lda\tr0, [r0]", raw)
        self.assertIn("ubfx\tr0, r0, #3, #1", raw)
        self.assertIn("bx\tlr", raw)
        self.assertNotIn("17ad8:", raw)

    def test_catalog_extents_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[SETTER]["name"], int(rows[SETTER]["size_bytes"])), (SETTER_NAME, 56))
        self.assertEqual((rows[TESTER]["name"], int(rows[TESTER]["size_bytes"])), (TESTER_NAME, 16))
        module = (ROOT / "src/module_00016000_00017fff.c").read_text()

        start = module.index("address:  0x00017a90")
        end = module.index("address:  0x00017ac8", start)
        setter = module[start:end]
        self.assertIn(f"undefined4 {SETTER_NAME}(int param_1,uint param_2)", setter)
        self.assertIn("return 0;", setter)
        self.assertNotIn("FUN_00017a90", module)

        start = module.index("address:  0x00017ac8")
        end = module.index("address:  0x00017ad8", start)
        tester = module[start:end]
        self.assertIn(f"undefined4 {TESTER_NAME}(int param_1)", tester)
        self.assertNotIn("FUN_00017ac8", module)

    def test_cataloged_caller_in_round188(self):
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        self.assertIn(f"{TESTER_NAME}((int)(void *)0x1e5f0)", module)
        self.assertIn(f"{SETTER_NAME}((int)(void *)0x1e5f0,1)", module)


if __name__ == "__main__":
    unittest.main()
