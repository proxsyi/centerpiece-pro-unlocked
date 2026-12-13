import csv
import hashlib
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
FUNCTION_START = 0xDAE4
FUNCTION_END = 0xDE9C
FUNCTION_SHA256 = "a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90"
DMA0_BASE_NS = 0x40082000
INPUTMUX_BASE_NS = 0x40006000
INPUTMUX_DMA0_REQ_ENA_SET = 0x40006748


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def objdump(start, stop):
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


class DmaDynamicChannelEnableSetRound272Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.raw = objdump(FUNCTION_START, FUNCTION_END)

    def test_candidate_image_and_function_extent_are_pinned(self):
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as manifest:
            row = next(
                row
                for row in csv.DictReader(manifest)
                if int(row["address"], 16) == FUNCTION_START
            )
        self.assertEqual(
            (int(row["size_bytes"]), row["name"], row["decompile_status"]),
            (FUNCTION_END - FUNCTION_START, "dma_mcux_lpc_configure", "ok"),
        )
        self.assertEqual(
            hashlib.sha256(self.image[FUNCTION_START:FUNCTION_END]).hexdigest(),
            FUNCTION_SHA256,
        )

    def test_candidate_dma_config_sets_channel_cfg_and_common_enableset(self):
        dma_header = (SDK / "cmsis/periph/PERI_DMA.h").read_text()
        dma_driver = (SDK / "drivers/fsl_dma.h").read_text()
        common_header = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        inputmux_header = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()

        self.assertRegex(common_header, r"#define DMA0_BASE_NS\s+\(0x40082000u\)")
        self.assertRegex(common_header, r"#define INPUTMUX_BASE_NS\s+\(0x40006000u\)")
        self.assertRegex(dma_header, r"#define DMA_CHANNEL_COUNT\s+23u")
        self.assertRegex(dma_header, r"#define DMA_COMMON_COUNT\s+1u")
        self.assertIn(
            "struct {                                         /* offset: 0x400, array step: 0x10 */",
            dma_header,
        )
        self.assertIn("} CHANNEL[DMA_CHANNEL_COUNT];", dma_header)
        self.assertIn(
            "struct {                                         /* offset: 0x20, array step: 0x5C */",
            dma_header,
        )
        self.assertIn("} COMMON[DMA_COMMON_COUNT];", dma_header)
        self.assertRegex(dma_header, r"#define DMA_CHANNEL_CFG_HWTRIGEN_MASK\s+\(0x2U\)")
        self.assertRegex(dma_header, r"#define DMA_CHANNEL_CFG_PERIPHREQEN_MASK\s+\(0x1U\)")
        self.assertRegex(
            dma_driver,
            r"#define DMA_CHANNEL_GROUP\(channel\)\s+\(\(\(uint8_t\)\(channel\)\)\s*>>\s*5U\)",
        )
        self.assertRegex(
            dma_driver,
            r"#define DMA_CHANNEL_INDEX\(base, channel\)\s+\(\(\(uint8_t\)\(channel\)\)\s*&\s*0x1FU\)",
        )
        self.assertIn("#define DMA_COMMON_REG_SET(base, channel, reg, value) \\", dma_driver)
        self.assertIn("->COMMON[0].reg", dma_driver)
        self.assertIn("[DMA_CHANNEL_GROUP(channel)] = (value)", dma_driver)
        self.assertRegex(inputmux_header, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")

        # r6 is copied from the incoming r0; r5 is copied from incoming r2.
        self.assertRegex(self.raw, r"(?m)^\s*daea:.*mov\s+r5,\s*r2")
        self.assertRegex(self.raw, r"(?m)^\s*daec:.*mov\s+r6,\s*r0")
        # Channel CFG: bits 5..11 of the configuration halfword select the
        # candidate channel; CFG bit 1 is ORed before the direct store.
        self.assertRegex(self.raw, r"(?m)^\s*dd0c:.*ldr\s+r2,\s*\[r6,\s*#4\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd0e:.*ldrh\s+r1,\s*\[r5,\s*#2\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd10:.*ldr\s+r2,\s*\[r2")
        self.assertRegex(self.raw, r"(?m)^\s*dd12:.*ubfx\s+r1,\s*r1,\s*#5,\s*#7")
        self.assertRegex(self.raw, r"(?m)^\s*dd16:.*add\.w\s+r2,\s*r2,\s*r1,\s*lsl\s*#4")
        self.assertRegex(self.raw, r"(?m)^\s*dd1a:.*ldr\.w\s+r1,\s*\[r2,\s*#1024\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd20:.*orr\.w\s+r1,\s*r1,\s*#2")
        self.assertRegex(self.raw, r"(?m)^\s*dd24:.*str\.w\s+r1,\s*\[r2,\s*#1024\]")

        # Common ENABLESET: the same field is split into channel-group bits
        # 10..11 and channel-index bits 5..9, then used for a direct RMW store.
        self.assertRegex(self.raw, r"(?m)^\s*dd28:.*ldrh\s+r2,\s*\[r5,\s*#2\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd2c:.*ubfx\s+r0,\s*r2,\s*#10,\s*#2")
        self.assertRegex(self.raw, r"(?m)^\s*dd30:.*ubfx\s+lr,\s*r2,\s*#5,\s*#5")
        self.assertRegex(self.raw, r"(?m)^\s*dd36:.*ldr\s+r1,\s*\[r1")
        self.assertRegex(self.raw, r"(?m)^\s*dd38:.*lsl\.w\s+r2,\s*r2,\s*lr")
        self.assertRegex(self.raw, r"(?m)^\s*dd3c:.*adds\s+r1,\s*#32")
        self.assertRegex(self.raw, r"(?m)^\s*dd3e:.*ldr\.w\s+ip,\s*\[r1,\s*r0,\s*lsl\s*#2\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd42:.*orr\.w\s+r2,\s*r2,\s*ip")
        self.assertRegex(self.raw, r"(?m)^\s*dd46:.*str\.w\s+r2,\s*\[r1,\s*r0,\s*lsl\s*#2\]")

        # A separate guarded byte-indexed update ORs PERIPHREQEN into CFG.
        self.assertRegex(self.raw, r"(?m)^\s*de3a:.*ldr\s+r3,\s*\[sp,\s*#12\]")
        self.assertRegex(self.raw, r"(?m)^\s*de3c:.*ldr\s+r2,\s*\[sp,\s*#12\]")
        self.assertRegex(self.raw, r"(?m)^\s*de3e:.*ldr\s+r3,\s*\[r3,\s*#8\]")
        self.assertRegex(self.raw, r"(?m)^\s*de40:.*ldrb\s+r2,\s*\[r2,\s*#12\]")
        self.assertRegex(self.raw, r"(?m)^\s*de42:.*ldr\s+r1,\s*\[sp,\s*#36\]")
        self.assertRegex(self.raw, r"(?m)^\s*de44:.*add\.w\s+r3,\s*r3,\s*r2,\s*lsl\s*#4")
        self.assertRegex(self.raw, r"(?m)^\s*de48:.*ldr\.w\s+r2,\s*\[r3,\s*#1024\]")
        self.assertRegex(self.raw, r"(?m)^\s*de4c:.*cbz\s+r1,\s*0xde90")
        self.assertRegex(self.raw, r"(?m)^\s*de4e:.*orr\.w\s+r2,\s*r2,\s*#1")
        self.assertRegex(self.raw, r"(?m)^\s*de52:.*str\.w\s+r2,\s*\[r3,\s*#1024\]")

        # Conditional candidate dataflow only: this pinned object/context pair
        # points at DMA0, but no argument path proves this object is invoked.
        self.assertEqual(word(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(word(self.image, 0x223D8), DMA0_BASE_NS)
        self.assertRegex(self.raw, r"(?m)^\s*dd4e:.*ldr\s+r0,\s*\[pc,\s*#352\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd52:.*bl\s+0x1ac06")
        self.assertRegex(self.raw, r"(?m)^\s*dd5c:.*ldr\s+r0,\s*\[pc,\s*#336\]")
        self.assertRegex(self.raw, r"(?m)^\s*dd64:.*bl\s+0x1ac06")
        self.assertEqual(word(self.image, 0xDEB0), INPUTMUX_BASE_NS)

        # For each valid exact-part channel, the field split maps to group 0,
        # that channel's bit in the common ENABLESET, and CHANNEL[n].CFG.
        for channel_number in range(23):
            packed_channel = channel_number << 5
            group = (packed_channel >> 10) & 0x3
            channel_index = (packed_channel >> 5) & 0x1F
            decoded_channel = (packed_channel >> 5) & 0x7F
            self.assertEqual(decoded_channel, channel_number)
            self.assertEqual(group, 0)
            self.assertEqual(channel_index, channel_number)
            self.assertEqual(DMA0_BASE_NS + 0x20 + 4 * group, 0x40082020)
            self.assertEqual(1 << channel_index, 1 << channel_number)
            self.assertEqual(
                DMA0_BASE_NS + 0x400 + 0x10 * decoded_channel,
                0x40082000 + 0x400 + 0x10 * channel_number,
            )

        # Specifically for candidate channel 21, the common-register bit is
        # distinct from the separate INPUTMUX request-enable register.
        self.assertEqual(1 << 21, 0x00200000)
        self.assertEqual(DMA0_BASE_NS + 0x20, 0x40082020)
        self.assertEqual(INPUTMUX_BASE_NS + 0x748, INPUTMUX_DMA0_REQ_ENA_SET)
        self.assertEqual(INPUTMUX_DMA0_REQ_ENA_SET, 0x40006748)
        self.assertNotEqual(DMA0_BASE_NS + 0x20, INPUTMUX_DMA0_REQ_ENA_SET)


if __name__ == "__main__":
    unittest.main()
