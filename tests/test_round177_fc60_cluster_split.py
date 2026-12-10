import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

F_C = (0xFC60, 0xFCC2, "select_measured_clock_channel_and_relay_to_trim_selector")
F_B = (0xFBD0, 0xFC58, "select_trim_mode_by_measured_clock_thresholds")
F_A = (0xFB30, 0xFBCC, "write_pll_trim_fields_for_bucketed_threshold")

EXTERNAL_CALLERS_OF_FC = [0x4188, 0x4220, 0xC664]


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


class Round177Fc60ClusterSplitTests(unittest.TestCase):
    def test_fc60_has_three_external_bl_callers(self):
        full = subprocess.check_output(
            ["arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
             "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE)],
            text=True,
        )
        hits = [l for l in full.splitlines() if "bl\t0xfc60" in l]
        self.assertEqual(len(hits), 3)

    def test_fbd0_and_fb30_have_no_external_bl_callers(self):
        full = subprocess.check_output(
            ["arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
             "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE)],
            text=True,
        )
        for addr in (0xFBD0, 0xFB30):
            needle = f"bl\t{addr:#x}"
            self.assertEqual(sum(needle in l for l in full.splitlines()), 0)

    def test_fc_ends_cleanly_and_tailcalls_fb(self):
        raw = objdump(*F_C[:2])
        self.assertIn("b.w\t0xfbd0", raw)

    def test_fb_ends_cleanly_and_tailcalls_fa(self):
        raw = objdump(*F_B[:2])
        self.assertIn("b.w\t0xfb30", raw)

    def test_fa_ends_with_pop_r4_pc(self):
        raw = objdump(*F_A[:2])
        self.assertIn("pop\t{r4, pc}", raw)

    def test_manifest_has_three_correctly_sized_rows_no_overlap(self):
        rows = manifest_rows()
        for addr, end, name in (F_C, F_B, F_A):
            self.assertIn(addr, rows, f"missing row for {addr:#x}")
            self.assertEqual(rows[addr]["name"], name)
            self.assertEqual(int(rows[addr]["size_bytes"]), end - addr)
        self.assertNotIn(0xFC60 + 1, rows)  # old 390-byte claim gone
        old_claim_end = 0xFC60 + 390
        # Confirm the old false claim no longer overlaps named neighbors.
        self.assertIn(0xFCD0, rows)
        self.assertEqual(rows[0xFCD0]["name"], "SDK_DelayAtLeastUs")
        self.assertLess(F_C[1], 0xFCD0)

    def test_source_updated_with_three_functions_no_stale_name(self):
        text = (ROOT / "src/module_0000e000_0000ffff.c").read_text()
        for _addr, _end, name in (F_C, F_B, F_A):
            self.assertIn(f"{name}(", text)
        self.assertNotIn("FUN_0000fc60", text)
        caller1 = (ROOT / "src/module_0000c000_0000dfff.c").read_text()
        caller2 = (ROOT / "src/module_00004000_00005fff.c").read_text()
        self.assertNotIn("FUN_0000fc60", caller1)
        self.assertNotIn("FUN_0000fc60", caller2)
        self.assertIn("select_measured_clock_channel_and_relay_to_trim_selector(", caller1)
        self.assertEqual(caller2.count("select_measured_clock_channel_and_relay_to_trim_selector("), 2)


if __name__ == "__main__":
    unittest.main()
