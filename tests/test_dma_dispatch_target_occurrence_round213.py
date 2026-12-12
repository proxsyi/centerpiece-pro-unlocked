import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def occurrences(image, value):
    needle = struct.pack("<I", value)
    return [match.start() for match in re.finditer(re.escape(needle), image)]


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


def forced_thumb_bl_sites(image_length, target):
    listing = disassemble(0, image_length)
    sites = []
    for line in listing.splitlines():
        match = re.match(
            r"\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x([0-9a-fA-F]+)\b",
            line,
        )
        if match and int(match.group(2), 16) == target:
            sites.append(int(match.group(1), 16))
    return sites


class DmaDispatchTargetOccurrenceRound213Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

    def test_candidate_words_bound_the_known_object_to_table_references(self):
        self.assertEqual(occurrences(self.image, 0x1858), [])
        self.assertEqual(occurrences(self.image, 0x1859), [])
        self.assertEqual(occurrences(self.image, 0x1E218), [0x1E00C, 0x24E88])
        self.assertEqual(occurrences(self.image, 0x223EC), [0x1E220])
        self.assertEqual(occurrences(self.image, 0x0000DAE5), [0x223EC])
        self.assertEqual(occurrences(self.image, 0x0000DA4D), [0x223F0])
        self.assertEqual(word(self.image, 0x1E220), 0x223EC)
        self.assertEqual(word(self.image, 0x223EC), 0x0000DAE5)
        self.assertEqual(word(self.image, 0x223F0), 0x0000DA4D)
        # Exact word scans find no stored dispatcher pointer; computed or
        # indirect references and runtime reachability are not excluded.

    def test_dispatcher_direct_bl_decodings_are_inside_the_two_cataloged_callers(self):
        sites = forced_thumb_bl_sites(len(self.image), 0x1858)
        self.assertEqual(sites, [0x19274, 0x192B4])
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        self.assertEqual(
            (int(rows[0x19238]["size_bytes"]), rows[0x19238]["name"]),
            (68, "set_pwm_period_pulse_ns_with_overflow_check"),
        )
        self.assertEqual(
            (int(rows[0x1927C]["size_bytes"]), rows[0x1927C]["name"]),
            (72, "set_pwm_duty_cycle_percent"),
        )
        self.assertLess(0x19274, 0x19238 + 68)
        self.assertLess(0x192B4, 0x1927C + 72)
        first = disassemble(0x1926C, 0x19278)
        second = disassemble(0x192A8, 0x192B8)
        self.assertRegex(first, r"(?m)^\s*19272:.*\bldr\s+r0,\s*\[r5,\s*r6\]")
        self.assertRegex(first, r"(?m)^\s*19274:.*\bbl\s+0x1858\b")
        self.assertRegex(second, r"(?m)^\s*192b0:.*\bldr\.w\s+r0,\s*\[r7,\s*r8\]")
        self.assertRegex(second, r"(?m)^\s*192b4:.*\bbl\s+0x1858\b")
        # These decoded sites establish indirect API calls through 0x1858,
        # not that either call supplies object 0x1e218 or selects table 0x223ec.


if __name__ == "__main__":
    unittest.main()
