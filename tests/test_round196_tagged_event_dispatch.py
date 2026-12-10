import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x9A80
NAME = "dispatch_tagged_event_0x22208"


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


class TaggedEventDispatchTests(unittest.TestCase):
    def test_9a80_raw_extent_and_struct_build(self):
        raw = disassemble(ADDRESS, 0x9AA8)
        self.assertIn("push\t{r0, r1, r2, r3, r4, r5, r6, lr}", raw)
        self.assertIn("stmia.w\tr3, {r0, r1}", raw)
        self.assertIn("str\tr2, [sp, #20]", raw)
        self.assertIn("str\tr2, [sp, #12]", raw)
        self.assertIn("ldr\tr2, [pc, #24]", raw)
        self.assertIn("str\tr2, [sp, #8]", raw)
        self.assertIn("ldmia.w\tr3, {r0, r1}", raw)
        self.assertIn("str\tr0, [sp, #16]", raw)
        self.assertIn("add\tr0, sp, #8", raw)
        self.assertIn("strh.w\tr1, [sp, #20]", raw)
        self.assertIn("bl\t0x16c38", raw)
        self.assertIn("add\tsp, #28", raw)
        self.assertIn("ldr.w\tpc, [sp], #4", raw)
        self.assertNotIn("9aa8:", raw)

    def test_tag_literal(self):
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x9AA8)[0], 0x22208)

    def test_catalog_extent_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 40))
        module = (ROOT / "src/rpc_registry.c").read_text()
        start = module.index("address:  0x00009a80")
        end = module.index("address:  0x00009aac", start)
        body = module[start:end]
        self.assertIn(f"int {NAME}(int param_1,ushort param_2)", body)
        self.assertIn("local_14 = 0x22208", body)
        self.assertIn("local_10 = 0", body)
        self.assertIn("local_c = param_1", body)
        self.assertIn("local_8 = param_2", body)
        self.assertIn("scan_keyed_callback_entries_from_zero_index(&local_14)", body)
        self.assertNotIn("void FUN_00009a80(void)", module)

    def test_known_call_sites_use_two_arguments(self):
        module = (ROOT / "src/rpc_registry.c").read_text()
        self.assertIn(f"{NAME}(DAT_000078d0,1)", module)
        self.assertIn(f"{NAME}(uVar6,1)", module)
        self.assertIn(f"{NAME}(local_50,local_44)", module)
        keymap_module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        self.assertIn(f"{NAME}(0x10005,local_30)", keymap_module)
        self.assertIn(f"{NAME}(0x10005,uVar1)", keymap_module)


if __name__ == "__main__":
    unittest.main()
