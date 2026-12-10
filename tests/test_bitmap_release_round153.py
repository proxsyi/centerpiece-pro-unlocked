import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x10A38
END = 0x10A96
NAME = "clear_64_byte_bitmap_run_for_pointer_and_size"
CALLERS = [0x10B7E, 0x10B86, 0x10B8E, 0x1B560]


def disassemble(start=None, stop=None):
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


def source_entry(path, address):
    source = path.read_text()
    start = source.index(f"address:  0x{address:08x}")
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        raise AssertionError(f"next source header missing after {address:#x}")
    return source[start + 1:start + 1 + next_header.start()]


class Round153BitmapReleaseTests(unittest.TestCase):
    def test_raw_extent_literals_bounds_bitmap_clear_and_basepri_restore(self):
        image = FIRMWARE.read_bytes()
        body = image[ADDRESS:END]
        self.assertEqual(len(body), 94)
        self.assertEqual(hashlib.sha256(body).hexdigest(),
                         "7ad2d6b737c36133a1433d6a97b0d4823ed5346b8bca07ed140825ecb7802020")
        self.assertEqual(image[0x10A98:0x10A9C], bytes.fromhex("80011040"))
        self.assertEqual(image[0x10A9C:0x10AA0], bytes.fromhex("779c0020"))
        raw = disassemble(ADDRESS, 0x10AA0)
        for fragment in (
            "ldr\tr3, [pc, #92]", "cmp\tr0, r3", "bcc.n\t0x10a7e",
            "add.w\tr2, r3, #13312", "bcs.n\t0x10a7e",
            "subs\tr0, r0, r3", "asrs\tr0, r0, #6",
            "mrs\tr7, BASEPRI", "msr\tBASEPRI_MAX, r3", "isb\tsy",
            "adds\tr1, #63", "lsrs\tr1, r1, #6", "uxtb\tr3, r2",
            "bic.w\tr3, r4, r3", "strb\tr3, [r5, r6]",
            "msr\tBASEPRI, r7", "pop\t{r4, r5, r6, r7, pc}",
        ):
            self.assertIn(fragment, raw)

    def test_all_four_raw_callers_supply_pointer_and_size(self):
        full = disassemble()
        sites = [
            int(match.group(1), 16)
            for line in full.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x10a38\b", line))
        ]
        self.assertEqual(sites, CALLERS)
        context_release = disassemble(0x10B48, 0x10B9A)
        for fragment in (
            "movs\tr1, #64", "ldr\tr0, [r4, #4]", "ldr\tr0, [r4, #8]",
            "bl\t0x10a38",
        ):
            self.assertIn(fragment, context_release)
        queue_record = disassemble(0x1B522, 0x1B590)
        for fragment in (
            "ldr\tr0, [r4, #16]", "ubfx\tr1, r1, #0, #12",
            "adds\tr1, #63", "bic.w\tr1, r1, #63",
            "lsls\tr1, r1, #1", "bl\t0x10a38", "movs\tr0, #0",
        ):
            self.assertIn(fragment, queue_record)

    def test_manifest_source_abi_priority_model_and_all_call_sites(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next(item for item in rows if int(item["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        module = ROOT / "src/module_00010000_00011fff.c"
        entry = source_entry(module, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, re.compile(rf"void {NAME}\(uint param_1,uint param_2\).*?", re.S))
        self.assertNotIn("isCurrentModePrivileged", entry)
        self.assertIn("setBasePriorityMax(0x20)", entry)
        self.assertIn("getBasePriority()", entry)
        self.assertIn("setBasePriority(uVar7)", entry)
        self.assertEqual(entry.count("setBasePriority(uVar7)"), 1)

        release_entry = source_entry(module, 0x10B48)
        self.assertEqual(release_entry.count(f"{NAME}(param_1["), 3)
        queue_source = ROOT / "src/queue_scheduler.c"
        record_entry = source_entry(queue_source, 0x1B522)
        self.assertEqual(record_entry.count(f"{NAME}("), 1)
        self.assertNotRegex(record_entry, rf"{NAME}\([^)]*\)\s*;[^\n]*\breturn\s+[^;]*{NAME}")
        all_source = "\n".join(p.read_text() for p in (ROOT / "src").rglob("*.c"))
        self.assertNotIn("FUN_00010a38", all_source)
        self.assertEqual(all_source.count(f"{NAME}("), 5)


if __name__ == "__main__":
    unittest.main()
