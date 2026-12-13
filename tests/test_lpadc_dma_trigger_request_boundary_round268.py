import csv
import hashlib
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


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


def word(image: bytes, address: int) -> int:
    return int.from_bytes(image[address : address + 4], "little")


class LpadcDmaTriggerRequestBoundaryRound268Tests(unittest.TestCase):
    """Pin candidate-static ADC trigger setup, not request-route execution."""

    def test_candidate_image_identity_and_bounded_spans(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        for start, end, digest in (
            (
                0x1FA4,
                0x2062,
                "f3a2517116b5d55b3e44f32df3e477922fa4b48aea422aba63b8f99a1aeebe9c",
            ),
            (
                0x15E2C,
                0x15E84,
                "c2790160d5588cf68149c609392e9252b4a6cdcd9ebde249815a22b17b5fb228",
            ),
            (
                0x1A87C,
                0x1A8BE,
                "3a2b4f5204aab96e76af3bd63c5a7f7253b7d79a7637ad33e626c05814fa84de",
            ),
            (
                0x1A50,
                0x1B26,
                "bf9768197ec5af83b3dfb0a1ee156e3e4b96129d32384e1db9c12cf4407a8912",
            ),
        ):
            with self.subTest(span=(start, end)):
                self.assertEqual(hashlib.sha256(image[start:end]).hexdigest(), digest)

        with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
            manifest = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        for address, name, size in (
            (0x1FA4, "initialize_lpadc_with_dma_fixed_channels_and_scale", 190),
            (0x15E2C, "configure_indexed_trigger_from_mask", 88),
            (0x1A87C, "LPADC_SetConvTriggerConfig", 66),
            (0x1A50, "configure_dma_ping_pong_transfer_with_callback", 214),
        ):
            with self.subTest(manifest_address=address):
                self.assertEqual(
                    (
                        manifest[address]["name"],
                        int(manifest[address]["size_bytes"]),
                        manifest[address]["decompile_status"],
                    ),
                    (name, size, "ok"),
                )

    def test_adc_setup_passes_exact_dma_and_trigger_arguments(self):
        body = objdump(0x1FA4, 0x2062)
        for pattern in (
            r"1ff4:\s+f8c6 70e0\s+str\.w\s+r7,\s*\[r6,\s*#224\]",
            r"1ff8:\s+69f7\s+ldr\s+r7,\s*\[r6,\s*#28\]",
            r"1ffc:\s+431f\s+orrs\s+r7,\s*r3",
            r"2000:\s+61f7\s+str\s+r7,\s*\[r6,\s*#28\]",
            r"1ffa:\s+2048\s+movs\s+r0,\s*#72",
            r"1ffe:\s+491d\s+ldr\s+r1,\s*\[pc,\s*#116\].*@\s*\(0x2074\)",
            r"2002:\s+f7ff fd25\s+bl\s+0x1a50",
            r"2006:\s+4623\s+mov\s+r3,\s*r4",
            r"2008:\s+4630\s+mov\s+r0,\s*r6",
            r"200a:\s+2101\s+movs\s+r1,\s*#1",
            r"200c:\s+4622\s+mov\s+r2,\s*r4",
            r"200e:\s+f013 ff0d\s+bl\s+0x15e2c",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)

        image = FIRMWARE.read_bytes()
        self.assertEqual(word(image, 0x2064), 0x400A0000)
        self.assertEqual(word(image, 0x2074), 0x20005430)

    def test_dma_helper_receives_channel_21_separately_from_inputmux(self):
        helper = objdump(0x1A50, 0x1B26)
        for pattern in (
            r"1ad2:\s+6a3b\s+ldr\s+r3,\s*\[r7,\s*#32\]",
            r"1ad4:\s+4639\s+mov\s+r1,\s*r7",
            r"1ad6:\s+f443 1300\s+orr\.w\s+r3,\s*r3,\s*#2097152",
            r"1ada:\s+2215\s+movs\s+r2,\s*#21",
            r"1adc:\s+4815\s+ldr\s+r0,\s*\[pc,\s*#84\].*@\s*\(0x1b34\)",
            r"1ade:\s+623b\s+str\s+r3,\s*\[r7,\s*#32\]",
            r"1ae0:\s+f00e fb0a\s+bl\s+0x100f8",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(helper, pattern)
        image = FIRMWARE.read_bytes()
        self.assertEqual(word(image, 0x1B28), 0x40082000)  # DMA0 base
        self.assertEqual(word(image, 0x1B34), 0x20005560)  # handle storage
        dma = (
            ROOT
            / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/periph/PERI_DMA.h"
        ).read_text()
        self.assertRegex(dma, r"ENABLESET;[^\n]*offset: 0x20")
        self.assertIn("Bit n enables or disables DMA channel n", dma)

    def test_trigger_helper_selects_tctrl6_and_builds_command_one_hardware_enable(self):
        caller = objdump(0x1FA4, 0x2062)
        helper = objdump(0x15E2C, 0x15E84)
        setter = objdump(0x1A87C, 0x1A8BE)
        for text, patterns in (
            (
                helper,
                (
                    r"15e30:\s+fa94 f4a4\s+rbit\s+r4,\s*r4",
                    r"15e36:\s+fab4 f484\s+clz\s+r4,\s*r4",
                    r"15e44:\s+3401\s+adds\s+r4,\s*#1",
                    r"15e5a:\s+b963\s+cbnz\s+r3,\s*0x15e76",
                    r"15e5c:\s+b926\s+cbnz\s+r6,\s*0x15e68",
                    r"15e5e:\s+2106\s+movs\s+r1,\s*#6",
                    r"15e60:\s+f004 fd0c\s+bl\s+0x1a87c",
                ),
            ),
            (
                setter,
                (
                    r"1a882:\s+061b\s+lsls\s+r3,\s*r3,\s*#24",
                    r"1a886:.*and\.w\s+r4,\s*r4,\s*#983040",
                    r"1a892:\s+0224\s+lsls\s+r4,\s*r4,\s*#8",
                    r"1a89a:\s+7b14\s+ldrb\s+r4,\s*\[r2,\s*#12\]",
                    r"1a8a4:\s+7b54\s+ldrb\s+r4,\s*\[r2,\s*#13\]",
                    r"1a8a6:\s+7b92\s+ldrb\s+r2,\s*\[r2,\s*#14\]",
                    r"1a8b2:\s+f043 0301\s+orr\.w\s+r3,\s*r3,\s*#1",
                    r"1a8b6:\s+3128\s+adds\s+r1,\s*#40",
                    r"1a8b8:\s+f840 3021\s+str\.w\s+r3,\s*\[r0,\s*r1,\s*lsl\s+#2\]",
                ),
            ),
        ):
            for pattern in patterns:
                with self.subTest(pattern=pattern):
                    self.assertRegex(text, pattern)
        self.assertIn("200e:\tf013 ff0d", caller)

        # r1=1 produces local field 0 = 1; r2=r3=0 leave the
        # optional fields zero; byte +14 becomes (r2 XOR 1) = 1.
        fields = (1, 0, 0, 0, 0, 1)
        tctrl = (
            ((fields[0] & 0xF) << 24)
            | ((fields[1] & 0xF) << 16)
            | ((fields[2] & 0xF) << 8)
            | ((fields[3] & 1) << 1)
            | ((fields[4] & 1) << 2)
            | int(bool(fields[5]))
        )
        self.assertEqual(tctrl, 0x01000001)
        self.assertEqual(0x400A0000 + 4 * (40 + 6), 0x400A00B8)

        adc = (
            ROOT
            / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/periph/PERI_ADC.h"
        ).read_text()
        self.assertRegex(adc, r"TCTRL\[ADC_TCTRL_COUNT\];[^\n]*array offset: 0xA0, array step: 0x4")
        self.assertIn("#define ADC_TCTRL_HTEN_MASK                      (0x1U)", adc)
        self.assertIn("#define ADC_TCTRL_TCMD_MASK                      (0xF000000U)", adc)

    def test_exact_part_maps_request_enable_21_to_adc0_fifo0_channel21(self):
        root = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
        connections = (root / "drivers/fsl_inputmux_connections.h").read_text()
        inputmux = (root / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        common = (root / "cmsis/LPC5526_COMMON.h").read_text()
        self.assertRegex(common, r"#define INPUTMUX_BASE\s+\(0x40006000u\)")
        self.assertIn("#define DMA0_REQ_ENA_ID     0x740U", connections)
        self.assertIn("#define ENA_SHIFT           8U", connections)
        self.assertRegex(
            connections,
            r"kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna\s*=\s*21U\s*\+\s*\(DMA0_REQ_ENA_ID\s*<<\s*ENA_SHIFT\)",
        )
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")
        self.assertIn("INPUTMUX_DMA0_REQ_ENA_SET_SET_MASK       (0x7FFFFFU)", inputmux)
        self.assertEqual((0x740 << 8) + 21, 0x74015)

        image = FIRMWARE.read_bytes()
        for value in (0x00074015, 0x00074016, 0x40006740, 0x40006744, 0x40006748):
            needle = value.to_bytes(4, "little")
            self.assertNotIn(needle, image, f"unexpected exact word {value:#010x}")


if __name__ == "__main__":
    unittest.main()
