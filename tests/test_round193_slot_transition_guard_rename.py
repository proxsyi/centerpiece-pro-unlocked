import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SLEEP_ADDR = 0xEB58
SLEEP_NAME = "process_pending_slot_transition_and_sleep"
PRED_ADDR = 0xEB88
PRED_NAME = "is_pending_slot_transition_armed"


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as stream:
        return {int(row["address"], 16): row for row in csv.DictReader(stream)}


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


class SlotTransitionGuardRenameTests(unittest.TestCase):
    def test_eb58_raw_guard_and_sleep_call(self):
        raw = disassemble(SLEEP_ADDR, 0xEB7E)
        self.assertIn("ldrb\tr3, [r4, #8]", raw)
        self.assertIn("cbz\tr3, 0xeb7e", raw)
        self.assertIn("ldrb\tr0, [r4, #9]", raw)
        self.assertIn("cbnz\tr0, 0xeb7e", raw)
        self.assertIn("bl\t0x63cc", raw)
        self.assertIn("strb\tr3, [r4, #9]", raw)
        self.assertIn("b.w\t0x148b0", raw)

    def test_eb88_raw_guard_matches_same_globals(self):
        raw = disassemble(PRED_ADDR, 0xEBA2)
        self.assertIn("ldrb\tr0, [r3, #8]", raw)
        self.assertIn("cbz\tr0, 0xeba0", raw)
        self.assertIn("ldrb\tr3, [r3, #9]", raw)
        self.assertIn("cbnz\tr3, 0xeb9e", raw)
        self.assertIn("bx\tlr", raw)

    def test_both_literal_pools_reference_the_same_two_globals(self):
        import struct
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0xEB80)[0], 0x20007808)
        self.assertEqual(struct.unpack_from("<I", data, 0xEBA4)[0], 0x20007808)
        self.assertEqual(struct.unpack_from("<I", data, 0xEB84)[0], 0x20007818)
        self.assertEqual(struct.unpack_from("<I", data, 0xEBA8)[0], 0x20007818)

    def test_catalog_and_source_renamed(self):
        rows = manifest_rows()
        self.assertEqual((rows[SLEEP_ADDR]["name"], int(rows[SLEEP_ADDR]["size_bytes"])), (SLEEP_NAME, 40))
        self.assertEqual((rows[PRED_ADDR]["name"], int(rows[PRED_ADDR]["size_bytes"])), (PRED_NAME, 26))
        for name_pattern in ("FUN_0000eb58", "FUN_0000eb88"):
            for path in ROOT.glob("src/*.c"):
                self.assertNotIn(name_pattern, path.read_text(errors="replace"), path)

    def test_known_callers_use_new_names(self):
        usb_dispatch = (ROOT / "src/usb_hid_dispatch.c").read_text()
        self.assertIn(f"{SLEEP_NAME}();", usb_dispatch)
        keymap_module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        self.assertIn(f"{PRED_NAME}();", keymap_module)


if __name__ == "__main__":
    unittest.main()
