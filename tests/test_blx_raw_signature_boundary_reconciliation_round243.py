import collections
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
EXPECTED_NONSTART_SIGNATURES = [
    0x0B08,
    0x13BA,
    0x18FA,
    0x3326,
    0x343E,
    0x36D6,
    0x4CAA,
    0x6F6E,
    0x772E,
    0x7996,
    0x88A4,
    0x88DE,
    0x8CB0,
    0x8D40,
    0x8D52,
    0x9566,
    0xA286,
    0xA2C2,
    0xA542,
    0xB916,
    0xDA4E,
    0x111FE,
    0x125E6,
    0x12D6E,
    0x14D7C,
    0x14DBC,
    0x17F84,
    0x19010,
    0x1AD06,
    0x1B484,
]
EXPECTED_RAW_REGISTER_COUNTS = {
    0: 1,
    2: 3,
    3: 162,
    4: 11,
    5: 20,
    6: 11,
    7: 8,
    8: 3,
    9: 4,
    10: 2,
    11: 1,
    13: 1,
    14: 29,
}
EXPECTED_OBJDUMP_OPERAND_COUNTS = {
    "r2": 3,
    "r3": 162,
    "r4": 11,
    "r5": 20,
    "r6": 11,
    "r7": 8,
    "r8": 3,
    "r9": 4,
    "sl": 2,
    "fp": 1,
    "sp": 1,
}


def full_disassembly():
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
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class BlxRawSignatureBoundaryReconciliationRound243Tests(unittest.TestCase):
    def test_extra_halfword_signatures_are_wide_instruction_second_halves(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        helper_bytes = {
            0x1ABF8: bytes.fromhex("4ff080434ff40062c3f820227047"),
            0x1AC06: bytes.fromhex("c2f3130300eb8100120d83507047"),
            0x1AC14: bytes.fromhex("4ff080434ff40062c3f840227047"),
        }
        for address, expected in helper_bytes.items():
            with self.subTest(helper=hex(address)):
                self.assertEqual(image[address : address + len(expected)], expected)

        helper_pointer_words = (0x1ABF8, 0x1ABF9, 0x1AC06, 0x1AC07, 0x1AC14, 0x1AC15)
        for target in helper_pointer_words:
            encoded = struct.pack("<I", target)
            self.assertFalse(
                any(image[offset : offset + 4] == encoded for offset in range(len(image) - 3)),
                msg=f"unexpected exact pointer word for {target:#x}",
            )

        raw_sites = {}
        raw_counts = collections.Counter()
        for offset in range(0, len(image) - 1, 2):
            halfword = struct.unpack_from("<H", image, offset)[0]
            if halfword & 0xFF87 == 0x4780:
                register = (halfword >> 3) & 0xF
                raw_sites[offset] = (register, halfword)
                raw_counts[register] += 1
        self.assertEqual(dict(sorted(raw_counts.items())), EXPECTED_RAW_REGISTER_COUNTS)
        self.assertEqual(sum(raw_counts.values()), 256)

        instructions = {}
        operands = collections.Counter()
        blx_sites = set()
        encoding_re = re.compile(r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{4}\s+){1,2})")
        blx_re = re.compile(r"\bblx\s+(r\d+|sl|fp|ip|sp|lr)\b")
        for line in full_disassembly().splitlines():
            match = encoding_re.match(line)
            if match is None:
                continue
            address = int(match.group(1), 16)
            encodings = tuple(re.findall(r"[0-9a-f]{4}", match.group(2)))
            instructions[address] = (encodings, line)
            operand_match = blx_re.search(line)
            if operand_match:
                blx_sites.add(address)
                operands[operand_match.group(1)] += 1

        self.assertEqual(dict(sorted(operands.items())), EXPECTED_OBJDUMP_OPERAND_COUNTS)
        self.assertEqual(len(blx_sites), 226)
        nonstart_signatures = sorted(set(raw_sites) - blx_sites)
        self.assertEqual(nonstart_signatures, EXPECTED_NONSTART_SIGNATURES)
        self.assertEqual(len(nonstart_signatures), 30)

        for address in nonstart_signatures:
            with self.subTest(candidate_signature=hex(address)):
                self.assertNotIn(address, instructions)
                previous = instructions.get(address - 2)
                if previous is None:
                    self.fail(f"no decoded instruction begins at {address - 2:#x}")
                encodings, _line = previous
                self.assertEqual(len(encodings), 2)
                self.assertEqual(int(encodings[1], 16), raw_sites[address][1])


if __name__ == "__main__":
    unittest.main()
