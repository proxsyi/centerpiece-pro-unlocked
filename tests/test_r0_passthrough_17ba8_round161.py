import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x17BA8
END = 0x17BAA
NAME = "pass_through_r0_at_0x17ba8"
OLD_NAME = "FUN_00017ba8"
CALL_SITES = [
    0x36B8, 0x39DE, 0x3AF0, 0x3B14, 0x3B7E, 0x3B9E,
    0x3BFE, 0x4FFE, 0x18620,
]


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


class R0Passthrough17ba8Round161Tests(unittest.TestCase):
    def test_raw_leaf_and_next_entry_boundary(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[ADDRESS:END], bytes.fromhex("7047"))
        self.assertEqual(image[END:END + 4], bytes.fromhex("002930b4"))

        raw = objdump(ADDRESS, END + 4)
        self.assertIn("bx\tlr", raw)
        self.assertIn("cmp\tr1, #0", raw)
        self.assertIn("push\t{r4, r5}", raw)

    def test_full_image_direct_call_census(self):
        raw = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
                raw,
                re.M,
            )
        )
        self.assertEqual(sites, CALL_SITES)

    def test_unlisted_caller_boundaries_and_r0_flow(self):
        settings = objdump(0x368C, 0x36CC)
        self.assertIn("push\t{r0, r1, r4, lr}", settings)
        self.assertIn("bl\t0x17ba8", settings)
        self.assertIn("pop\t{r4, pc}", settings)
        self.assertIn("cmp\tr4, #0", settings)

        storage = objdump(0x3A60, 0x3BAA)
        self.assertIn("stmdb\tsp!, {r4, r5, r6, r7, r8, r9, lr}", storage)
        self.assertIn("subw\tsp, sp, #1380", storage)
        self.assertEqual(storage.count("bl\t0x17ba8"), 4)
        self.assertIn("bl\t0x15c4a", storage)
        self.assertIn("bl\t0xeb38", storage)

        wrapper = objdump(0x180A0, 0x180B4)
        self.assertIn("bl\t0xffb4", wrapper)
        self.assertIn("pop\t{r3, pc}", wrapper)

        filesystem = objdump(0x18600, 0x18636)
        self.assertIn("ldrb.w\tr3, [r5, #32]", filesystem)
        self.assertIn("ldr.w\tr0, [r4, #236]", filesystem)
        self.assertIn("movs\tr5, #0", filesystem)
        self.assertIn("str.w\tr5, [r4, #236]", filesystem)
        self.assertIn("pop\t{r3, r4, r5, pc}", filesystem)

        erase = objdump(0x4FD4, 0x5008)
        self.assertIn("push\t{r0, r1, r4, lr}", erase)
        self.assertIn("bl\t0x17ba8", erase)
        self.assertIn("movs\tr0, #0", erase)
        self.assertIn("pop\t{r4, pc}", erase)

    def test_manifest_and_source_preserve_the_r0_return(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        index = next(i for i, row in enumerate(rows) if int(row["address"], 16) == ADDRESS)
        self.assertEqual((rows[index]["name"], int(rows[index]["size_bytes"])), (NAME, 2))
        self.assertEqual((int(rows[index + 1]["address"], 16), rows[index + 1]["name"]),
                         (END, "storage_device_read"))

        entry, all_source = bounded_entry(ROOT / "src/storage.c", ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"uint\s+{NAME}\(uint incoming_r0\)")
        self.assertIn("return incoming_r0;", entry)
        self.assertNotIn(OLD_NAME, all_source)

    def test_cataloged_callers_pass_raw_r0_and_ignore_the_return(self):
        storage = ROOT / "src/storage.c"
        verify, _ = bounded_entry(storage, 0x39B8)
        erase, _ = bounded_entry(storage, 0x3BCC)
        unmount, _ = bounded_entry(ROOT / "src/module_00018000_00019fff.c", 0x18600)

        self.assertIn(f"{NAME}(local_220);", verify)
        self.assertIn(f"{NAME}(local_c);", erase)
        self.assertIn(f"{NAME}(*(undefined4 *)(iVar1 + 0xec));", unmount)
        self.assertNotIn(OLD_NAME, verify + erase + unmount)


if __name__ == "__main__":
    unittest.main()
