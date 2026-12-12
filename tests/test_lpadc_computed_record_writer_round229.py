import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
KNOWN_RECORDS = (0x20000990, 0x200009B4, 0x200009D8, 0x200009FC)
KNOWN_RECORD_END = 0x20000A20
CONTEXT_BASE_LEAD = 0x200008DC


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


def manifest_row(address: int):
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return next(
            row for row in csv.DictReader(handle) if int(row["address"], 16) == address
        )


class LpadcComputedRecordWriterRound229Tests(unittest.TestCase):
    """Pin a candidate computed record writer without asserting runtime aliasing."""

    def test_descriptor_parser_builds_and_writes_a_36_byte_context_slot(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        row = manifest_row(0x1889E)
        self.assertEqual(row["name"], "parse_and_initialize_endpoint_descriptor")
        self.assertEqual(row["size_bytes"], "122")

        body = objdump(0x1889E, 0x18918)
        for instruction in (
            "188a2:\t790f      \tldrb\tr7, [r1, #4]",
            "188a6:\tf007 071f \tand.w\tr7, r7, #31",
            "188aa:\t2f0e      \tcmp\tr7, #14",
            "188ac:\t6906      \tldr\tr6, [r0, #16]",
            "188be:\t2524      \tmovs\tr5, #36",
            "188c0:\t437d      \tmuls\tr5, r7",
            "188c2:\tf105 00b4 \tadd.w\tr0, r5, #180",
            "188c6:\t4430      \tadd\tr0, r6",
            "188cc:\tf002 f83d \tbl\t0x1a94a",
            "188e8:\tf885 30b4 \tstrb.w\tr3, [r5, #180]",
            "188fa:\tfb03 6607 \tmla\tr6, r3, r7, r6",
            "18900:\tf8c6 80b8 \tstr.w\tr8, [r6, #184]",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, body)

        zero_helper = objdump(0x1A94A, 0x1A95E)
        for instruction in (
            "1a94c:\t2223      \tmovs\tr2, #35",
            "1a952:\t3001      \tadds\tr0, #1",
            "1a954:\tf003 fabf \tbl\t0x1ded6",
            "1a958:\t2300      \tmovs\tr3, #0",
            "1a95a:\t7023      \tstrb\tr3, [r4, #0]",
        ):
            with self.subTest(zero_helper_instruction=instruction):
                self.assertIn(instruction, zero_helper)

    def test_lpadc_consumer_uses_the_same_context_field_and_36_byte_slots(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        row = manifest_row(0x18A04)
        self.assertEqual(row["name"], "apply_lpadc_command_config_under_semaphore_guard")
        self.assertEqual(row["size_bytes"], "234")

        body = objdump(0x18A04, 0x18A86)
        for instruction in (
            "18a08:\t6903      \tldr\tr3, [r0, #16]",
            "18a10:\tf103 0848 \tadd.w\tr8, r3, #72",
            "18a4c:\t6924      \tldr\tr4, [r4, #16]",
            "18a4e:\tf504 722b \tadd.w\tr2, r4, #684",
            "18a72:\t9203      \tstr\tr2, [sp, #12]",
            "18a74:\tf001 ff2b \tbl\t0x1a8ce",
            "18a80:\tf1a2 0224 \tsub.w\tr2, r2, #36",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, body)

    def test_only_a_conditional_base_value_aliases_the_known_sram_records(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        # The writer formula is base + 0xb4 + 36*index. If, and only if, the
        # dynamic object field equals this candidate base, the first four slots
        # align with the four startup-template records characterized earlier.
        starts = tuple(CONTEXT_BASE_LEAD + 0xB4 + 36 * index for index in range(15))
        self.assertEqual(starts[:4], KNOWN_RECORDS)
        self.assertEqual(starts[0], 0x20000990)
        self.assertEqual(starts[-1] + 36, 0x20000BAC)
        self.assertEqual(starts[0] + 15 * 36, 0x20000BAC)
        self.assertEqual(KNOWN_RECORDS[0] + 36, KNOWN_RECORDS[1])
        self.assertEqual(KNOWN_RECORDS[-1] + 36, KNOWN_RECORD_END)

        # No exact stored base word occurs in this image. This does not exclude
        # arithmetic construction, fields written at runtime, or indirect setup.
        exact_base_words = tuple(
            offset
            for offset in range(len(image) - 3)
            if int.from_bytes(image[offset : offset + 4], "little") == CONTEXT_BASE_LEAD
        )
        self.assertEqual(exact_base_words, ())

        # Candidate pointer-table-shaped data references both bounded methods;
        # its presence is not proof that a dispatcher invokes either entry.
        self.assertEqual(int.from_bytes(image[0x1E598 : 0x1E59C], "little"), 0x223B0)
        self.assertEqual(int.from_bytes(image[0x223B0 : 0x223B4], "little"), 0x1889F)
        self.assertEqual(int.from_bytes(image[0x223B4 : 0x223B8], "little"), 0x18A05)
        hits = tuple(
            offset
            for offset in range(len(image) - 3)
            if int.from_bytes(image[offset : offset + 4], "little") == 0x223B0
        )
        self.assertEqual(hits, (0x1E598,))


if __name__ == "__main__":
    unittest.main()
