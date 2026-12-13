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


def u32(image, address):
    return struct.unpack_from("<I", image, address)[0]


def c_string(image, address):
    return image[address:].split(b"\0", 1)[0]


def occurrences(image, word):
    needle = struct.pack("<I", word)
    return [offset for offset in range(len(image)) if image.startswith(needle, offset)]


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


class DmaExtPowerLookupGapRound275Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.entry_a = disassemble(0x81D8, 0x822A)
        cls.entry_b = disassemble(0x8230, 0x826A)
        cls.transfers = disassemble(0, len(cls.image))

    def test_two_manifest_gap_lookup_bodies_have_separate_pinned_code_and_literal_ranges(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        spans = {
            (0x81D8, 0x822A): "e33396bc5e2cb134da3bd288e949f8c7fb094ea7559793f58ae8468494da84aa",
            (0x8230, 0x826A): "584b062971907665e279a8e98d93d602b3d24c9648d09cacef70a13664b90fe7",
        }
        with MANIFEST.open(newline="") as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        for start, end in spans:
            with self.subTest(span=(hex(start), hex(end))):
                self.assertEqual(end - start, len(self.image[start:end]))
                self.assertEqual(
                    hashlib.sha256(self.image[start:end]).hexdigest(), spans[(start, end)]
                )
            owners = [
                row
                for row in rows
                if start < int(row["address"], 0) + int(row["size_bytes"])
                and int(row["address"], 0) < end
            ]
            self.assertEqual(owners, [])
            preceding_ends = [
                int(row["address"], 0) + int(row["size_bytes"])
                for row in rows
                if int(row["address"], 0) + int(row["size_bytes"]) <= start
            ]
            following_starts = [
                int(row["address"], 0)
                for row in rows
                if int(row["address"], 0) >= end
            ]
            self.assertEqual((max(preceding_ends), min(following_starts)), (0x81B2, 0x827C))

        # The alignment NOPs and literal pools are separate from both code spans.
        self.assertEqual(self.image[0x822A:0x822C], bytes.fromhex("00 bf"))
        self.assertEqual(self.image[0x822C:0x8230], bytes.fromhex("f2 37 02 00"))
        self.assertEqual(self.image[0x826A:0x826C], bytes.fromhex("00 bf"))
        self.assertEqual(self.image[0x826C:0x8270], bytes.fromhex("f2 37 02 00"))
        self.assertEqual(u32(self.image, 0x822C), 0x000237F2)
        self.assertEqual(u32(self.image, 0x826C), 0x000237F2)
        self.assertEqual(c_string(self.image, 0x237F2), b"EXT_POWER")

        self.assertRegex(self.entry_a, r"(?m)^\s*81d8:.*sub\s+sp, #8")
        self.assertRegex(self.entry_a, r"(?m)^\s*81e4:.*ldr\s+r0, \[pc, #68\].*\(0x822c\)")
        self.assertRegex(self.entry_a, r"(?m)^\s*81e6:.*bl\s+0x13920")
        self.assertRegex(self.entry_a, r"(?m)^\s*8204:.*bl\s+0x16c8c")
        self.assertRegex(self.entry_a, r"(?m)^\s*8200:.*b\.w\s+0x16c7e")
        self.assertRegex(self.entry_a, r"(?m)^\s*8214:.*b\.w\s+0x16c70")
        self.assertRegex(self.entry_a, r"(?m)^\s*8222:.*bx\s+lr")

        self.assertRegex(self.entry_b, r"(?m)^\s*8230:.*sub\s+sp, #8")
        self.assertRegex(self.entry_b, r"(?m)^\s*823c:.*ldr\s+r0, \[pc, #44\].*\(0x826c\)")
        self.assertRegex(self.entry_b, r"(?m)^\s*823e:.*bl\s+0x13920")
        self.assertRegex(self.entry_b, r"(?m)^\s*8254:.*bl\s+0x16c8c")
        self.assertRegex(self.entry_b, r"(?m)^\s*8260:.*str\s+r0, \[r4, #4\]")
        self.assertRegex(self.entry_b, r"(?m)^\s*8252:.*bx\s+lr")

    def test_candidate_thumb_words_point_to_entries_but_do_not_establish_dispatch(self):
        self.assertEqual(occurrences(self.image, 0x8231), [0x20A08])
        self.assertEqual(occurrences(self.image, 0x81D9), [0x20A0C])
        self.assertEqual(occurrences(self.image, 0x8230), [])
        self.assertEqual(occurrences(self.image, 0x81D8), [])
        self.assertEqual(u32(self.image, 0x20A08), 0x8231)
        self.assertEqual(u32(self.image, 0x20A0C), 0x81D9)

        direct_calls = []
        pattern = re.compile(r"^\s*([0-9a-f]+):.*\bbl(?:\.w)?\s+0x([0-9a-f]+)\b", re.I)
        for line in self.transfers.splitlines():
            match = pattern.match(line)
            if match:
                direct_calls.append((int(match.group(1), 16), int(match.group(2), 16)))
        decoded_targets = [target for _, target in direct_calls]
        self.assertNotIn(0x81D8, decoded_targets)
        self.assertNotIn(0x8230, decoded_targets)

        # The whole-image forced-Thumb BL scan is a candidate-decoding screen,
        # not a validated instruction-boundary or exhaustive caller census.
        # These are candidate Thumb-tagged data references only. This test does
        # not establish table ownership, registration, runtime reachability, or
        # invocation of either entry.


if __name__ == "__main__":
    unittest.main()
