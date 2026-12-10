import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

# Verified safe to catalog this round: F4 (rename only, body already
# correct) plus three newly-discovered wrapper functions after it.
RENAME_ADDRESS = 0x16D42
RENAME_END = 0x16DA0
RENAME_NAME = "build_record_and_invoke_handler_at_0x9624"
HELPER_CALL_TARGET = 0x9624
HELPER_NAME = "FUN_00009624"

NEW_ENTRIES = [
    (0x16DA0, 0x16DB4, "tailcall_record_handler_with_flag_0_and_offset4_as_r0", 0x20A30),
    (0x16DB4, 0x16DC8, "tailcall_record_handler_with_flag_1_and_offset4_as_r0", 0x20A2C),
    (0x16DC8, 0x16DD4, "return_zero_with_dead_r2_r3_store_at_0x16dc8", 0x20A78),
]

# Documented open lead, NOT fixed this round: FUN_00016cea (130 bytes),
# FUN_00016d08 (118 bytes), and FUN_00016d26 (128 bytes) are three
# mutually-overlapping manifest rows, each claiming far more than its own
# raw 28-30-byte dispatcher stub. Each stub ends with a `bx lr` plus two
# Thumb tail branches (`b.w`) into a distinct target (0x847c/0x8540 for
# the first, 0x84b8/0x8574 for the second, 0x84f8/0x85ac for the third).
# The EXISTING decompiled source bodies for these three rows contain
# large, detailed logic (bitfield manipulation, indexed loops) that does
# NOT correspond to any instruction in the raw 28-30-byte stub extents --
# strongly suggesting Ghidra inlined the tail-call targets' real bodies
# under the wrong (dispatcher) address, the same class of bug fixed in
# Round 163, but spanning a `b.w` tail-call boundary instead of a direct
# fallthrough. Resolving this requires tracing 0x847c/0x8540/0x84b8/
# 0x8574/0x84f8/0x85ac as independent targets first.
OPEN_LEAD_STUBS = [
    (0x16CEA, 0x16D08, (0x847C, 0x8540)),
    (0x16D08, 0x16D26, (0x84B8, 0x8574)),
    (0x16D26, 0x16D42, (0x84F8, 0x85AC)),
]
OPEN_LEAD_ROWS = {
    0x16CEA: ("FUN_00016cea", 130),
    0x16D08: ("FUN_00016d08", 118),
    0x16D26: ("FUN_00016d26", 128),
}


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


class RecordHandlerWrappersRound173Tests(unittest.TestCase):
    def test_f4_raw_extent_matches_its_existing_correct_body(self):
        raw = objdump(RENAME_ADDRESS, RENAME_END)
        self.assertIn(f"bl\t{HELPER_CALL_TARGET:#x}", raw)
        self.assertIn("pop\t{r4, r5, r6, pc}", raw)

    def test_three_new_wrappers_are_table_registered_and_end_cleanly(self):
        image = FIRMWARE.read_bytes()
        for address, end, _name, slot in NEW_ENTRIES:
            pointer = struct.unpack_from("<I", image, slot)[0]
            self.assertEqual(pointer, address | 1, f"table slot {slot:#x}")
            raw = objdump(address, end)
            self.assertTrue("bx\tlr" in raw or "b.w" in raw)

    def test_manifest_renamed_and_three_new_rows_present(self):
        rows = manifest_rows()
        self.assertEqual(rows[RENAME_ADDRESS]["name"], RENAME_NAME)
        self.assertEqual(int(rows[RENAME_ADDRESS]["size_bytes"]), RENAME_END - RENAME_ADDRESS)
        for address, end, name, _slot in NEW_ENTRIES:
            self.assertIn(address, rows, f"missing row for {address:#x}")
            self.assertEqual(rows[address]["name"], name)
            self.assertEqual(int(rows[address]["size_bytes"]), end - address)

    def test_source_updated_with_no_stale_names(self):
        path = ROOT / "src/module_00016000_00017fff.c"
        text = path.read_text()
        self.assertIn(f"{RENAME_NAME}(", text)
        for _address, _end, name, _slot in NEW_ENTRIES:
            self.assertIn(f"{name}(", text)
        self.assertNotIn("FUN_00016d42", text)
        self.assertNotIn("FUN_00016da0", text)
        self.assertNotIn("FUN_00016db4", text)
        self.assertNotIn("FUN_00016dc8", text)

    def test_open_lead_overlap_cluster_was_resolved_in_round_174(self):
        # Round 174 found and fixed this: the dispatcher stubs are
        # genuinely 28-30 bytes raw, and the inlined logic belongs to the
        # 6 tail-call targets, now independently catalogued.
        for start, end, targets in OPEN_LEAD_STUBS:
            raw = objdump(start, end)
            self.assertIn("bx\tlr", raw)
            for target in targets:
                self.assertIn(f"b.w\t{target:#x}", raw)
        rows = manifest_rows()
        resolved_names = {
            0x16CEA: "dispatch_field_value_7_or_12_tailcall_pair_else_minus22",
            0x16D08: "dispatch_field_value_7_or_12_tailcall_pair_else_minus22_at_0x16d08",
            0x16D26: "dispatch_field_value_7_or_12_tailcall_pair_else_zero",
        }
        resolved_sizes = {0x16CEA: 30, 0x16D08: 30, 0x16D26: 28}
        for address in OPEN_LEAD_ROWS:
            self.assertEqual(rows[address]["name"], resolved_names[address])
            self.assertEqual(int(rows[address]["size_bytes"]), resolved_sizes[address])


if __name__ == "__main__":
    unittest.main()
