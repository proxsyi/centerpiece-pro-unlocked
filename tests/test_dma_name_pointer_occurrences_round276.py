import hashlib
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
DMA_OBJECT = 0x1E218
DMA_NAME = b"dma-controller@82000\0"
DMA_NAME_ADDRESS = 0x23AFF


def exact_word_offsets(data, value):
    word = struct.pack("<I", value)
    return [offset for offset in range(len(data) - 3) if data[offset : offset + 4] == word]


class DmaNamePointerOccurrencesRound276Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_dma_registry_name_pointer_has_only_its_record_word_occurrence(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(struct.unpack_from("<I", self.image, DMA_OBJECT)[0], DMA_NAME_ADDRESS)
        self.assertEqual(exact_word_offsets(self.image, DMA_NAME_ADDRESS), [DMA_OBJECT])

    def test_dma_registry_name_bytes_are_unique_and_nul_terminated(self):
        self.assertEqual(self.image[DMA_NAME_ADDRESS : DMA_NAME_ADDRESS + len(DMA_NAME)], DMA_NAME)
        self.assertEqual(self.image.count(DMA_NAME), 1)


if __name__ == "__main__":
    unittest.main()
