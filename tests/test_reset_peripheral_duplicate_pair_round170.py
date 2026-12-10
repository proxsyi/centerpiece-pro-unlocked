import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ENTRIES = [
    (0x191E2, 0x191F2, "reset_peripheral_from_device_config_then_return_success", 0x1DFF8),
    (0x19228, 0x19238, "reset_peripheral_from_device_config_then_return_success_at_0x19228", 0x1E000),
]
HELPER_ADDRESS = 0x102EC
HELPER_NAME = "enable_clock_bit_and_reset_peripheral_by_index"


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def bounded_entry(path, address):
    source = path.read_text()
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        return source[start:]
    return source[start:start + 1 + next_header.start()]


class ResetPeripheralDuplicatePairRound170Tests(unittest.TestCase):
    def test_raw_extents_are_byte_identical_two_argument_reset_calls(self):
        image = FIRMWARE.read_bytes()
        bodies = [image[a:e] for a, e, _n, _t in ENTRIES]
        # Identical except for the two-byte relative branch displacement.
        self.assertEqual(bodies[0][:8], bodies[1][:8])
        self.assertEqual(bodies[0][12:], bodies[1][12:])
        for address, end, _name, _table in ENTRIES:
            raw = objdump(address, end)
            self.assertIn("push\t{r3, lr}", raw)
            self.assertIn("ldr\tr3, [r0, #4]", raw)
            self.assertIn("ldr\tr0, [r3, #4]", raw)
            self.assertIn("ldr\tr1, [r3, #16]", raw)
            self.assertIn(f"bl\t{HELPER_ADDRESS:#x}", raw)
            self.assertIn("movs\tr0, #0", raw)

    def test_each_entry_is_referenced_once_from_a_device_table_slot(self):
        image = FIRMWARE.read_bytes()
        for address, _end, _name, table_slot in ENTRIES:
            pointer = struct.unpack_from("<I", image, table_slot)[0]
            self.assertEqual(pointer, address | 1)  # Thumb function pointer

    def test_manifest_renamed_with_extents_unchanged(self):
        import csv
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(r["address"], 16): r for r in csv.DictReader(handle)}
        for address, end, name, _table in ENTRIES:
            self.assertEqual(rows[address]["name"], name)
            self.assertEqual(int(rows[address]["size_bytes"]), end - address)

    def test_decompiled_bodies_match_raw_two_argument_call(self):
        path = ROOT / "src/module_00018000_00019fff.c"
        for address, _end, name, _table in ENTRIES:
            entry = bounded_entry(path, address)
            self.assertIn(f"undefined4 {name}(int param_1,undefined4 param_2)", entry)
            body = entry[entry.index(f"undefined4 {name}(int param_1,undefined4 param_2)"):]
            self.assertIn(
                f"{HELPER_NAME}(*(undefined4 *)(iVar1 + 4),*(undefined4 *)(iVar1 + 0x10));",
                body,
            )
            self.assertIn("return 0;", body)
            # The raw code never reads a third or fourth caller argument.
            self.assertNotIn("param_3", body)
            self.assertNotIn("param_4", body)


if __name__ == "__main__":
    unittest.main()
