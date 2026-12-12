import csv
import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
SOURCE = ROOT / "src/module_00012000_00013fff.c"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
ENTRY = 0x13A08
ENTRY_END = 0x13A34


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


def instruction_at(disassembly: str, address: int) -> str:
    prefix = f"{address:x}:"
    for line in disassembly.splitlines():
        if line.strip().startswith(prefix):
            return " ".join(line.strip().split())
    raise AssertionError(f"instruction {prefix} missing")


class CandidateStaticThreadEntryRound251Tests(unittest.TestCase):
    """Pin the candidate startup thread entry and its bounded r0 path."""

    @classmethod
    def setUpClass(cls):
        cls.image = IMAGE.read_bytes()
        if hashlib.sha256(cls.image).hexdigest() != EXPECTED_SHA256:
            raise AssertionError("candidate firmware hash changed")

    def test_entry_span_literals_and_manifest_source_record(self):
        self.assertEqual(ENTRY_END - ENTRY, 44)
        self.assertEqual(
            hashlib.sha256(self.image[ENTRY:ENTRY_END]).hexdigest(),
            "709da32c625bae210001f141fc5e72c0d405668e83f18ef35b4bbd2560322a0e",
        )
        self.assertEqual(struct.unpack_from("<I", self.image, 0x13A34)[0], 0x20009C91)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x13A38)[0], 0x20005110)
        self.assertEqual(self.image[0x13A34:0x13A3C].hex(), "919c002010510020")

        with MANIFEST.open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next(row for row in rows if int(row["address"], 16) == ENTRY)
        self.assertEqual(
            (row["name"], row["size_bytes"], row["decompile_status"]),
            ("candidate_static_thread_entry", "44", "raw-reconstructed"),
        )
        entry_index = rows.index(row)
        self.assertEqual(int(rows[entry_index - 1]["address"], 16), 0x139A4)
        next_row = rows[entry_index + 1]
        self.assertEqual(int(next_row["address"], 16), 0x13A3C)
        self.assertEqual((next_row["name"], next_row["size_bytes"]), ("zero_ram_region", "16"))

        source = SOURCE.read_text()
        prior = source.index(" * address:  0x000139a4")
        start = source.index(" * address:  0x00013a08")
        end = source.index(" * address:  0x00013a3c", start)
        self.assertLess(prior, start)
        self.assertLess(start, end)
        entry = source[start:end]
        self.assertIn("undefined4 candidate_static_thread_entry(void)", entry)
        for fragment in (
            "*(undefined1 *)0x20009c91 = 1;",
            "invoke_callback_range_and_clamp_status_byte(3);",
            "invoke_callback_range_and_clamp_status_byte(4);",
            "z_init_static_threads();",
            "result = main();",
            "*(byte *)0x2000511c = *(byte *)0x2000511c & 0xfe;",
            "return result;",
        ):
            with self.subTest(source_fragment=fragment):
                self.assertIn(fragment, entry)

    def test_entry_call_order_and_return_preserving_cleanup(self):
        raw = disassemble(ENTRY, 0x13A3C)
        expected = (
            (0x13A08, "2201 movs r2, #1"),
            (0x13A0C, "4b09 ldr r3, [pc, #36] @ (0x13a34)"),
            (0x13A0E, "2003 movs r0, #3"),
            (0x13A10, "701a strb r2, [r3, #0]"),
            (0x13A12, "f7ff ffc7 bl 0x139a4"),
            (0x13A16, "f00a f952 bl 0x1dcbe"),
            (0x13A1A, "2004 movs r0, #4"),
            (0x13A1C, "f7ff ffc2 bl 0x139a4"),
            (0x13A20, "f000 f980 bl 0x13d24"),
            (0x13A24, "f7f3 f9b0 bl 0x6d88"),
            (0x13A28, "4a03 ldr r2, [pc, #12] @ (0x13a38)"),
            (0x13A2A, "7b13 ldrb r3, [r2, #12]"),
            (0x13A2C, "f023 0301 bic.w r3, r3, #1"),
            (0x13A30, "7313 strb r3, [r2, #12]"),
            (0x13A32, "bd08 pop {r3, pc}"),
        )
        for address, expected_instruction in expected:
            self.assertIn(expected_instruction, instruction_at(raw, address))

        # The first dispatcher result passes through BX LR but is replaced with
        # index 4. The second result enters the initializer, whose terminal
        # unlock path replaces r0 before transferring to the irq-unlock helper.
        self.assertEqual(self.image[0x1DCBE:0x1DCC0], bytes.fromhex("7047"))
        initializer = disassemble(0x13D24, 0x13DBC)
        self.assertIn("push {r4, r5, r6, lr}", instruction_at(initializer, 0x13D24))
        self.assertIn("ldrd r0, r1, [r4, #-48]", instruction_at(initializer, 0x13D74))
        self.assertIn("bl 0x13c48", instruction_at(initializer, 0x13D78))
        self.assertIn("bl 0x1473c", instruction_at(initializer, 0x13D36))
        self.assertIn("b.w 0x14764", instruction_at(initializer, 0x13D48))
        scheduler_lock = disassemble(0x1473C, 0x14760)
        self.assertFalse(any("r0" in line for line in scheduler_lock.splitlines()))
        unlock = disassemble(0x14764, 0x14796)
        for address, fragment in (
            (0x14778, "movs r0, #0"),
            (0x14782, "bl 0x143d8"),
            (0x14786, "msr BASEPRI, r4"),
            (0x14792, "b.w 0x1d794"),
        ):
            self.assertIn(fragment, instruction_at(unlock, address))
        tail = disassemble(0x1D794, 0x1D7A8)
        self.assertIn("mrs r0, BASEPRI", instruction_at(tail, 0x1D798))
        self.assertIn("b.w 0x1d77c", instruction_at(tail, 0x1D7A4))

    def test_main_discards_incoming_r0_before_clock_value_use(self):
        main = disassemble(0x6D88, 0x6DA6)
        self.assertIn("push {r3, r4, r5, r6, r7, lr}", instruction_at(main, 0x6D88))
        self.assertIn("bl 0xfd24", instruction_at(main, 0x6D8A))

        clock = disassemble(0xFD24, 0xFFA0)
        self.assertIn("tbh [pc, r5, lsl #1]", instruction_at(clock, 0xFD3C))
        self.assertIn("tbb [pc, r3]", instruction_at(clock, 0xFDAE))
        self.assertIn("tbb [pc, r3]", instruction_at(clock, 0xFED0))
        tbh_entries = struct.unpack_from("<4H", self.image, 0xFD40)
        self.assertEqual(tbh_entries, (4, 0x31, 0xC2, 0x126))
        self.assertEqual(
            tuple(0xFD40 + 2 * value for value in tbh_entries),
            (0xFD48, 0xFDA2, 0xFEC4, 0xFF8C),
        )

        # Nested TBB entries are raw bytes, not instructions. Decode both tables
        # and pin the first r0 definitions on every selected path.
        second_table = tuple(self.image[0xFDB2:0xFDB6])
        self.assertEqual(second_table, (2, 0x5D, 0x63, 0x6B))
        self.assertEqual(
            tuple(0xFDB2 + 2 * value for value in second_table),
            (0xFDB6, 0xFE6C, 0xFE78, 0xFE88),
        )
        third_table = tuple(self.image[0xFED4:0xFED8])
        self.assertEqual(third_table, (2, 0x45, 0x4B, 0x53))
        self.assertEqual(
            tuple(0xFED4 + 2 * value for value in third_table),
            (0xFED8, 0xFF5E, 0xFF6A, 0xFF7A),
        )
        for address, fragment in (
            (0xFD5A, "ldr r0, [r3, #16]"),
            (0xFD84, "ldr r0, [r3, #32]"),
            (0xFD8E, "ldr.w r0, [r3, #2584]"),
            (0xFDB8, "ldr r0, [r3, #16]"),
            (0xFE6E, "ldr r0, [r3, #32]"),
            (0xFE7C, "ldr.w r0, [r3, #2584]"),
            (0xFE8E, "movs r0, #0"),
            (0xFEDA, "ldr r0, [r3, #16]"),
            (0xFF60, "ldr r0, [r3, #32]"),
            (0xFF6E, "ldr.w r0, [r3, #2584]"),
            (0xFF80, "movs r0, #0"),
            (0xFF92, "movs r0, #0"),
            (0xFF8C, "bl 0xfcf0"),
            (0xFE88, "bl 0xfcf0"),
            (0xFF7A, "bl 0xfcf0"),
        ):
            self.assertIn(fragment, instruction_at(clock, address))
        helper = disassemble(0xFCF0, 0xFD24)
        self.assertIn("lsls r0, r2, #25", instruction_at(helper, 0xFCF6))

        # The first clock routine overwrites incoming r0 on every mode path.
        # main's only bounded return sets r0=0; its alternate path loops.
        main_body = disassemble(0x6D88, 0x6F42)
        self.assertIn("movs r0, #0", instruction_at(main_body, 0x6F3E))
        self.assertIn("pop {r3, r4, r5, r6, r7, pc}", instruction_at(main_body, 0x6F40))
        self.assertIn("b.n 0x6eda", instruction_at(main_body, 0x6F26))


if __name__ == "__main__":
    unittest.main()
