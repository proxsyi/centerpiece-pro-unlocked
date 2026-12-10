import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x760C
NAME = "initialize_global_state_if_argument_is_zero"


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


class ZeroSelectorInitializerTests(unittest.TestCase):
    def test_760c_raw_extent_and_status_paths(self):
        raw = disassemble(ADDRESS, 0x762C)
        self.assertIn("push\t{r3, r4, r5, lr}", raw)
        self.assertIn("cbnz\tr0, 0x7626", raw)
        self.assertIn("ldr\tr0, [pc, #24]", raw)
        self.assertIn("bl\t0x758c", raw)
        self.assertIn("subs\tr4, r0, #0", raw)
        self.assertIn("blt.n\t0x7622", raw)
        self.assertIn("bl\t0x74f4", raw)
        self.assertIn("mov\tr0, r4", raw)
        self.assertIn("mvn.w\tr4, #21", raw)
        self.assertIn("pop\t{r3, r4, r5, pc}", raw)
        self.assertIn("762a:", raw)
        self.assertNotIn("762c:", raw)

    def test_cataloged_caller_passes_selected_byte(self):
        caller = disassemble(0x7630, 0x766C)
        self.assertIn("ldr\tr7, [pc, #36]", caller)
        self.assertIn("ldrb\tr0, [r7, #0]", caller)
        self.assertIn("bl\t0x760c", caller)

    def test_manifest_source_and_cataloged_caller(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 32))
        source = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = source.index("address:  0x0000760c")
        end = source.index("address:  0x00007630", start)
        entry = source[start:end]
        self.assertIn(f"int {NAME}(int param_1)", entry)
        self.assertIn("if (param_1 != 0)", entry)
        self.assertIn("replace_global_pointer_0x20006548_with_0x20878((void *)0x20878)", entry)
        self.assertIn("FUN_000074f4(0)", entry)
        self.assertIn("return iVar1;", entry)
        self.assertNotIn("FUN_0000760c", source)
        self.assertIn(f"return {NAME}(*(undefined1 *)0x20001218);", source)


if __name__ == "__main__":
    unittest.main()
