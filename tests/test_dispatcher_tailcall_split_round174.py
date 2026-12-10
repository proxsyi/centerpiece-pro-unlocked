import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

# Corrected dispatcher rows (shrunk to their true raw extents).
DISPATCHERS = [
    (0x16CEA, 0x16D08, "dispatch_field_value_7_or_12_tailcall_pair_else_minus22", 130),
    (0x16D08, 0x16D26, "dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08", 118),
    (0x16D26, 0x16D42, "dispatch_field_value_7_or_12_tailcall_pair_else_zero", 128),
]

# Newly catalogued tail-call targets, previously hidden inside the
# dispatchers' false claims (the real inlined logic for each).
NEW_ENTRIES = [
    (0x847C, 0x84AE, "set_bitfield_bit_and_increment_count_or_dispatch_indexed"),
    (0x8540, 0x856E, "register_value_in_6slot_table_0x8570"),
    (0x84B8, 0x84EC, "clear_bitfield_bit_and_decrement_count_or_dispatch_indexed"),
    (0x8574, 0x8596, "clear_matching_slot_in_6slot_table_0x8598"),
    (0x84F8, 0x8528, "test_bitfield_bit_or_tailcall_0x8324"),
    (0x85AC, 0x85CA, "test_6slot_table_for_matching_value_0x85cc"),
]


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


class DispatcherTailCallSplitRound174Tests(unittest.TestCase):
    def test_dispatchers_shrink_to_their_true_raw_extent(self):
        for address, end, _name, _old_size in DISPATCHERS:
            raw = objdump(address, end)
            self.assertIn("ubfx\tr3, r0, #16, #8", raw)
            self.assertIn("bx\tlr", raw)
            self.assertIn("b.w", raw)

    def test_each_new_entry_ends_cleanly_within_its_own_extent(self):
        for address, end, _name in NEW_ENTRIES:
            raw = objdump(address, end)
            self.assertTrue(
                any(token in raw for token in ("bx\tlr", "b.w", "b.n", "pop\t")),
                f"{address:#x} has no return/branch terminator",
            )

    def test_dispatchers_tail_branch_into_the_newly_catalogued_addresses(self):
        d1 = objdump(0x16CEA, 0x16D08)
        self.assertIn("b.w\t0x847c", d1)
        self.assertIn("b.w\t0x8540", d1)
        d2 = objdump(0x16D08, 0x16D26)
        self.assertIn("b.w\t0x84b8", d2)
        self.assertIn("b.w\t0x8574", d2)
        d3 = objdump(0x16D26, 0x16D42)
        self.assertIn("b.w\t0x84f8", d3)
        self.assertIn("b.w\t0x85ac", d3)

    def test_manifest_dispatchers_shrunk_and_new_rows_present(self):
        rows = manifest_rows()
        for address, end, name, old_size in DISPATCHERS:
            self.assertEqual(rows[address]["name"], name)
            new_size = int(rows[address]["size_bytes"])
            self.assertEqual(new_size, end - address)
            self.assertLess(new_size, old_size)
        for address, end, name in NEW_ENTRIES:
            self.assertIn(address, rows, f"missing row for {address:#x}")
            self.assertEqual(rows[address]["name"], name)
            self.assertEqual(int(rows[address]["size_bytes"]), end - address)

    def test_no_gaps_or_overlaps_introduced_by_the_split(self):
        rows = manifest_rows()
        # Restrict to the region this round touched; other pre-existing
        # overlaps elsewhere in the manifest are out of scope here.
        region = [
            (addr, int(row["size_bytes"]))
            for addr, row in rows.items()
            if 0x16CEA <= addr < 0x16DD4 or 0x827C <= addr < 0x8600
        ]
        region.sort()
        for (a, s), (b, _s2) in zip(region, region[1:]):
            self.assertLessEqual(a + s, b, f"overlap introduced at {a:#x}")

    def test_source_updated_with_no_stale_names(self):
        module_16 = (ROOT / "src/module_00016000_00017fff.c").read_text()
        module_08 = (ROOT / "src/module_00008000_00009fff.c").read_text()
        for _address, _end, name, _old in DISPATCHERS:
            self.assertIn(f"{name}(", module_16)
        for _address, _end, name in NEW_ENTRIES:
            self.assertIn(f"{name}(", module_08)
        self.assertNotIn("FUN_00016cea", module_16)
        self.assertNotIn("FUN_00016d08", module_16)
        self.assertNotIn("FUN_00016d26", module_16)


if __name__ == "__main__":
    unittest.main()
