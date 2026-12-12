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


def disassemble(start=None, stop=None):
    command = [
        "arm-none-eabi-objdump",
        "-D",
        "-b",
        "binary",
        "-m",
        "arm",
        "-M",
        "force-thumb",
        "--adjust-vma=0",
    ]
    if start is not None:
        command.extend((f"--start-address={start:#x}", f"--stop-address={stop:#x}"))
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


class BlxFpSlotCallersRound241Tests(unittest.TestCase):
    def test_bounded_direct_callers_of_0x998c(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        with MANIFEST.open(newline="", encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))

        def owners(address):
            return [
                row
                for row in rows
                if int(row["address"], 16)
                <= address
                < int(row["address"], 16) + int(row["size_bytes"])
            ]

        listing = disassemble()
        direct_calls = []
        for line in listing.splitlines():
            if re.search(r"\bbl(?:\.w)?\s+0x998c\b", line):
                match = re.match(r"\s*([0-9a-f]+):", line)
                if match is None:
                    self.fail(f"unexpected disassembly line: {line!r}")
                direct_calls.append(int(match.group(1), 16))
        self.assertEqual(direct_calls, [0x9A20, 0x9ABA])
        self.assertFalse(
            any(re.search(r"\bb(?:\.n|\.w)?\s+0x998c\b", line) for line in listing.splitlines())
        )
        for entry_word in (0x998C, 0x998D):
            word = struct.pack("<I", entry_word)
            self.assertFalse(any(image[i : i + 4] == word for i in range(len(image) - 3)))

        expected_owners = {
            0x9A20: ("scan_8byte_key_table_and_update_12byte_rows", 0x99F4, 0x9A80),
            0x9ABA: ("route_event_by_cached_object_type", 0x9AAC, 0x9B22),
        }
        for call, (name, start, end) in expected_owners.items():
            with self.subTest(call=hex(call)):
                owner = owners(call)
                self.assertEqual(len(owner), 1)
                self.assertEqual(owner[0]["name"], name)
                self.assertEqual(int(owner[0]["address"], 16), start)
                self.assertEqual(start + int(owner[0]["size_bytes"]), end)

        key_table_caller = disassemble(0x99F4, 0x9A80)
        for pool, value in (
            (0x9A68, 0x0002562C),
            (0x9A6C, 0x000256B4),
            (0x9A70, 0x000256BB),
            (0x9A74, 0x00025625),
            (0x9A78, 0x200018DC),
            (0x9A7C, 0x20001900),
        ):
            self.assertEqual(struct.unpack_from("<I", image, pool)[0], value)
        for pattern in (
            r"99f4:\s+2000\s+movs\s+r0, #0",
            r"99f6:\s+491c\s+ldr\s+r1, \[pc, #112\].*@ \(0x9a68\)",
            r"99fa:\s+4602\s+mov\s+r2, r0",
            r"9a02:\s+4e1a\s+ldr\s+r6, \[pc, #104\].*@ \(0x9a6c\)",
            r"9a04:\s+f8df c074\s+ldr\.w\s+ip, \[pc, #116\].*@ 0x9a7c",
            r"9a2a:\s+4b13\s+ldr\s+r3, \[pc, #76\].*@ \(0x9a78\)",
            r"9a2c:\s+4563\s+cmp\s+r3, ip",
            r"9a3c:\s+461a\s+mov\s+r2, r3",
            r"9a3e:\s+3001\s+adds\s+r0, #1",
            r"9a40:\s+3108\s+adds\s+r1, #8",
            r"9a4c:\s+330c\s+adds\s+r3, #12",
            r"9a0c:\s+b142\s+cbz\s+r2, 0x9a20",
            r"9a0e:\s+4b18\s+ldr\s+r3, \[pc, #96\].*@ \(0x9a70\)",
            r"9a10:\s+4918\s+ldr\s+r1, \[pc, #96\].*@ \(0x9a74\)",
            r"9a12:\s+1bdb\s+subs\s+r3, r3, r7",
            r"9a14:\s+08db\s+lsrs\s+r3, r3, #3",
            r"9a1e:\s+80d3\s+strh\s+r3, \[r2, #6\]",
            r"9a5e:\s+f8a2 e006\s+strh\.w\s+lr, \[r2, #6\]",
            r"9a20:\s+f7ff ffb4\s+bl\s+0x998c",
        ):
            with self.subTest(first_caller=pattern):
                self.assertRegex(key_table_caller, pattern)

        event_caller = disassemble(0x9AAC, 0x9B22)
        for pattern in (
            r"9ab0:\s+4604\s+mov\s+r4, r0",
            r"9ab2:\s+f7ff f9b9\s+bl\s+0x8e28",
            r"9ab6:\s+4601\s+mov\s+r1, r0",
            r"9ab8:\s+b120\s+cbz\s+r0, 0x9ac4",
            r"9aba:\s+f7ff ff67\s+bl\s+0x998c",
        ):
            with self.subTest(second_caller=pattern):
                self.assertRegex(event_caller, pattern)
        self.assertRegex(
            event_caller,
            r"(?s)9ab2:\s+f7ff f9b9\s+bl\s+0x8e28\n\s*"
            r"9ab6:\s+4601\s+mov\s+r1, r0\n\s*"
            r"9ab8:\s+b120\s+cbz\s+r0, 0x9ac4\n\s*"
            r"9aba:\s+f7ff ff67\s+bl\s+0x998c",
        )


if __name__ == "__main__":
    unittest.main()
