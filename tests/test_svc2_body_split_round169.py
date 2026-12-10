import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ADDRESS = 0x18094
END = 0x180A0
NAME = "set_base_priority_zero_then_software_interrupt_2"
NEXT_ADDRESS = 0x180A0
NEXT_NAME = "call_system_init_then_set_dat_40000308_to_0x4000000"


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


class SetBasePriorityThenSvc2Round169Tests(unittest.TestCase):
    def test_raw_extent_is_exactly_four_straight_line_instructions(self):
        raw = objdump(ADDRESS, END)
        self.assertIn("eors\tr0, r0", raw)
        self.assertIn("msr\tBASEPRI, r0", raw)
        self.assertIn("mov.w\tr0, #2", raw)
        self.assertIn("svc\t2", raw)
        # No branch/compare/call instruction exists in this 12-byte extent.
        for mnemonic in ("bl", "cmp", "b.n", "b.w", "bne", "beq"):
            self.assertNotIn(f"\t{mnemonic}", raw)

    def test_decompiled_body_no_longer_contains_the_next_functions_tail(self):
        path = ROOT / "src/module_00018000_00019fff.c"
        entry = bounded_entry(path, ADDRESS)
        self.assertIn(f"void {NAME}(void)", entry)
        body = entry[entry.index(f"void {NAME}(void)"):]
        self.assertIn("setBasePriority(0);", body)
        self.assertIn("software_interrupt(2);", body)
        # These lines belonged to the next function (0x180a0) and must be
        # gone from the actual C body (the explanatory comment above the
        # body is allowed to reference them for documentation purposes).
        self.assertNotIn("isCurrentModePrivileged", body)
        self.assertNotIn("SystemInit", body)
        self.assertNotIn("_DAT_40000308", body)

        next_entry = bounded_entry(path, NEXT_ADDRESS)
        self.assertIn(f"void {NEXT_NAME}(void)", next_entry)
        self.assertIn("SystemInit();", next_entry)
        self.assertIn("_DAT_40000308 = 0x4000000;", next_entry)

    def test_manifest_renamed_and_extent_unchanged(self):
        import csv
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(r["address"], 16): r for r in csv.DictReader(handle)}
        self.assertEqual(rows[ADDRESS]["name"], NAME)
        self.assertEqual(int(rows[ADDRESS]["size_bytes"]), END - ADDRESS)
        self.assertEqual(rows[NEXT_ADDRESS]["name"], NEXT_NAME)

    def test_sole_caller_still_calls_by_new_name(self):
        text = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        self.assertIn(f"{NAME}();", text)
        self.assertNotIn("FUN_00018094", text)


if __name__ == "__main__":
    unittest.main()
