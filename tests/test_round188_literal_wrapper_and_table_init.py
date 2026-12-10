import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ENTRY = 0x7674
ENTRY_NAME = "load_0x20878_literal_and_tailcall_758c"
INIT = 0x7680
INIT_NAME = "zero_fill_0x20006428_table_init_work_and_tailcall_7674"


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


class LiteralWrapperAndTableInitTests(unittest.TestCase):
    def test_7674_raw_extent_is_literal_load_and_tailcall(self):
        raw = disassemble(ENTRY, 0x767A)
        self.assertIn("ldr\tr0, [pc, #4]", raw)
        self.assertIn("b.w\t0x758c", raw)
        self.assertNotIn("767a:", raw)
        self.assertIn("nop", disassemble(0x767A, 0x767C))

    def test_7680_raw_extent_initializes_work_and_zero_fills_table(self):
        raw = disassemble(INIT, 0x76B0)
        self.assertIn("push\t{r3, lr}", raw)
        self.assertIn("bl\t0x1d508", raw)
        self.assertIn("bl\t0x17ac8", raw)
        self.assertIn("cbz\tr0, 0x769a", raw)
        self.assertIn("bl\t0x17a90", raw)
        self.assertIn("str.w\tr3, [r2], #4", raw)
        self.assertIn("cmp\tr3, #68", raw)
        self.assertIn("bne.n\t0x769e", raw)
        self.assertIn("ldmia.w\tsp!, {r3, lr}", raw)
        self.assertIn("b.w\t0x7674", raw)
        self.assertNotIn("76b0:", raw)

    def test_catalog_extents_and_literal_evidence(self):
        rows = manifest_rows()
        self.assertEqual((rows[ENTRY]["name"], int(rows[ENTRY]["size_bytes"])), (ENTRY_NAME, 6))
        self.assertEqual((rows[INIT]["name"], int(rows[INIT]["size_bytes"])), (INIT_NAME, 48))
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x00007674")
        end = module.index("address:  0x00007680", start)
        entry = module[start:end]
        self.assertIn(f"int {ENTRY_NAME}(void)", entry)
        self.assertIn("replace_global_pointer_0x20006548_with_0x20878((void *)0x20878)", entry)

        start = module.index("address:  0x00007680")
        end = module.index("address:  0x0000772c", start)
        init = module[start:end]
        self.assertIn(f"int {INIT_NAME}(void)", init)
        self.assertIn("k_work_init((void *)0x20006538,(code *)0x7431)", init)
        self.assertIn("test_context_offset14_atomic_bit3((int)(void *)0x1e5f0)", init)
        self.assertIn("set_or_clear_context_offset14_atomic_bit4((int)(void *)0x1e5f0,1", init)
        self.assertIn("(undefined4 *)0x20006428", init)
        self.assertIn(f"return {ENTRY_NAME}();", init)
        self.assertNotIn("FUN_00007674", module)
        self.assertNotIn("FUN_00007680", module)


if __name__ == "__main__":
    unittest.main()
