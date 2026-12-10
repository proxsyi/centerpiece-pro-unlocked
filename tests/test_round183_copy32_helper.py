import csv
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x17414
NAME = "copy_32_bytes_from_r1_minus_8_to_r0_return_r0"


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as stream:
        return {int(row["address"], 16): row for row in csv.DictReader(stream)}


def disassemble(start, stop):
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}",
            str(FIRMWARE),
        ],
        text=True,
    )


class Copy32BytesHelperTests(unittest.TestCase):
    def test_raw_extent_copies_eight_words_from_r1_minus_eight(self):
        raw = disassemble(ADDRESS, ADDRESS + 26)
        self.assertIn("sub.w\tr4, r1, #8", raw)
        self.assertIn("ldmia\tr4!, {r0, r1, r2, r3}", raw)
        self.assertIn("stmia\tr5!, {r0, r1, r2, r3}", raw)
        self.assertIn("ldmia.w\tr4, {r0, r1, r2, r3}", raw)
        self.assertIn("stmia.w\tr5, {r0, r1, r2, r3}", raw)
        self.assertIn("mov\tr0, r6", raw)
        self.assertIn("pop\t{r4, r5, r6, pc}", raw)
        self.assertNotIn("1742e:", raw)
        lookahead = disassemble(ADDRESS + 26, ADDRESS + 34)
        self.assertIn("push\t{r3, lr}", lookahead)
        self.assertIn("bl\t0x9694", lookahead)

    def test_catalog_and_source_use_raw_supported_name(self):
        row = manifest_rows()[ADDRESS]
        self.assertEqual(row["name"], NAME)
        self.assertEqual(int(row["size_bytes"]), 26)
        source = (ROOT / "src/rpc_registry.c").read_text()
        start = source.index("address:  0x00017414")
        end = source.index("/* ============================================================================", start + 10)
        body = source[start:end]
        self.assertIn(f"name:     {NAME}", body)
        self.assertIn(f"{NAME}(", body)

    def test_cataloged_caller_forwards_destination_and_source_pointer(self):
        source = (ROOT / "src/module_00008000_00009fff.c").read_text()
        start = source.index("address:  0x00008b40")
        end = source.index("address:  0x00008e28", start)
        body = source[start:end]
        self.assertIn(f"{NAME}(auStack_98,puVar5)", body)
        raw = disassemble(0x8c2a, 0x8c3c)
        self.assertIn("mov\tr1, r4", raw)
        self.assertIn("add\tr0, sp, #24", raw)
        self.assertIn("bl\t0x17414", raw)

    def test_old_placeholder_has_no_source_or_manifest_references(self):
        for path in [ROOT / "MANIFEST.csv", *sorted((ROOT / "src").rglob("*.c"))]:
            self.assertNotIn("FUN_00017414", path.read_text())


if __name__ == "__main__":
    unittest.main()
