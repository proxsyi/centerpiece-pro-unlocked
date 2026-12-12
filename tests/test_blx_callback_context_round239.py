import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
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


class BlxCallbackContextRound239Tests(unittest.TestCase):
    def test_fs_size_local_counter_is_forwarded_as_callback_context(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        fs_size = disassemble(0x11A0C, 0x11A24)
        self.assertRegex(fs_size, r"11a0c:\s+2300\s+movs\s+r3, #0")
        self.assertRegex(fs_size, r"11a0e:\s+b507\s+push\s+\{r0, r1, r2, lr\}")
        self.assertRegex(fs_size, r"11a10:\s+4904\s+ldr\s+r1, \[pc, #16\].*@ \(0x11a24\)")
        self.assertRegex(fs_size, r"11a12:\s+aa01\s+add\s+r2, sp, #4")
        self.assertRegex(fs_size, r"11a14:\s+9301\s+str\s+r3, \[sp, #4\]")
        self.assertRegex(fs_size, r"11a16:\s+f7ff feef\s+bl\s+0x117f8")
        self.assertRegex(fs_size, r"11a1c:\s+9801\s+ldr\s+r0, \[sp, #4\]")

        traverse_entry = disassemble(0x117F8, 0x11810)
        self.assertRegex(traverse_entry, r"11802:\s+4616\s+mov\s+r6, r2")
        traverse_leaf_callback = disassemble(0x118B8, 0x118D8)
        self.assertRegex(traverse_leaf_callback, r"118c4:\s+4630\s+mov\s+r0, r6")
        self.assertRegex(traverse_leaf_callback, r"118c6:\s+9906\s+ldr\s+r1, \[sp, #24\]")
        self.assertRegex(traverse_leaf_callback, r"118c8:\s+47a8\s+blx\s+r5")
        self.assertRegex(traverse_leaf_callback, r"118ce:\s+4630\s+mov\s+r0, r6")
        self.assertRegex(traverse_leaf_callback, r"118d2:\s+47a8\s+blx\s+r5")

        traversal = disassemble(0x11898, 0x118B0)
        self.assertRegex(traversal, r"118a4:\s+e9cd 5601\s+strd\s+r5, r6, \[sp, #4\]")
        self.assertRegex(traversal, r"118aa:\s+f00a fc82\s+bl\s+0x1c1b2")

        ctz = disassemble(0x1C1B2, 0x1C224)
        self.assertRegex(ctz, r"1c1ba:\s+e9dd 0a12\s+ldrd\s+r0, sl, \[sp, #72\]")
        self.assertRegex(ctz, r"1c1da:\s+9814\s+ldr\s+r0, \[sp, #80\]")
        self.assertRegex(ctz, r"1c1dc:\s+47d0\s+blx\s+sl")
        self.assertRegex(ctz, r"1c20a:\s+9814\s+ldr\s+r0, \[sp, #80\]")
        self.assertRegex(ctz, r"1c20c:\s+47d0\s+blx\s+sl")


if __name__ == "__main__":
    unittest.main()
