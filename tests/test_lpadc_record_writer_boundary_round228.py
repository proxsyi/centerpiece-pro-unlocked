import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
RECORDS = (0x20000990, 0x200009B4, 0x200009D8, 0x200009FC)
RECORD_END = 0x20000A20

# PC-relative pointer loads observed in candidate configuration paths. The
# 0x243c load joins the shared call block at 0x2394 before calling the API.
RECORD_LOADS = {
    0x1FC8: (0x2068, 0x20000990, 0x1FCA, "r2"),
    0x1FD2: (0x206C, 0x200009B4, 0x1FD4, "r2"),
    0x1FDC: (0x2070, 0x200009D8, 0x1FDE, "r2"),
    0x2392: (0x2444, 0x200009FC, 0x2398, "r2"),
    0x2428: (0x2450, 0x20000990, 0x242C, "r2"),
    0x2432: (0x2454, 0x200009B4, 0x2436, "r2"),
    0x243C: (0x2458, 0x200009D8, 0x2398, "r2"),
    0x2480: (0x24F4, 0x20000990, 0x2482, "r2"),
    0x248A: (0x24F8, 0x200009B4, 0x248C, "r2"),
    0x2494: (0x24FC, 0x200009D8, 0x2496, "r2"),
    0x2F0A: (0x2FD0, 0x200009FC, 0x2F0C, "r2"),
    0x32AC: (0x331C, 0x20000990, 0x32B4, "r5"),
}


def objdump(start: int, stop: int) -> str:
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


def manifest_row(address: int):
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return next(
            row for row in csv.DictReader(handle) if int(row["address"], 16) == address
        )


class LpadcRecordWriterBoundaryRound228Tests(unittest.TestCase):
    """Bounded candidate-static pointer/API audit, not a complete writer census."""

    def test_record_pointer_words_and_load_sites_are_exact(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        expected_offsets = {
            0x20000990: (0x2068, 0x2450, 0x24F4, 0x331C),
            0x200009B4: (0x206C, 0x2454, 0x24F8),
            0x200009D8: (0x2070, 0x2458, 0x24FC),
            0x200009FC: (0x2444, 0x2FD0),
        }
        expected_all_record_words = tuple(
            sorted(
                (offset, address)
                for address, offsets in expected_offsets.items()
                for offset in offsets
            )
        )
        all_record_words = tuple(
            (offset, int.from_bytes(image[offset : offset + 4], "little"))
            for offset in range(len(image) - 3)
            if RECORDS[0]
            <= int.from_bytes(image[offset : offset + 4], "little")
            < RECORD_END
        )
        self.assertEqual(all_record_words, expected_all_record_words)

        for address, offsets in expected_offsets.items():
            with self.subTest(record=hex(address)):
                needle = address.to_bytes(4, "little")
                found = []
                cursor = 0
                while True:
                    cursor = image.find(needle, cursor)
                    if cursor < 0:
                        break
                    found.append(cursor)
                    cursor += 1
                self.assertEqual(tuple(found), offsets)

        for site, (pool, address, call, register) in RECORD_LOADS.items():
            with self.subTest(site=hex(site)):
                self.assertEqual(int.from_bytes(image[pool : pool + 4], "little"), address)
                text = objdump(site, site + 4)
                self.assertRegex(text, rf"{site:x}:.*ldr\s+{register},\s*\[pc,\s*#\d+\].*@\s*\(0x{pool:x}\)")
                self.assertGreaterEqual(address, RECORDS[0])
                self.assertLessEqual(address + 0x24, RECORD_END)
                if site == 0x243C:
                    self.assertRegex(objdump(site + 2, site + 4), r"b\.n\s+0x2394")
                else:
                    self.assertIn("bl\t0x1a8ce", objdump(call, call + 4))

        scanner = objdump(0x32AC, 0x32D0)
        for instruction in (
            "32b0:\t462a      \tmov\tr2, r5",
            "32b4:\tf017 fb0b \tbl\t0x1a8ce",
            "32ba:\tf105 0224 \tadd.w\tr2, r5, #36",
            "32c0:\tf017 fb05 \tbl\t0x1a8ce",
            "32c4:\tf105 0248 \tadd.w\tr2, r5, #72",
            "32cc:\tf017 faff \tbl\t0x1a8ce",
        ):
            with self.subTest(scanner_instruction=instruction):
                self.assertIn(instruction, scanner)

        one_past = int.from_bytes(image[0x2E6C : 0x2E70], "little")
        self.assertEqual(one_past, RECORD_END)

    def test_command_config_api_reads_config_and_stores_elsewhere(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)
        row = manifest_row(0x1A8CE)
        self.assertEqual(row["name"], "LPADC_SetConvCommandConfig")
        self.assertEqual(row["size_bytes"], "124")

        body = objdump(0x1A8CE, 0x1A94A)
        for instruction in (
            "1a8ce:\t6853      \tldr\tr3, [r2, #4]",
            "1a8d6:\tf892 4020 \tldrb.w\tr4, [r2, #32]",
            "1a8da:\t7813      \tldrb\tr3, [r2, #0]",
            "1a8f2:\t6893      \tldr\tr3, [r2, #8]",
            "1a8f4:\t6914      \tldr\tr4, [r2, #16]",
            "1a904:\t7d94      \tldrb\tr4, [r2, #22]",
            "1a90c:\t7d14      \tldrb\tr4, [r2, #20]",
            "1a916:\t7d54      \tldrb\tr4, [r2, #21]",
            "1a920:\tf892 4021 \tldrb.w\tr4, [r2, #33]",
            "1a92a:\t7b14      \tldrb\tr4, [r2, #12]",
            "1a936:\t7d93      \tldrb\tr3, [r2, #22]",
            "1a93a:\t6994      \tldr\tr4, [r2, #24]",
            "1a93c:\t8b93      \tldrh\tr3, [r2, #28]",
            "1a8ee:\tf8c5 30f8 \tstr.w\tr3, [r5, #248]",
            "1a932:\tf8c5 30fc \tstr.w\tr3, [r5, #252]",
            "1a944:\tf840 3021 \tstr.w\tr3, [r0, r1, lsl #2]",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, body)

        stores = re.findall(r"\bstr(?:b|h|d)?\.?(?:w)?\s+[^\n]+", body)
        self.assertEqual(len(stores), 3)
        self.assertTrue(all("[r2" not in store for store in stores))


if __name__ == "__main__":
    unittest.main()
