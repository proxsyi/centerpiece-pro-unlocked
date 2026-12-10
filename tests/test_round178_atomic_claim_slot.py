import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0x1DF80
END = 0x1DFB2
NAME = "atomic_claim_counter_slot_if_flag_bit0_set"
NEIGHBOR_ADDRESS = 0x1DFB2
NEIGHBOR_NAME = "get_fpscr_rounding_mode_bits"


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


class Round178AtomicClaimSlotTests(unittest.TestCase):
    def test_raw_extent_is_50_bytes_with_ldaexh_stlexh(self):
        raw = objdump(ADDRESS, END)
        self.assertIn("ldaexh\tr2, [r1]", raw)
        self.assertIn("stlexh\tip, r3, [r1]", raw)
        self.assertIn("bx\tlr", raw)
        # The old 18-byte claim cut this sequence mid-instruction.
        self.assertNotIn("udf", raw)

    def test_no_overlap_with_already_named_neighbor(self):
        rows = manifest_rows()
        self.assertEqual(rows[ADDRESS]["name"], NAME)
        self.assertEqual(int(rows[ADDRESS]["size_bytes"]), END - ADDRESS)
        self.assertEqual(rows[NEIGHBOR_ADDRESS]["name"], NEIGHBOR_NAME)
        self.assertLessEqual(ADDRESS + int(rows[ADDRESS]["size_bytes"]), NEIGHBOR_ADDRESS)

    def test_source_has_no_bad_instruction_warning_or_stale_name(self):
        text = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        self.assertIn(f"{NAME}(", text)
        self.assertNotIn("FUN_0001df80", text)
        # Scoped to this function's body only.
        start = text.index(f"{NAME}(")
        body = text[start:start + 1200]
        self.assertNotIn("halt_baddata", body)
        self.assertNotIn("Bad instruction", body)


if __name__ == "__main__":
    unittest.main()
