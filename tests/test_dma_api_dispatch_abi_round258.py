import csv
import hashlib
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
FUNCTION_SPANS = {
    0x1858: (0x18E8, 144, "715fd5820b7c1c587603233edde0eacb562d31d048fbf68b10d304386983c1b1"),
    0xDA4C: (0xDADA, 142, "2ed24782bb82f3137b7ccdea6819962b6f0e138f4e5f099386abc5af0810bc97"),
    0xDAE4: (0xDE9C, 952, "a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90"),
}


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


class DmaApiDispatchAbiRound258Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_identity_and_method_table_function_spans_are_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}

        expected = {
            0x1858: (144, "convert_period_pulse_to_cycles_and_program_timer"),
            0xDA4C: (142, "configure_dma_or_software_channel_transfer"),
            0xDAE4: (952, "dma_mcux_lpc_configure"),
        }
        for start, (end, size, span_sha256) in FUNCTION_SPANS.items():
            self.assertEqual(end - start, size)
            row = rows[start]
            self.assertEqual((int(row["size_bytes"]), row["name"]), expected[start])
            self.assertEqual(
                hashlib.sha256(self.image[start:end]).hexdigest(), span_sha256
            )

        self.assertEqual(struct.unpack_from("<I", self.image, 0x1E220)[0], 0x223EC)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x223EC)[0], 0xDAE5)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x223F0)[0], 0xDA4D)

    def test_dispatch_call_setup_does_not_prove_dma_config_pointer_arguments(self):
        dispatcher = disassemble(0x1858, 0x18E8)
        configure = disassemble(0xDAE4, 0xDB58)
        transfer = disassemble(0xDA4C, 0xDADA)

        # The first operation loads API slot +4 into r3 and immediately calls
        # through that same register. r2 is a local output address; r3 is not
        # restored from the dispatcher's saved entry value before BLX.
        self.assertRegex(dispatcher, r"(?m)^\s*1868:.*\badd\s+r2,\s*sp,\s*#16")
        self.assertRegex(dispatcher, r"(?m)^\s*186a:.*\bldr\s+r3,\s*\[r3,\s*#4\]")
        self.assertRegex(dispatcher, r"(?m)^\s*186c:.*\bblx\s+r3\b")
        first_call_setup = disassemble(0x1858, 0x186E)
        self.assertNotRegex(
            first_call_setup,
            r"(?m)^\s*[0-9a-f]+:.*\bstr(?:\.w)?\s+\w+,\s*\[sp(?:,\s*#0)?\]",
        )
        self.assertRegex(transfer, r"(?m)^\s*da50:.*\bmov\s+r5,\s*r3\b")
        self.assertRegex(transfer, r"(?m)^\s*da54:.*\bmov\s+r6,\s*r2\b")
        self.assertRegex(transfer, r"(?m)^\s*da6a:.*\bldr\.w\s+sl,\s*\[sp,\s*#72\]")

        # On the later slot-0 call, r2 is reloaded from the dispatcher's
        # arithmetic temporary. The candidate configure entry consumes r2 as
        # a memory base (including +6 and +0x10); the bytes alone do not prove
        # that this computed value is a valid configuration pointer.
        self.assertRegex(dispatcher, r"(?m)^\s*18ce:.*\bldr\s+r4,\s*\[r2,\s*#0\]")
        self.assertRegex(dispatcher, r"(?m)^\s*18d0:.*\bldrd\s+r2,\s*r1,\s*\[sp,\s*#8\]")
        self.assertRegex(dispatcher, r"(?m)^\s*18d4:.*\bblx\s+r4\b")
        self.assertRegex(configure, r"(?m)^\s*daea:.*\bmov\s+r5,\s*r2\b")
        self.assertRegex(configure, r"(?m)^\s*dafe:.*\bldrb\s+r1,\s*\[r5,\s*#6\]")
        self.assertRegex(configure, r"(?m)^\s*db00:.*\bldr\s+r7,\s*\[r2,\s*#16\]")


if __name__ == "__main__":
    unittest.main()
