import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x1ABE2
END = 0x1ABF8
NAME = "write_1u_shifted_by_r1_to_offset_0x24_when_base_bit_clear_and_offset_bit_set_return_base"
OLD_NAME = "FUN_0001abe2"
CALLER = 0xD10C
CALLER_END = 0xD13C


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


def bounded_entry(source, address):
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        raise AssertionError(f"next source header not found after {address:#x}")
    return source[start + 1:start + 1 + next_header.start()]


def c_model(base, destination, register_count):
    shift = register_count & 0xFF
    mask = (1 << shift) if shift < 32 else 0
    if (base & mask) == 0 and (destination & mask) != 0:
        return mask
    return destination


def arm_model(base, destination, register_count):
    mask = 1
    for _ in range(register_count & 0xFF):
        mask = (mask << 1) & 0xFFFFFFFF
    if (base & mask) == 0 and (destination & mask) != 0:
        return mask
    return destination


class MaskRegisterWriteRound157Tests(unittest.TestCase):
    def test_manifest_and_source_match_the_two_register_returning_helper(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 22))

        source_path = ROOT / "src/module_0001a000_0001bfff.c"
        source = source_path.read_text()
        entry = bounded_entry(source, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"uint\s+{NAME}\(uint \*param_1,uint param_2\)")
        self.assertIn("uVar1 = ((param_2 & 0xffU) < 32U) ? (1U << (param_2 & 0xffU)) : 0U;", entry)
        self.assertIn("if (((*param_1 & uVar1) == 0) && ((uVar1 & param_1[9]) != 0))", entry)
        self.assertIn("param_1[9] = uVar1;", entry)
        self.assertIn("return (uint)param_1;", entry)
        self.assertNotIn(OLD_NAME, source)

    def test_raw_target_extent_and_conditional_word_store(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("0123026803fa01f10a42436a02d1194218bf41627047"),
        )
        raw = objdump(ADDRESS, END)
        for fragment in (
            "movs\tr3, #1", "ldr\tr2, [r0, #0]", "lsl.w\tr1, r3, r1",
            "tst\tr2, r1", "ldr\tr3, [r0, #36]", "bne.n\t0x1abf6",
            "tst\tr1, r3", "strne\tr1, [r0, #36]", "bx\tlr",
        ):
            self.assertIn(fragment, raw)

    def test_register_shift_translation_covers_all_low_byte_counts(self):
        source = (ROOT / "src/module_0001a000_0001bfff.c").read_text()
        entry = bounded_entry(source, ADDRESS)
        self.assertIn(
            "((param_2 & 0xffU) < 32U) ? (1U << (param_2 & 0xffU)) : 0U",
            entry,
        )

        edge_masks = (0, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF)
        for count in range(256):
            mask = 1
            for _ in range(count & 0xFF):
                mask = (mask << 1) & 0xFFFFFFFF
            values = set(edge_masks) | {mask, (~mask) & 0xFFFFFFFF}
            for base in values:
                for destination in values:
                    self.assertEqual(
                        c_model(base, destination, count),
                        arm_model(base, destination, count),
                        f"base={base:#010x}, destination={destination:#010x}, count={count}",
                    )

    def test_only_raw_caller_supplies_base_and_byte_index_and_ignores_return(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["d116"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual(int(owners[0]["address"], 16), CALLER)

        image = FIRMWARE.read_bytes()
        self.assertEqual(image[CALLER:CALLER + 14], bytes.fromhex("10b5044601784ff040200df064fd"))
        caller_raw = objdump(CALLER, CALLER_END)
        self.assertIn("ldrb\tr1, [r0, #0]", caller_raw)
        self.assertIn("mov.w\tr0, #1073758208", caller_raw)
        self.assertIn("bl\t0x1abe2", caller_raw)
        self.assertIn("ldrb\tr0, [r2, #8]", caller_raw)

        caller_source = (ROOT / "src/module_0000c000_0000dfff.c").read_text()
        caller_entry = bounded_entry(caller_source, CALLER)
        self.assertIn(f"{NAME}((uint *)0x40004000,*param_1);", caller_entry)
        self.assertNotIn(OLD_NAME, (ROOT / "src/module_0001a000_0001bfff.c").read_text())


if __name__ == "__main__":
    unittest.main()
