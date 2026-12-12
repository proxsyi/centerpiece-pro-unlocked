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
BASE_POOLS = (0x326C, 0x63AC, 0xD1C4, 0xD9E4, 0xDEB0)
BASE_LOADS = {
    0x31F4: 0x326C,
    0x6196: 0x63AC,
    0x61A0: 0x63AC,
    0x61AA: 0x63AC,
    0xD18A: 0xD1C4,
    0xD196: 0xD1C4,
    0xD19C: 0xD1C4,
    0xD9BE: 0xD9E4,
    0xDD4E: 0xDEB0,
    0xDD5C: 0xDEB0,
}
CALLS = {
    0x3206: 0x1ABF8,
    0x3210: 0x1AC06,
    0x6198: 0x1ABF8,
    0x61A2: 0x1AC06,
    0x61AC: 0x1AC06,
    0xD18C: 0x1ABF8,
    0xD198: 0x1AC06,
    0xD19E: 0x1AC14,
    0xD9C0: 0x1ABF8,
    0xDD52: 0x1AC06,
    0xDD64: 0x1AC06,
}
EXTENTS = {
    0x31E0: (0x3260, "configure_and_start_dma_channel_transfer", "ok"),
    0x6154: (0x63CC, "configure_sctimer_channels_for_kscan_adc", "ok"),
    0xD140: (0xD1BA, "configure_sctimer_output_channel", "ok"),
    0xD998: (0xD9E2, "initialize_dma_driver_state_arrays_and_return_zero", "raw-reconstructed"),
    0xDAE4: (0xDE9C, "dma_mcux_lpc_configure", "ok"),
    0x1ABF8: (0x1AC06, "write_word_0x800_to_0x40000220", "ok"),
    0x1AC06: (0x1AC14, "store_masked_low20_value_with_high12_byte_offset_at_indexed_word", "ok"),
    0x1AC14: (0x1AC22, "write_word_0x800_to_0x40000240", "ok"),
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


class DmaInputmuxBaseLiteralAuditRound211Tests(unittest.TestCase):
    def test_exact_base_literals_and_loads_are_bounded_candidate_sites(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        base_word = struct.pack("<I", 0x40006000)
        base_offsets = tuple(
            offset
            for offset in range(len(image) - 3)
            if image[offset : offset + 4] == base_word
        )
        self.assertEqual(base_offsets, BASE_POOLS)

        full = objdump(0, len(image))
        load_refs = {}
        for line in full.splitlines():
            match = re.match(
                r"\s*([0-9a-fA-F]+):.*\bldr(?:\.w)?\s+r\d+,\s*"
                r"\[pc,.*@\s*\(0x([0-9a-fA-F]+)\)",
                line,
            )
            if match and int(match.group(2), 16) in BASE_POOLS:
                load_refs[int(match.group(1), 16)] = int(match.group(2), 16)
        self.assertEqual(load_refs, BASE_LOADS)

        with (ROOT / "MANIFEST.csv").open(newline="") as manifest_file:
            rows = {int(row["address"], 16): row for row in csv.DictReader(manifest_file)}
        for address, (end, name, status) in EXTENTS.items():
            row = rows[address]
            self.assertEqual(
                (int(row["address"], 16) + int(row["size_bytes"]), row["name"], row["decompile_status"]),
                (end, name, status),
            )

        decoded_calls = {}
        known_targets = set(CALLS.values())
        for line in full.splitlines():
            match = re.match(
                r"\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x([0-9a-fA-F]+)\b",
                line,
            )
            if match and int(match.group(2), 16) in known_targets:
                decoded_calls[int(match.group(1), 16)] = int(match.group(2), 16)
        self.assertEqual(decoded_calls, CALLS)

        for address, target in CALLS.items():
            containing = next(
                (start, end)
                for start, (end, _name, _status) in EXTENTS.items()
                if start <= address < end
            )
            self.assertLessEqual(containing[0], address)
            self.assertLess(address, containing[1])
            self.assertLess(target, EXTENTS[target][0])

    def test_fixed_write_helpers_ignore_inputmux_base_and_target_syscon(self):
        write_220 = objdump(0x1ABF8, 0x1AC06)
        self.assertRegex(write_220, r"1abf8:.*mov\.w\s+r3,\s*#1073741824.*0x40000000")
        self.assertRegex(write_220, r"1abfc:.*mov\.w\s+r2,\s*#2048.*0x800")
        self.assertRegex(write_220, r"1ac00:.*str\.w\s+r2,\s*\[r3,\s*#544\].*0x220")

        write_240 = objdump(0x1AC14, 0x1AC22)
        self.assertRegex(write_240, r"1ac14:.*mov\.w\s+r3,\s*#1073741824.*0x40000000")
        self.assertRegex(write_240, r"1ac18:.*mov\.w\s+r2,\s*#2048.*0x800")
        self.assertRegex(write_240, r"1ac1c:.*str\.w\s+r2,\s*\[r3,\s*#576\].*0x240")

    def test_d140_packed_call_cannot_address_dma0_request_enable_register(self):
        raw = objdump(0xD140, 0xD1BA)
        for instruction in (
            r"d140:.*cmp\s+r0,\s*#64",
            r"d144:.*mov\s+r7,\s*r0",
            r"d14e:.*ldrb\s+r4,\s*\[r2,\s*r0\]",
            r"d154:.*movs\s+r4,\s*#0",
            r"d162:.*adds\s+r4,\s*#1",
            r"d164:.*cmp\s+r4,\s*#8",
            r"d190:.*mov\s+r1,\s*r4",
            r"d192:.*add\.w\s+r2,\s*r7,\s*#201326592.*0xc000000",
            r"d196:.*ldr\s+r0,.*\(0xd1c4\)",
            r"d198:.*bl\s+0x1ac06",
        ):
            with self.subTest(instruction=instruction):
                self.assertRegex(raw, instruction)

        # The existing-map index is an LDRB value; an unassigned slot is
        # replaced by the bounded 0..7 allocation loop before this call.
        max_encoded = 0x0C000000 + 64
        self.assertEqual((max_encoded >> 20, max_encoded & 0x000FFFFF), (0xC0, 64))
        self.assertLess((max_encoded >> 20) + 4 * 0xFF, 0x748)

        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(inputmux, r"PINTSEL\[INPUTMUX_PINTSEL_COUNT\];[^\n]*array offset: 0xC0, array step: 0x4")
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")

    def test_indexed_writer_masks_payload_below_dma_request_enable_bit(self):
        writer = objdump(0x1AC06, 0x1AC14)
        self.assertRegex(writer, r"1ac06:.*ubfx\s+r3,\s*r2,\s*#0,\s*#20")
        self.assertRegex(writer, r"1ac0a:.*add\.w\s+r0,\s*r0,\s*r1,\s*lsl\s*#2")
        self.assertRegex(writer, r"1ac0e:.*lsrs\s+r2,\s*r2,\s*#20")
        self.assertRegex(writer, r"1ac10:.*str\s+r3,\s*\[r0,\s*r2\]")

        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(inputmux, r"PINTSEL\[INPUTMUX_PINTSEL_COUNT\];[^\n]*array offset: 0xC0, array step: 0x4")
        self.assertRegex(inputmux, r"DMA0_ITRIG_INMUX\[INPUTMUX_DMA0_ITRIG_INMUX_COUNT\];[^\n]*array offset: 0xE0, array step: 0x4")
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")

        image = FIRMWARE.read_bytes()
        for address in (0x40006740, 0x40006744, 0x40006748):
            word = struct.pack("<I", address)
            self.assertNotIn(word, image)
        # The literal/immediate absence is only a static lead; computed and
        # indirect MMIO writers are not excluded by this test.


if __name__ == "__main__":
    unittest.main()
