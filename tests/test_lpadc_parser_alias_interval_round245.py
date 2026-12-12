import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
RECORD_START = 0x20000990
RECORD_END = 0x20000A20
SLOT_BYTES = 36
MAX_INDEX = 14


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
            str(IMAGE),
        ],
        text=True,
    )


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def u32(image: bytes, offset: int) -> int:
    return struct.unpack_from("<I", image, offset)[0]


class LpadcParserAliasIntervalRound245Tests(unittest.TestCase):
    """Pin computed LPADC alias bounds and a separate stack-local path."""

    def test_parser_slot_can_overlap_records_only_for_computed_base_interval(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        rows = manifest_rows()
        parser = next(row for row in rows if int(row["address"], 16) == 0x1889E)
        self.assertEqual(parser["name"], "parse_and_initialize_endpoint_descriptor")
        self.assertEqual(parser["size_bytes"], "122")
        self.assertFalse(any(int(row["address"], 16) == 0x1892E for row in rows))

        parser_body = disassemble(0x1889E, 0x18918)
        for instruction in (
            "188a2:\t790f      \tldrb\tr7, [r1, #4]",
            "188a6:\tf007 071f \tand.w\tr7, r7, #31",
            "188aa:\t2f0e      \tcmp\tr7, #14",
            "188ae:\td903      \tbls.n\t0x188b8",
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
                self.assertIn(instruction, parser_body)

        clear_helper = disassemble(0x1A94A, 0x1A95E)
        for instruction in (
            "1a94c:\t2223      \tmovs\tr2, #35",
            "1a952:\t3001      \tadds\tr0, #1",
            "1a954:\tf003 fabf \tbl\t0x1ded6",
            "1a95a:\t7023      \tstrb\tr3, [r4, #0]",
        ):
            with self.subTest(clear_helper_instruction=instruction):
                self.assertIn(instruction, clear_helper)

        # For slot [base + 0xb4 + 36*i, +36), overlap with the complete
        # known record interval requires both half-open intervals to intersect.
        possible_bases = set()
        per_index_ranges = []
        for index in range(MAX_INDEX + 1):
            slot_offset = 0xB4 + SLOT_BYTES * index
            low = RECORD_START - SLOT_BYTES + 1 - slot_offset
            high = RECORD_END - 1 - slot_offset
            per_index_ranges.append((low, high))
            possible_bases.update(range(low, high + 1))

        self.assertEqual(per_index_ranges[0], (0x200008B9, 0x2000096B))
        self.assertEqual(per_index_ranges[-1], (0x200006C1, 0x20000773))
        self.assertEqual(min(possible_bases), 0x200006C1)
        self.assertEqual(max(possible_bases), 0x2000096B)
        self.assertEqual(
            len(possible_bases),
            max(possible_bases) - min(possible_bases) + 1,
        )

        # Round 229's example base aligns slots 0–3 with the four known starts;
        # the row-specific 0x200002e0 lead is outside every aliasing interval.
        base = 0x200008DC
        self.assertEqual(
            tuple(base + 0xB4 + SLOT_BYTES * i for i in range(4)),
            (0x20000990, 0x200009B4, 0x200009D8, 0x200009FC),
        )
        self.assertNotIn(0x200002E0, possible_bases)

        # The method-table words and registry-row field are references only.
        self.assertEqual(u32(image, 0x1E598), 0x223B0)
        self.assertEqual((u32(image, 0x223B0), u32(image, 0x223B4)), (0x1889F, 0x18A05))
        self.assertEqual(u32(image, 0x1E590 + 0x10), 0x200002E0)
        self.assertEqual(
            tuple(i for i in range(len(image) - 3) if u32(image, i) == 0x1889F),
            (0x223B0,),
        )
        self.assertEqual(
            tuple(i for i in range(len(image) - 3) if u32(image, i) == 0x1889E),
            (),
        )
        whole_image = subprocess.check_output(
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
                str(IMAGE),
            ],
            text=True,
        )
        decoded_direct_calls_or_unconditional_branches = [
            line
            for line in whole_image.splitlines()
            if re.search(r"\b(?:bl(?:\.w)?|b\.n|b\.w)\s+0x1889e\b", line)
        ]
        self.assertEqual(decoded_direct_calls_or_unconditional_branches, [])

    def test_registry_initializer_passes_stack_local_defaults_and_has_dynamic_later_effects(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        self.assertEqual(
            tuple(u32(image, 0x1E590 + 4 * i) for i in range(6)),
            (0x23ADD, 0x22358, 0x223B0, 0x20001464, 0x200002E0, 0),
        )
        self.assertEqual(
            tuple(u32(image, 0x22358 + 4 * i) for i in (0, 5)),
            (0x400A0000, 0x18919),
        )

        caller = disassemble(0x1892E, 0x189DA)
        for instruction in (
            "18932:\t6845      \tldr\tr5, [r0, #4]",
            "18936:\tf8d0 8010 \tldr.w\tr8, [r0, #16]",
            "1893a:\t4606      \tmov\tr6, r0",
            "18942:\t682f      \tldr\tr7, [r5, #0]",
            "18968:\t4668      \tmov\tr0, sp",
            "1896a:\tf001 ff68 \tbl\t0x1a83e",
            "1898a:\tf001 fefe \tbl\t0x1a78a",
            "189a0:\t643b      \tstr\tr3, [r7, #64]",
            "189a8:\t4630      \tmov\tr0, r6",
            "189b0:\t696b      \tldr\tr3, [r5, #20]",
            "189b2:\t4798      \tblx\tr3",
            "189b4:\tf8c8 6000 \tstr.w\tr6, [r8]",
            "189b8:\tf8d8 3050 \tldr.w\tr3, [r8, #80]",
            "189be:\tf108 0048 \tadd.w\tr0, r8, #72",
            "189c2:\tf7fb fb69 \tbl\t0x14098",
        ):
            with self.subTest(caller_instruction=instruction):
                self.assertIn(instruction, caller)

        defaults = disassemble(0x1A83E, 0x1A85A)
        for instruction in (
            "1a840:\t2215      \tmovs\tr2, #21",
            "1a842:\t4604      \tmov\tr4, r0",
            "1a844:\t2100      \tmovs\tr1, #0",
            "1a846:\t3003      \tadds\tr0, #3",
            "1a848:\tf003 fb45 \tbl\t0x1ded6",
            "1a84e:\t8023      \tstrh\tr3, [r4, #0]",
            "1a852:\t70a3      \tstrb\tr3, [r4, #2]",
            "1a856:\t6063      \tstr\tr3, [r4, #4]",
        ):
            with self.subTest(defaults_instruction=instruction):
                self.assertIn(instruction, defaults)

        self.assertFalse(any(int(row["address"], 16) == 0x18918 for row in manifest_rows()))
        callback = disassemble(0x18918, 0x1892E)
        for instruction in (
            "18918:\t2200      \tmovs\tr2, #0",
            "1891c:\t2016      \tmovs\tr0, #22",
            "1891e:\t4611      \tmov\tr1, r2",
            "18920:\tf7ff fb78 \tbl\t0x18014",
            "18928:\t2016      \tmovs\tr0, #22",
            "1892a:\tf7f3 bb7b \tb.w\t0xc024",
        ):
            with self.subTest(callback_instruction=instruction):
                self.assertIn(instruction, callback)

        priority = disassemble(0x18014, 0x1801C)
        for instruction in (
            "18014:\t3101      \tadds\tr1, #1",
            "18016:\tb240      \tsxtb\tr0, r0",
            "18018:\tf7f3 bff0 \tb.w\t0xbffc",
        ):
            with self.subTest(priority_instruction=instruction):
                self.assertIn(instruction, priority)

        irq_enable = disassemble(0xC024, 0xC03C)
        self.assertIn("c036:\tf842 3021 \tstr.w\tr3, [r2, r1, lsl #2]", irq_enable)
        self.assertEqual(u32(image, 0xC03C), 0xE000E100)
        irq = 22
        self.assertEqual(0xE000E100 + 4 * (irq // 32), 0xE000E100)
        self.assertEqual(1 << (irq % 32), 0x00400000)


if __name__ == "__main__":
    unittest.main()
