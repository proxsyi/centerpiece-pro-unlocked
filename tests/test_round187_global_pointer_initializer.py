import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
REPLACE = 0x758C
ARRAY_HELPER = 0x168CA
REPLACE_NAME = "replace_global_pointer_0x20006548_with_0x20878"
ARRAY_NAME = "write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22"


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


class GlobalPointerInitializerTests(unittest.TestCase):
    def test_758c_raw_extent_and_release_update_paths(self):
        raw = disassemble(REPLACE, 0x75FA)
        self.assertIn("push\t{r3, r4, r5, lr}", raw)
        self.assertIn("beq.n\t0x75f4", raw)
        self.assertIn("blx\tr3", raw)
        self.assertIn("bl\t0x17afc", raw)
        self.assertIn("bl\t0x168ca", raw)
        self.assertIn("bl\t0xa05c", raw)
        self.assertIn("str\tr4, [r5, #0]", raw)
        self.assertIn("mvn.w\tr0, #18", raw)
        self.assertIn("pop\t{r3, r4, r5, pc}", raw)
        self.assertNotIn("75fa:", raw)
        self.assertIn("nop", disassemble(0x75FA, 0x75FC))

    def test_168ca_raw_extent_writes_index_sequence_and_returns_status(self):
        raw = disassemble(ARRAY_HELPER, 0x168E4)
        self.assertIn("orrs\tr0, r1", raw)
        self.assertIn("bne.n\t0x168de", raw)
        self.assertIn("cmp\tr2, r0", raw)
        self.assertIn("str.w\tr0, [r3, r0, lsl #2]", raw)
        self.assertIn("adds\tr0, #1", raw)
        self.assertIn("mvn.w\tr0, #21", raw)
        self.assertIn("bx\tlr", raw)
        self.assertNotIn("168e4:", raw)
        self.assertIn("b.w\t0x7674", disassemble(0x168E4, 0x168E8))

    def test_catalog_extents_sources_and_known_caller_abi(self):
        rows = manifest_rows()
        self.assertEqual(
            (rows[REPLACE]["name"], int(rows[REPLACE]["size_bytes"])),
            (REPLACE_NAME, 110),
        )
        self.assertEqual(
            (rows[ARRAY_HELPER]["name"], int(rows[ARRAY_HELPER]["size_bytes"])),
            (ARRAY_NAME, 26),
        )
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x0000758c")
        end = module.index("address:  0x0000760c", start)
        replace = module[start:end]
        self.assertIn(f"int {REPLACE_NAME}(void *param_1)", replace)
        self.assertIn("*(void **)0x20006548", replace)
        self.assertIn("write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22", replace)
        self.assertNotIn("FUN_0000758c", module)
        self.assertIn(f"{REPLACE_NAME}((void *)0x20878)", module)

        helper_module = (ROOT / "src/module_00016000_00017fff.c").read_text()
        start = helper_module.index("address:  0x000168ca")
        end = helper_module.index("address:  0x000168e8", start)
        helper = helper_module[start:end]
        self.assertRegex(helper, rf"int {ARRAY_NAME}\s*\(")
        self.assertIn("param_4[iVar1] = iVar1", helper)
        self.assertIn("return -0x16", helper)

        caller = disassemble(0x760C, 0x762C)
        self.assertIn("bl\t0x758c", caller)
        self.assertIn("7614:", caller)


if __name__ == "__main__":
    unittest.main()
