import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(FIRMWARE),
        ],
        text=True,
    )


def full_candidate_listing():
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE),
        ],
        text=True,
    )


def manifest_entries():
    with MANIFEST.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    return [(int(row["address"], 16), int(row["size_bytes"]), row["name"])
            for row in rows]


class PintCallbackTableInitRound219Tests(unittest.TestCase):
    def assert_candidate_hash(self):
        self.assertEqual(hashlib.sha256(FIRMWARE.read_bytes()).hexdigest(), IMAGE_SHA256)

    def test_callback_table_literal_words_resolve_to_two_pools_each(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        expected = {
            0x200079D8: [0x10378, 0x103CC],
            0x200079B8: [0x10380, 0x103C8],
        }
        for value, offsets in expected.items():
            with self.subTest(value=hex(value)):
                needle = struct.pack("<I", value)
                occurrences = [
                    offset for offset in range(len(image))
                    if image.startswith(needle, offset)
                ]
                self.assertEqual(occurrences, offsets)
                self.assertEqual(
                    [struct.unpack_from("<I", image, offset)[0] for offset in offsets],
                    [value, value],
                )

        reset = disassemble(0x10318, 0x10378)
        self.assertRegex(reset, r"10326:\s+4b14\s+ldr\s+r3, \[pc, #80\].*@ \(0x10378\)")
        self.assertRegex(reset, r"1036e:\s+4804\s+ldr\s+r0, \[pc, #16\].*@ \(0x10380\)")
        helper = disassemble(0x10384, 0x103c6)
        self.assertRegex(helper, r"1038e:\s+4d0e\s+ldreq\s+r5, \[pc, #56\].*@ \(0x103c8\)")
        self.assertRegex(helper, r"10390:\s+4d0e\s+ldrne\s+r5, \[pc, #56\].*@ \(0x103cc\)")

    def test_nonsecure_base_path_zero_fills_32_bytes_at_its_table(self):
        self.assert_candidate_hash()
        reset = disassemble(0x10318, 0x10378)
        self.assertRegex(reset, r"10318:.*cmp\.w\s+r0, #1073758208\s+@ 0x40004000")
        self.assertRegex(reset, r"10320:\s+d023\s+beq\.n\s+0x1036a")
        self.assertRegex(reset, r"1036a:\s+2100\s+movs\s+r1, #0")
        self.assertRegex(reset, r"1036c:\s+2220\s+movs\s+r2, #32")
        self.assertRegex(reset, r"10370:\s+f00d fdb1\s+bl\s+0x1ded6")

        fill = disassemble(0x1ded6, 0x1dee6)
        for pattern in (
            r"1ded6:\s+4402\s+add\s+r2, r0",
            r"1ded8:\s+4603\s+mov\s+r3, r0",
            r"1deda:\s+4293\s+cmp\s+r3, r2",
            r"1dee0:\s+f803 1b01\s+strb\.w\s+r1, \[r3\], #1",
            r"1dee4:\s+e7f9\s+b\.n\s+0x1deda",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(fill, pattern)

    def test_other_base_path_emits_doubleword_store_after_zero_setup(self):
        self.assert_candidate_hash()
        reset = disassemble(0x10318, 0x10378)
        expected = (
            r"10322:\s+2200\s+movs\s+r2, #0",
            r"10324:\s+2102\s+movs\s+r1, #2",
            r"10326:\s+4b14\s+ldr\s+r3, \[pc, #80\].*@ \(0x10378\)",
            r"10328:\s+e9c3 2200\s+strd\s+r2, r2, \[r3\]",
        )
        for pattern in expected:
            with self.subTest(pattern=pattern):
                self.assertRegex(reset, pattern)

    def test_only_bounded_transfer_is_a_confirmed_caller_extent(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        transfers = [
            line.strip()
            for line in full_candidate_listing().splitlines()
            if re.search(r"\b(?:bl|b\.w)\s+0x10318\b", line)
        ]
        self.assertEqual(len(transfers), 2)
        self.assertRegex(transfers[0], r"c70e:\s+f003 fe03\s+bl\s+0x10318")
        self.assertRegex(transfers[1], r"d0f6:\s+f003 f90f\s+bl\s+0x10318")

        bounded = disassemble(0xc620, 0xc718)
        self.assertRegex(bounded, r"c70a:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000")
        self.assertRegex(bounded, r"c70e:\s+f003 fe03\s+bl\s+0x10318")
        gap_site = disassemble(0xd0f2, 0xd0fa)
        self.assertRegex(gap_site, r"d0f2:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000")
        self.assertRegex(gap_site, r"d0f6:\s+f003 f90f\s+bl\s+0x10318")

        entries = manifest_entries()
        containing = [
            (start, size, name) for start, size, name in entries
            if start <= 0xc70e < start + size
        ]
        self.assertEqual(containing, [(0xc620, 248, "configure_clocks_usbhs0_and_sctimer")])
        gap_neighbors = [entry for entry in entries if 0xd044 <= entry[0] <= 0xd10c]
        self.assertEqual(
            gap_neighbors,
            [(0xd044, 38, "enqueue_request_record"),
             (0xd10c, 48, "configure_pin_and_invoke_handler_if_armed")],
        )
        self.assertGreater(0xd0f6, 0xd044 + 38)
        self.assertLess(0xd0f6, 0xd10c)


if __name__ == "__main__":
    unittest.main()
