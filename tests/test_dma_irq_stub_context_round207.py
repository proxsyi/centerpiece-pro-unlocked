import hashlib
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def halfwords(image, address, count):
    return struct.unpack_from("<" + "H" * count, image, address)


def disassemble(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class DmaIrqStubContextRound207Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)

    def test_conditional_stub_forwards_context_pointer_to_irq_fifth_argument(self):
        # If this stub receives object 0x1e218, r3 becomes its +4 field
        # (0x223d8); r0 becomes that field's first word (DMA base).
        self.assertEqual(halfwords(self.image, 0x18DCE, 4),
                         (0x6843, 0x6818, 0xF7F7, 0xBA25))
        self.assertEqual(struct.unpack_from("<I", self.image, 0x1E21C)[0], 0x223D8)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x223D8)[0], 0x40082000)

        stub = disassemble(0x18DCE, 0x18DD6)
        self.assertRegex(stub, r"(?m)^\s*18dce:.*ldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(stub, r"(?m)^\s*18dd0:.*ldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(stub, r"(?m)^\s*18dd2:.*b\.w\s+0x10220")

        handler = disassemble(0x10220, 0x10290)
        self.assertEqual(halfwords(self.image, 0x10220, 2), (0xE92D, 0x43F8))
        self.assertRegex(handler, r"(?m)^\s*10220:.*stmdb\s+sp!,\s*\{r3,\s*r4,\s*r5,\s*r6,\s*r7,\s*r8,\s*r9,\s*lr\}")
        self.assertRegex(handler, r"(?m)^\s*1027e:.*cbz\s+r5,\s*0x1028a")
        self.assertRegex(handler, r"(?m)^\s*10284:.*mov\s+r0,\s*r4")
        self.assertRegex(handler, r"(?m)^\s*10286:.*ldr\s+r1,\s*\[r4,\s*#4\]")
        self.assertRegex(handler, r"(?m)^\s*10288:.*blx\s+r5")
        self.assertNotRegex(handler, r"(?m)^\s*102[0-9a-f]{2}:.*(?:add|sub)\s+sp")
        # The entry push saves incoming r3 at [sp]. No stack adjustment follows
        # before BLX, so [sp] is the callback's fifth AAPCS argument. The call
        # itself is conditional on the callback pointer being nonzero.


if __name__ == "__main__":
    unittest.main()
