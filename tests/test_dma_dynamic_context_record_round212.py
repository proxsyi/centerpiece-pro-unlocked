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
FUNCTION_START = 0xDAE4
FUNCTION_END = 0xDE9C


def objdump(start, stop):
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


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


class DmaDynamicContextRecordRound212Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.function = objdump(FUNCTION_START, FUNCTION_END)

    def test_image_manifest_object_and_context_record_are_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        row = rows[FUNCTION_START]
        self.assertEqual(
            (int(row["size_bytes"]), row["name"], row["decompile_status"]),
            (FUNCTION_END - FUNCTION_START, "dma_mcux_lpc_configure", "ok"),
        )

        # Candidate-static object fields; they do not prove a caller passes
        # this object to dma_mcux_lpc_configure.
        self.assertEqual(word(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(word(self.image, 0x1E220), 0x223EC)
        self.assertEqual(
            [word(self.image, offset) for offset in (0x223D8, 0x223DC, 0x223E0, 0x223E4)],
            [0x40082000, 0, 0, 0x17],
        )
        self.assertEqual(self.image[0x223D8 + 13], 0)
        self.assertEqual(
            [word(self.image, 0x223EC + 4 * index) for index in range(5)],
            [0x0000DAE5, 0x0000DA4D, 0x00018D8F, 0x00018D0F, 0],
        )

    def test_context_mux_fields_are_guarded_before_either_mux_call(self):
        self.assertRegex(self.function, r"(?m)^\s*dc02:.*\bbne\.n\s+0xdc7a\b")
        self.assertRegex(self.function, r"(?m)^\s*dc7a:.*\bldr\s+r2,\s*\[r3,\s*#4\]")
        self.assertRegex(self.function, r"(?m)^\s*dc7c:.*\bcbz\s+r2,\s*0xdc9a\b")
        self.assertRegex(self.function, r"(?m)^\s*dc7e:.*\bldr\s+r2,\s*\[r3,\s*#8\]")
        self.assertRegex(self.function, r"(?m)^\s*dc80:.*\bcbz\s+r2,\s*0xdc9a\b")
        self.assertRegex(self.function, r"(?m)^\s*dca4:.*\bmvn\.w\s+r0,\s*#5")
        self.assertRegex(self.function, r"(?m)^\s*dca8:.*\bb\.n\s+0xdaf8\b")
        self.assertRegex(self.function, r"(?m)^\s*dd52:.*\bbl\s+0x1ac06\b")
        self.assertRegex(self.function, r"(?m)^\s*dd64:.*\bbl\s+0x1ac06\b")
        # If this call receives the candidate object at 0x1e218, its +4
        # context field is zero and the guarded branch returns -6 before
        # reaching either packed-writer call. Invocation is not established.

    def test_first_mux_index_starts_at_zero_and_is_bounded_by_context_count(self):
        prefix = objdump(0xDBEC, 0xDC04)
        guards = objdump(0xDC7A, 0xDC84)
        for instruction in (
            r"dbec:.*\bmovs\s+r1,\s*#0",
            r"dc02:.*\bbne\.n\s+0xdc7a",
        ):
            self.assertRegex(prefix, instruction)
        r1_writes = re.findall(
            r"(?m)^\s*([0-9a-f]+):.*\b(?:movs?|ldr(?:\.w|b(?:\.w)?|h(?:\.w)?|sb\.w)?|"
            r"adds?|add\.w|subs?|sub\.w|uxtb(?:\.w)?|ubfx|lsls|orrs?|ands?|eors?)\s+r1\s*,",
            prefix,
        )
        self.assertEqual(r1_writes, ["dbec"])
        self.assertRegex(guards, r"(?m)^\s*dc82:.*\bmov\s+sl,\s*r1")
        self.assertRegex(self.function, r"(?m)^\s*dc84:.*\bldrb\s+r0,\s*\[r3,\s*#13\]")
        self.assertRegex(self.function, r"(?m)^\s*dc86:.*\buxtb\.w\s+r2,\s*sl")
        self.assertRegex(self.function, r"(?m)^\s*dc8a:.*\bcmp\s+r2,\s*r0")
        self.assertRegex(self.function, r"(?m)^\s*dc8c:.*\bbcc\.n\s+0xdcaa\b")
        self.assertRegex(self.function, r"(?m)^\s*dcc8:.*\badd\.w\s*ip,\s*sl,\s*#1")
        self.assertRegex(self.function, r"(?m)^\s*dcce:.*\bmov\s+sl,\s*ip")
        self.assertRegex(self.function, r"(?m)^\s*dcd0:.*\bb\.n\s+0xdc86\b")
        self.assertRegex(self.function, r"(?m)^\s*dd4c:.*\bmov\s+r1,\s*sl")
        self.assertRegex(self.function, r"(?m)^\s*dd52:.*\bbl\s+0x1ac06\b")
        # Any path reaching the first mux call has passed the byte-count guard;
        # sl begins at zero and advances only through the guarded scan loop.

    def test_no_candidate_direct_bl_targets_the_indirect_table_entry(self):
        full = objdump(0, len(self.image))
        calls = []
        for line in full.splitlines():
            match = re.match(
                r"\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x([0-9a-fA-F]+)\b",
                line,
            )
            if match and int(match.group(2), 16) == FUNCTION_START:
                calls.append(int(match.group(1), 16))
        self.assertEqual(calls, [])
        # The Thumb-tagged table entry is separately pinned above. Absence of
        # direct BL bytes does not exclude indirect dispatch or prove reachability.


if __name__ == "__main__":
    unittest.main()
