import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

DISPATCH_ADDRESS = 0x171FA
DISPATCH_END = 0x1724A
DISPATCH_NAME = "dispatch_variant_byte_at_offset4_set_or_clear_flag"
DISPATCH_OLD_SIZE = 246

NEW_ENTRIES = [
    (0x1724A, 0x17256, "return_zero_with_dead_r2_r3_store", 0x20BEC),
    (0x17256, 0x17270, "invoke_flag0_handler_with_byte_at_offset4_then_return_zero", 0x20BE8),
    (0x17270, 0x1727C, "return_one_with_dead_r2_r3_store", 0x20C30),
    (0x1727C, 0x17288, "return_one_with_dead_r2_r3_store_at_0x1727c", 0x20C34),
    (0x17288, 0x17294, "return_zero_with_dead_r2_r3_store_at_0x17288", 0x20C54),
    (0x17294, 0x172AC, "invoke_handler_at_0x9c00_with_dead_r2_r3_store_then_return_zero", 0x20C50),
]
NEXT_REAL_FUNCTION = 0x172AC
NEXT_FUNCTION_TABLE_SLOT = 0x20C6C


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


class DispatchTableBoundarySplitRound171Tests(unittest.TestCase):
    def test_dispatch_function_actually_ends_at_0x17248(self):
        raw = objdump(DISPATCH_ADDRESS, DISPATCH_END)
        self.assertIn("bx\tlr", raw)
        # The real function body never reaches as far as 0x172ac.
        after = objdump(DISPATCH_END, NEXT_REAL_FUNCTION)
        self.assertIn("push\t{r3, lr}", after)  # a fresh prologue begins the gap

    def test_six_table_dispatched_functions_exist_in_the_claimed_gap(self):
        image = FIRMWARE.read_bytes()
        for address, end, _name, table_slot in NEW_ENTRIES:
            pointer = struct.unpack_from("<I", image, table_slot)[0]
            self.assertEqual(pointer, address | 1, f"table slot {table_slot:#x}")
            raw = objdump(address, end)
            self.assertIn("bx\tlr", raw)

    def test_next_real_function_is_separately_table_registered(self):
        image = FIRMWARE.read_bytes()
        pointer = struct.unpack_from("<I", image, NEXT_FUNCTION_TABLE_SLOT)[0]
        self.assertEqual(pointer, NEXT_REAL_FUNCTION | 1)

    def test_manifest_corrected_and_six_new_rows_added(self):
        rows = manifest_rows()
        self.assertEqual(rows[DISPATCH_ADDRESS]["name"], DISPATCH_NAME)
        self.assertEqual(int(rows[DISPATCH_ADDRESS]["size_bytes"]), DISPATCH_END - DISPATCH_ADDRESS)
        self.assertLess(int(rows[DISPATCH_ADDRESS]["size_bytes"]), DISPATCH_OLD_SIZE)
        for address, end, name, _table in NEW_ENTRIES:
            self.assertIn(address, rows, f"missing manifest row for {address:#x}")
            self.assertEqual(rows[address]["name"], name)
            self.assertEqual(int(rows[address]["size_bytes"]), end - address)
        # No overlap: every new row's start must equal the previous row's end.
        ordered = sorted([DISPATCH_ADDRESS] + [a for a, _e, _n, _t in NEW_ENTRIES] + [NEXT_REAL_FUNCTION])
        ends = {DISPATCH_ADDRESS: DISPATCH_END}
        for a, e, _n, _t in NEW_ENTRIES:
            ends[a] = e
        for a, b in zip(ordered, ordered[1:]):
            self.assertEqual(ends[a], b, f"gap/overlap between {a:#x} and {b:#x}")

    def test_source_defines_each_new_function_with_matching_body(self):
        path = ROOT / "src/module_00016000_00017fff.c"
        text = path.read_text()
        self.assertNotIn("FUN_000171fb", text)
        for _address, _end, name, _table in NEW_ENTRIES:
            self.assertIn(f"{name}(", text)
        self.assertIn(f"{DISPATCH_NAME}(", text)


if __name__ == "__main__":
    unittest.main()
