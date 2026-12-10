import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x9610
END = 0x961E
NAME = "select_r0_plus_8_if_first_word_is_0x21934_else_zero"
OLD_NAME = "FUN_00009610"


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


class PointerFilterRound147Tests(unittest.TestCase):
    def test_manifest_and_source_name_match_the_raw_pointer_filter(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 14))

        source = (ROOT / "src/module_00008000_00009fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next source header not found")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertTrue(
            re.search(
                rf"int \*\s*{NAME}\(int \*param_1\).*?\*param_1 == DAT_00009620.*?param_1 \+ 2",
                entry,
                re.S,
            )
        )
        self.assertNotIn(OLD_NAME, source)

    def test_raw_body_and_literal_match_exact_comparison_and_return(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("0268034b9a420cbf083000207047"),
        )
        self.assertEqual(int.from_bytes(image[0x9620:0x9624], "little"), 0x21934)
        raw = objdump(ADDRESS, END + 2)
        for fragment in (
            "ldr\tr2, [r0, #0]", "ldr\tr3, [pc, #12]",
            "cmp\tr2, r3", "addeq\tr0, #8", "movne\tr0, #0", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_only_raw_call_is_inside_cataloged_caller_and_passes_r0(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["160be"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual(owners[0]["name"], "notify_highest_eligible_slot_if_record_tag_matches")
        caller = objdump(0x160BC, 0x160D0)
        self.assertIn("push\t{r3, lr}", caller)
        self.assertIn("bl\t0x9610", caller)
        self.assertNotIn("mov\tr0", caller[:caller.index("bl\t0x9610")])

        source = (ROOT / "src/module_00016000_00017fff.c").read_text()
        start = source.index("address:  0x000160bc")
        next_header = source.index("address:  0x000160d0", start)
        caller_source = source[start:next_header]
        self.assertRegex(caller_source, r"notify_highest_eligible_slot_if_record_tag_matches\(int \*param_1\)")
        self.assertIn(f"{NAME}(param_1)", caller_source)
        self.assertNotIn(OLD_NAME, source)


if __name__ == "__main__":
    unittest.main()
