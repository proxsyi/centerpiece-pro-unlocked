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
ALIAS_SITES = {
    0x978E: ("fp", "d8 47"),
    0x1C1DC: ("sl", "d0 47"),
    0x1C20C: ("sl", "d0 47"),
    0x1E650: ("sp", "e8 47"),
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


class BlxAliasProvenanceRound237Tests(unittest.TestCase):
    def test_alias_register_sites_are_pinned_and_provenance_is_bounded(self):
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

        expected_owners = {
            0x978E: ("write_escaped_bytes_to_ring_buffer_and_call_chunk_handler", 0x9704),
            0x1C1DC: ("lfs_ctz_traverse", 0x1C1B2),
            0x1C20C: ("lfs_ctz_traverse", 0x1C1B2),
        }
        for address, (register, raw_hex) in ALIAS_SITES.items():
            with self.subTest(address=hex(address)):
                self.assertEqual(image[address : address + 2], bytes.fromhex(raw_hex))
                owner = owners(address)
                if address in expected_owners:
                    name, start = expected_owners[address]
                    self.assertEqual(len(owner), 1)
                    self.assertEqual(owner[0]["name"], name)
                    self.assertEqual(int(owner[0]["address"], 16), start)
                else:
                    # The forced-Thumb decode at 0x1e650 has no manifest owner.
                    self.assertEqual(owner, [])
                self.assertRegex(
                    disassemble(address, address + 2),
                    rf"{address:x}:\s+{struct.unpack('<H', bytes.fromhex(raw_hex))[0]:04x}\s+blx\s+{register}\b",
                )

        escaped = disassemble(0x9704, 0x97A4)
        for pattern in (
            r"9718:\s+f8df a08c\s+ldr\.w\s+sl, \[pc, #140\].*@ 0x97a8",
            r"9778:\s+f8da 3000\s+ldr\.w\s+r3, \[sl\]",
            r"9784:\s+f8d3 b008\s+ldr\.w\s+fp, \[r3, #8\]",
            r"978e:\s+47d8\s+blx\s+fp",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(escaped, pattern)
        self.assertEqual(struct.unpack_from("<I", image, 0x97A8)[0], 0x20007360)

        traverse = disassemble(0x1C1B2, 0x1C224)
        self.assertRegex(
            traverse,
            r"1c1ba:\s+e9dd 0a12\s+ldrd\s+r0, sl, \[sp, #72\]",
        )
        self.assertRegex(traverse, r"1c1dc:\s+47d0\s+blx\s+sl")
        self.assertRegex(traverse, r"1c20c:\s+47d0\s+blx\s+sl")

        callers = disassemble(0x117F8, 0x11936)
        self.assertRegex(callers, r"11800:\s+460d\s+mov\s+r5, r1")
        for pattern in (
            r"118a4:\s+e9cd 5601\s+strd\s+r5, r6, \[sp, #4\]",
            r"118aa:\s+f00a fc82\s+bl\s+0x1c1b2",
            r"118f8:\s+e9cd 5601\s+strd\s+r5, r6, \[sp, #4\]",
            r"1190a:\s+f00a fc52\s+bl\s+0x1c1b2",
            r"11914:\s+e9cd 5601\s+strd\s+r5, r6, \[sp, #4\]",
            r"11926:\s+f00a fc44\s+bl\s+0x1c1b2",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(callers, pattern)

        # This forced decode is unowned; the neighboring bytes are not asserted
        # to be executable code or to establish a valid call target.
        self.assertEqual(
            image[0x1E648:0x1E65A],
            bytes.fromhex("00 00 00 00 00 00 00 00 e8 47 00 20 98 9e 00 20 00 10"),
        )


if __name__ == "__main__":
    unittest.main()
