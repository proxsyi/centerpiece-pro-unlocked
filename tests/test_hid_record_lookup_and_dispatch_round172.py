import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

TAG_CHECK_ADDRESS = 0x965C
TAG_CHECK_END = 0x966A
TAG_CHECK_NAME = "return_offset8_if_tag_equals_0x2193c_else_zero"
TAG_LITERAL_ADDRESS = 0x966C
TAG_LITERAL_VALUE = 0x2193C

# Open lead documented, not yet catalogued/named this round (see
# docs/ROUND172-HID-RECORD-LOOKUP-AND-DISPATCH.md): a 150-byte function at
# 0x172ac, separately table-registered, that was inside the false 246-byte
# claim corrected in Round 171.
OPEN_LEAD_ADDRESS = 0x172AC
OPEN_LEAD_END = 0x17342
OPEN_LEAD_TABLE_SLOT = 0x20C6C

# Second open lead found while investigating the first: FUN_00016cea's
# existing 130-byte manifest row is itself a boundary overclaim hiding at
# least three independent small functions.
SECOND_LEAD_ROW_ADDRESS = 0x16CEA
SECOND_LEAD_SUBFUNCTION_STARTS = [0x16CEA, 0x16D08, 0x16D26, 0x16D42]


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class TagCheckRenameAndOpenLeadsRound172Tests(unittest.TestCase):
    def test_tag_check_literal_and_raw_bytes(self):
        image = FIRMWARE.read_bytes()
        literal = struct.unpack_from("<I", image, TAG_LITERAL_ADDRESS)[0]
        self.assertEqual(literal, TAG_LITERAL_VALUE)
        raw = objdump(TAG_CHECK_ADDRESS, TAG_CHECK_END)
        self.assertIn("cmp\tr2, r3", raw)
        self.assertIn("ite\teq", raw)
        self.assertIn("bx\tlr", raw)

    def test_manifest_and_source_renamed_for_tag_check(self):
        import csv
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(r["address"], 16): r for r in csv.DictReader(handle)}
        self.assertEqual(rows[TAG_CHECK_ADDRESS]["name"], TAG_CHECK_NAME)
        self.assertEqual(int(rows[TAG_CHECK_ADDRESS]["size_bytes"]), TAG_CHECK_END - TAG_CHECK_ADDRESS)
        text = (ROOT / "src/module_00008000_00009fff.c").read_text()
        self.assertIn(f"{TAG_CHECK_NAME}(", text)
        self.assertNotIn("FUN_0000965c", text)

    def test_open_lead_one_was_resolved_in_round_176(self):
        # Round 176 catalogued this as apply_tagged_record_updates_and_notify_selector.
        image = FIRMWARE.read_bytes()
        pointer = struct.unpack_from("<I", image, OPEN_LEAD_TABLE_SLOT)[0]
        self.assertEqual(pointer, OPEN_LEAD_ADDRESS | 1)
        raw = objdump(OPEN_LEAD_ADDRESS, OPEN_LEAD_END)
        self.assertIn(f"bl\t{TAG_CHECK_ADDRESS:#x}", raw)
        self.assertIn("bx\tlr", raw)
        import csv
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(r["address"], 16): r for r in csv.DictReader(handle)}
        self.assertEqual(
            rows[OPEN_LEAD_ADDRESS]["name"],
            "apply_tagged_record_updates_and_notify_selector",
        )

    def test_open_lead_two_was_resolved_in_round_174(self):
        # FUN_00016cea's manifest row originally claimed 130 bytes; Round
        # 174 found and fixed the real bug (tail-call targets inlined
        # under the dispatcher's extent) and shrank it to its true 30-byte
        # raw dispatcher size. This test now documents the resolution.
        for start in SECOND_LEAD_SUBFUNCTION_STARTS[:-1]:
            raw = objdump(start, start + 28)
            self.assertIn("bx\tlr", raw)
        import csv
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(r["address"], 16): r for r in csv.DictReader(handle)}
        self.assertEqual(
            rows[SECOND_LEAD_ROW_ADDRESS]["name"],
            "dispatch_field_value_7_or_12_tailcall_pair_else_minus22",
        )
        self.assertEqual(int(rows[SECOND_LEAD_ROW_ADDRESS]["size_bytes"]), 30)


if __name__ == "__main__":
    unittest.main()
