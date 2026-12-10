import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAME = "tailcall_callback_from_r0_plus_0x0c_return_r0"


class Offset0CTailcallTests(unittest.TestCase):
    def test_raw_entry_loads_field_and_tail_branches(self):
        output = subprocess.check_output(
            [
                "arm-none-eabi-objdump",
                "-D",
                "-b",
                "binary",
                "-m",
                "arm",
                "-M",
                "force-thumb",
                "--adjust-vma=0",
                "--start-address=0x1c2a0",
                "--stop-address=0x1c2a4",
                str(ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"),
            ],
            text=True,
        )
        self.assertRegex(output, r"1c2a0:\s+68c3\s+ldr\s+r3, \[r0, #12\]")
        self.assertRegex(output, r"1c2a2:\s+4718\s+bx\s+r3")

    def test_source_models_forwarded_arguments_and_callback_return(self):
        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        start = source.index("address:  0x0001c2a0")
        end = source.index("address:  0x0001c2a4", start)
        entry = source[start:end]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(
            entry,
            rf"int\s+{NAME}\(int param_1,\s*undefined4 param_2\)",
        )
        self.assertRegex(entry, r"return\s+callback\(param_1,\s*param_2\);?\s*}")

    def test_full_image_has_the_three_verified_direct_callers(self):
        output = subprocess.check_output(
            [
                "arm-none-eabi-objdump",
                "-D",
                "-b",
                "binary",
                "-m",
                "arm",
                "-M",
                "force-thumb",
                "--adjust-vma=0",
                str(ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"),
            ],
            text=True,
        )
        callers = [
            int(match.group(1), 16)
            for line in output.splitlines()
            if (match := re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0x1c2a0\b", line, re.I))
        ]
        self.assertEqual(callers, [0x11A46, 0x11B76, 0x1C570])

    def test_all_three_direct_source_callers_are_named_and_have_two_arguments(self):
        storage = (ROOT / "src/module_00010000_00011fff.c").read_text()
        lfs = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        call_lines = [
            line
            for line in (storage + "\n" + lfs).splitlines()
            if re.search(rf"\b{NAME}\s*\(", line)
            and not re.search(rf"\bint\s+{NAME}\s*\(", line)
        ]
        self.assertEqual(len(call_lines), 3)
        self.assertIn(f"{NAME}(*(undefined4 *)(param_1 + 0x68),local_2c[0])", storage)
        self.assertIn(f"{NAME}(*(undefined4 *)(param_1 + 0x68),param_2[1])", storage)
        self.assertIn(f"{NAME}(*(undefined4 *)(param_1 + 0x68),local_34)", lfs)
        manifest = (ROOT / "MANIFEST.csv").read_text()
        self.assertIn(f"0x0001c2a0,{NAME},4,ok", manifest)
        self.assertNotIn("FUN_0001c2a0", storage + lfs + manifest)


if __name__ == "__main__":
    unittest.main()
