import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
TABLE_BASE = 0x200079F4
ZERO_FILL = (0x20001A00, 0x20009C94)
HELPER_WORDS = (0x1ABF8, 0x1ABF9, 0x1AC06, 0x1AC07, 0x1AC14, 0x1AC15)


def disassemble(start, stop):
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


class BlxIndexedDispatchRound236Tests(unittest.TestCase):
    def test_blx_uses_an_indexed_callback_word_from_candidate_sram(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(
            image[0x103E0:0x10408],
            bytes.fromhex(
                "df f8 20 80 2f 40 eb 07 03 d5 58 f8 26 30 03 b1 "
                "98 47 6d 08 02 d0 01 36 10 2e f4 d1 c4 f8 f4 70 "
                "bd e8 f0 81 f4 79 00 20"
            ),
        )
        self.assertEqual(struct.unpack_from("<I", image, 0x10404)[0], TABLE_BASE)
        self.assertEqual(
            [offset for offset in range(len(image) - 3)
             if image.startswith(struct.pack("<I", TABLE_BASE), offset)],
            [0x10404, 0x104B4],
        )

        listing = disassemble(0x103D0, 0x10408)
        for pattern in (
            r"103e0:\s+f8df 8020\s+ldr\.w\s+r8, \[pc, #32\].*@ 0x10404",
            r"103ea:\s+f858 3026\s+ldr\.w\s+r3, \[r8, r6, lsl #2\]",
            r"103ee:\s+b103\s+cbz\s+r3, 0x103f2",
            r"103f0:\s+4798\s+blx\s+r3",
            r"103f6:\s+3601\s+adds\s+r6, #1",
            r"103f8:\s+2e10\s+cmp\s+r6, #16",
            r"103fa:\s+d1f4\s+bne\.n\s+0x103e6",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(listing, pattern)
        self.assertEqual(image[0x103F0:0x103F2], b"\x98\x47")

        table_end = TABLE_BASE + 16 * 4
        self.assertEqual(table_end, 0x20007A34)
        self.assertLessEqual(ZERO_FILL[0], TABLE_BASE)
        self.assertLessEqual(table_end, ZERO_FILL[1])

        for target in HELPER_WORDS:
            with self.subTest(target=hex(target)):
                needle = struct.pack("<I", target)
                self.assertNotIn(needle, image)

        with MANIFEST.open(newline="", encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))
        owners = [
            row for row in rows
            if int(row["address"], 16) <= 0x103F0
            < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(owners, [])
        self.assertTrue(re.search(r"103d0:\s+e92d 41f0\s+stmdb", listing))
        self.assertTrue(re.search(r"10400:\s+e8bd 81f0\s+ldmia\.w", listing))

        init = disassemble(0x10408, 0x104A2)
        for pattern in (
            r"1047a:\s+2400\s+movs\s+r4, #0",
            r"10480:\s+2240\s+movs\s+r2, #64",
            r"10486:\s+4621\s+mov\s+r1, r4",
            r"1048c:\s+4809\s+ldr\s+r0, \[pc, #36\].*@ \(0x104b4\)",
            r"10494:\s+f00d fd1f\s+bl\s+0x1ded6",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(init, pattern)

        fill = disassemble(0x1DED6, 0x1DEE6)
        for pattern in (
            r"1ded6:\s+4402\s+add\s+r2, r0",
            r"1ded8:\s+4603\s+mov\s+r3, r0",
            r"1deda:\s+4293\s+cmp\s+r3, r2",
            r"1dee0:\s+f803 1b01\s+strb\.w\s+r1, \[r3\], #1",
            r"1dee4:\s+e7f9\s+b\.n\s+0x1deda",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(fill, pattern)

        init_row = next(
            row for row in rows if int(row["address"], 16) == 0x10408
        )
        self.assertEqual(init_row["name"], "SCTIMER_Init")
        self.assertEqual(int(init_row["size_bytes"]), 154)


if __name__ == "__main__":
    unittest.main()
