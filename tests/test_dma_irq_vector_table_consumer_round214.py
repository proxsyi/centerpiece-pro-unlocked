import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK_IRQ_HEADER = (
    ROOT
    / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h"
)
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
DATA_SOURCE_START = 0x23C3C
DATA_SOURCE_END = 0x2553C
DATA_DESTINATION_START = 0x20000000
IRQ_TABLE_FLASH_OFFSET = 0x24E80
IRQ_TABLE_RAM_START = 0x20001244


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def occurrences(image, value):
    needle = struct.pack("<I", value)
    return [match.start() for match in re.finditer(re.escape(needle), image)]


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


def forced_thumb_bl_sites(image_length, target):
    listing = disassemble(0, image_length)
    sites = []
    pattern = re.compile(
        r"\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x([0-9a-fA-F]+)\b"
    )
    for line in listing.splitlines():
        match = pattern.match(line)
        if match and int(match.group(2), 16) == target:
            sites.append(int(match.group(1), 16))
    return sites


class DmaIrqVectorTableConsumerRound214Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

    def test_startup_data_template_places_dma0_argument_and_handler_in_slot_one(self):
        # The separate startup-copy trace pins this source interval to RAM
        # [0x20000000, 0x20001900) when the candidate reset path executes.
        self.assertEqual(DATA_SOURCE_END - DATA_SOURCE_START, 0x1900)
        self.assertEqual(
            DATA_DESTINATION_START
            + (IRQ_TABLE_FLASH_OFFSET - DATA_SOURCE_START),
            IRQ_TABLE_RAM_START,
        )

        # The IRQ table is pairs of {argument, handler}: slot 0 occupies
        # [0x24e80, 0x24e88), and DMA0's slot 1 occupies [0x24e88, 0x24e90).
        self.assertEqual(
            [word(self.image, address) for address in range(0x24E80, 0x24E90, 4)],
            [0x00000000, 0x0001801D, 0x0001E218, 0x00018DCF],
        )
        self.assertEqual(occurrences(self.image, 0x1E218), [0x1E00C, 0x24E88])
        self.assertEqual(occurrences(self.image, 0x00018DCF), [0x24E8C])
        self.assertEqual(word(self.image, 0x24E88), 0x1E218)
        self.assertEqual(word(self.image, 0x24E8C), 0x18DCF)
        # This is candidate initializer data, not proof the reset copy ran.

    def test_dma0_vector_selects_the_relocated_slot_through_isr_wrapper(self):
        sdk_header = SDK_IRQ_HEADER.read_text()
        self.assertRegex(sdk_header, r"(?m)^\s*DMA0_IRQn\s*=\s*1,")
        # Cortex-M vector index is core exception count (16) plus IRQn; each
        # vector word is four bytes, so DMA0's candidate vector is at 0x44.
        self.assertEqual(word(self.image, 0x44), 0x0000C199)
        self.assertEqual(word(self.image, 0xC1B8), IRQ_TABLE_RAM_START)

        wrapper = disassemble(0xC198, 0xC1B6)
        self.assertRegex(wrapper, r"(?m)^\s*c19a:.*mrs\s+r0,\s*IPSR")
        self.assertRegex(wrapper, r"(?m)^\s*c19e:.*sub\.w\s+r0,\s*r0,\s*#16")
        self.assertRegex(wrapper, r"(?m)^\s*c1a2:.*mov\.w\s+r0,\s*r0,\s*lsl\s*#3")
        self.assertRegex(wrapper, r"(?m)^\s*c1a8:.*add\s+r1,\s*r0")
        self.assertRegex(wrapper, r"(?m)^\s*c1aa:.*ldmia\s+r1!,\s*\{r0,\s*r3\}")
        self.assertRegex(wrapper, r"(?m)^\s*c1ac:.*blx\s+r3")
        # With IPSR=16+DMA0_IRQn, this computes slot 1 at RAM 0x2000124c,
        # loading argument 0x1e218 and Thumb handler 0x18dcf.

    def test_irq_slot_writer_and_its_observed_caller_are_bounded(self):
        writer = disassemble(0xBB50, 0xBB5E)
        self.assertRegex(writer, r"(?m)^\s*bb50:.*ldr\s+r3,\s*\[pc,\s*#12\]")
        self.assertRegex(writer, r"(?m)^\s*bb52:.*str\.w\s+r2,\s*\[r3,\s*r0,\s*lsl\s*#3\]")
        self.assertRegex(writer, r"(?m)^\s*bb5a:.*str\s+r1,\s*\[r3,\s*#4\]")
        wrapper = disassemble(0x18024, 0x1803E)
        self.assertRegex(wrapper, r"(?m)^\s*1802a:.*mov\s+r1,\s*r2")
        self.assertRegex(wrapper, r"(?m)^\s*1802c:.*mov\s+r2,\s*r3")
        self.assertRegex(wrapper, r"(?m)^\s*1802e:.*bl\s+0xbb50")
        self.assertEqual(word(self.image, 0x63B8), 0x0001E5C0)
        self.assertEqual(word(self.image, 0x63BC), 0x00005F35)
        self.assertEqual(forced_thumb_bl_sites(len(self.image), 0x18024), [0x6386])
        self.assertEqual(forced_thumb_bl_sites(len(self.image), 0xBB50), [0x1802E])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        self.assertEqual(
            (int(rows[0x6154]["size_bytes"]), rows[0x6154]["name"]),
            (632, "configure_sctimer_channels_for_kscan_adc"),
        )
        self.assertLess(0x6386, 0x6154 + 632)
        caller = disassemble(0x6362, 0x638A)
        self.assertRegex(caller, r"(?m)^\s*6366:.*movs\s+r0,\s*#12")
        self.assertRegex(caller, r"(?m)^\s*6380:.*ldr\s+r3,\s*\[pc,\s*#52\]")
        self.assertRegex(caller, r"(?m)^\s*6382:.*ldr\s+r2,\s*\[pc,\s*#56\]")
        self.assertRegex(caller, r"(?m)^\s*6386:.*bl\s+0x18024")
        # This direct setup call selects IRQ index 12, not DMA0 index 1.
        # Other computed/indirect stores to the table are not excluded.


if __name__ == "__main__":
    unittest.main()
