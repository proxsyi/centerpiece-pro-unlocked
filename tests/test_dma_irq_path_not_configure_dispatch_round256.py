import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
SDK_IRQ_HEADER = (
    ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h"
)
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
DMA_OBJECT = 0x1E218
IRQ_TEMPLATE = 0x24E80
DMA0_IRQ_PAIR = IRQ_TEMPLATE + 8
DMA_API = 0x223EC
IRQ_WRAPPER = 0xC198
DMA_IRQ_STUB = 0x18DCE
DMA_IRQ_HANDLER = 0x10220


def u32(image: bytes, address: int) -> int:
    return struct.unpack_from("<I", image, address)[0]


def occurrences(image: bytes, value: int) -> tuple[int, ...]:
    needle = struct.pack("<I", value)
    return tuple(i for i in range(len(image) - 3) if image[i : i + 4] == needle)


def disassemble(start: int, stop: int) -> str:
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


class DmaIrqPathNotConfigureDispatchRound256Tests(unittest.TestCase):
    """Keep the DMA IRQ vector path distinct from API-slot dispatch."""

    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_dma_pointer_occurrence_is_irq_template_argument_not_api_entry(self):
        image = self.image
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        # The two exact object-pointer words are the phase-1 init argument and
        # the DMA0 IRQ-template argument. The IRQ record is {argument, handler}.
        self.assertEqual(occurrences(image, DMA_OBJECT), (0x1E00C, DMA0_IRQ_PAIR))
        self.assertEqual(
            [u32(image, address) for address in range(IRQ_TEMPLATE, IRQ_TEMPLATE + 16, 4)],
            [0, 0x1801D, DMA_OBJECT, 0x18DCF],
        )
        self.assertEqual(DMA0_IRQ_PAIR, 0x24E88)

        # Startup's candidate data-copy mapping places that pair at the slot
        # selected by the DMA0 vector wrapper; it is outside init-range records.
        data_source_start = 0x23C3C
        data_source_end = 0x2553C
        data_destination_start = 0x20000000
        self.assertEqual(data_source_end - data_source_start, 0x1900)
        self.assertTrue(
            data_source_start <= DMA0_IRQ_PAIR
            and DMA0_IRQ_PAIR + 8 <= data_source_end
        )
        ram_pair = data_destination_start + (DMA0_IRQ_PAIR - data_source_start)
        self.assertEqual(ram_pair, 0x2000124C)
        sdk_header = SDK_IRQ_HEADER.read_text(encoding="utf-8")
        self.assertRegex(sdk_header, r"(?m)^\s*DMA0_IRQn\s*=\s*1,")
        self.assertEqual(u32(image, 0x44), 0x0000C199)
        self.assertEqual(u32(image, 0xC1B8), 0x20001244)
        wrapper = disassemble(IRQ_WRAPPER, 0xC1B6)
        self.assertRegex(wrapper, r"(?m)^\s*c19a:.*mrs\s+r0,\s*IPSR")
        self.assertRegex(wrapper, r"(?m)^\s*c1aa:.*ldmia\s+r1!,\s*\{r0,\s*r3\}")
        self.assertRegex(wrapper, r"(?m)^\s*c1ac:.*blx\s+r3")
        init_boundaries = tuple(u32(image, 0x226BC + 4 * i) for i in range(6))
        self.assertEqual(
            init_boundaries,
            (0x1DFD0, 0x1DFD0, 0x1E038, 0x1E040, 0x1E1B0, 0x1E1E8),
        )
        init_ranges = tuple(zip(init_boundaries, init_boundaries[1:]))
        overlaps_init_range = any(
            start < DMA0_IRQ_PAIR + 8 and DMA0_IRQ_PAIR < end
            for start, end in init_ranges
        )
        self.assertFalse(overlaps_init_range)

        # This stub reads object +4 (the DMA context) and tail-branches to the
        # IRQ handler. It does not load the object's +8 API-table field.
        stub = disassemble(DMA_IRQ_STUB, DMA_IRQ_STUB + 8)
        for instruction in (
            "18dce:\t6843      \tldr\tr3, [r0, #4]",
            "18dd0:\t6818      \tldr\tr0, [r3, #0]",
            "18dd2:\tf7f7 ba25 \tb.w\t0x10220",
        ):
            self.assertIn(instruction, stub)
        self.assertEqual(u32(image, DMA_OBJECT + 4), 0x223D8)
        self.assertEqual(u32(image, DMA_OBJECT + 8), DMA_API)
        self.assertEqual(u32(image, DMA_API), 0xDAE5)

        # The bounded IRQ handler has dynamic event-callback BLX sites, but no
        # direct transfer to either the generic dispatcher or configure entry.
        with MANIFEST.open(newline="", encoding="utf-8") as manifest_file:
            rows = {int(row["address"], 16): row for row in csv.DictReader(manifest_file)}
        self.assertEqual(
            (rows[DMA_IRQ_HANDLER]["name"], int(rows[DMA_IRQ_HANDLER]["size_bytes"])),
            ("DMA_IRQHandle", 200),
        )
        handler = disassemble(DMA_IRQ_HANDLER, DMA_IRQ_HANDLER + 200)
        blx_sites = [
            int(match.group(1), 16)
            for line in handler.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):.*\bblx\s+r", line, re.I))
        ]
        self.assertEqual(blx_sites, [0x10288, 0x102B6, 0x102E4])
        direct_targets = [
            int(match.group(1), 16)
            for line in handler.splitlines()
            if (match := re.search(r"\b(?:bl(?:\.w)?|b(?:\.n|\.w)?)\s+0x([0-9a-f]+)\b", line, re.I))
        ]
        self.assertNotIn(0x1858, direct_targets)
        self.assertNotIn(0xDAE4, direct_targets)
        # Dynamic callbacks, other computed paths, registration, runtime
        # execution, and hardware behavior remain outside this bounded result.


if __name__ == "__main__":
    unittest.main()
