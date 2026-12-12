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
IRQ_EXTENT = (0x10220, 0x102E8)
SETTER_EXTENT = (0x1AB50, 0x1AB56)
PING_PONG_EXTENT = (0x1A50, 0x1B26)
CHANNEL_SETUP_EXTENT = (0xDAE4, 0xDE9C)
HELPERS = {0x1ABF8, 0x1AC06, 0x1AC14}
CALLBACK_POINTERS = {0x1CF5: 0x1CF4, 0x18D47: 0x18D46}


def disassemble(start, stop):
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


def instructions(start, stop):
    result = {}
    pattern = re.compile(
        r"\s*([0-9a-fA-F]+):\s+((?:[0-9a-fA-F]{2,8}\s+)+)"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*)$"
    )
    for line in disassemble(start, stop).splitlines():
        match = pattern.match(line)
        if match:
            result[int(match.group(1), 16)] = (
                match.group(2).strip(),
                match.group(3).lower(),
                match.group(4).strip().lower(),
            )
    return result


class DmaCallbackTargetsFromIrqDispatchRound224Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.irq = instructions(*IRQ_EXTENT)
        cls.ping_pong = instructions(*PING_PONG_EXTENT)
        cls.channel_setup = instructions(*CHANNEL_SETUP_EXTENT)
        with MANIFEST.open(newline="") as stream:
            cls.manifest = {
                int(row["address"], 16): row for row in csv.DictReader(stream)
            }

    def word(self, address):
        return struct.unpack_from("<I", self.image, address)[0]

    def assert_instruction(self, listing, address, mnemonic, operands_prefix):
        self.assertEqual(listing[address][1], mnemonic)
        self.assertTrue(
            listing[address][2].startswith(operands_prefix),
            (hex(address), listing[address][2], operands_prefix),
        )

    def test_pinned_image_and_bounded_dma_irq_extent(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(len(self.image), 153296)
        row = self.manifest[IRQ_EXTENT[0]]
        self.assertEqual(row["name"], "DMA_IRQHandle")
        self.assertEqual(int(row["size_bytes"]), IRQ_EXTENT[1] - IRQ_EXTENT[0])
        self.assertEqual(row["decompile_status"], "ok")

    def test_irq_dispatch_loads_registered_callback_before_three_blx_sites(self):
        expected = {
            0x10288: ("r5", b"\xa8\x47"),
            0x102B6: ("r9", b"\xc8\x47"),
            0x102E4: ("r9", b"\xc8\x47"),
        }
        for address, (register, raw) in expected.items():
            with self.subTest(address=hex(address)):
                self.assertEqual(self.image[address : address + 2], raw)
                self.assert_instruction(self.irq, address, "blx", register)
        self.assert_instruction(self.irq, 0x1027C, "ldr", "r5, [r4, #0]")
        self.assert_instruction(self.irq, 0x102A4, "ldr.w", "r9, [r4]")
        self.assert_instruction(self.irq, 0x102D2, "ldr.w", "r9, [r4]")
        self.assert_instruction(self.irq, 0x10236, "ldr.w", "r4, [r6], #4")
        self.assert_instruction(self.irq, 0x1028C, "cmp", "r7, #23")
        self.assert_instruction(self.irq, 0x10230, "ldr", "r6, [pc, #180]")
        self.assertEqual(self.word(0x102E8), 0x20007900)

    def test_known_setter_calls_resolve_to_non_inputmux_callbacks(self):
        self.assert_instruction(
            self.ping_pong, 0x1AEC, "ldr", "r1, [pc, #72]"
        )
        self.assert_instruction(self.ping_pong, 0x1AF4, "bl", "0x1ab50")
        self.assertEqual(self.word(0x1B38), 0x1CF5)
        self.assert_instruction(
            self.channel_setup, 0xDBB6, "ldr", "r1, [pc, #296]"
        )
        self.assert_instruction(self.channel_setup, 0xDBBA, "bl", "0x1ab50")
        self.assertEqual(self.word(0xDCE0), 0x18D47)
        self.assertEqual(set(CALLBACK_POINTERS), {self.word(0x1B38), self.word(0xDCE0)})
        self.assertTrue({entry & ~1 for entry in CALLBACK_POINTERS}.isdisjoint(HELPERS))
        self.assertEqual(self.manifest[0x18D46]["name"], "handle_dma_event_extract_bit_and_notify")
        self.assertEqual(int(self.manifest[0x18D46]["size_bytes"]), 72)
        self.assertEqual(self.manifest[0x1CF4]["name"], "dma_callback_give_semaphore_when_r2_nonzero")
        self.assertEqual(int(self.manifest[0x1CF4]["size_bytes"]), 16)

    def test_dma_set_callback_stores_pointer_and_user_data_at_handle_start(self):
        setter = instructions(*SETTER_EXTENT)
        self.assert_instruction(setter, 0x1AB50, "strd", "r1, r2, [r0]")
        self.assert_instruction(setter, 0x1AB54, "bx", "lr")

    def test_scope_does_not_claim_complete_mutable_callback_table_census(self):
        self.assertTrue(HELPERS.isdisjoint({entry & ~1 for entry in CALLBACK_POINTERS}))
        # These two bounded direct setup paths do not rule out other computed,
        # indirect, or runtime-mutated writes to DMA handle callback slots.


if __name__ == "__main__":
    unittest.main()
