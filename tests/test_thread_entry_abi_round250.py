import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def word(image: bytes, address: int) -> int:
    return struct.unpack_from("<I", image, address)[0]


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


class ThreadEntryAbiRound250Tests(unittest.TestCase):
    """Pin candidate thread-entry arguments and return-register flow."""

    @classmethod
    def setUpClass(cls):
        cls.image = IMAGE.read_bytes()
        if hashlib.sha256(cls.image).hexdigest() != EXPECTED_SHA256:
            raise AssertionError("candidate firmware hash changed")

    def test_static_thread_start_calls_candidate_entry_with_three_zero_arguments(self):
        self.assertEqual(word(self.image, 0x13B94), 0x13A09)

        startup = disassemble(0x13AD0, 0x13BA2)
        for instruction in (
            "13afa:\t4f26      \tldr\tr7, [pc, #152]\t@ (0x13b94)",
            "13b5a:\t463b      \tmov\tr3, r7",
            "13b62:\tf000 f871 \tbl\t0x13c48",
            "13b7c:\t463a      \tmov\tr2, r7",
            "13b7e:\t4631      \tmov\tr1, r6",
            "13b80:\t4628      \tmov\tr0, r5",
            "13b82:\tf7f8 fad1 \tbl\t0xc128",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, startup)

        r7_uses = tuple(
            int(line.split(":", 1)[0], 16)
            for line in startup.splitlines()
            if "r7" in line
        )
        self.assertEqual(r7_uses, (0x13AD0, 0x13AFA, 0x13B5A, 0x13B7C))
        setup_helper = disassemble(0x13C48, 0x13CC6)
        for instruction in (
            "13c48:\te92d 43f0 \tstmdb\tsp!, {r4, r5, r6, r7, r8, r9, lr}",
            "13cc2:\te8bd 83f0 \tldmia.w\tsp!, {r4, r5, r6, r7, r8, r9, pc}",
        ):
            with self.subTest(setup_helper_instruction=instruction):
                self.assertIn(instruction, setup_helper)

        trampoline = disassemble(0xC128, 0xC168)
        for instruction in (
            "c14e:\t4610      \tmov\tr0, r2",
            "c154:\t2100      \tmovs\tr1, #0",
            "c160:\t2200      \tmovs\tr2, #0",
            "c162:\t2300      \tmovs\tr3, #0",
            "c164:\tf7fd fec4 \tbl\t0x9ef0",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, trampoline)

        thread_entry = disassemble(0x9EF0, 0x9F24)
        ordered_flow = (
            "9ef2:\t4605      \tmov\tr5, r0",
            "9ef4:\t460e      \tmov\tr6, r1",
            "9ef6:\t4617      \tmov\tr7, r2",
            "9ef8:\t4698      \tmov\tr8, r3",
            "9efa:\tf00a fcf1 \tbl\t0x148e0",
            "9efe:\t4603      \tmov\tr3, r0",
            "9f00:\tf014 f85c \tbl\t0x1dfbc",
            "9f04:\t4604      \tmov\tr4, r0",
            "9f06:\tf8df 9018 \tldr.w\tr9, [pc, #24]\t@ 0x9f20",
            "9f0a:\t4642      \tmov\tr2, r8",
            "9f0c:\tf849 3000 \tstr.w\tr3, [r9, r0]",
            "9f10:\t4639      \tmov\tr1, r7",
            "9f12:\t4630      \tmov\tr0, r6",
            "9f14:\t47a8      \tblx\tr5",
        )
        cursor = 0
        for instruction in ordered_flow:
            position = thread_entry.find(instruction, cursor)
            self.assertGreaterEqual(position, 0, instruction)
            cursor = position + len(instruction)

        # The two bounded helpers on this path do not write r5-r8; these exact
        # leaf bodies establish that the saved entry and p1/p2/p3 survive.
        for start, stop, instructions in (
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
            body = disassemble(start, stop)
            for instruction in instructions:
                with self.subTest(helper_instruction=instruction):
                    self.assertIn(instruction, body)

    def test_first_dispatch_result_is_passthrough_then_overwritten(self):
        entry = disassemble(0x13A08, 0x13A24)
        for instruction in (
            "13a08:\t2201      \tmovs\tr2, #1",
            "13a0e:\t2003      \tmovs\tr0, #3",
            "13a12:\tf7ff ffc7 \tbl\t0x139a4",
            "13a16:\tf00a f952 \tbl\t0x1dcbe",
            "13a1a:\t2004      \tmovs\tr0, #4",
            "13a1c:\tf7ff ffc2 \tbl\t0x139a4",
            "13a20:\tf000 f980 \tbl\t0x13d24",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, entry)

        # 0x1dcbe is exactly BX LR: it preserves the range-dispatch return in
        # r0. The following MOVS overwrites that value before dispatch index 4.
        self.assertEqual(self.image[0x1DCBE:0x1DCC0], bytes.fromhex("7047"))
        for address, size, expected in (
            (0x13A16, 4, "0af052f9"),  # BL 0x1dcbe
            (0x13A1A, 2, "0420"),      # MOVS r0, #4
            (0x13A1C, 4, "fff7c2ff"),  # BL 0x139a4
            (0x13A20, 4, "00f080f9"),  # BL 0x13d24
        ):
            with self.subTest(address=hex(address)):
                self.assertEqual(self.image[address:address + size].hex(), expected)

    def test_candidate_entry_preserves_main_r0_until_thread_entry_overwrites_it(self):
        entry = disassemble(0x13A08, 0x13A34)
        self.assertIn("13a24:\tf7f3 f9b0 \tbl\t0x6d88", entry)
        self.assertEqual(
            self.image[0x13A28:0x13A34],
            bytes.fromhex("034a137b23f00103137308bd"),
        )
        # After the call to 0x6d88, the candidate only loads/stores through
        # r2/r3 and pops r3/pc; its raw r0 return is the live value from 0x6d88.
        self.assertIn("13a32:\tbd08      \tpop\t{r3, pc}", entry)

        caller = disassemble(0x9EF0, 0x9F24)
        self.assertIn("9f14:\t47a8      \tblx\tr5", caller)
        self.assertIn("9f16:\tf854 0009 \tldr.w\tr0, [r4, r9]", caller)
        self.assertLess(caller.index("9f14:"), caller.index("9f16:"))


if __name__ == "__main__":
    unittest.main()
