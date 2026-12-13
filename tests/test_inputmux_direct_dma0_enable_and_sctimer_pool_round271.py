import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
INPUTMUX_NS = 0x40006000
DMA0_NS = 0x40082000
DMA0_ENABLESET = DMA0_NS + 0x20
DMA0_REQ_ENA_SET = INPUTMUX_NS + 0x748
SPANS = {
    0x31E0: (
        0x3260,
        "configure_and_start_dma_channel_transfer",
        "ok",
        "00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc",
    ),
    0x6154: (
        0x63CC,
        "configure_sctimer_channels_for_kscan_adc",
        "ok",
        "d6c9dd162002f492da173c5bb0f0d53fc98e141eb3b7ca8d53c3a7d32249572b",
    ),
}
POOL_WORDS = {
    0x63A4: 0x000233AF,
    0x63A8: 0x40085000,
    0x63AC: 0x40006000,
    0x63B0: 0x200063E4,
    0x63B4: 0x200063E0,
    0x63B8: 0x0001E5C0,
    0x63BC: 0x00005F35,
    0x63C0: 0xE000E100,
    0x63C4: 0x200063EC,
    0x63C8: 0x200063E8,
}
LITERAL_LOADS = {
    0x6168: (0x63A4, "r0"),
    0x6176: (0x63C0, "fp"),
    0x6186: (0x63A8, "r4"),
    0x6196: (0x63AC, "r0"),
    0x61A0: (0x63AC, "r0"),
    0x61AA: (0x63AC, "r0"),
    0x61B8: (0x63C4, "sl"),
    0x61E0: (0x63C8, "r9"),
    0x636E: (0x63B0, "r3"),
    0x637C: (0x63B4, "r3"),
    0x6380: (0x63B8, "r3"),
    0x6382: (0x63BC, "r2"),
}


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


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def instruction_rows(listing):
    rows = {}
    pattern = re.compile(
        r"\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+)+"
        r"([a-z][a-z0-9.]*)\s*(.*)"
    )
    for line in listing.splitlines():
        match = pattern.match(line)
        if match:
            rows[int(match.group(1), 16)] = (
                match.group(2).lower(),
                match.group(3).strip(),
            )
    return rows


class InputmuxDirectDma0EnableAndSctimerPoolRound271Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.dma_setup = objdump(0x31E0, 0x3260)
        cls.kscan_code = objdump(0x6154, 0x63A4)
        cls.kscan_full = objdump(0x6154, 0x63CC)
        cls.kscan_rows = instruction_rows(cls.kscan_code)

    def test_candidate_image_and_bounded_manifest_spans_are_pinned(self):
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        for start, (end, name, status, digest) in SPANS.items():
            with self.subTest(start=hex(start)):
                row = rows[start]
                self.assertEqual(
                    (start + int(row["size_bytes"]), row["name"], row["decompile_status"]),
                    (end, name, status),
                )
                self.assertEqual(
                    hashlib.sha256(self.image[start:end]).hexdigest(), digest
                )

    def test_direct_dma_enable_store_is_enable_set_bit1_not_request_enable_bit21(self):
        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        dma = (SDK / "cmsis/periph/PERI_DMA.h").read_text()
        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(common, r"#define DMA0_BASE_NS\s+\(0x40082000u\)")
        self.assertRegex(common, r"#define SCT0_BASE_NS\s+\(0x40085000u\)")
        self.assertRegex(dma, r"#define DMA_CHANNEL_COUNT\s+23u")
        self.assertRegex(
            dma,
            r"ENABLESET;[^\n]*array offset: 0x20, array step: 0x5C",
        )
        self.assertRegex(
            dma,
            r"Bit n enables or disables DMA channel n\.",
        )
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")

        self.assertEqual(word(self.image, 0x3264), DMA0_NS)
        self.assertRegex(self.dma_setup, r"(?m)^\s*31ee:.*ldr\s+r1,.*\(0x3264\)")
        self.assertRegex(self.dma_setup, r"(?m)^\s*31f2:.*ldr\s+r3,\s*\[r1,\s*#32\]")
        self.assertRegex(self.dma_setup, r"(?m)^\s*31f6:.*orr\.w\s+r3,\s*r3,\s*#2")
        self.assertRegex(self.dma_setup, r"(?m)^\s*31fa:.*str\s+r3,\s*\[r1,\s*#32\]")

        self.assertEqual(DMA0_ENABLESET, 0x40082020)
        self.assertEqual(1 << 1, 0x2)
        self.assertEqual((0x2 & (1 << 21)), 0)
        self.assertEqual(DMA0_REQ_ENA_SET, 0x40006748)
        self.assertNotEqual(DMA0_ENABLESET, DMA0_REQ_ENA_SET)
        # This candidate-static store targets DMA0.ENABLESET bit 1. It does not
        # establish the separate INPUTMUX request-enable bit 21 or runtime use.

    def test_sctimer_tail_words_are_literal_operands_after_direct_branch(self):
        self.assertEqual(word(self.image, 0x63AC), INPUTMUX_NS)
        self.assertEqual(
            {pool: word(self.image, pool) for pool in POOL_WORDS},
            POOL_WORDS,
        )

        for site, (pool, register) in LITERAL_LOADS.items():
            with self.subTest(site=hex(site)):
                self.assertIn(site, self.kscan_rows)
                mnemonic, operands = self.kscan_rows[site]
                self.assertTrue(mnemonic.startswith("ldr"), (site, mnemonic, operands))
                self.assertRegex(operands, rf"\b{register}\b")
                self.assertRegex(operands, rf"\b0x{pool:x}\b")

        branch = self.kscan_rows[0x63A2]
        self.assertEqual(branch[0], "b.n")
        self.assertRegex(branch[1], r"0x61d8")

        branch_mnemonics = re.compile(
            r"^(?:b(?:eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?"
            r"(?:\.n|\.w)?|bl(?:\.w)?|cbz|cbnz)$"
        )
        targets = []
        for address, (mnemonic, operands) in self.kscan_rows.items():
            if not branch_mnemonics.match(mnemonic):
                continue
            target = re.search(r"\b0x([0-9a-f]+)\b", operands)
            if target:
                targets.append((address, int(target.group(1), 16)))
        self.assertFalse(
            [(site, target) for site, target in targets if 0x63A4 <= target < 0x63CC]
        )
        # This bounded direct-target scan does not exclude indirect entries.

        full_rows = instruction_rows(self.kscan_full)
        for address in (0x63A8, 0x63AC, 0x63B0, 0x63B4):
            with self.subTest(pool_decode=hex(address)):
                self.assertTrue(full_rows[address][0].startswith("str"))
                self.assertIn(address, POOL_WORDS)

        self.assertEqual(self.kscan_rows[0x6370][0], "str")
        self.assertRegex(self.kscan_rows[0x6370][1], r"\[r3(?:,\s*#0)?\]")
        self.assertEqual(self.kscan_rows[0x637E][0], "str")
        self.assertRegex(self.kscan_rows[0x637E][1], r"\[r3(?:,\s*#0)?\]")
        # At these reachable store sites r3 came from literal words 0x200063e4
        # and 0x200063e0, not from the INPUTMUX literal at 0x63ac. Object
        # ownership and runtime execution remain unassigned/unobserved.


if __name__ == "__main__":
    unittest.main()
