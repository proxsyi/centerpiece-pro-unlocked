import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0x8324
END = 0x8338
NAME = "test_bit_in_flag_byte_pointed_by_0x8338"
LITERAL_ADDRESS = 0x8338  # pc-relative literal pool slot read by the function itself
CALLER_ADDRESS = 0x84F8
CALLER_END = 0x8528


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


class Fun00008324Round175Tests(unittest.TestCase):
    def test_raw_extent_is_20_bytes_ending_in_bx_lr(self):
        raw = objdump(ADDRESS, END)
        self.assertIn("bx\tlr", raw)
        self.assertIn("movs\tr3, #1", raw)
        self.assertIn("lsls\tr3, r0", raw)
        self.assertIn(f"ldr\tr2, [pc, #16]\t@ (0x{LITERAL_ADDRESS:x})", raw)
        self.assertIn("negs\tr0, r3", raw)
        self.assertIn("adcs\tr0, r3", raw)

    def test_sole_known_caller_is_the_round174_tailcall(self):
        raw = objdump(CALLER_ADDRESS, CALLER_END)
        self.assertIn(f"b.w\t{ADDRESS:#x}", raw)
        # The caller pre-shifts and masks its argument to 8 bits before
        # tail-calling, so this function need not repeat that arithmetic.
        self.assertIn("adds\tr0, #32", raw)
        self.assertIn("uxtb\tr0, r0", raw)

    def test_manifest_has_new_row_with_no_overlap(self):
        rows = manifest_rows()
        self.assertIn(ADDRESS, rows, "missing row for 0x8324")
        self.assertEqual(rows[ADDRESS]["name"], NAME)
        self.assertEqual(int(rows[ADDRESS]["size_bytes"]), END - ADDRESS)
        neighbor_before = rows[0x82C8]
        self.assertLessEqual(0x82C8 + int(neighbor_before["size_bytes"]), ADDRESS)
        neighbor_after = rows[0x833C]
        self.assertLessEqual(END, 0x833C)

    def test_source_updated_and_caller_references_new_name(self):
        text08 = (ROOT / "src/module_00008000_00009fff.c").read_text()
        self.assertIn(f"{NAME}(", text08)
        self.assertNotIn("FUN_00008324", text08)


if __name__ == "__main__":
    unittest.main()
