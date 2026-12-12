import csv
import hashlib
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


class BlxFpSlotWriterRound240Tests(unittest.TestCase):
    def test_bounded_pointer_slot_writer_and_indirect_readers(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        with MANIFEST.open(newline="", encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))

        def owners(address):
            return [
                row
                for row in rows
                if int(row["address"], 16)
                <= address
                < int(row["address"], 16) + int(row["size_bytes"])
            ]

        def exact_word_hits(value):
            needle = struct.pack("<I", value)
            return [
                offset
                for offset in range(len(image) - 3)
                if image[offset : offset + 4] == needle
            ]

        slot = 0x20007360
        slot_hits = exact_word_hits(slot)
        self.assertEqual(slot_hits, [0x97A8, 0x98C8, 0x99E4])
        for offset in slot_hits:
            self.assertEqual(struct.unpack_from("<I", image, offset)[0], slot)

        expected_owners = {
            0x9718: ("write_escaped_bytes_to_ring_buffer_and_call_chunk_handler", 0x9704),
            0x9840: ("log_ring_buffer_markers_around_field_serialization", 0x9838),
            0x9998: ("lock_and_evict_mismatched_cached_object", 0x998C),
        }
        for address, (name, start) in expected_owners.items():
            with self.subTest(owner=hex(address)):
                owner = owners(address)
                self.assertEqual(len(owner), 1)
                self.assertEqual(owner[0]["name"], name)
                self.assertEqual(int(owner[0]["address"], 16), start)

        escaped = disassemble(0x9704, 0x97A4)
        for pattern in (
            r"9718:\s+f8df a08c\s+ldr\.w\s+sl, \[pc, #140\].*@ 0x97a8",
            r"9778:\s+f8da 3000\s+ldr\.w\s+r3, \[sl\]",
            r"9784:\s+f8d3 b008\s+ldr\.w\s+fp, \[r3, #8\]",
            r"978e:\s+47d8\s+blx\s+fp",
        ):
            with self.subTest(reader=pattern):
                self.assertRegex(escaped, pattern)

        serializer = disassemble(0x9838, 0x98C8)
        for pattern in (
            r"9840:\s+4e21\s+ldr\s+r6, \[pc, #132\].*@ \(0x98c8\)",
            r"9850:\s+6833\s+ldr\s+r3, \[r6, #0\]",
            r"9856:\s+685c\s+ldr\s+r4, \[r3, #4\]",
            r"985a:\s+47a0\s+blx\s+r4",
            r"9880:\s+6833\s+ldr\s+r3, \[r6, #0\]",
            r"9886:\s+f8d3 8008\s+ldr\.w\s+r8, \[r3, #8\]",
            r"988e:\s+47c0\s+blx\s+r8",
            r"98b0:\s+6833\s+ldr\s+r3, \[r6, #0\]",
            r"98b4:\s+689d\s+ldr\s+r5, \[r3, #8\]",
            r"98ba:\s+47a8\s+blx\s+r5",
        ):
            with self.subTest(serializer=pattern):
                self.assertRegex(serializer, pattern)

        writer = disassemble(0x998C, 0x99E2)
        for pool, expected in (
            (0x99E8, 0x20001524),
            (0x99EC, 0x000256B8),
            (0x99F0, 0x000256CC),
        ):
            self.assertEqual(struct.unpack_from("<I", image, pool)[0], expected)
        self.assertEqual(0x000256CC - 0x000256B8, 0x14)
        for pattern in (
            r"9998:\s+4c12\s+ldr\s+r4, \[pc, #72\].*@ \(0x99e4\)",
            r"99a8:\s+6823\s+ldr\s+r3, \[r4, #0\]",
            r"99ac:\s+781a\s+ldrb\s+r2, \[r3, #0\]",
            r"99b2:\s+691b\s+ldr\s+r3, \[r3, #16\]",
            r"99b8:\s+2300\s+movs\s+r3, #0",
            r"99ba:\s+6023\s+str\s+r3, \[r4, #0\]",
            r"99bc:\s+4b0b\s+ldr\s+r3, \[pc, #44\].*@ \(0x99ec\)",
            r"99be:\s+4a0c\s+ldr\s+r2, \[pc, #48\].*@ \(0x99f0\)",
            r"99c4:\s+7819\s+ldrb\s+r1, \[r3, #0\]",
            r"99ca:\s+6023\s+str\s+r3, \[r4, #0\]",
            r"99cc:\s+68db\s+ldr\s+r3, \[r3, #12\]",
            r"99d0:\s+4798\s+blx\s+r3",
            r"99de:\s+3314\s+adds\s+r3, #20",
        ):
            with self.subTest(writer=pattern):
                self.assertRegex(writer, pattern)

        # This adjacent address is referenced only by a gap decoding. Preserve
        # it as a lead; do not merge it into the owned 0x20007360 slot.
        adjacent_hits = exact_word_hits(0x20007364)
        self.assertEqual(adjacent_hits, [0x9E28])
        self.assertEqual(owners(0x9DD6), [])
        gap = disassemble(0x9DCC, 0x9DE8)
        self.assertRegex(gap, r"9dd6:\s+4f14\s+ldr\s+r7, \[pc, #80\].*@ \(0x9e28\)")
        self.assertRegex(gap, r"9ddc:\s+603b\s+str\s+r3, \[r7, #0\]")
        self.assertRegex(gap, r"9de4:\s+607b\s+str\s+r3, \[r7, #4\]")


if __name__ == "__main__":
    unittest.main()
