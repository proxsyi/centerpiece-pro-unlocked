import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
RECORD = 0x7D2C
RECORD_NAME = "build_keymap_metadata_status_record"
STORE = 0x7E1C
STORE_NAME = "store_r1_byte_to_0x20001219"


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


class KeymapMetadataRecordTests(unittest.TestCase):
    def test_7d2c_raw_extent_and_control_flow(self):
        raw = disassemble(RECORD, 0x7D66)
        self.assertIn("push\t{r0, r1, r2, r3, r4, r5, r6, lr}", raw)
        self.assertIn("bl\t0x16992", raw)
        self.assertIn("bl\t0x1ded6", raw)
        self.assertIn("ldmia.w\tr5, {r0, r1, r2, r3}", raw)
        self.assertIn("stmia.w\tr6, {r0, r1, r2, r3}", raw)
        self.assertIn("pop\t{r4, r5, r6, pc}", raw)
        self.assertNotIn("7d66:", raw)

    def test_7e1c_raw_extent_and_literal(self):
        raw = disassemble(STORE, 0x7E22)
        self.assertIn("ldr\tr3, [pc, #4]", raw)
        self.assertIn("strb\tr1, [r3, #0]", raw)
        self.assertIn("bx\tlr", raw)
        self.assertNotIn("7e22:", raw)
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x7E24)[0], 0x20001219)

    def test_catalog_extents_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[RECORD]["name"], int(rows[RECORD]["size_bytes"])), (RECORD_NAME, 58))
        self.assertEqual((rows[STORE]["name"], int(rows[STORE]["size_bytes"])), (STORE_NAME, 6))

        module = (ROOT / "src/module_00006000_00007fff.c").read_text()

        start = module.index("address:  0x00007d2c")
        end = module.index("address:  0x00007e1c", start)
        record = module[start:end]
        self.assertIn(f"int {RECORD_NAME}(int *param_1)", record)
        self.assertIn("local_10 = 0x76c1", record)
        self.assertIn("initialize_keymap_root_callback_metadata(&local_10)", record)
        self.assertIn("fill_bytes_with_value((undefined4 *)(param_1 + 2),0,0x2e)", record)
        self.assertNotIn("FUN_00007d2c", module)

        start = module.index("address:  0x00007e1c")
        end = module.index("address:  0x00007e7c", start)
        store = module[start:end]
        self.assertIn(f"void {STORE_NAME}(undefined4 param_1,byte param_2)", store)
        self.assertIn("*(byte *)0x20001219 = param_2", store)
        self.assertNotIn("FUN_00007e1c", module)


if __name__ == "__main__":
    unittest.main()
