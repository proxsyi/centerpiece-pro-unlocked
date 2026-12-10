import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x756C
NAME = "write_global_status_byte_to_kv_0x236aa"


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


class GlobalStatusKvWriteTests(unittest.TestCase):
    def test_756c_raw_extent_and_kv_write(self):
        raw = disassemble(ADDRESS, 0x7586)
        self.assertIn("push\t{r0, r1, r2, lr}", raw)
        self.assertIn("bl\t0x752c", raw)
        self.assertIn("strb.w\tr0, [sp, #7]", raw)
        self.assertIn("movs\tr2, #1", raw)
        self.assertIn("bl\t0xb42c", raw)
        self.assertIn("add\tsp, #12", raw)
        self.assertIn("ldr.w\tpc, [sp], #4", raw)
        self.assertNotIn("7586:", raw)

    def test_literal_key_value(self):
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x7588)[0], 0x236AA)

    def test_catalog_extent_and_source_and_caller(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 26))
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x0000756c")
        end = module.index("address:  0x0000758c", start)
        body = module[start:end]
        self.assertIn(f"void {NAME}(void)", body)
        self.assertIn("check_global_value_matches_0x20878()", body)
        self.assertIn("storage_kv_write_dispatch(0x236aa,&local_5,1)", body)
        self.assertNotIn("FUN_0000756c", module)

        caller = disassemble(0x7D6C, 0x7D82)
        self.assertIn(f"bl\t0x756c", caller)


if __name__ == "__main__":
    unittest.main()
