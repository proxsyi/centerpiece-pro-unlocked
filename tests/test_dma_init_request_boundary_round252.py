import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis"


def u32(image, address):
    return struct.unpack_from("<I", image, address)[0]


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


class DmaInitRequestBoundaryRound252Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.instance = disassemble(0x10060, 0x1007C)
        cls.init = disassemble(0x1007C, 0x100BC)
        cls.setup = disassemble(0x1A50, 0x1A76)
        cls.reset = disassemble(0x1A740, 0x1A786)
        cls.common = (SDK / "LPC5526_COMMON.h").read_text()
        cls.dma = (SDK / "periph/PERI_DMA.h").read_text()
        cls.syscon = (SDK / "periph/PERI_SYSCON.h").read_text()

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            hashlib.sha256(self.image[0x1007C:0x100BC]).hexdigest(),
            "9b3d3a05a20b2b5842de3d2c260e3da2264fab5f1ffc07bf3bb389f751262b45",
        )

    def test_dma_init_resolves_dma0_and_only_has_two_direct_calls(self):
        self.assertEqual(u32(self.image, 0x10078), 0x40082000)
        self.assertRegex(self.instance, r"(?m)^\s*10062:.*cmp\s+r0,\s*r3")
        self.assertRegex(self.instance, r"(?m)^\s*10074:.*movs\s+r0,\s*#0")
        self.assertRegex(self.init, r"(?m)^\s*10080:.*bl\s+0x10060")
        self.assertRegex(self.init, r"(?m)^\s*100a6:.*bl\s+0x1a77a")
        self.assertNotRegex(self.init, r"(?m)^\s*[0-9a-f]+:.*\bblx\s+")
        direct_calls = [
            int(target, 16)
            for target in re.findall(r"(?m)^\s*[0-9a-f]+:.*\bbl\s+0x([0-9a-f]+)", self.init)
        ]
        self.assertEqual(direct_calls, [0x10060, 0x1A77A])
        self.assertIn("#define DMA0_BASE_NS                             (0x40082000u)", self.common)

    def test_descriptor_setup_passes_dma0_base_to_dma_init(self):
        self.assertEqual(u32(self.image, 0x1B28), 0x40082000)
        self.assertRegex(self.setup, r"1a5a:.*ldr.*0x1b28")
        self.assertRegex(self.setup, r"1a70:.*mov.*r0, r7")
        self.assertRegex(self.setup, r"1a72:.*bl.*0x1007c")

    def test_dma0_clock_gate_and_reset_use_exact_part_syscon_bits(self):
        self.assertEqual(u32(self.image, 0x100BC), 0x00022A20)
        table_word = struct.unpack_from("<H", self.image, 0x22A20)[0]
        self.assertEqual(table_word, 0x14)
        address = 0x40000000 + (((table_word >> 8) + 0x88) * 4)
        value = (1 << (table_word & 0xFF)) & 0xFFFFFFFF
        self.assertEqual((address, value), (0x40000220, 1 << 20))
        self.assertRegex(self.init, r"(?m)^\s*10092:.*lsls\s+r1,\s*r3")
        self.assertRegex(self.init, r"(?m)^\s*1009c:.*str\.w\s+r1,\s*\[r2,\s*r3,\s*lsl\s*#2\]")
        self.assertIn("SYSCON_AHBCLKCTRL0_DMA0_MASK             (0x100000U)", self.syscon)
        self.assertIn("offset: 0x220", self.syscon)

        self.assertEqual(u32(self.image, 0x100C0), 0x00022610)
        reset_word = u32(self.image, 0x22610)
        self.assertEqual(reset_word, 0x14)
        self.assertEqual(1 << (reset_word & 0xFF), 1 << 20)
        self.assertRegex(self.reset, r"(?m)^\s*1a77c:.*bl\s+0x1a740")
        self.assertRegex(self.reset, r"(?m)^\s*1a784:.*b\.w\s+0x1a75c")
        self.assertIn("SYSCON_PRESETCTRL0_DMA0_RST_MASK         (0x100000U)", self.syscon)

    def test_dma_init_sets_descriptor_base_and_controller_enable_only(self):
        self.assertEqual(u32(self.image, 0x100C4), 0x00022608)
        self.assertEqual(u32(self.image, 0x22608), 0x20001C00)
        self.assertRegex(self.init, r"(?m)^\s*100b0:.*str\s+r3,\s*\[r4,\s*#8\]")
        self.assertRegex(self.init, r"(?m)^\s*100b4:.*orr\.w\s+r3,\s*r3,\s*#1")
        self.assertRegex(self.init, r"(?m)^\s*100b8:.*str\s+r3,\s*\[r4,\s*#0\]")
        self.assertIn("__IO uint32_t CTRL;", self.dma)
        self.assertIn("__IO uint32_t SRAMBASE;", self.dma)
        self.assertIn("offset: 0x8", self.dma)
        self.assertIn("DMA_CTRL_ENABLE_MASK                     (0x1U)", self.dma)


if __name__ == "__main__":
    unittest.main()
