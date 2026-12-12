import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def disassemble(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class DmaApiDispatchTableRound201Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)

    def test_dma_instance_points_to_configure_and_query_slots(self):
        # Static pointer-table membership only; no invocation is implied.
        self.assertEqual(word(self.image, 0x1E220), 0x223EC)
        self.assertEqual(word(self.image, 0x223EC), 0xDAE5)  # Thumb entry 0xDAE4
        self.assertEqual(word(self.image, 0x223F0), 0xDA4D)  # Thumb entry 0xDA4C

    def test_object_pointer_occurs_in_two_candidate_data_records(self):
        # Pointer-shaped data references do not prove dispatch or reachability.
        self.assertEqual(word(self.image, 0x1E00C), 0x1E218)
        self.assertEqual(word(self.image, 0x24E88), 0x1E218)
        self.assertEqual(word(self.image, 0x24E8C), 0x18DCF)

    def test_known_manager_example_selects_a_different_child_object(self):
        # This bounds the observed 0x1E608 manager chain; it is not a whole-image
        # proof that no other object can dispatch through the 0x223EC table.
        self.assertEqual(word(self.image, 0x1E60C), 0x22494)
        self.assertEqual(word(self.image, 0x22494), 1)
        self.assertEqual(word(self.image, 0x22498), 0x2249C)
        self.assertEqual(word(self.image, 0x2249C), 0x1E5D8)
        self.assertEqual(word(self.image, 0x1E5E0), 0x22518)
        self.assertNotEqual(word(self.image, 0x1E5E0), 0x223EC)

    def test_candidate_callback_stub_forwards_dma_base_to_10220(self):
        raw = disassemble(0x18DC8, 0x18DD6)
        self.assertRegex(raw, r"(?m)^\s*18dce:.*ldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(raw, r"(?m)^\s*18dd0:.*ldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(raw, r"(?m)^\s*18dd2:.*b\.w\s+0x10220")
        self.assertEqual(word(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(word(self.image, 0x223D8), 0x40082000)

    def test_known_direct_1858_call_sites_do_not_establish_dma_object_dispatch(self):
        raw = disassemble(0x19238, 0x192C4)
        self.assertRegex(raw, r"(?m)^\s*19274:.*bl\s+0x1858")
        self.assertRegex(raw, r"(?m)^\s*192b4:.*bl\s+0x1858")
        # The statically inspected 0x1E608 manager's child is 0x1E5D8,
        # not the DMA instance at 0x1E218.
        self.assertEqual(word(self.image, 0x2249C), 0x1E5D8)
        self.assertNotEqual(word(self.image, 0x2249C), 0x1E218)


if __name__ == "__main__":
    unittest.main()
