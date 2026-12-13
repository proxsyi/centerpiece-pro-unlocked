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
CONFIG_START = 0xDAE4
CONFIG_END = 0xDE9C
CONFIG_SHA256 = "a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90"
BIT_HELPER_START = 0x18CA8
BIT_HELPER_END = 0x18CC4
BIT_HELPER_SHA256 = "eea437480d0d8bbac94329d9a4f310adf419cd810918c6653468968a443b3042"
DMA0_BASE_NS = 0x40082000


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


class DmaChannelCfgClearRound273Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.configure = objdump(CONFIG_START, CONFIG_END)
        cls.bit_helper = objdump(BIT_HELPER_START, BIT_HELPER_END)

    def manifest_row(self, address):
        with (ROOT / "MANIFEST.csv").open(newline="") as manifest:
            return next(
                row
                for row in csv.DictReader(manifest)
                if int(row["address"], 16) == address
            )

    def test_candidate_image_entries_and_data_base_are_pinned(self):
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        config = self.manifest_row(CONFIG_START)
        self.assertEqual(
            (int(config["size_bytes"]), config["name"], config["decompile_status"]),
            (CONFIG_END - CONFIG_START, "dma_mcux_lpc_configure", "ok"),
        )
        self.assertEqual(
            hashlib.sha256(self.image[CONFIG_START:CONFIG_END]).hexdigest(),
            CONFIG_SHA256,
        )

        helper = self.manifest_row(BIT_HELPER_START)
        self.assertEqual(
            (int(helper["size_bytes"]), helper["name"], helper["decompile_status"]),
            (BIT_HELPER_END - BIT_HELPER_START, "set_bit_in_context_bitmap", "ok"),
        )
        self.assertEqual(
            hashlib.sha256(self.image[BIT_HELPER_START:BIT_HELPER_END]).hexdigest(),
            BIT_HELPER_SHA256,
        )
        self.assertEqual(word(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(word(self.image, 0x223D8), DMA0_BASE_NS)

    def test_two_direct_cfg_stores_clear_hwtrig_enable(self):
        dma_header = (SDK / "cmsis/periph/PERI_DMA.h").read_text()
        common_header = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        driver_header = (SDK / "drivers/fsl_dma.h").read_text()

        self.assertRegex(common_header, r"#define DMA0_BASE_NS\s+\(0x40082000u\)")
        self.assertRegex(dma_header, r"#define DMA_CHANNEL_COUNT\s+23u")
        self.assertRegex(dma_header, r"#define DMA_COMMON_COUNT\s+1u")
        self.assertIn("#define DMA_CHANNEL_CFG_HWTRIGEN_MASK            (0x2U)", dma_header)
        self.assertIn(
            "struct {                                         /* offset: 0x400, array step: 0x10 */",
            dma_header,
        )
        self.assertIn("} CHANNEL[DMA_CHANNEL_COUNT];", dma_header)
        self.assertRegex(
            driver_header,
            r"#define DMA_CHANNEL_GROUP\(channel\)\s+\(\(\(uint8_t\)\(channel\)\)\s*>>\s*5U\)",
        )

        # Entry ABI: r9 preserves param2, r6 preserves param1, and r5 preserves param3.
        self.assertRegex(self.configure, r"(?m)^\s*dae8:.*mov\s+r9,\s*r1")
        self.assertRegex(self.configure, r"(?m)^\s*daea:.*mov\s+r5,\s*r2")
        self.assertRegex(self.configure, r"(?m)^\s*daec:.*mov\s+r6,\s*r0")

        # Non-mapping path: a matched signed-byte channel other than -1 reaches
        # the helper and a post-call CFG read/clear/store. The branch/table
        # predicates are not a check against DMA_CHANNEL_COUNT.
        self.assertRegex(self.configure, r"(?m)^\s*dc02:.*bne\.n\s+0xdc7a")
        self.assertRegex(self.configure, r"(?m)^\s*dc20:.*cmp\.w\s+r1,\s*#4294967295")
        self.assertRegex(self.configure, r"(?m)^\s*dc24:.*beq\.w\s+0xde64")
        self.assertRegex(self.configure, r"(?m)^\s*dc2c:.*cmp\s+r2,\s*r9")
        self.assertRegex(self.configure, r"(?m)^\s*dc2e:.*bne\.w\s+0xde64")
        self.assertRegex(self.configure, r"(?m)^\s*dc34:.*str\s+r1,\s*\[sp,\s*#32\]")
        self.assertRegex(self.configure, r"(?m)^\s*dc38:.*bl\s+0x18ca8")
        self.assertRegex(self.configure, r"(?m)^\s*dc3e:.*ldr\s+r1,\s*\[sp,\s*#32\]")
        self.assertRegex(self.configure, r"(?m)^\s*dc42:.*add\.w\s+r3,\s*r3,\s*r1,\s*lsl\s*#4")
        self.assertRegex(self.configure, r"(?m)^\s*dc46:.*ldr\.w\s+r2,\s*\[r3,\s*#1024\]")
        self.assertRegex(self.configure, r"(?m)^\s*dc4a:.*bic\.w\s+r2,\s*r2,\s*#2")
        self.assertRegex(self.configure, r"(?m)^\s*dc4e:.*str\.w\s+r2,\s*\[r3,\s*#1024\]")

        # Mapping path: matching the selector reaches the helper; a mismatch at
        # dce6 skips the clear and continues at dd0c. The signed-byte index is
        # retained across the helper and used directly for channel CFG address
        # arithmetic, with no visible 0..22 validation.
        self.assertRegex(self.configure, r"(?m)^\s*dcb8:.*ldrsb\.w\s+r1,\s*\[r1,\s*#1\]")
        self.assertRegex(self.configure, r"(?m)^\s*dcc0:.*cmp\.w\s+r1,\s*#4294967295")
        self.assertRegex(self.configure, r"(?m)^\s*dcc4:.*beq\.n\s+0xdce4")
        self.assertRegex(self.configure, r"(?m)^\s*dcc6:.*cmp\s+r9,\s*r2")
        self.assertRegex(self.configure, r"(?m)^\s*dccc:.*beq\.n\s+0xdce8")
        self.assertRegex(self.configure, r"(?m)^\s*dce4:.*cmp\s+r9,\s*r2")
        self.assertRegex(self.configure, r"(?m)^\s*dce6:.*bne\.n\s+0xdd0c")
        self.assertRegex(self.configure, r"(?m)^\s*dce8:.*ldr\s+r2,\s*\[r6,\s*#4\]")
        self.assertRegex(self.configure, r"(?m)^\s*dcec:.*ldr\s+r0,\s*\[r2,\s*#0\]")
        self.assertRegex(self.configure, r"(?m)^\s*dcee:.*str\s+r1,\s*\[sp,\s*#40\]")
        self.assertRegex(self.configure, r"(?m)^\s*dcf0:.*bl\s+0x18ca8")
        self.assertRegex(self.configure, r"(?m)^\s*dcf6:.*ldr\s+r1,\s*\[sp,\s*#40\]")
        self.assertRegex(self.configure, r"(?m)^\s*dcfc:.*add\.w\s+r1,\s*r2,\s*r1,\s*lsl\s*#4")
        self.assertRegex(self.configure, r"(?m)^\s*dd00:.*ldr\.w\s+r2,\s*\[r1,\s*#1024\]")
        self.assertRegex(self.configure, r"(?m)^\s*dd04:.*bic\.w\s+r2,\s*r2,\s*#2")
        self.assertRegex(self.configure, r"(?m)^\s*dd08:.*str\.w\s+r2,\s*\[r1,\s*#1024\]")

    def test_indexed_helper_sets_a_bit_at_base_plus_common_enableclr(self):
        dma_header = (SDK / "cmsis/periph/PERI_DMA.h").read_text()
        self.assertIn("__O  uint32_t ENABLECLR;", dma_header)
        self.assertIn("array offset: 0x20, array step: 0x5C", dma_header)
        self.assertIn("array offset: 0x28, array step: 0x5C", dma_header)
        self.assertIn("} COMMON[DMA_COMMON_COUNT];", dma_header)
        self.assertIn("DMA_CHANNEL_CFG_HWTRIGEN_MASK            (0x2U)", dma_header)

        self.assertRegex(self.bit_helper, r"(?m)^\s*18cb0:.*adds\s+r0,\s*#40")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cac:.*ubfx\s+r2,\s*r1,\s*#5,\s*#3")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cb2:.*ldr\.w\s+r4,\s*\[r0,\s*r2,\s*lsl\s*#2\]")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cb6:.*and\.w\s+r1,\s*r1,\s*#31")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cba:.*lsls\s+r3,\s*r1")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cbc:.*orrs\s+r3,\s*r4")
        self.assertRegex(self.bit_helper, r"(?m)^\s*18cbe:.*str\.w\s+r3,\s*\[r0,\s*r2,\s*lsl\s*#2\]")

        # The helper's generic formula is r0 + 0x28 + 4*(index[7:5]),
        # setting bit index[4:0]. Valid LPC5526 channels all use group zero.
        for channel in range(23):
            byte_index = channel & 0xFF
            group = (byte_index >> 5) & 0x7
            bit = byte_index & 0x1F
            self.assertEqual(group, 0)
            self.assertEqual(DMA0_BASE_NS + 0x28 + 4 * group, DMA0_BASE_NS + 0x28)
            self.assertEqual(1 << bit, 1 << channel)

    def test_minus_one_mapping_sentinel_conditionally_targets_reserved_dma_offsets(self):
        dma_header = (SDK / "cmsis/periph/PERI_DMA.h").read_text()
        self.assertIn("#define DMA_COMMON_COUNT                          1u", dma_header)
        self.assertIn("__O  uint32_t ENABLECLR;", dma_header)
        self.assertIn("__IO uint32_t ERRINT;", dma_header)
        self.assertIn("uint8_t RESERVED_4[4];", dma_header)
        self.assertIn("uint8_t RESERVED_1[900];", dma_header)
        self.assertIn(
            "struct {                                         /* offset: 0x400, array step: 0x10 */",
            dma_header,
        )

        # If the signed-byte mapping value is -1, dcc4 takes dce4. Only a
        # matching selector (r9 == r2) falls through dce6 into the helper and
        # direct store; a mismatch branches to dd0c and skips both.
        base = DMA0_BASE_NS
        index = -1
        byte_index = index & 0xFF
        group = (byte_index >> 5) & 0x7
        bit = byte_index & 0x1F
        helper_address = base + 0x28 + 4 * group
        helper_mask = 1 << bit
        cfg_address = base + 0x400 + 16 * index

        self.assertEqual(group, 7)
        self.assertEqual(bit, 31)
        self.assertEqual(helper_address, base + 0x44)
        self.assertEqual(helper_mask, 0x80000000)
        self.assertEqual(cfg_address, base + 0x3F0)

        # COMMON[0] ends at +0x7c; RESERVED_1 fills [+0x7c,+0x400).
        # Thus +0x44 is COMMON[0].RESERVED_4 and +0x3f0 is in RESERVED_1,
        # not in a valid DMA channel CFG register. These are conditional
        # candidate-static calculations, not observed MMIO writes.
        common_end = 0x20 + 0x5C
        channel_array_start = 0x400
        self.assertLessEqual(0x44, common_end)
        self.assertLess(0x44, common_end)
        self.assertGreaterEqual(0x3F0, common_end)
        self.assertLess(0x3F0, channel_array_start)


if __name__ == "__main__":
    unittest.main()
