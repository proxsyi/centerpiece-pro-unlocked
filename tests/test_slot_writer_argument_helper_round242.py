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


class SlotWriterArgumentHelperRound242Tests(unittest.TestCase):
    def test_helper_return_controls_slot_writer_arguments(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)
        self.assertEqual(struct.unpack_from("<I", image, 0x8E38)[0], 0x00020C68)

        with MANIFEST.open(newline="", encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))

        expected_owners = {
            0x8E28: ("pointer_plus_8_if_word0_eq_0x20c68", 0x8E28, 0x8E36),
            0x9AB2: ("route_event_by_cached_object_type", 0x9AAC, 0x9B22),
            0x9ABA: ("route_event_by_cached_object_type", 0x9AAC, 0x9B22),
            0x998C: ("lock_and_evict_mismatched_cached_object", 0x998C, 0x99E2),
        }
        for address, (name, start, end) in expected_owners.items():
            owners = [
                row
                for row in rows
                if int(row["address"], 16)
                <= address
                < int(row["address"], 16) + int(row["size_bytes"])
            ]
            with self.subTest(owner=hex(address)):
                self.assertEqual(len(owners), 1)
                self.assertEqual(owners[0]["name"], name)
                self.assertEqual(int(owners[0]["address"], 16), start)
                self.assertEqual(start + int(owners[0]["size_bytes"]), end)

        listing = disassemble()
        direct_calls = []
        for line in listing.splitlines():
            if re.search(r"\bbl(?:\.w)?\s+0x8e28\b", line):
                match = re.match(r"\s*([0-9a-f]+):", line)
                if match is None:
                    self.fail(f"unexpected disassembly line: {line!r}")
                direct_calls.append(int(match.group(1), 16))
        self.assertEqual(direct_calls, [0x9AB2])

        helper = disassemble(0x8E28, 0x8E36)
        for pattern in (
            r"8e28:\s+6802\s+ldr\s+r2, \[r0, #0\]",
            r"8e2a:\s+4b03\s+ldr\s+r3, \[pc, #12\].*@ \(0x8e38\)",
            r"8e2c:\s+429a\s+cmp\s+r2, r3",
            r"8e2e:\s+bf0c\s+ite\s+eq",
            r"8e30:\s+3008\s+addeq\s+r0, #8",
            r"8e32:\s+2000\s+movne\s+r0, #0",
            r"8e34:\s+4770\s+bx\s+lr",
        ):
            with self.subTest(helper_instruction=pattern):
                self.assertRegex(helper, pattern)

        caller = disassemble(0x9AAC, 0x9AC4)
        self.assertRegex(
            caller,
            r"(?s)9ab0:\s+4604\s+mov\s+r4, r0\n\s*"
            r"9ab2:\s+f7ff f9b9\s+bl\s+0x8e28\n\s*"
            r"9ab6:\s+4601\s+mov\s+r1, r0\n\s*"
            r"9ab8:\s+b120\s+cbz\s+r0, 0x9ac4\n\s*"
            r"9aba:\s+f7ff ff67\s+bl\s+0x998c",
        )

        # On the path to 0x9aba, the equality arm returned input-r0 + 8.
        # r2 is not changed by the helper after loading the matched word.
        # Therefore, conditionally on reaching the call, r2 equals 0x20c68.
        helper_source_word = struct.unpack_from("<I", image, 0x8E38)[0]
        self.assertEqual(helper_source_word, 0x20C68)


if __name__ == "__main__":
    unittest.main()
