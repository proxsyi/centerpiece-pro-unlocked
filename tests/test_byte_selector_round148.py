import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x1080C
END = 0x1081A
NAME = "is_0x130010f6_byte_equal_to_3"
OLD_NAME = "FUN_0001080c"
DIRECT_CALLS = [0x10852, 0x10886, 0x108C8, 0x108EC, 0x10912, 0x1093A, 0x10960]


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


def call_sites(output, target):
    return [
        int(match.group(1), 16)
        for line in output.splitlines()
        if (match := re.match(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{target:x}\b", line
        ))
    ]


class ByteSelectorRound148Tests(unittest.TestCase):
    def test_manifest_and_source_name_match_the_byte_predicate(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next source header not found")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertIsNotNone(re.search(
            rf"bool {NAME}\(void\).*?return \*\(unsigned char \*\)0x130010f6 == 3;",
            entry, re.S,
        ))
        self.assertNotIn(OLD_NAME, source)
        self.assertEqual(source.count(f"{NAME}()"), 5)

    def test_raw_body_is_exactly_fourteen_bytes_and_returns_byte_equals_three(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[ADDRESS:END], bytes.fromhex("034b93f8f600c31e584258417047"))
        raw = objdump(ADDRESS, END + 2)
        for fragment in (
            "ldr\tr3, [pc, #12]", "ldrb.w\tr0, [r3, #246]",
            "subs\tr3, r0, #3", "negs\tr0, r3", "adcs\tr0, r3", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_all_direct_calls_and_raw_gap_callers_are_mapped(self):
        image = FIRMWARE.read_bytes()
        output = objdump()
        self.assertEqual(call_sites(output, ADDRESS), DIRECT_CALLS)
        self.assertEqual(call_sites(output, 0x10934), [0x1AF24, 0x1AF3A])
        self.assertEqual(call_sites(output, 0x1095C), [0x5868])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        for site, expected in zip(DIRECT_CALLS[:5], (
            "dispatch_fixed_handler_or_vtable_slot_0x08_by_flag3", "dispatch_fixed_handler_or_vtable_slot_0x0c_by_flag3", "dispatch_vtable_slot_0x24_or_0x30_by_flag3", "dispatch_vtable_slot_0x28_or_0x34_by_flag3", "dispatch_vtable_slot_0x2c_or_0x38_by_flag3"
        )):
            owners = [row for row in rows if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])]
            self.assertEqual([row["name"] for row in owners], [expected])
        for site in DIRECT_CALLS[5:]:
            self.assertFalse([
                row for row in rows
                if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
            ], f"{site:#x} remains outside current source/manifest coverage")

        # Entry and pool boundaries for the two raw owners inside the manifest gap.
        self.assertTrue(0x10934 <= DIRECT_CALLS[5] < 0x10958)
        self.assertTrue(0x1095C <= DIRECT_CALLS[6] < 0x10984)
        self.assertEqual(image[0x10934:0x10938], bytes.fromhex("70b51d46"))
        self.assertEqual(image[0x10958:0x1095C], bytes.fromhex("00100013"))
        self.assertEqual(image[0x1095C:0x10960], bytes.fromhex("10b50446"))
        self.assertEqual(image[0x10984:0x10988], bytes.fromhex("00100013"))
        wrapper_10934 = objdump(0x10934, 0x10958)
        self.assertIn("push" + chr(9) + "{r4, r5, r6, lr}", wrapper_10934)
        self.assertIn("bl" + chr(9) + "0x1080c", wrapper_10934)
        self.assertIn("bx" + chr(9) + "ip", wrapper_10934)
        self.assertIn("b.n" + chr(9) + "0x10948", wrapper_10934)
        wrapper_1095c = objdump(0x1095C, 0x10984)
        self.assertIn("push" + chr(9) + "{r4, lr}", wrapper_1095c)
        self.assertIn("bl" + chr(9) + "0x1080c", wrapper_1095c)
        self.assertIn("blx" + chr(9) + "r3", wrapper_1095c)
        self.assertIn("pop" + chr(9) + "{r4, pc}", wrapper_1095c)
        self.assertIn("b.w" + chr(9) + "0x1af10", wrapper_1095c)
        caller_1af10 = objdump(0x1AF10, 0x1AF54)
        self.assertIn("push" + chr(9) + "{r4, r5, r6, r7, lr}", caller_1af10)
        self.assertIn("pop" + chr(9) + "{r4, r5, r6, r7, pc}", caller_1af10)
        caller_5828 = objdump(0x5828, 0x58D4)
        self.assertIn("push" + chr(9) + "{r4, r5, lr}", caller_5828)
        self.assertIn("bl" + chr(9) + "0x1095c", caller_5828)


if __name__ == "__main__":
    unittest.main()
