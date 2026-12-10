import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x7CA0
NAME = "build_selected_setting_status_record_and_emit_telemetry"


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


class SelectedSettingStatusRecordTests(unittest.TestCase):
    def test_7ca0_raw_extent_and_control_flow(self):
        raw = disassemble(ADDRESS, 0x7D24)
        self.assertIn("push\t{r4, r5, r6, r7, lr}", raw)
        self.assertIn("sub\tsp, #36", raw)
        self.assertIn("bl\t0x752c", raw)
        self.assertIn("bl\t0x16992", raw)
        self.assertIn("uxtb\tr0, r5", raw)
        self.assertIn("beq.n\t0x7cfa", raw)
        self.assertIn("bl\t0x760c", raw)
        self.assertIn("bl\t0x9a80", raw)
        self.assertIn("bl\t0x1ded6", raw)
        self.assertIn("pop\t{r4, r5, r6, r7, pc}", raw)
        self.assertNotIn("7d24:", raw)

    def test_literal_pool_values(self):
        import struct
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x7D24)[0], 0x76C1)
        self.assertEqual(struct.unpack_from("<I", data, 0x7D28)[0], 0x10005)

    def test_catalog_extent_and_source_body(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 132))
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x00007ca0")
        end = module.index("address:  0x00007e7c", start)
        body = module[start:end]
        self.assertIn(f"int {NAME}(int *param_1,uint *param_2)", body)
        self.assertIn("check_global_value_matches_0x20878()", body)
        self.assertIn("local_1c = 0x76c1", body)
        self.assertIn("initialize_keymap_root_callback_metadata(&local_1c)", body)
        self.assertIn("initialize_global_state_if_argument_is_zero(extraout_r0)", body)
        self.assertIn("dispatch_tagged_event_0x22208(0x10005,local_30)", body)
        self.assertIn("fill_bytes_with_value((undefined4 *)(param_1 + 2),0,0x2e)", body)
        self.assertNotIn("FUN_00007ca0", module)


if __name__ == "__main__":
    unittest.main()
