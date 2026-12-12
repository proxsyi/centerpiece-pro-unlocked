import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
RAM_BASE = 0x20000000
RAM_DATA_END = 0x20001900
IMAGE_DATA_SOURCE = 0x00023C3C
RECORD_STRIDE = 0x24
RECORD_WORDS = {
    0x20000990: (3, 0, 2, 1, 1, 0, 0, 0, 0),
    0x200009B4: (0, 2, 3, 0, 0, 0, 0, 0, 0),
    0x200009D8: (3, 3, 0, 1, 1, 0, 0, 0, 0),
    0x200009FC: (3, 0, 0, 1, 4, 0, 0, 0, 0),
}
RECORD_POINTER_LITERAL_OFFSETS = {
    0x20000990: (0x2068, 0x2450, 0x24F4, 0x331C),
    0x200009B4: (0x206C, 0x2454, 0x24F8),
    0x200009D8: (0x2070, 0x2458, 0x24FC),
    0x200009FC: (0x2444, 0x2FD0),
}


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


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


class LpadcRecordInitialValuesRound206Tests(unittest.TestCase):
    """Candidate startup-template bytes, not observed live SRAM values."""

    def test_startup_data_copy_initializes_the_four_lpadc_record_templates(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        self.assertEqual(int.from_bytes(image[4:8], "little"), 0x0000BE8D)

        reset = objdump(0xBE8C, 0xBEB6)
        self.assertRegex(reset, r"beb2:\s+f000 f8c5\s+bl\s+0xc040")
        startup = objdump(0xC040, 0xC092)
        startup_flat = " ".join(startup.split())
        self.assertIn("c082: f007 fcdb bl 0x13a3c", startup_flat)
        self.assertIn("c086: f008 fca7 bl 0x149d8", startup_flat)

        data_copy = objdump(0x149D8, 0x149F4)
        for pattern in (
            r"149da:\s+4806\s+ldr\s+r0,\s*\[pc,\s*#24\].*@\s*\(0x149f4\)",
            r"149dc:\s+4a06\s+ldr\s+r2,\s*\[pc,\s*#24\].*@\s*\(0x149f8\)",
            r"149de:\s+4907\s+ldr\s+r1,\s*\[pc,\s*#28\].*@\s*\(0x149fc\)",
            r"149e0:\s+1a12\s+subs\s+r2,\s*r2,\s*r0",
            r"149e2:\s+f008 fc36\s+bl\s+0x1d252",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(data_copy, pattern)

        self.assertEqual(int.from_bytes(image[0x149F4:0x149F8], "little"), RAM_BASE)
        self.assertEqual(int.from_bytes(image[0x149F8:0x149FC], "little"), RAM_DATA_END)
        self.assertEqual(int.from_bytes(image[0x149FC:0x14A00], "little"), IMAGE_DATA_SOURCE)
        self.assertEqual(RAM_DATA_END - RAM_BASE, 0x1900)

        copy_thunk = objdump(0x1D252, 0x1D256)
        self.assertIn("b.w\t0x1de88", copy_thunk)
        copy_body = objdump(0x1DE88, 0x1DEA2)
        for instruction in (
            "add\tr2, r1",
            "ldrb.w\tr4, [r1], #1",
            "strb.w\tr4, [r3, #1]!",
            "pop\t{r4, pc}",
        ):
            self.assertIn(instruction, copy_body)

        rows = manifest_rows()
        self.assertEqual(rows[0x149D8]["name"], "z_data_copy")
        self.assertEqual(rows[0x149D8]["size_bytes"], "28")
        self.assertEqual(rows[0x1D252]["name"], "thunk_copy_bytes")
        self.assertEqual(rows[0x1DE88]["name"], "copy_bytes")

        for record_address, expected_words in RECORD_WORDS.items():
            with self.subTest(record=hex(record_address)):
                self.assertLessEqual(RAM_BASE, record_address)
                self.assertLess(record_address + RECORD_STRIDE, RAM_DATA_END)
                source_address = IMAGE_DATA_SOURCE + (record_address - RAM_BASE)
                start = source_address
                stop = start + RECORD_STRIDE
                self.assertLessEqual(stop, len(image))
                observed_words = tuple(
                    int.from_bytes(image[offset : offset + 4], "little")
                    for offset in range(start, stop, 4)
                )
                self.assertEqual(observed_words, expected_words)

        self.assertEqual(
            tuple(RECORD_WORDS[address][1] for address in RECORD_WORDS),
            (0, 2, 3, 0),
        )

    def test_raw_pointer_literal_occurrences_match_the_bounded_reference_set(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        for record_address, expected_offsets in RECORD_POINTER_LITERAL_OFFSETS.items():
            with self.subTest(record=hex(record_address)):
                literal = record_address.to_bytes(4, "little")
                offsets = []
                cursor = 0
                while True:
                    cursor = image.find(literal, cursor)
                    if cursor < 0:
                        break
                    offsets.append(cursor)
                    cursor += 1
                self.assertEqual(tuple(offsets), expected_offsets)

    def test_candidate_zero_fill_range_is_disjoint_from_lpadc_records(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        clear = objdump(0x13A3C, 0x13A4C)
        for pattern in (
            r"13a3e:\s+4803\s+ldr\s+r0,\s*\[pc,\s*#12\].*@\s*\(0x13a4c\)",
            r"13a40:\s+4a03\s+ldr\s+r2,\s*\[pc,\s*#12\].*@\s*\(0x13a50\)",
            r"13a42:\s+2100\s+movs\s+r1,\s*#0",
            r"13a44:\s+1a12\s+subs\s+r2,\s*r2,\s*r0",
            r"13a46:\s+f009 fc02\s+bl\s+0x1d24e",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(clear, pattern)
        self.assertRegex(objdump(0x1D24E, 0x1D252), r"b\.w\s+0x1ded6")

        zero_start = int.from_bytes(image[0x13A4C:0x13A50], "little")
        zero_end = int.from_bytes(image[0x13A50:0x13A54], "little")
        copy_start = int.from_bytes(image[0x149F4:0x149F8], "little")
        copy_end = int.from_bytes(image[0x149F8:0x149FC], "little")
        self.assertEqual((zero_start, zero_end), (0x20001A00, 0x20009C94))
        self.assertEqual((copy_start, copy_end), (0x20000000, 0x20001900))

        for record_address in RECORD_WORDS:
            record_end = record_address + RECORD_STRIDE
            with self.subTest(record=hex(record_address)):
                self.assertLessEqual(copy_start, record_address)
                self.assertLessEqual(record_end, copy_end)
                self.assertFalse(zero_start < record_end and record_address < zero_end)

    def test_exact_part_sdk_places_channel_number_at_record_offset_four(self):
        sdk = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
        features = (sdk / "cmsis/LPC5526_features.h").read_text()
        header = (sdk / "drivers/fsl_lpadc.h").read_text()
        self.assertRegex(features, r"#define FSL_FEATURE_LPADC_HAS_CMDL_CSCALE\s+\(0\)")
        command = re.search(
            r"typedef struct\s*\{(?P<body>.*?)\}\s*lpadc_conv_command_config_t;",
            header[
                header.index("Define structure to keep the configuration for conversion command.")
            :],
            re.S,
        )
        self.assertIsNotNone(command)
        assert command is not None
        command_body = " ".join(command.group("body").split())
        sample_mode = "lpadc_sample_channel_mode_t sampleChannelMode;"
        channel_number = "uint32_t channelNumber;"
        self.assertIn(sample_mode, command_body)
        self.assertIn(channel_number, command_body)
        self.assertLess(command_body.index(sample_mode), command_body.index(channel_number))


if __name__ == "__main__":
    unittest.main()
