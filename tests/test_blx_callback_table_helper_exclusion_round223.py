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
FUNCTION_START = 0x3324
FUNCTION_SIZE = 294
FUNCTION_STOP = FUNCTION_START + FUNCTION_SIZE
BLX_SITES = (
    0x3340,
    0x3364,
    0x3378,
    0x338C,
    0x339E,
    0x33B6,
    0x33C8,
    0x33DA,
    0x33EC,
    0x3402,
    0x3418,
    0x342E,
)
LITERAL_WORDS = {
    0x344C: 0x0001E230,
    0x3450: 0x0001E248,
    0x3454: 0x00020001,
}
OBJECT_WORDS = {
    0x1E238: 0x00022464,
    0x1E240: 0x200077F0,
    0x1E250: 0x00022464,
    0x1E258: 0x200077FC,
}
CALLBACK_WORDS = {
    0x22464: 0x00019067,
    0x22470: 0x0001915B,
    0x22474: 0x0001916D,
}
TARGET_ENTRIES = {
    0x19066: ("configure_usb_endpoint_control_bits_by_flags", 192),
    0x1915A: ("store_u32_to_indexed_table_slot_0x880", 18),
    0x1916C: ("store_u32_to_indexed_table_slot_0x8a0", 18),
}
HELPERS = {0x1ABF8, 0x1AC06, 0x1AC14}
DIRECT_HELPER_CALLER_EXTENTS = (
    (0x31E0, 0x3260),
    (0x6154, 0x63CC),
    (0xD140, 0xD1BA),
    (0xD998, 0xD9E2),
    (0xDAE4, 0xDE9C),
)


def objdump(start, stop):
    return subprocess.check_output(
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
            f"--start-address={start:#x}",
            f"--stop-address={stop:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


def instruction_map(listing):
    result = {}
    pattern = re.compile(
        r"\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2,8}\s+)+)"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*)$"
    )
    for line in listing.splitlines():
        match = pattern.match(line)
        if match:
            result[int(match.group(1), 16)] = (
                match.group(2).strip(),
                match.group(3).lower(),
                match.group(4).strip().lower(),
            )
    return result


class BlxCallbackTableHelperExclusionRound223Tests(unittest.TestCase):
    def test_bounded_indirect_call_sites_match_the_candidate_extent(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(len(image), 153296)

        with MANIFEST.open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next(item for item in rows if int(item["address"], 16) == FUNCTION_START)
        self.assertEqual(row["name"], "configure_clock_and_pinmux_for_two_peripherals")
        self.assertEqual(int(row["size_bytes"]), FUNCTION_SIZE)
        self.assertEqual(row["decompile_status"], "ok")

        instructions = instruction_map(objdump(FUNCTION_START, FUNCTION_STOP))
        sites = tuple(
            address
            for address, (_, mnemonic, operands) in sorted(instructions.items())
            if mnemonic == "blx" and operands == "r3"
        )
        self.assertEqual(sites, BLX_SITES)
        for address in BLX_SITES:
            with self.subTest(site=hex(address)):
                self.assertEqual(image[address : address + 2], b"\x98\x47")
                self.assertEqual(instructions[address][1:], ("blx", "r3"))

        self.assertEqual(instructions[0x33E6][1:], ("ldrpl", "r3, [r6, #16]"))
        self.assertEqual(instructions[0x33E8][1:], ("ldrmi", "r3, [r6, #12]"))

    def test_referenced_callback_words_resolve_away_from_inputmux_helpers(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        for offset, expected in {**LITERAL_WORDS, **OBJECT_WORDS, **CALLBACK_WORDS}.items():
            with self.subTest(offset=hex(offset)):
                word = struct.unpack_from("<I", image, offset)[0]
                self.assertEqual(word, expected)

        entry_targets = {value & ~1 for value in CALLBACK_WORDS.values()}
        self.assertEqual(entry_targets, set(TARGET_ENTRIES))
        self.assertTrue(entry_targets.isdisjoint(HELPERS))

        with MANIFEST.open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        for address, (expected_name, expected_size) in TARGET_ENTRIES.items():
            with self.subTest(target=hex(address)):
                row = next(item for item in rows if int(item["address"], 16) == address)
                self.assertEqual(row["name"], expected_name)
                self.assertEqual(int(row["size_bytes"]), expected_size)
                self.assertEqual(row["decompile_status"], "ok")

        # This only characterizes one referenced callback object/caller, not all
        # register-indirect transfers or runtime table contents.

    def test_bounded_direct_helper_callers_have_no_blx_decodings(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        for start, stop in DIRECT_HELPER_CALLER_EXTENTS:
            with self.subTest(extent=(hex(start), hex(stop))):
                instructions = instruction_map(objdump(start, stop))
                sites = tuple(
                    address
                    for address, (_, mnemonic, _) in sorted(instructions.items())
                    if mnemonic == "blx"
                )
                self.assertEqual(sites, ())


if __name__ == "__main__":
    unittest.main()
