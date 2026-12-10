import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
WRAPPER = 0x7404
TARGET = 0x16864
WRAPPER_NAME = "register_storage_backend_and_ensure_path_directories"
TARGET_NAME = "stat_and_create_missing_directory_prefixes"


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


class SplitSettingsPathTailTests(unittest.TestCase):
    def test_7404_raw_extent_is_setup_tailcall_and_error_return_only(self):
        raw = disassemble(WRAPPER, 0x742A)
        self.assertIn("bl\t0x73b4", raw)
        self.assertIn("bl\t0x73d0", raw)
        self.assertIn("bl\t0x73ec", raw)
        self.assertIn("b.w\t0x16864", raw)
        self.assertIn("pop\t{r4, pc}", raw)
        self.assertNotIn("7404:", raw[raw.find("7424:"):])
        lookahead = disassemble(0x742A, 0x7436)
        self.assertIn("stmdb\tsp!, {r4, r5, r6, r7, r8, lr}", lookahead)

    def test_16864_raw_path_loop_boundary_and_callee_return(self):
        raw = disassemble(TARGET, 0x168CA)
        self.assertIn("sub\tsp, #300", raw)
        self.assertIn("bl\t0x182d4", raw)
        self.assertIn("bl\t0x181bc", raw)
        self.assertIn("bl\t0x15c4a", raw)
        self.assertIn("ldmia.w\tsp!, {r4, r5, r6, r7, r8, r9, pc}", raw)
        self.assertIn("b.n\t0x16876", raw)
        self.assertNotIn("168ca:", raw)
        self.assertIn("orrs\tr0, r1", disassemble(0x168CA, 0x168E8))

    def test_catalog_source_split_and_return_forwarding(self):
        rows = manifest_rows()
        self.assertEqual((rows[WRAPPER]["name"], int(rows[WRAPPER]["size_bytes"])), (WRAPPER_NAME, 38))
        self.assertEqual((rows[TARGET]["name"], int(rows[TARGET]["size_bytes"])), (TARGET_NAME, 102))
        wrapper_source = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = wrapper_source.index("address:  0x00007404")
        end = wrapper_source.index("address:  0x00007430", start)
        wrapper = wrapper_source[start:end]
        self.assertIn(f"int {WRAPPER_NAME}(void)", wrapper)
        self.assertIn(f"return {TARGET_NAME}(*(char **)(iVar3 + 8));", wrapper)
        target_source = (ROOT / "src/module_00016000_00017fff.c").read_text()
        start = target_source.index("address:  0x00016864")
        end = target_source.index("address:  0x000168e8", start)
        target = target_source[start:end]
        self.assertIn(f"int {TARGET_NAME}(char *param_1)", target)
        self.assertIn("fs_stat(acStack_148,local_128)", target)
        self.assertIn("fs_mkdir(acStack_148)", target)
        self.assertNotIn("FUN_00007404", wrapper_source)

    def test_raw_caller_uses_wrapper_return_as_status(self):
        caller = disassemble(0xB6D0, 0xB6FA)
        self.assertIn("bl\t0x7404", caller)
        self.assertIn("cbnz\tr0, 0xb6f8", caller)


if __name__ == "__main__":
    unittest.main()
