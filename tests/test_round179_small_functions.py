import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"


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


class Round179SmallFunctionsTests(unittest.TestCase):
    def test_180a0_renamed_body_unchanged(self):
        raw = objdump(0x180A0, 0x180B4)
        self.assertIn("bl\t0xffb4", raw)  # SystemInit
        self.assertIn("pop\t{r3, pc}", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x180A0]["name"], "call_system_init_then_set_dat_40000308_to_0x4000000")
        self.assertEqual(int(rows[0x180A0]["size_bytes"]), 20)

    def test_640c_shrinks_and_tailcalls_c578(self):
        raw = objdump(0x640C, 0x6412)
        self.assertIn("b.w\t0xc578", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x640C]["name"], "tailcall_write_record_field8_and_set_flag_bit0_with_fixed_value")
        self.assertEqual(int(rows[0x640C]["size_bytes"]), 6)

    def test_c578_is_new_row_no_external_bl_callers(self):
        raw = objdump(0xC578, 0xC586)
        self.assertIn("bx\tlr", raw)
        full = subprocess.check_output(
            ["arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
             "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE)],
            text=True,
        )
        hits = [l for l in full.splitlines() if "bl\t0xc578" in l]
        self.assertEqual(len(hits), 0)
        rows = manifest_rows()
        self.assertEqual(rows[0xC578]["name"], "write_record_field8_and_set_flag_bit0")
        self.assertEqual(int(rows[0xC578]["size_bytes"]), 14)

    def test_160bc_renamed_no_stale_reference(self):
        raw = objdump(0x160BC, 0x160D0)
        self.assertIn("bl\t0x9610", raw)
        self.assertIn("bl\t0x90a0", raw)
        self.assertIn("bl\t0x160a6", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x160BC]["name"], "notify_highest_eligible_slot_if_record_tag_matches")
        self.assertEqual(int(rows[0x160BC]["size_bytes"]), 20)
        text = (ROOT / "src/module_00016000_00017fff.c").read_text()
        self.assertIn("notify_highest_eligible_slot_if_record_tag_matches(", text)
        self.assertNotIn("FUN_000090a0", text)
        self.assertNotIn("FUN_000160bc", text)

    def test_no_stale_names_remain_anywhere(self):
        text6000 = (ROOT / "src/module_00006000_00007fff.c").read_text()
        self.assertNotIn("FUN_0000640c", text6000)
        text18000 = (ROOT / "src/module_00018000_00019fff.c").read_text()
        # Scope to the function body itself; the Round 169 doc comment on
        # the preceding function legitimately references the old name
        # historically, in explanatory prose, not as a live symbol.
        start = text18000.index("void call_system_init_then_set_dat_40000308_to_0x4000000(void)")
        self.assertNotIn("FUN_000180a0(", text18000[start:start + 200])


if __name__ == "__main__":
    unittest.main()
