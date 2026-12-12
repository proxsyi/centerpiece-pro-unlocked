import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def decode_whole_image(image_path):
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
    decoded = {}
    for line in output.splitlines():
        match = pattern.match(line)
        if match:
            address = int(match.group(1), 16)
            encoded = match.group(2).split()
            decoded[address] = (
                sum(len(group) // 2 for group in encoded),
                match.group(3).lower(),
                match.group(4).strip().lower(),
            )
    return decoded


def read_manifest():
    with MANIFEST.open(newline="") as stream:
        return [
            (
                int(row["address"], 0),
                int(row["address"], 0) + int(row["size_bytes"], 0),
                row["name"],
            )
            for row in csv.DictReader(stream)
        ]


class BlxCallbackSiteProvenanceRound226Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.decoded = decode_whole_image(FIRMWARE)
        cls.manifest = read_manifest()

    def instruction(self, address):
        return self.decoded[address]

    def owners(self, address):
        return [
            (start, end, name)
            for start, end, name in self.manifest
            if start <= address < end
        ]

    def assert_instruction(self, address, mnemonic, operands_prefix, size):
        actual = self.instruction(address)
        self.assertEqual(actual[0], size, hex(address))
        self.assertEqual(actual[1], mnemonic, hex(address))
        self.assertTrue(
            actual[2].startswith(operands_prefix),
            f"{address:#x}: expected {mnemonic} {operands_prefix!r}, got {actual[2]!r}",
        )

    def test_nested_callback_chain_is_dynamic_and_bounded_to_manifest_entries(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(len(self.image), 153296)
        self.assertEqual(
            self.owners(0x1D1E4),
            [(0x1D164, 0x1D1F0, "copy_payload_append_crc16_and_notify")],
        )
        self.assertEqual(
            self.owners(0x1CE20),
            [(0x1CE20, 0x1CE2C, "tailcall_1d164_when_byte12_at_most_1")],
        )
        self.assertEqual(
            self.owners(0x1CE72),
            [(0x1CE2C, 0x1CE88, "route_context_state_callback")],
        )

        self.assert_instruction(0x1CE64, "mov", "r0, r5", 2)
        self.assert_instruction(0x1CE66, "bl", "0x132cc", 4)
        self.assert_instruction(0x1CE6A, "cbz", "r0, 0x1ce76", 2)
        self.assert_instruction(0x1CE6C, "mov", "r0, r5", 2)
        self.assert_instruction(0x1CE72, "b.w", "0x1ce20", 4)
        self.assert_instruction(0x1CE20, "ldrb", "r3, [r0, #12]", 2)
        self.assert_instruction(0x1CE22, "cmp", "r3, #1", 2)
        self.assert_instruction(0x1CE26, "b.w", "0x1d164", 4)
        direct_to_callback_function = [
            (address, mnemonic)
            for address, (_, mnemonic, operands) in self.decoded.items()
            if mnemonic in ("b", "b.n", "b.w", "bl", "bl.w")
            and operands.startswith("0x1d164")
        ]
        self.assertEqual(direct_to_callback_function, [(0x1CE26, "b.w")])

        self.assert_instruction(0x1D1DC, "ldr", "r0, [r4, #0]", 2)
        self.assert_instruction(0x1D1DE, "ldr", "r3, [r0, #8]", 2)
        self.assert_instruction(0x1D1E0, "ldr", "r3, [r3, #28]", 2)
        self.assert_instruction(0x1D1E2, "cbz", "r3, 0x1d1e6", 2)
        self.assert_instruction(0x1D1E4, "blx", "r3", 2)

    def test_timer_stop_callback_load_is_dynamic_and_only_direct_caller_is_bounded(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            self.owners(0x1D962),
            [(0x1D952, 0x1D98C, "z_impl_k_timer_stop")],
        )
        self.assert_instruction(0x1D95C, "ldr", "r3, [r4, #36]", 2)
        self.assert_instruction(0x1D95E, "cbz", "r3, 0x1d964", 2)
        self.assert_instruction(0x1D960, "mov", "r0, r4", 2)
        self.assert_instruction(0x1D962, "blx", "r3", 2)

        direct_calls = [
            address
            for address, (_, mnemonic, operands) in self.decoded.items()
            if mnemonic in ("bl", "bl.w") and operands.startswith("0x1d952")
        ]
        self.assertEqual(direct_calls, [0x18BF4])
        self.assertEqual(
            self.owners(0x18BF4),
            [(0x18B1E, 0x18C02, "process_lpadc_conversion_result_and_signal_completion")],
        )
        self.assert_instruction(0x18BF4, "bl", "0x1d952", 4)


if __name__ == "__main__":
    unittest.main()
