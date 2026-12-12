import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
RANGE_TABLE = 0x226BC
PAIR = 0x1E158
ADC_ROW = 0x1E590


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


class LpadcRegistryRangeProvenanceRound232Tests(unittest.TestCase):
    """Pin candidate range membership separately from startup invocation."""

    def test_adc_initializer_pair_is_in_range_three_not_startup_called_ranges(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        # The dispatcher indexes adjacent begin/end pointers by its r0 argument.
        bounds = words(image, RANGE_TABLE, 6)
        self.assertEqual(
            bounds,
            (0x1DFD0, 0x1DFD0, 0x1E038, 0x1E040, 0x1E1B0, 0x1E1E8),
        )
        callback, argument = words(image, PAIR, 2)
        self.assertEqual((callback & ~1, argument), (0x1892E, ADC_ROW))
        self.assertGreaterEqual(PAIR, bounds[3])
        self.assertLess(PAIR + 8, bounds[4])

        dispatcher = disassemble(0x139A4, 0x13A04)
        self.assertIn("ldr.w\tr5, [r3, r0, lsl #2]", dispatcher)
        self.assertIn("ldr.w\tr6, [r3, r0, lsl #2]", dispatcher)
        self.assertIn("ldrd\tr3, r4, [r5]", dispatcher)
        self.assertIn("blx\tr3", dispatcher)
        self.assertIn("mov\tr0, r4", dispatcher)

        startup = disassemble(0x13AD0, 0x13B42)
        for expected in (
            "movs\tr0, #0\n",
            "bl\t0x139a4",
            "movs\tr0, #1",
            "bl\t0x139a4",
            "movs\tr0, #2",
            "bl\t0x139a4",
        ):
            self.assertIn(expected, startup)
        self.assertNotIn("movs\tr0, #3", startup)


if __name__ == "__main__":
    unittest.main()
