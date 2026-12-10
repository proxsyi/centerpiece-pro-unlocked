import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

ACQUIRE_ADDRESS = 0xEAA8
ACQUIRE_END = 0xEAC0
ACQUIRE_NAME = "atomic_store_u32_1_to_0x20007820_retry_until_success"
ACQUIRE_OLD_NAME = "FUN_0000eaa8"

RELEASE_ADDRESS = 0xEAC0
RELEASE_END = 0xEAD8
RELEASE_NAME = "atomic_store_u32_0_to_0x20007820_retry_until_success"
RELEASE_OLD_NAME = "FUN_0000eac0"

CALL_SITES = {
    ACQUIRE_ADDRESS: [0x3DE4, 0x3E0A, 0x3E38, 0x6E88],
    RELEASE_ADDRESS: [0x3994, 0x3CB0, 0x3E50, 0x6EB6],
}


def objdump(start=None, stop=None):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


def bounded_entry(path, address):
    source = path.read_text()
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        return source[start:], source
    return source[start:start + 1 + next_header.start()], source


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return list(csv.DictReader(handle))


class AtomicFlagPairRound162Tests(unittest.TestCase):
    def test_raw_bytes_and_literal_pool_targets(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ACQUIRE_ADDRESS:ACQUIRE_END],
            bytes.fromhex("0122044bd3e8ef1fc3e8e02f0028f9d1704700bf20780020"),
        )
        self.assertEqual(
            image[RELEASE_ADDRESS:RELEASE_END],
            bytes.fromhex("0022044bd3e8ef1fc3e8e02f0028f9d1704700bf20780020"),
        )
        self.assertEqual(struct.unpack_from("<I", image, 0xEABC)[0], 0x20007820)
        self.assertEqual(struct.unpack_from("<I", image, 0xEAD4)[0], 0x20007820)

        acquire_raw = objdump(ACQUIRE_ADDRESS, ACQUIRE_END)
        self.assertIn("movs\tr2, #1", acquire_raw)
        self.assertIn("ldaex\tr1, [r3]", acquire_raw)
        self.assertIn("stlex\tr0, r2, [r3]", acquire_raw)
        self.assertIn("bne.n", acquire_raw)
        self.assertIn("bx\tlr", acquire_raw)

        release_raw = objdump(RELEASE_ADDRESS, RELEASE_END)
        self.assertIn("movs\tr2, #0", release_raw)
        self.assertIn("ldaex\tr1, [r3]", release_raw)
        self.assertIn("stlex\tr0, r2, [r3]", release_raw)
        self.assertIn("bne.n", release_raw)
        self.assertIn("bx\tlr", release_raw)

    def test_manifest_extents_corrected_from_four_bytes(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        by_addr = {int(row["address"], 16): row for row in rows}

        self.assertEqual(
            (by_addr[ACQUIRE_ADDRESS]["name"], int(by_addr[ACQUIRE_ADDRESS]["size_bytes"])),
            (ACQUIRE_NAME, ACQUIRE_END - ACQUIRE_ADDRESS),
        )
        self.assertEqual(
            (by_addr[RELEASE_ADDRESS]["name"], int(by_addr[RELEASE_ADDRESS]["size_bytes"])),
            (RELEASE_NAME, RELEASE_END - RELEASE_ADDRESS),
        )
        self.assertIn(0xEAD8, by_addr)
        self.assertEqual(by_addr[0xEAD8]["name"], "test_u32_0x20007820_nonzero")

    def test_full_image_direct_call_census(self):
        raw = objdump()
        for address, expected_sites in CALL_SITES.items():
            sites = sorted(
                int(site, 16)
                for site in re.findall(
                    rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{address:x}\b",
                    raw,
                    re.M,
                )
            )
            self.assertEqual(sites, expected_sites, hex(address))

    def test_source_bodies_match_raw_retry_loop_and_old_names_removed(self):
        path = ROOT / "src/module_0000e000_0000ffff.c"
        acquire_entry, all_source = bounded_entry(path, ACQUIRE_ADDRESS)
        release_entry, _ = bounded_entry(path, RELEASE_ADDRESS)

        self.assertIn(f"* name:     {ACQUIRE_NAME}", acquire_entry)
        self.assertRegex(acquire_entry, rf"void\s+{ACQUIRE_NAME}\(void\)")
        self.assertIn("0x20007820", acquire_entry)
        self.assertIn("do {", acquire_entry)

        self.assertIn(f"* name:     {RELEASE_NAME}", release_entry)
        self.assertRegex(release_entry, rf"void\s+{RELEASE_NAME}\(void\)")
        self.assertIn("0x20007820", release_entry)
        self.assertIn("do {", release_entry)

        self.assertNotIn(ACQUIRE_OLD_NAME, all_source)
        self.assertNotIn(RELEASE_OLD_NAME, all_source)
        self.assertNotIn("halt_baddata", acquire_entry)
        self.assertNotIn("halt_baddata", release_entry)


if __name__ == "__main__":
    unittest.main()
