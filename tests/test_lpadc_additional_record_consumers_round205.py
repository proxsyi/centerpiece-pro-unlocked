import csv
import hashlib
import re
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


def image_word(image: bytes, address: int) -> int:
    return int.from_bytes(image[address : address + 4], "little")


class AdditionalLpadcRecordConsumersRound205Tests(unittest.TestCase):
    """Candidate-static callsite evidence; not runtime or pin-mapping proof."""

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(
            hashlib.sha256(FIRMWARE.read_bytes()).hexdigest(), EXPECTED_SHA256
        )

    def test_sample_reader_passes_the_fourth_record_for_command_one(self):
        body = objdump(0x2EE4, 0x2FCC)
        for pattern in (
            r"2f04:\s+4e31\s+ldr\s+r6,\s*\[pc,\s*#196\].*@\s*\(0x2fcc\)",
            r"2f06:\s+2101\s+movs\s+r1,\s*#1",
            r"2f08:\s+4630\s+mov\s+r0,\s*r6",
            r"2f0a:\s+4a31\s+ldr\s+r2,\s*\[pc,\s*#196\].*@\s*\(0x2fd0\)",
            r"2f0c:\s+f017 fcdf\s+bl\s+0x1a8ce",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)

        image = FIRMWARE.read_bytes()
        self.assertEqual(image_word(image, 0x2FCC), 0x400A0000)
        self.assertEqual(image_word(image, 0x2FD0), 0x200009FC)

        caller = objdump(0x2FDC, 0x3046)
        for pattern in (
            r"2ff0:\s+bb18\s+cbnz\s+r0,\s*0x303a",
            r"2ff2:\s+f000 fe3b\s+bl\s+0x3c6c",
            r"2ff6:\s+bb20\s+cbnz\s+r0,\s*0x3042",
            r"2ffc:\s+f7ff ff72\s+bl\s+0x2ee4",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(caller, pattern)

    def test_scanner_setup_uses_contiguous_records_for_slots_one_to_three(self):
        body = objdump(0x32A8, 0x3318)
        for pattern in (
            r"32aa:\s+4c1b\s+ldr\s+r4,\s*\[pc,\s*#108\].*@\s*\(0x3318\)",
            r"32ac:\s+4d1b\s+ldr\s+r5,\s*\[pc,\s*#108\].*@\s*\(0x331c\)",
            r"32b2:\s+2101\s+movs\s+r1,\s*#1",
            r"32b4:\s+f017 fb0b\s+bl\s+0x1a8ce",
            r"32ba:\s+f105 0224\s+add\.w\s+r2,\s*r5,\s*#36",
            r"32be:\s+2102\s+movs\s+r1,\s*#2",
            r"32c0:\s+f017 fb05\s+bl\s+0x1a8ce",
            r"32c4:\s+f105 0248\s+add\.w\s+r2,\s*r5,\s*#72",
            r"32c8:\s+2103\s+movs\s+r1,\s*#3",
            r"32cc:\s+f017 faff\s+bl\s+0x1a8ce",
            r"3314:\s+f012 bd8a\s+b\.w\s+0x15e2c",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)
        self.assertEqual(len(re.findall(r"\bbl\s+0x1a8ce\b", body)), 3)

        image = FIRMWARE.read_bytes()
        self.assertEqual(image_word(image, 0x3318), 0x400A0000)
        self.assertEqual(image_word(image, 0x331C), 0x20000990)
        self.assertEqual((0x20000990 + 36, 0x20000990 + 72), (0x200009B4, 0x200009D8))

    def test_scanner_initializer_has_a_direct_conditional_call_to_setup(self):
        body = objdump(0xEB14, 0xEB38)
        self.assertRegex(body, r"eb1a:\s+b102\s+cbz\s+r2,\s*0xeb1e")
        self.assertRegex(body, r"eb24:\s+f7f4 fb5c\s+bl\s+0x31e0")
        self.assertRegex(body, r"eb28:\s+f7f4 fbbe\s+bl\s+0x32a8")

    def test_source_models_the_observed_record_pointer_arithmetic(self):
        source = (ROOT / "src/module_00002000_00003fff.c").read_text()
        reader = re.search(
            r"(?m)^\s*\* address:\s+0x00002ee4\s*$.*?"
            r"(?=^\s*/\* =+\n\s*\* address:\s+0x00002fdc\s*$)",
            source,
            re.S,
        )
        setup = re.search(
            r"(?m)^\s*\* address:\s+0x000032a8\s*$.*?"
            r"(?=^\s*/\* =+\n\s*\* address:\s+0x00003324\s*$)",
            source,
            re.S,
        )
        self.assertIsNotNone(reader, "sample-reader source extent is missing")
        self.assertIsNotNone(setup, "scanner-setup source extent is missing")
        assert reader is not None
        assert setup is not None

        with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
            manifest = {
                int(row["address"], 16): row for row in csv.DictReader(handle)
            }
        for address, name, size in (
            (0x2EE4, "read_nine_scaled_lpadc_samples", 232),
            (0x32A8, "configure_lpadc_commands_and_enable_trigger", 112),
        ):
            row = manifest[address]
            self.assertEqual(
                (row["name"], int(row["size_bytes"]), row["decompile_status"]),
                (name, size, "ok"),
            )

        image = FIRMWARE.read_bytes()
        self.assertEqual(
            hashlib.sha256(image[0x2EE4:0x2FCC]).hexdigest(),
            "87e61b316e03f7b16ff397ad9dc9cdc339b90ad2e3be82ef9fd0daeb23d7ed5a",
        )
        self.assertEqual(
            hashlib.sha256(image[0x32A8:0x3318]).hexdigest(),
            "512fb062cea5d8363ed712d54abd1c45f5810cb7ec91611b1e312f0357f8f10e",
        )

        self.assertIn("LPADC_SetConvCommandConfig(DAT_00002fcc,1,DAT_00002fd0);", reader.group())
        self.assertIn("LPADC_SetConvCommandConfig(DAT_00003318,1,DAT_0000331c);", setup.group())
        self.assertIn("LPADC_SetConvCommandConfig(iVar1,2,iVar2 + 0x24);", setup.group())
        self.assertIn("LPADC_SetConvCommandConfig(iVar1,3,iVar2 + 0x48);", setup.group())


if __name__ == "__main__":
    unittest.main()
