import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
NAME = "call_0x1defe_and_increment_u32_at_r1_if_nonnegative_return_status"
DIRECT_CALLS = [
    0x155FE,
    0x15734,
    0x157EA,
    0x15884,
    0x1589E,
    0x158B6,
    0x158E6,
    0x1592E,
    0x159B0,
    0x1DE4C,
]


def objdump(start=None, end=None):
    command = [
        "arm-none-eabi-objdump",
        "-D",
        "-b",
        "binary",
        "-m",
        "arm",
        "-M",
        "force-thumb",
        "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if end is not None:
        command.append(f"--stop-address={end:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


def call_arguments(source, symbol):
    calls = []
    pattern = re.compile(rf"\b{re.escape(symbol)}\s*\(")
    for match in pattern.finditer(source):
        prefix = source[max(0, match.start() - 80):match.start()]
        if re.search(r"\b(?:int|void|uint|undefined4)\s+$", prefix):
            continue
        depth = 1
        index = match.end()
        while index < len(source) and depth:
            if source[index] == "(":
                depth += 1
            elif source[index] == ")":
                depth -= 1
            index += 1
        if depth == 0:
            calls.append(source[match.end():index - 1])
    return calls


def top_level_arg_count(arguments):
    depth = 0
    commas = 0
    for char in arguments:
        if char in "([{":
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif char == "," and depth == 0:
            commas += 1
    return 0 if not arguments.strip() else commas + 1


class CallbackStatusCounterRound140Tests(unittest.TestCase):
    def test_raw_wrapper_calls_target_and_increments_counter_only_for_nonnegative_status(self):
        raw = objdump(0x1DDE8, 0x1DDFC)
        self.assertRegex(raw, r"1dde8:\s+b510\s+push\s+\{r4, lr\}")
        self.assertRegex(raw, r"1ddea:\s+460c\s+mov\s+r4, r1")
        self.assertRegex(raw, r"1ddec:\s+f000 f887\s+bl\s+0x1defe")
        self.assertRegex(raw, r"1ddf0:\s+2800\s+cmp\s+r0, #0")
        self.assertRegex(raw, r"1ddf2:\s+bfa2\s+ittt\s+ge")
        self.assertRegex(raw, r"1ddf4:\s+6823\s+ldrge\s+r3, \[r4, #0\]")
        self.assertRegex(raw, r"1ddf6:\s+3301\s+addge\s+r3, #1")
        self.assertRegex(raw, r"1ddf8:\s+6023\s+strge\s+r3, \[r4, #0\]")
        self.assertRegex(raw, r"1ddfa:\s+bd10\s+pop\s+\{r4, pc\}")

    def test_manifest_and_source_match_the_twenty_byte_entry(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = {row["address"]: row for row in csv.DictReader(stream)}
        self.assertEqual(rows["0x0001dde8"]["name"], NAME)
        self.assertEqual(int(rows["0x0001dde8"]["size_bytes"]), 20)
        self.assertEqual(rows["0x0001dde8"]["decompile_status"], "ok")

        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        start = source.index("address:  0x0001dde8")
        end = source.index("address:  0x0001ddfc", start)
        entry = source[start:end]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"int\s+{NAME}\(void \*param_1,\s*int \*param_2\)")
        self.assertIn("iVar1 = atomic_decrement_resource_count_or_initialize((ushort *)param_1);", entry)
        self.assertIn("if (iVar1 >= 0) *param_2 = *param_2 + 1;", entry)
        self.assertIn("return iVar1;", entry)

        target = (ROOT / "src/response_builder.c").read_text()
        self.assertRegex(target, r"int\s+atomic_decrement_resource_count_or_initialize\(ushort \*param_1\)")
        self.assertIn("return (int)uVar3;", target)

    def test_scanner_extent_includes_two_reachable_tail_branches(self):
        raw = objdump(0x159B8, 0x159BC)
        self.assertIn("159b8:", raw)
        self.assertIn("dac2", raw)
        self.assertIn("bge.n", raw)
        self.assertIn("0x15940", raw)
        self.assertIn("159ba:", raw)
        self.assertIn("e7d3", raw)
        self.assertIn("b.n", raw)
        self.assertIn("0x15964", raw)
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = {row["address"]: row for row in csv.DictReader(stream)}
        self.assertEqual(int(rows["0x000155d0"]["size_bytes"]), 0x159BC - 0x155D0)
        self.assertEqual(rows["0x000159bc"]["name"], "compute_double_precision_square_root")
        source = (ROOT / "src/module_00014000_00015fff.c").read_text()
        start = source.index("address:  0x000155d0")
        end = source.index("address:  0x000159bc", start)
        self.assertIn("* size:     1004 bytes", source[start:end])

    def test_all_ten_raw_direct_callers_are_inside_cataloged_entries(self):
        lines = objdump().splitlines()
        callers = [
            int(match.group(1), 16)
            for line in lines
            if (match := re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0x1dde8\b", line, re.I))
        ]
        self.assertEqual(callers, DIRECT_CALLS)
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = [
                (int(row["address"], 16), int(row["address"], 16) + int(row["size_bytes"]), row["name"])
                for row in csv.DictReader(stream)
            ]
        containing_names = []
        for caller in callers:
            matches = [name for start, end, name in rows if start <= caller < end]
            self.assertEqual(len(matches), 1, hex(caller))
            containing_names.append(matches[0])
        self.assertEqual(containing_names.count("scan_input_from_format_string"), 9)
        self.assertEqual(containing_names.count("retry_claim_until_non_retryable_then_release"), 1)

    def test_all_source_calls_match_the_two_register_argument_abi(self):
        source_files = list((ROOT / "src").rglob("*.c"))
        source = "\n".join(path.read_text() for path in source_files)
        calls = call_arguments(source, NAME)
        self.assertEqual(len(calls), 10)
        self.assertTrue(all(top_level_arg_count(call) == 2 for call in calls))
        self.assertNotIn("FUN_0001dde8", source)
        self.assertNotIn("FUN_0001dde8", (ROOT / "MANIFEST.csv").read_text())


if __name__ == "__main__":
    unittest.main()
