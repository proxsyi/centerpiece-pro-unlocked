import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
ADC_ROW = 0x1E590
METHOD_TABLE = 0x223B0
DISPATCHER_START = 0x1858
DISPATCHER_END = 0x18E8


def words(image: bytes, offset: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, offset + 4 * i)[0] for i in range(count))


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


class LpadcOperationTableSameRowRound233Tests(unittest.TestCase):
    """Pin bounded two-slot dispatch without claiming the caller's row value."""

    def test_dispatcher_calls_slot_one_then_slot_zero_with_preserved_input_row(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        self.assertEqual(words(image, ADC_ROW, 6),
                         (0x23ADD, 0x22358, METHOD_TABLE, 0x20001464, 0x200002E0, 0))
        self.assertEqual(words(image, METHOD_TABLE, 2), (0x1889F, 0x18A05))

        code = disassemble(DISPATCHER_START, DISPATCHER_END)
        # r5 retains the input row across the first call and supplies it to
        # the second call. The two function pointers come from table +4, then +0.
        expected_in_order = (
            "185e:\t4605      \tmov\tr5, r0",
            "1866:\t6883      \tldr\tr3, [r0, #8]",
            "186a:\t685b      \tldr\tr3, [r3, #4]",
            "186c:\t4798      \tblx\tr3",
            "18c0:\t68aa      \tldr\tr2, [r5, #8]",
            "18ca:\t4628      \tmov\tr0, r5",
            "18ce:\t6814      \tldr\tr4, [r2, #0]",
            "18d4:\t47a0      \tblx\tr4",
        )
        cursor = 0
        for instruction in expected_in_order:
            position = code.find(instruction, cursor)
            self.assertGreaterEqual(position, 0, instruction)
            cursor = position + len(instruction)

        # The row value used by both calls is the dispatcher's input row; the
        # image evidence does not prove a caller passes ADC_ROW at runtime.
        self.assertIn("mov\tr0, r5", code)


if __name__ == "__main__":
    unittest.main()
