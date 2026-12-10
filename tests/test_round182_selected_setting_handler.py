import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
NAME = "handle_selected_setting_exact_name_match"


def rows_by_address():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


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


class SelectedSettingHandlerTests(unittest.TestCase):
    def test_raw_extent_and_control_flow_are_bounded(self):
        raw = disassemble(0x7630, 0x766C)
        self.assertIn("push\t{r0, r1, r2, r4, r5, r6, r7, lr}", raw)
        self.assertIn("bl\t0x17e32", raw)
        self.assertIn("blx\tr5", raw)
        self.assertIn("ldrb\tr0, [r7, #0]", raw)
        self.assertIn("pop\t{r4, r5, r6, r7, pc}", raw)

    def test_literal_is_the_selected_key_and_callback_context(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", image, 0x766C)[0], 0x000236BB)
        self.assertEqual(image[0x236BB:0x236C3], b"selected")
        self.assertEqual(struct.unpack_from("<I", image, 0x7670)[0], 0x20001218)

    def test_thumb_pointer_reference_is_documented_without_dispatch_claim(self):
        image = FIRMWARE.read_bytes()
        target = struct.pack("<I", 0x7631)
        hits = [i for i in range(len(image)) if image.startswith(target, i)]
        self.assertEqual(hits, [0x1E6B0])

    def test_source_forwards_the_suffix_output_pointer_and_callback_arguments(self):
        source = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = source.index("address:  0x00007630")
        end = source.index("address:  0x0000772c", start)
        body = source[start:end]
        self.assertIn(
            'settings_name_steq(param_1,(int)"selected",&puVar2)', body
        )
        self.assertIn("(*param_3)(param_4,0x20001218,1)", body)
        self.assertIn("initialize_global_state_if_argument_is_zero(*(undefined1 *)0x20001218)", body)

    def test_manifest_and_source_use_the_evidence_based_name(self):
        rows = rows_by_address()
        self.assertIn(0x7630, rows, "the verified 0x7630 entry is not cataloged")
        row = rows[0x7630]
        self.assertEqual(row["name"], NAME)
        self.assertEqual(int(row["size_bytes"]), 60)
        source = (ROOT / "src/module_00006000_00007fff.c").read_text()
        self.assertIn("address:  0x00007630", source)
        self.assertIn(f"name:     {NAME}", source)
        self.assertRegex(source, rf"{NAME}\s*\(")


if __name__ == "__main__":
    unittest.main()
