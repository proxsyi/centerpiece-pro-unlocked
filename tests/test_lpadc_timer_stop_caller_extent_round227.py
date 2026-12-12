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
SOURCE = ROOT / "src/module_00018000_00019fff.c"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
FUNCTION_NAME = "process_lpadc_conversion_result_and_signal_completion"


def decode(image_path):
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
            str(image_path),
        ],
        text=True,
    )
    pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2,8}\s+)+)"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*)$"
    )
    instructions = {}
    for line in output.splitlines():
        match = pattern.match(line)
        if match:
            address = int(match.group(1), 16)
            encoded = match.group(2).split()
            instructions[address] = (
                sum(len(token) // 2 for token in encoded),
                match.group(3).lower(),
                match.group(4).strip().lower(),
            )
    return instructions


def manifest_rows():
    with MANIFEST.open(newline="") as stream:
        return [
            {
                "start": int(row["address"], 0),
                "end": int(row["address"], 0) + int(row["size_bytes"], 0),
                "name": row["name"],
                "status": row["decompile_status"],
            }
            for row in csv.DictReader(stream)
        ]


class LpadcTimerStopCallerExtentRound227Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.instructions = decode(FIRMWARE)
        cls.rows = manifest_rows()
        cls.source = SOURCE.read_text()

    def instruction(self, address):
        return self.instructions[address]

    def owners(self, address):
        return [row for row in self.rows if row["start"] <= address < row["end"]]

    def assert_instruction(self, address, mnemonic, operands_prefix, size):
        actual = self.instruction(address)
        self.assertEqual(actual[0], size, hex(address))
        self.assertEqual(actual[1], mnemonic, hex(address))
        self.assertTrue(
            actual[2].startswith(operands_prefix),
            f"{address:#x}: expected {mnemonic} {operands_prefix!r}, got {actual[2]!r}",
        )

    def test_timer_stop_call_and_exclusive_tail_belong_to_lpadc_entry(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(len(self.image), 153296)

        entry = next(row for row in self.rows if row["start"] == 0x18B1E)
        self.assertEqual(
            entry,
            {
                "start": 0x18B1E,
                "end": 0x18C02,
                "name": FUNCTION_NAME,
                "status": "raw-reconstructed",
            },
        )
        self.assertEqual(
            next(row for row in self.rows if row["start"] == 0x18C06),
            {
                "start": 0x18C06,
                "end": 0x18C06 + 122,
                "name": "mcux_lpc_syscon_clock_control_get_subsys_rate",
                "status": "ok",
            },
        )
        self.assertEqual(self.owners(0x18BF4), [entry])
        zero_leaf = next(row for row in self.rows if row["start"] == 0x18C02)
        self.assertEqual(
            zero_leaf,
            {
                "start": 0x18C02,
                "end": 0x18C06,
                "name": "return_zero_0x18c02",
                "status": "raw-reconstructed",
            },
        )
        self.assertEqual(self.owners(0x18C02), [zero_leaf])
        self.assertEqual(self.owners(0x18C05), [zero_leaf])

        self.assert_instruction(0x18B9C, "beq.n", "0x18bea", 2)
        self.assert_instruction(0x18BA8, "bls.n", "0x18bea", 2)
        self.assert_instruction(0x18BEA, "ldr.w", "r3, [r4, #144]", 4)
        self.assert_instruction(0x18BEE, "cbz", "r3, 0x18bf8", 2)
        self.assert_instruction(0x18BF0, "add.w", "r0, r4, #16", 4)
        self.assert_instruction(0x18BF4, "bl", "0x1d952", 4)
        self.assert_instruction(0x18BF8, "add.w", "r0, r4, #96", 4)
        self.assert_instruction(0x18BFC, "bl", "0x14098", 4)
        self.assert_instruction(0x18C00, "b.n", "0x18be6", 2)
        self.assert_instruction(0x18BD4, "ldaex", "r3, [r0]", 4)
        self.assert_instruction(0x18BD8, "subs", "r2, r3, #1", 2)
        self.assert_instruction(0x18BDA, "stlex", "r1, r2, [r0]", 4)
        self.assert_instruction(0x18BDE, "cmp", "r1, #0", 2)
        self.assert_instruction(0x18BE0, "bne.n", "0x18bd4", 2)
        self.assert_instruction(0x18BE2, "cmp", "r3, #1", 2)
        self.assert_instruction(0x18BE4, "bgt.n", "0x18bce", 2)
        self.assertEqual(
            self.image[0x18BD4:0x18BE6],
            bytes.fromhex("d0 e8 ef 3f 5a 1e c0 e8 e1 2f 00 29 f8 d1 "
                           "01 2b f3 dc"),
        )
        self.assertEqual(
            self.image[0x18BEA:0x18C02],
            bytes.fromhex("d4 f8 90 30 1b b1 04 f1 10 00 04 f0 ad fe "
                           "04 f1 60 00 fb f7 4c fa f1 e7"),
        )

        direct_timer_stop_calls = [
            address
            for address, (_, mnemonic, operands) in self.instructions.items()
            if mnemonic in ("bl", "bl.w") and operands.startswith("0x1d952")
        ]
        self.assertEqual(direct_timer_stop_calls, [0x18BF4])
        self.assertEqual(struct.unpack_from("<I", self.image, 0x223BC)[0], 0x18C03)
        self.assertEqual(self.image[0x18C02:0x18C06], bytes.fromhex("00 20 70 47"))

        source_entry = self.source.split(" * address:  0x00018b1e", 1)[1].split(
            " * address:  0x00018c06", 1
        )[0]
        self.assertIn("* size:     228 bytes", source_entry)
        self.assertIn("* status:   raw-reconstructed", source_entry)
        self.assertIn("exclusive_decrement_word_and_return_previous", source_entry)
        self.assertIn("if ((int)uVar3 > 1)", source_entry)
        self.assertNotIn("__LDREXW", source_entry)
        self.assertNotIn("__STREXW", source_entry)
        self.assertIn("z_impl_k_timer_stop(iVar5 + 0x10);", source_entry)
        self.assertNotIn("halt_baddata", source_entry)


if __name__ == "__main__":
    unittest.main()
