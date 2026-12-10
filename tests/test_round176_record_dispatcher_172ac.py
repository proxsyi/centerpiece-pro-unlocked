import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

MAIN_ADDRESS = 0x172AC
MAIN_END = 0x1733E
MAIN_NAME = "apply_tagged_record_updates_and_notify_selector"

STUB_ADDRESS = 0x1733E
STUB_END = 0x17342
STUB_NAME = "return_zero_0x1733e"

TABLE_SLOT = 0x20C6C  # verified in Round 172 as this address's registration

CALLEES = [0x965C, 0x16D26, 0x16D08, 0x15E0E, 0x16CEA, 0x16CA6, 0x83B8, 0x16CC8, 0x83EC]


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return {int(r["address"], 16): r for r in __import__("csv").DictReader(handle)}


class Round176RecordDispatcherTests(unittest.TestCase):
    def test_all_nine_callees_are_already_named(self):
        rows = manifest_rows()
        for callee in CALLEES:
            self.assertIn(callee, rows, f"callee {callee:#x} not yet catalogued")
            self.assertFalse(rows[callee]["name"].startswith("FUN_"))

    def test_main_function_raw_extent_and_calls(self):
        raw = objdump(MAIN_ADDRESS, MAIN_END)
        self.assertIn("push\t{r3, r4, r5, lr}", raw)
        self.assertIn(f"bl\t{0x965c:#x}", raw)
        self.assertIn(f"bl\t{0x16d26:#x}", raw)
        self.assertIn(f"bl\t{0x16d08:#x}", raw)
        self.assertIn(f"bl\t{0x15e0e:#x}", raw)
        self.assertIn(f"bl\t{0x16cea:#x}", raw)
        self.assertIn(f"bl\t{0x16ca6:#x}", raw)
        self.assertIn(f"bl\t{0x83b8:#x}", raw)
        self.assertIn(f"bl\t{0x16cc8:#x}", raw)
        self.assertIn(f"bl\t{0x83ec:#x}", raw)
        self.assertIn("pop\t{r3, r4, r5, pc}", raw)

    def test_stub_is_a_plain_four_byte_return_zero(self):
        raw = objdump(STUB_ADDRESS, STUB_END)
        self.assertIn("movs\tr0, #0", raw)
        self.assertIn("bx\tlr", raw)

    def test_table_registration_still_points_at_main_address(self):
        image = FIRMWARE.read_bytes()
        pointer = struct.unpack_from("<I", image, TABLE_SLOT)[0]
        self.assertEqual(pointer, MAIN_ADDRESS | 1)

    def test_manifest_rows_present_with_correct_sizes_and_no_overlap(self):
        rows = manifest_rows()
        self.assertEqual(rows[MAIN_ADDRESS]["name"], MAIN_NAME)
        self.assertEqual(int(rows[MAIN_ADDRESS]["size_bytes"]), MAIN_END - MAIN_ADDRESS)
        self.assertEqual(rows[STUB_ADDRESS]["name"], STUB_NAME)
        self.assertEqual(int(rows[STUB_ADDRESS]["size_bytes"]), STUB_END - STUB_ADDRESS)
        neighbor_before = rows[0x171FA]
        self.assertLessEqual(0x171FA + int(neighbor_before["size_bytes"]), MAIN_ADDRESS)
        neighbor_after = rows[0x17342]
        self.assertLessEqual(STUB_END, 0x17342)

    def test_source_updated_with_no_stale_fun_name(self):
        text = (ROOT / "src/module_00016000_00017fff.c").read_text()
        self.assertIn(f"{MAIN_NAME}(", text)
        self.assertIn(f"{STUB_NAME}(", text)
        self.assertNotIn("FUN_000172ac", text)
        self.assertNotIn("FUN_0001733e", text)


if __name__ == "__main__":
    unittest.main()
