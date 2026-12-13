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
INPUTMUX_SECURE = 0x50006000
DMA0_REQ_ENA_SET_NS = 0x40006748
HELPER_START = 0x1AC06
HELPER_END = 0x1AC14
DIRECT_HELPER_CALLS = (0x3210, 0x61A2, 0x61AC, 0xD198, 0xDD52, 0xDD64)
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
    0xD140: (
        0xD1BA,
        "configure_sctimer_output_channel",
        "ok",
        "5201c74de19c1215174024f3d858abff08c9b9b936d385ccced5afa7c80bd492",
    ),
    0x1AC06: (
        0x1AC14,
        "store_masked_low20_value_with_high12_byte_offset_at_indexed_word",
        "ok",
        "694e3c0eb2d04ad8cc2c4cd35eaa6bd956b13c2c810b7eb93cbdbcbdb89f3a09",
    ),
    0xDAE4: (
        0xDE9C,
        "dma_mcux_lpc_configure",
        "ok",
        "a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90",
    ),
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


class InputmuxDirectWriterBoundsRound270Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.helper = objdump(HELPER_START, HELPER_END)
        cls.dma_configure = objdump(0xDAE4, 0xDE9C)
        cls.output_channel = objdump(0xD140, 0xD1BA)
        cls.kscan_adc = objdump(0x6154, 0x63CC)
        cls.dma_setup = objdump(0x31E0, 0x3260)

    def test_image_and_exact_part_address_relationships_are_pinned(self):
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(common, r"#define INPUTMUX_BASE\s+\(0x50006000u\)")
        self.assertRegex(common, r"#define INPUTMUX_BASE_NS\s+\(0x40006000u\)")
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")
        self.assertEqual(INPUTMUX_NS + 0x748, DMA0_REQ_ENA_SET_NS)
        self.assertEqual(INPUTMUX_SECURE - INPUTMUX_NS, 0x10000000)

    def test_candidate_span_extents_and_hashes_match_manifest(self):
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

    def test_indexed_helper_address_and_payload_equation_matches_raw_code(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        row = rows[HELPER_START]
        self.assertEqual(
            (int(row["size_bytes"]), row["name"], row["decompile_status"]),
            (HELPER_END - HELPER_START,
             "store_masked_low20_value_with_high12_byte_offset_at_indexed_word",
             "ok"),
        )
        self.assertRegex(self.helper, r"(?m)^\s*1ac06:.*\bubfx\s+r3,\s*r2,\s*#0,\s*#20")
        self.assertRegex(self.helper, r"(?m)^\s*1ac0a:.*\badd\.w\s+r0,\s*r0,\s*r1,\s*lsl\s*#2")
        self.assertRegex(self.helper, r"(?m)^\s*1ac0e:.*\blsrs\s+r2,\s*r2,\s*#20")
        self.assertRegex(self.helper, r"(?m)^\s*1ac10:.*\bstr\s+r3,\s*\[r0,\s*r2\]")
        # Effective address is base + 4*index + (packed >> 20); only packed
        # bits 0..19 reach the stored payload.

    def test_all_forced_thumb_direct_helper_callsites_are_the_bounded_set(self):
        listing = objdump(0, len(self.image))
        call_sites = []
        for line in listing.splitlines():
            match = re.match(
                r"\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x([0-9a-fA-F]+)\b",
                line,
            )
            if match and int(match.group(2), 16) == HELPER_START:
                call_sites.append(int(match.group(1), 16))
        self.assertEqual(tuple(call_sites), DIRECT_HELPER_CALLS)
        # Forced-Thumb direct-call decoding is a bounded lead, not a proof of
        # instruction boundaries or absence of computed/indirect dispatch.

    def test_fixed_direct_callers_stay_near_the_nonsecure_base(self):
        self.assertEqual(word(self.image, 0x326C), INPUTMUX_NS)
        self.assertEqual(word(self.image, 0x3270), 0x0E000013)
        self.assertRegex(self.dma_setup, r"(?m)^\s*31f4:.*\bldr\s+r5,.*\(0x326c\)")
        self.assertRegex(self.dma_setup, r"(?m)^\s*320a:.*\bmov\s+r0,\s*r5")
        self.assertRegex(self.dma_setup, r"(?m)^\s*320c:.*\bmovs\s+r1,\s*#1")
        self.assertRegex(self.dma_setup, r"(?m)^\s*320e:.*\bldr\s+r2,.*\(0x3270\)")
        self.assertRegex(self.dma_setup, r"(?m)^\s*3210:.*\bbl\s+0x1ac06")
        packed_offset = word(self.image, 0x3270) >> 20
        self.assertEqual(INPUTMUX_NS + 4 * 1 + packed_offset, 0x400060E4)

        self.assertEqual(word(self.image, 0x63AC), INPUTMUX_NS)
        self.assertRegex(self.kscan_adc, r"(?m)^\s*6196:.*\bldr\s+r0,.*\(0x63ac\)")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*619c:.*\bmovs\s+r2,\s*#16")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*619e:.*\bmovs\s+r1,\s*#1")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61a0:.*\bldr\s+r0,.*\(0x63ac\)")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61a2:.*\bbl\s+0x1ac06")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61a6:.*\bmovs\s+r2,\s*#13")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61a8:.*\bmovs\s+r1,\s*#2")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61aa:.*\bldr\s+r0,.*\(0x63ac\)")
        self.assertRegex(self.kscan_adc, r"(?m)^\s*61ac:.*\bbl\s+0x1ac06")
        self.assertEqual((INPUTMUX_NS + 4, INPUTMUX_NS + 8), (0x40006004, 0x40006008))

    def test_output_channel_and_dynamic_configure_ranges_do_not_reach_secure_alias(self):
        self.assertEqual(word(self.image, 0xD1C4), INPUTMUX_NS)
        self.assertRegex(self.output_channel, r"(?m)^\s*d140:.*\bcmp\s+r0,\s*#64")
        self.assertRegex(self.output_channel, r"(?m)^\s*d144:.*\bmov\s+r7,\s*r0")
        self.assertRegex(self.output_channel, r"(?m)^\s*d148:.*\bbhi\.n\s+0xd1b4")
        self.assertRegex(self.output_channel, r"(?m)^\s*d14e:.*\bldrb\s+r4,\s*\[r2,\s*r0\]")
        self.assertRegex(self.output_channel, r"(?m)^\s*d152:.*\bbne\.n\s+0xd172")
        self.assertRegex(self.output_channel, r"(?m)^\s*d162:.*\badds\s+r4,\s*#1")
        self.assertRegex(self.output_channel, r"(?m)^\s*d164:.*\bcmp\s+r4,\s*#8")
        self.assertRegex(self.output_channel, r"(?m)^\s*d190:.*\bmov\s+r1,\s*r4")
        self.assertRegex(self.output_channel, r"(?m)^\s*d192:.*\badd\.w\s+r2,\s*r7,\s*#201326592")
        self.assertRegex(self.output_channel, r"(?m)^\s*d196:.*\bldr\s+r0,.*\(0xd1c4\)")
        self.assertRegex(self.output_channel, r"(?m)^\s*d198:.*\bbl\s+0x1ac06")
        # Existing table entries are loaded as bytes, so conservatively use
        # the full 0..255 value range rather than assuming allocated slots.
        packed_min = 0x0C000000
        packed_max = packed_min + 64
        self.assertEqual((packed_min >> 20, packed_max >> 20), (0xC0, 0xC0))
        output_max = INPUTMUX_NS + 0xC0 + 4 * 0xFF
        self.assertEqual(output_max, 0x400064BC)
        self.assertLess(output_max, DMA0_REQ_ENA_SET_NS)

        # In dma_mcux_lpc_configure, the first index is a slot counter starting
        # at zero and guarded by an 8-bit context count; the second is a 7-bit
        # field. The packed high 12 bits are an unsigned byte offset.
        prefix = objdump(0xDBEC, 0xDC04)
        r1_writes = re.findall(
            r"(?m)^\s*([0-9a-f]+):.*\b(?:movs?|ldr(?:\.w|b(?:\.w)?|h(?:\.w)?|"
            r"sb\.w)?|adds?|add\.w|subs?|sub\.w|uxtb(?:\.w)?|ubfx|lsls|"
            r"orrs?|ands?|eors?)\s+r1\s*,",
            prefix,
        )
        self.assertEqual(r1_writes, ["dbec"])
        self.assertRegex(self.dma_configure, r"(?m)^\s*dc82:.*\bmov\s+sl,\s*r1")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dc84:.*\bldrb\s+r0,\s*\[r3,\s*#13\]")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dc86:.*\buxtb\.w\s+r2,\s*sl")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dc8a:.*\bcmp\s+r2,\s*r0")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dc8c:.*\bbcc\.n\s+0xdcaa")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dcc8:.*\badd\.w\s*ip,\s*sl,\s*#1")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dcce:.*\bmov\s+sl,\s*ip")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dcd0:.*\bb\.n\s+0xdc86")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd4a:.*\bldr\s+r2,\s*\[r3,\s*#4\]")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd4c:.*\bmov\s+r1,\s*sl")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd4e:.*\bldr\s+r0,.*\(0xdeb0\)")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd50:.*\badd\s+r2,\s*r9")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd52:.*\bbl\s+0x1ac06")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd56:.*\bldr\s+r3,\s*\[sp,\s*#40\]")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd58:.*\bldrh\s+r1,\s*\[r5,\s*#2\]")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd5a:.*\bldr\s+r2,\s*\[r3,\s*#8\]")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd5c:.*\bldr\s+r0,.*\(0xdeb0\)")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd5e:.*\badd\s+r2,\s*sl")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd60:.*\bubfx\s+r1,\s*r1,\s*#5,\s*#7")
        self.assertRegex(self.dma_configure, r"(?m)^\s*dd64:.*\bbl\s+0x1ac06")
        self.assertEqual(word(self.image, 0xDEB0), INPUTMUX_NS)

        max_offset_dd52 = 0xFFF + 4 * 254
        max_offset_dd64 = 0xFFF + 4 * 127
        max_address_dd52 = INPUTMUX_NS + max_offset_dd52
        max_address_dd64 = INPUTMUX_NS + max_offset_dd64
        self.assertEqual((max_offset_dd52, max_address_dd52), (0x13F7, 0x400073F7))
        self.assertEqual((max_offset_dd64, max_address_dd64), (0x11FB, 0x400071FB))
        self.assertLess(max_address_dd52, INPUTMUX_SECURE)
        self.assertLess(max_address_dd64, INPUTMUX_SECURE)
        self.assertGreater(max_address_dd52, DMA0_REQ_ENA_SET_NS)
        # These dynamic bounds remain compatible with writes near the
        # nonsecure DMA0 request register, but the helper payload mask excludes
        # bit 21. Other writers/dispatch paths remain unaudited.


if __name__ == "__main__":
    unittest.main()
