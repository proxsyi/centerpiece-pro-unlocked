import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x7E28
NAME = "resolve_keymap_table_address_and_stride_by_selector"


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


class KeymapTableSelectorTests(unittest.TestCase):
    def test_7e28_raw_extent_and_dispatch(self):
        raw = disassemble(ADDRESS, 0x7E76)
        self.assertIn("push\t{r3, r4, r5, lr}", raw)
        self.assertIn("ldrh\tr3, [r1, #2]", raw)
        self.assertIn("and.w\tr2, r3, #65280", raw)
        self.assertIn("cmp.w\tr2, #256", raw)
        self.assertIn("bne.n\t0x7e70", raw)
        self.assertIn("uxtb\tr3, r3", raw)
        self.assertIn("bl\t0x833c", raw)
        self.assertIn("bl\t0x85d0", raw)
        self.assertIn("bl\t0x85d8", raw)
        self.assertIn("mvn.w\tr0, #21", raw)
        self.assertIn("mvn.w\tr0, #133", raw)
        self.assertIn("pop\t{r3, r4, r5, pc}", raw)
        self.assertNotIn("7e76:", raw)

    def test_mode_flag_literal_matches_0x20001219(self):
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x7E78)[0], 0x20001219)

    def test_catalog_extent_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 78))
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x00007e28")
        end = module.index("address:  0x00007e7c", start)
        body = module[start:end]
        self.assertRegex(
            body,
            rf"int {NAME}\s*\(undefined4 param_1,ushort \*param_2,int \*param_3,int \*param_4\)",
        )
        self.assertIn("return -0x85", body)
        self.assertIn("return -0x16", body)
        self.assertIn("if (*(byte *)0x20001219 == 1)", body)
        self.assertIn("return_address_0x20001228()", body)
        self.assertIn("expand_scan_code_masks_to_indices()", body)
        self.assertIn("return_address_0x2000121b()", body)
        self.assertIn("*param_4 = (int)", body)
        self.assertIn("*param_3 = 0x10", body)
        self.assertIn("*param_3 = 8", body)
        self.assertIn("*param_3 = 0xd", body)
        self.assertNotIn("FUN_00007e28", module)


if __name__ == "__main__":
    unittest.main()
