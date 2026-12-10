import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
NAME = "shift_r2_left_once_then_tailcall_k_event_wait_internal"


def objdump(start=None, stop=None):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


class ShiftedEventWaitWrapperTests(unittest.TestCase):
    def test_raw_entry_shifts_r2_and_tail_branches(self):
        raw = objdump(0x1DCB8, 0x1DCBE)
        self.assertRegex(raw, r"1dcb8:\s+0052\s+lsls\s+r2, r2, #1")
        self.assertRegex(raw, r"1dcba:\s+f7ff bf9f\s+b\.w\s+0x1dbfc")

    def test_wrapper_models_timeout_stack_arguments_and_return(self):
        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        start = source.index("address:  0x0001dcb8")
        end = source.index("address:  0x0001dcbe", start)
        entry = source[start:end]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(
            entry,
            rf"uint\s+{NAME}\(int param_1,\s*uint param_2,\s*uint param_3,\s*"
            r"undefined4 param_4,\s*uint param_5,\s*uint param_6\)",
        )
        self.assertRegex(
            entry,
            r"return\s+k_event_wait_internal\(param_1,\s*param_2,\s*"
            r"param_3\s*<<\s*1,\s*param_4,\s*param_5,\s*param_6\);",
        )

    def test_sole_caller_is_cataloged_and_forwards_timeout_words(self):
        output = objdump()
        callers = [
            int(match.group(1), 16)
            for line in output.splitlines()
            if (match := re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0x1dcb8\b", line, re.I))
        ]
        self.assertEqual(callers, [0xA13C])

        with (ROOT / "MANIFEST.csv").open() as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        caller = next(row for row in rows if int(row["address"], 16) <= 0xA13C <
                      int(row["address"], 16) + int(row["size_bytes"]))
        self.assertEqual((int(caller["address"], 16), int(caller["size_bytes"])), (0xA05C, 250))

        source = (ROOT / "src/module_0000a000_0000bfff.c").read_text()
        start = source.index("address:  0x0000a05c")
        end = source.index("address:  0x0000a284", start)
        caller_source = source[start:end]
        self.assertIn(f"{NAME}(puVar4 + 7,3,1,0,uVar6,uVar7)", caller_source)

        manifest = (ROOT / "MANIFEST.csv").read_text()
        self.assertIn(f"0x0001dcb8,{NAME},6,ok", manifest)
        self.assertNotIn("FUN_0001dcb8", manifest + source)


if __name__ == "__main__":
    unittest.main()
