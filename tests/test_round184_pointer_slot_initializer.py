import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
WRAPPER = 0x73EC
STORE = 0xB97C
WRAPPER_NAME = "initialize_0x20007578_from_literals_return_r0"
STORE_NAME = "write_r0_r1_r2_r3_low_byte_to_0x20007578_return_r0"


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


class PointerSlotInitializerTests(unittest.TestCase):
    def test_wrapper_is_12_byte_tail_call_with_three_literal_pointer_values(self):
        raw = disassemble(WRAPPER, 0x73F8)
        self.assertIn("movs\tr3, #1", raw)
        self.assertIn("ldr\tr2, [pc, #8]", raw)
        self.assertIn("ldr\tr1, [pc, #8]", raw)
        self.assertIn("ldr\tr0, [pc, #12]", raw)
        self.assertIn("b.w\t0xb97c", raw)
        image = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<III", image, 0x73F8), (0x1671B, 0x167FF, 0x16823))
        lookahead = disassemble(0x73F8, 0x740C)
        self.assertIn("push\t{r4, lr}", lookahead)
        self.assertIn("ldr\tr4, [pc, #36]", lookahead)

    def test_store_helper_extent_and_raw_memory_writes(self):
        raw = disassemble(STORE, 0xB98A)
        self.assertIn("ldr\tr4, [pc, #12]", raw)
        self.assertIn("strd\tr0, r1, [r4]", raw)
        self.assertIn("str\tr2, [r4, #8]", raw)
        self.assertIn("strb\tr3, [r4, #12]", raw)
        self.assertIn("pop\t{r4, pc}", raw)
        self.assertNotIn("mov\tr0", raw)
        self.assertEqual(struct.unpack_from("<I", FIRMWARE.read_bytes(), 0xB98C)[0], 0x20007578)
        self.assertIn("push\t{r4, r5, lr}", disassemble(0xB990, 0xB998))

    def test_catalog_and_source_match_raw_entries_and_abi(self):
        rows = manifest_rows()
        self.assertEqual((rows[WRAPPER]["name"], int(rows[WRAPPER]["size_bytes"])), (WRAPPER_NAME, 12))
        self.assertEqual((rows[STORE]["name"], int(rows[STORE]["size_bytes"])), (STORE_NAME, 14))
        wrapper_source = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = wrapper_source.index("address:  0x000073ec")
        end = wrapper_source.index("address:  0x00007404", start)
        body = wrapper_source[start:end]
        self.assertIn(f"name:     {WRAPPER_NAME}", body)
        self.assertRegex(
            body,
            rf"return\s+{STORE_NAME}\(\s*DAT_00007400,DAT_000073fc,DAT_000073f8,1\)",
        )
        self.assertIn(f"{WRAPPER_NAME}()", wrapper_source)
        caller_raw = disassemble(0x7418, 0x7422)
        self.assertIn("mov\tr0, r4", caller_raw)
        self.assertIn("bl\t0x73ec", caller_raw)
        self.assertIn("ldr\tr0, [r4, #8]", caller_raw)
        self.assertNotIn("FUN_000073ec", wrapper_source)
        store_source = (ROOT / "src/module_0000a000_0000bfff.c").read_text()
        self.assertIn(f"address:  0x0000b97c\n * name:     {STORE_NAME}\n * size:     14 bytes", store_source)
        self.assertRegex(
            store_source,
            rf"unsigned int {STORE_NAME}\(\s*unsigned int param_1,\s*"
            r"unsigned int param_2,\s*unsigned int param_3,\s*unsigned int param_4\)",
        )
        self.assertIn("(unsigned int *)0x20007578", store_source)
        self.assertIn("*(unsigned char *)(puVar1 + 3)", store_source)
        self.assertIn("return param_1;", store_source)

    def test_adjacent_extents_do_not_include_wrapper_literals_or_neighbor_entry(self):
        rows = manifest_rows()
        self.assertEqual(WRAPPER + int(rows[WRAPPER]["size_bytes"]), 0x73F8)
        self.assertEqual(STORE + int(rows[STORE]["size_bytes"]), 0xB98A)
        self.assertEqual(int(rows[0x7404]["address"], 16), 0x7404)
        self.assertEqual(int(rows[0xB990]["address"], 16), 0xB990)


if __name__ == "__main__":
    unittest.main()
