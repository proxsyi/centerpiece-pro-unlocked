import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis"


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(IMAGE),
        ],
        text=True,
    )


class PintCallbackTableRound218Tests(unittest.TestCase):
    def test_helper_selects_image_pinned_callback_table_literals(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        body = disassemble(0x10384, 0x103c6)
        for pattern in (
            r"10388:\s+f1b0 2f40\s+cmp\.w\s+r0, #1073758208\s+@ 0x40004000",
            r"1038e:\s+4d0e\s+ldreq\s+r5, \[pc, #56\]",
            r"10390:\s+4d0e\s+ldrne\s+r5, \[pc, #56\]",
            r"10398:\s+61c4\s+str\s+r4, \[r0, #28\]",
            r"1039a:\s+6204\s+str\s+r4, \[r0, #32\]",
            r"1039c:\s+f845 3021\s+str\.w\s+r3, \[r5, r1, lsl #2\]",
            r"103a6:\s+6803\s+ldr\s+r3, \[r0, #0\]",
            r"103b4:\s+6003\s+str\s+r3, \[r0, #0\]",
            r"103b8:\s+6084\s+strne\s+r4, \[r0, #8\]",
            r"103ba:\s+60c4\s+streq\s+r4, \[r0, #12\]",
            r"103c0:\s+6144\s+strmi\s+r4, \[r0, #20\]",
            r"103c2:\s+6184\s+strpl\s+r4, \[r0, #24\]",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(body, pattern)

        literal_cases = ((0x1038e, 0x103c8, 0x200079b8), (0x10390, 0x103cc, 0x200079d8))
        for instruction, pool, value in literal_cases:
            with self.subTest(instruction=hex(instruction)):
                aligned_pc = (instruction + 4) & ~3
                displacement = 0x38
                self.assertEqual(aligned_pc + displacement, pool)
                self.assertEqual(struct.unpack_from("<I", image, pool)[0], value)

    def test_bounded_direct_callers_clear_the_selected_callback_slot(self):
        configure = disassemble(0xd1a2, 0xd1b0)
        for pattern in (
            r"d1a2:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000",
            r"d1a6:\s+2300\s+movs\s+r3, #0",
            r"d1aa:\s+4621\s+mov\s+r1, r4",
            r"d1ac:\s+f003 f8ea\s+bl\s+0x10384",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(configure, pattern)

        disable = disassemble(0xd1d8, 0xd1f0)
        for pattern in (
            r"d1d8:\s+f04f 2040\s+mov\.w\s+r0, #1073758208\s+@ 0x40004000",
            r"d1e8:\s+2300\s+movs\s+r3, #0",
            r"d1ea:\s+461a\s+mov\s+r2, r3",
            r"d1ec:\s+f003 b8ca\s+b\.w\s+0x10384",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(disable, pattern)

    def test_exact_part_sdk_maps_base_and_register_offsets_to_pint(self):
        common = (SDK / "LPC5526_COMMON.h").read_text()
        pint = (SDK / "periph/PERI_PINT.h").read_text()
        self.assertRegex(common, r"#define PINT_BASE\s+\(0x50004000u\)")
        self.assertRegex(common, r"#define PINT_BASE_NS\s+\(0x40004000u\)")
        layout = pint[pint.index("typedef struct {"):pint.index("} PINT_Type;")]
        expected = {
            "ISEL": "0x0", "IENR": "0x4", "SIENR": "0x8", "CIENR": "0xC",
            "IENF": "0x10", "SIENF": "0x14", "CIENF": "0x18",
            "RISE": "0x1C", "FALL": "0x20",
        }
        for register, offset in expected.items():
            with self.subTest(register=register):
                self.assertRegex(
                    layout,
                    rf"__IO|__O\s+uint32_t\s+{register};.*offset: {re.escape(offset)}",
                )


if __name__ == "__main__":
    unittest.main()
