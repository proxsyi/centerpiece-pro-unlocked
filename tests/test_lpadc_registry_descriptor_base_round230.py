import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
REGISTRY_START = 0x1E1E8
REGISTRY_END = 0x1E620
ROW_SIZE = 24
ADC_ROW = 0x1E590
ADC_NAME = 0x23ADD
METHOD_TABLE = 0x223B0
PAIR_DATA = 0x1E158
COPY_SOURCE = 0x23C3C
COPY_RAM_BASE = 0x20000000
COPY_RAM_END = 0x20001900
DESCRIPTOR_BASE = 0x200002E0
KNOWN_LPADC_RECORDS = (0x20000990, 0x200009B4, 0x200009D8, 0x200009FC)


def objdump(start: int, stop: int) -> str:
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


def words(image: bytes, offset: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, offset + 4 * i)[0] for i in range(count))


def word_occurrences(image: bytes, value: int) -> tuple[int, ...]:
    needle = struct.pack("<I", value)
    return tuple(
        offset
        for offset in range(len(image) - 3)
        if image[offset : offset + 4] == needle
    )


class LpadcRegistryDescriptorBaseRound230Tests(unittest.TestCase):
    """Candidate-static registry linkage and initial descriptor-slot template."""

    def test_adc_registry_row_links_the_bounded_parser_and_consumer(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        self.assertGreaterEqual(ADC_ROW, REGISTRY_START)
        self.assertEqual((ADC_ROW - REGISTRY_START) % ROW_SIZE, 0)
        self.assertLessEqual(ADC_ROW + ROW_SIZE, REGISTRY_END)
        self.assertEqual(image[ADC_NAME : ADC_NAME + 10], b"adc@a0000\0")
        self.assertEqual(
            words(image, ADC_ROW, 6),
            (ADC_NAME, 0x22358, METHOD_TABLE, 0x20001464, DESCRIPTOR_BASE, 0),
        )
        self.assertEqual(words(image, METHOD_TABLE, 2), (0x1889F, 0x18A05))
        self.assertEqual(words(image, PAIR_DATA, 2), (0x1892F, ADC_ROW))

        parser = objdump(0x1889E, 0x18918)
        consumer = objdump(0x18A04, 0x18A86)
        self.assertIn("ldr\tr6, [r0, #16]", parser)
        self.assertIn("ldr\tr3, [r0, #16]", consumer)

    def test_adc_row_descriptor_base_selects_a_distinct_fifteen_slot_range(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        slot_start = DESCRIPTOR_BASE + 0xB4
        slot_end = DESCRIPTOR_BASE + 0x2D0
        starts = tuple(slot_start + 36 * index for index in range(15))
        self.assertEqual(starts[0], 0x20000394)
        self.assertEqual(starts[-1] + 36, slot_end)
        self.assertEqual(slot_end, 0x200005B0)
        self.assertTrue(all(end <= KNOWN_LPADC_RECORDS[0] or start >= 0x20000A20
                            for start, end in ((s, s + 36) for s in starts)))

        # The reset data-copy template for these computed slots is all zero.
        # This is candidate initial-state evidence, not a live SRAM observation.
        source_start = COPY_SOURCE + (slot_start - COPY_RAM_BASE)
        source_end = COPY_SOURCE + (slot_end - COPY_RAM_BASE)
        self.assertLessEqual(COPY_RAM_BASE, slot_start)
        self.assertLessEqual(slot_end, COPY_RAM_END)
        self.assertEqual(source_end - source_start, 15 * 36)
        self.assertEqual(image[source_start:source_end], bytes(15 * 36))

        self.assertEqual(word_occurrences(image, DESCRIPTOR_BASE), (0x1E5A0,))
        self.assertEqual(word_occurrences(image, 0x200008DC), ())


if __name__ == "__main__":
    unittest.main()
