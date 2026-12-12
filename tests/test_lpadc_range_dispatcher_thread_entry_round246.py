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
RANGE_TABLE = 0x226BC
ADC_PAIR = 0x1E158
ADC_ROW = 0x1E590
CALLBACK_RANGE_DISPATCHER = 0x139A4
THREAD_SETUP = 0x13C48
THREAD_ENTRY = 0x13A08


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


def word_occurrences(image: bytes, value: int) -> tuple[int, ...]:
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
            str(IMAGE),
        ],
        text=True,
    )


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


class LpadcRangeDispatcherThreadEntryRound246Tests(unittest.TestCase):
    """Pin candidate thread-entry setup and indexed callback-range calls."""

    def test_candidate_thread_entry_passes_indices_three_and_four(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        rows = manifest_rows()
        by_address = {int(row["address"], 16): row for row in rows}
        self.assertEqual(
            (by_address[0x13974]["name"], by_address[0x13974]["size_bytes"]),
            ("handle_fatal_error_halt_and_abort_thread", "48"),
        )
        self.assertEqual(
            (by_address[CALLBACK_RANGE_DISPATCHER]["name"],
             by_address[CALLBACK_RANGE_DISPATCHER]["size_bytes"]),
            ("invoke_callback_range_and_clamp_status_byte", "96"),
        )
        self.assertEqual((by_address[0x13AD0]["name"], by_address[0x13AD0]["size_bytes"]),
                         ("z_cstart", "210"))
        self.assertEqual(
            (by_address[THREAD_SETUP]["name"], by_address[THREAD_SETUP]["size_bytes"]),
            ("z_setup_new_thread", "126"),
        )
        self.assertEqual(
            (by_address[0xC128]["name"], by_address[0xC128]["size_bytes"]),
            ("arm_thread_context_switch_trampoline", "72"),
        )
        self.assertEqual(
            (by_address[0x9EF0]["name"], by_address[0x9EF0]["size_bytes"]),
            ("z_thread_entry", "52"),
        )

        boundaries = words(image, RANGE_TABLE, 6)
        self.assertEqual(
            boundaries,
            (0x1DFD0, 0x1DFD0, 0x1E038, 0x1E040, 0x1E1B0, 0x1E1E8),
        )
        self.assertEqual(words(image, ADC_PAIR, 2), (0x1892F, ADC_ROW))
        index_three_range = (boundaries[3], boundaries[4])
        index_four_range = (boundaries[4], boundaries[5])
        self.assertEqual(index_three_range, (0x1E040, 0x1E1B0))
        self.assertEqual(index_four_range, (0x1E1B0, 0x1E1E8))
        self.assertTrue(index_three_range[0] <= ADC_PAIR < ADC_PAIR + 8 <= index_three_range[1])

        # Whole-image forced-Thumb decoding finds three bounded z_cstart calls
        # and two call decodings in candidate entry 0x13a08. The latter are
        # outside the corrected 0x13974 extent.
        whole_image = subprocess.check_output(
            [
                "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
                "-M", "force-thumb", "--adjust-vma=0", str(IMAGE),
            ],
            text=True,
        )
        decoded_calls = [
            line for line in whole_image.splitlines()
            if re.search(r"\bbl(?:\.w)?\s+0x139a4\b", line)
        ]
        call_addresses = []
        for line in decoded_calls:
            match = re.match(r"\s*([0-9a-f]+):", line)
            self.assertIsNotNone(match, line)
            if match is not None:
                call_addresses.append(int(match.group(1), 16))
        addresses = tuple(call_addresses)
        self.assertEqual(addresses, (0x13A12, 0x13A1C, 0x13AD6, 0x13B36, 0x13B3E))
        self.assertTrue(all(0x13A08 <= address < 0x13A34 for address in addresses[:2]))
        self.assertFalse(any(0x13974 <= address < 0x139A4 for address in addresses[:2]))
        self.assertTrue(all(0x13AD0 <= address < 0x13AD0 + 210 for address in addresses[2:]))

        # The 0x13974 entry tail-branches before the separate candidate entry;
        # its two dispatcher-call decodings are not part of this function.
        prior_entry = disassemble(0x13974, 0x139A0)
        self.assertIn("1399c:\tf7f8 baa0 \tb.w\t0xbee0", prior_entry)
        self.assertIn("13986:\t4b06      \tldr\tr3, [pc, #24]", prior_entry)
        self.assertEqual(words(image, 0x139A0, 1), (0x20007D10,))
        index_three_four_code = disassemble(0x13A08, 0x13A20)
        for instruction in (
            "13a08:\t2201      \tmovs\tr2, #1",
            "13a0e:\t2003      \tmovs\tr0, #3",
            "13a12:\tf7ff ffc7 \tbl\t0x139a4",
            "13a1a:\t2004      \tmovs\tr0, #4",
            "13a1c:\tf7ff ffc2 \tbl\t0x139a4",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, index_three_four_code)

        # z_cstart also passes the Thumb-tagged 0x13a08 target to the candidate
        # thread setup helper, which forwards incoming r3 to its next helper.
        self.assertEqual(word_occurrences(image, THREAD_ENTRY | 1), (0x13B94,))
        z_cstart = disassemble(0x13AD0, 0x13BA2)
        for instruction in (
            "13ad2:\t2000      \tmovs\tr0, #0",
            "13ad6:\tf7ff ff65 \tbl\t0x139a4",
            "13b34:\t2001      \tmovs\tr0, #1",
            "13b36:\tf7ff ff35 \tbl\t0x139a4",
            "13b3a:\t2002      \tmovs\tr0, #2",
            "13b3e:\tf7ff ff31 \tbl\t0x139a4",
            "13afa:\t4f26      \tldr\tr7, [pc, #152]\t@ (0x13b94)",
            "13b5a:\t463b      \tmov\tr3, r7",
            "13b62:\tf000 f871 \tbl\t0x13c48",
            "13b82:\tf7f8 fad1 \tbl\t0xc128",
        ):
            with self.subTest(z_cstart_instruction=instruction):
                self.assertIn(instruction, z_cstart)
        self.assertEqual(words(image, 0x13B94, 1), (THREAD_ENTRY | 1,))

        thread_setup = disassemble(THREAD_SETUP, THREAD_SETUP + 0x7E)
        for instruction in (
            "13c4c:\t4698      \tmov\tr8, r3",
            "13ca2:\t4643      \tmov\tr3, r8",
            "13ca6:\tf7f8 f9f9 \tbl\t0xc09c",
        ):
            with self.subTest(thread_setup_instruction=instruction):
                self.assertIn(instruction, thread_setup)

        trampoline = disassemble(0xC128, 0xC168)
        for instruction in (
            "c14e:\t4610      \tmov\tr0, r2",
            "c154:\t2100      \tmovs\tr1, #0",
            "c160:\t2200      \tmovs\tr2, #0",
            "c162:\t2300      \tmovs\tr3, #0",
            "c164:\tf7fd fec4 \tbl\t0x9ef0",
        ):
            with self.subTest(trampoline_instruction=instruction):
                self.assertIn(instruction, trampoline)

        thread_entry = disassemble(0x9EF0, 0x9F24)
        entry_flow = (
            "9ef2:\t4605      \tmov\tr5, r0",
            "9ef4:\t460e      \tmov\tr6, r1",
            "9ef6:\t4617      \tmov\tr7, r2",
            "9ef8:\t4698      \tmov\tr8, r3",
            "9efa:\tf00a fcf1 \tbl\t0x148e0",
            "9efe:\t4603      \tmov\tr3, r0",
            "9f00:\tf014 f85c \tbl\t0x1dfbc",
            "9f04:\t4604      \tmov\tr4, r0",
            "9f0a:\t4642      \tmov\tr2, r8",
            "9f10:\t4639      \tmov\tr1, r7",
            "9f12:\t4630      \tmov\tr0, r6",
            "9f14:\t47a8      \tblx\tr5",
        )
        cursor = 0
        for instruction in entry_flow:
            position = thread_entry.find(instruction, cursor)
            self.assertGreaterEqual(position, 0, instruction)
            cursor = position + len(instruction)
        for helper_start, helper_end, helper_instructions in (
            (0x148E0, 0x148E6, (
                "148e0:\t4b01      \tldr\tr3, [pc, #4]",
                "148e2:\t6898      \tldr\tr0, [r3, #8]",
                "148e4:\t4770      \tbx\tlr",
            )),
            (0x1DFBC, 0x1DFC2, (
                "1dfbc:\t4801      \tldr\tr0, [pc, #4]",
                "1dfbe:\t6800      \tldr\tr0, [r0, #0]",
                "1dfc0:\t4770      \tbx\tlr",
            )),
        ):
            helper = disassemble(helper_start, helper_end)
            for instruction in helper_instructions:
                with self.subTest(helper_instruction=instruction):
                    self.assertIn(instruction, helper)

        # This supports a candidate indirect thread-entry path only; it does
        # not prove the configured thread or range-dispatch calls execute.
        direct_to_thread_entry = [
            line for line in whole_image.splitlines()
            if re.search(r"\b(?:bl(?:\.w)?|b\.n|b\.w)\s+0x13a08\b", line)
        ]
        self.assertEqual(direct_to_thread_entry, [])
        # Round 251 adds the independently bounded raw-reconstructed row; this
        # remains an indirect-only candidate entry, not a runtime proof.
        entry_row = next(row for row in rows if int(row["address"], 16) == THREAD_ENTRY)
        self.assertEqual(
            (entry_row["name"], entry_row["size_bytes"], entry_row["decompile_status"]),
            ("candidate_static_thread_entry", "44", "raw-reconstructed"),
        )

    def test_candidate_thread_entry_calls_static_thread_initializer(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        candidate_entry = disassemble(THREAD_ENTRY, 0x13A24)
        self.assertIn("13a20:\tf000 f980 \tbl\t0x13d24", candidate_entry)

        rows = manifest_rows()
        by_address = {int(row["address"], 16): row for row in rows}
        self.assertEqual(
            (by_address[0x13D24]["name"], by_address[0x13D24]["size_bytes"]),
            ("z_init_static_threads", "152"),
        )

    def test_candidate_entry_code_span_and_literal_pool(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        code_end = 0x13A34
        pool_end = 0x13A3C
        self.assertEqual(
            image[THREAD_ENTRY:code_end].hex(),
            "012208b5094b03201a70fff7c7ff0af052f90420fff7c2ff00f080f9"
            "f3f7b0f9034a137b23f00103137308bd",
        )
        local = disassemble(THREAD_ENTRY, code_end)
        instruction_addresses = tuple(
            int(match.group(1), 16)
            for line in local.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):", line)) is not None
        )
        self.assertEqual(
            instruction_addresses,
            (
                0x13A08, 0x13A0A, 0x13A0C, 0x13A0E, 0x13A10, 0x13A12,
                0x13A16, 0x13A1A, 0x13A1C, 0x13A20, 0x13A24, 0x13A28,
                0x13A2A, 0x13A2C, 0x13A30, 0x13A32,
            ),
        )
        self.assertIn("13a32:\tbd08      \tpop\t{r3, pc}", local)

        # Thumb literal loads use Align(PC, 4) plus the encoded displacement.
        first_pool = ((0x13A0C + 4) & ~3) + 36
        second_pool = ((0x13A28 + 4) & ~3) + 12
        self.assertEqual((first_pool, second_pool), (0x13A34, 0x13A38))
        self.assertEqual(words(image, first_pool, 1), (0x20009C91,))
        self.assertEqual(words(image, second_pool, 1), (0x20005110,))
        self.assertEqual(len(image[THREAD_ENTRY:pool_end]), 52)

        rows = manifest_rows()
        by_address = {int(row["address"], 16): row for row in rows}
        self.assertEqual(
            (by_address[0x13A3C]["name"], by_address[0x13A3C]["size_bytes"]),
            ("zero_ram_region", "16"),
        )


if __name__ == "__main__":
    unittest.main()
