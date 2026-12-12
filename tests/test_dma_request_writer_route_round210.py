import csv
import hashlib
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
ENTRY, END = 0x31E0, 0x3260
ENTRY_NAME = "configure_and_start_dma_channel_transfer"
ENTRY_SHA256 = "00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc"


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


class DmaRequestWriterRouteRound210Tests(unittest.TestCase):
    def test_candidate_call_selects_sct0_dma_request_in_dma_input_trigger_mux(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        entry = image[ENTRY:END]
        self.assertEqual(len(entry), 128)
        self.assertEqual(hashlib.sha256(entry).hexdigest(), ENTRY_SHA256)

        raw = objdump(ENTRY, END)
        for instruction in (
            r"31e0:\s+b5f0\s+push\s+\{r4, r5, r6, r7, lr\}",
            r"31f4:\s+4d1d\s+ldr\s+r5,\s*\[pc,\s*#116\].*@\s*\(0x326c\)",
            r"320a:\s+4628\s+mov\s+r0,\s*r5",
            r"320c:\s+2101\s+movs\s+r1,\s*#1",
            r"320e:\s+4a18\s+ldr\s+r2,\s*\[pc,\s*#96\].*@\s*\(0x3270\)",
            r"3210:\s+f017 fcf9\s+bl\s+0x1ac06",
            r"325e:\s+bdf0\s+pop\s+\{r4, r5, r6, r7, pc\}",
        ):
            with self.subTest(instruction=instruction):
                self.assertRegex(raw, instruction)

        with (ROOT / "MANIFEST.csv").open(newline="") as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        row = next(row for row in rows if int(row["address"], 16) == ENTRY)
        self.assertEqual(
            (row["name"], int(row["size_bytes"]), row["decompile_status"]),
            (ENTRY_NAME, END - ENTRY, "ok"),
        )

        literal_base = int.from_bytes(image[0x326C:0x3270], "little")
        encoded = int.from_bytes(image[0x3270:0x3274], "little")
        self.assertEqual(image[0x326C:0x3270], bytes.fromhex("00600040"))
        self.assertEqual(image[0x3270:0x3274], bytes.fromhex("1300000e"))
        self.assertEqual(literal_base, 0x40006000)
        self.assertEqual(encoded, 0x0E000013)

        register_byte_offset = encoded >> 20
        payload = encoded & 0x000FFFFF
        index = 1
        destination = literal_base + 4 * index + register_byte_offset
        self.assertEqual((register_byte_offset, payload), (0xE0, 0x13))
        self.assertEqual(destination, 0x400060E4)

        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(
            inputmux,
            r"DMA0_ITRIG_INMUX\[INPUTMUX_DMA0_ITRIG_INMUX_COUNT\];[^\n]*"
            r"array offset: 0xE0, array step: 0x4",
        )
        self.assertIn("0b10011..SCT0 DMA request 0", inputmux)
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")
        self.assertNotEqual(destination, 0x40006000 + 0x748)

        # This characterizes a candidate DMA0 trigger-input selection only;
        # it does not prove the function executes or enable DMA request bit 21.


if __name__ == "__main__":
    unittest.main()
