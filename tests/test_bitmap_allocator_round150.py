import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x109B8
END = 0x10A30
NAME = "claim_first_fit_run_of_64_byte_units_for_size"
CALLS = [0x10ACE, 0x10AD6, 0x10ADE, 0x1B70E]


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


class Round150BitmapAllocatorTests(unittest.TestCase):
    def test_manifest_and_source_capture_the_size_to_run_contract(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as f:
            rows = list(csv.DictReader(f))
        row = next((r for r in rows if int(r["address"], 16) == ADDRESS), None)
        if row is None:
            self.fail("verified bitmap allocator is not cataloged yet")
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next source header not found after allocator")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, re.compile(rf"uint {NAME}\(uint param_1\).*?return DAT_00010a34 \+ uVar5 \* 0x40;", re.S))
        for fragment in (
            "uVar5 = (param_1 + 0x3fU) >> 6;", "uVar4 == 0xd0",
            "DAT_00010a30", "setBasePriorityMax(0x20)",
        ):
            self.assertIn(fragment, entry)
        self.assertIn("return 0;", entry)
        self.assertNotIn("isCurrentModePrivileged", entry)
        self.assertIn("getBasePriority()", entry)
        self.assertIn("setBasePriorityMax(0x20)", entry)

        all_source = "\n".join(p.read_text() for p in (ROOT / "src").rglob("*.c"))
        self.assertEqual(all_source.count(NAME), 6)  # header, definition, and four callers
        self.assertNotIn("FUN_000109b8", all_source)

    def test_exact_raw_extent_bitmap_and_return_paths(self):
        image = FIRMWARE.read_bytes()
        body = image[ADDRESS:END]
        self.assertEqual(len(body), END - ADDRESS)
        self.assertEqual(
            hashlib.sha256(body).hexdigest(),
            "e4a1e89d37e8d5d3adcfcfc6ec7543c560121f3300a4d3551346dcc82cfbeaf5",
        )
        self.assertEqual(image[0x10A30:0x10A34], bytes.fromhex("779c0020"))
        self.assertEqual(image[0x10A34:0x10A38], bytes.fromhex("80011040"))
        raw = disassemble(ADDRESS, END + 8)
        for fragment in (
            "add.w\tr3, r0, #63", "lsrs\tr3, r3, #6",
            "mrs\tr4, BASEPRI", "msr\tBASEPRI_MAX, r2", "isb\tsy",
            "ldr\tr5, [pc, #88]", "cmp\tr2, #208", "ldrb\tr7, [r5, r7]",
            "tst\tr7, r1", "strb\tr0, [r6, r5]", "msr\tBASEPRI, r4",
            "add.w\tr0, r0, r3, lsl #6", "movs\tr0, #0", "pop\t{r4, r5, r6, r7, pc}",
        ):
            self.assertIn(fragment, raw)

    def test_every_raw_caller_is_cataloged_and_passes_one_size_value(self):
        full = disassemble()
        sites = [
            int(m.group(1), 16)
            for line in full.splitlines()
            if (m := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x109b8\b", line))
        ]
        self.assertEqual(sites, CALLS)

        with (ROOT / "MANIFEST.csv").open(newline="") as f:
            rows = list(csv.DictReader(f))
        expected = {0x10ACE: 0x10AA0, 0x10AD6: 0x10AA0, 0x10ADE: 0x10AA0, 0x1B70E: 0x1B590}
        for site, owner_address in expected.items():
            owners = [r for r in rows if int(r["address"], 16) <= site < int(r["address"], 16) + int(r["size_bytes"])]
            self.assertEqual(len(owners), 1)
            self.assertEqual(int(owners[0]["address"], 16), owner_address)

        source_a = (ROOT / "src/module_00010000_00011fff.c").read_text()
        source_b = (ROOT / "src/queue_scheduler.c").read_text()
        self.assertEqual(source_a.count(f"{NAME}(0x40)"), 3)
        self.assertIn(f"{NAME}((uVar9 + 0x3f & 0xffc0) << 1)", source_b)
        self.assertEqual(sum(source.count(NAME) for source in (source_a, source_b)), 6)


if __name__ == "__main__":
    unittest.main()
