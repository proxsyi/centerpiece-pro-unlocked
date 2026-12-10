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


class Round180FourFunctionsTests(unittest.TestCase):
    def test_1de2c_renamed_body_unchanged(self):
        raw = objdump(0x1DE2C, 0x1DE42)
        self.assertIn("bl\t0x1df80", raw)
        self.assertIn("pop\t{r4, pc}", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x1DE2C]["name"], "release_slot_and_decrement_counter_if_claim_succeeded")
        self.assertEqual(int(rows[0x1DE2C]["size_bytes"]), 22)

    def test_1a95e_renamed_tailcall_unchanged(self):
        raw = objdump(0x1A95E, 0x1A96A)
        self.assertIn("b.w\t0x10004", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x1A95E]["name"], "set_flag_bit3_at_offset16_then_tailcall_0x10004")
        self.assertEqual(int(rows[0x1A95E]["size_bytes"]), 12)

    def test_17afc_ldaex_fix_shrinks_to_true_extent(self):
        raw = objdump(0x17AFC, 0x17B2E)
        self.assertIn("ldaex\tr2, [r3]", raw)
        self.assertIn("stlex\tr0, r1, [r3]", raw)
        self.assertIn("pop\t{r4, pc}", raw)
        self.assertNotIn("udf", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x17AFC]["name"], "clear_flag_bit2_and_follow_chain_until_unset_or_check_fails")
        self.assertEqual(int(rows[0x17AFC]["size_bytes"]), 50)
        text = (ROOT / "src/module_00016000_00017fff.c").read_text()
        self.assertNotIn("halt_baddata", text[text.index(
            "clear_flag_bit2_and_follow_chain_until_unset_or_check_fails("):][:1500])

    def test_1d77c_renamed_body_unchanged(self):
        raw = objdump(0x1D77C, 0x1D794)
        self.assertIn("mrs\tr2, IPSR", raw)
        self.assertIn("b.w\t0xbf0c", raw)
        self.assertIn("msr\tBASEPRI, r3", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x1D77C]["name"], "arch_irq_unlock")
        self.assertEqual(int(rows[0x1D77C]["size_bytes"]), 24)

    def test_no_stale_fun_names_remain(self):
        for name, pat in (
            ("module_0001c000_0001dfff.c", "FUN_0001de2c"),
            ("module_0001a000_0001bfff.c", "FUN_0001a95e"),
            ("module_00016000_00017fff.c", "FUN_00017afc"),
            ("queue_scheduler.c", "FUN_0001d77c"),
        ):
            text = (ROOT / "src" / name).read_text()
            self.assertNotIn(pat, text)


if __name__ == "__main__":
    unittest.main()
