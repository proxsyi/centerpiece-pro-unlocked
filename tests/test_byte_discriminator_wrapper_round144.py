import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SPECS = {
    0x168EC: ("dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x168ec", "module_00016000_00017fff.c", 0x25530),
    0x17486: ("dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x17486", "rpc_registry.c", 0x25518),
    0x174E2: ("dispatch_r2_byte8_via_0x9b30_preserve_r0_at_0x174e2", "rpc_registry.c", 0x25524),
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


class ByteDiscriminatorCallbackWrapperTests(unittest.TestCase):
    def test_each_exact_wrapper_forwards_r0_r1_r2_and_byte8_as_r3(self):
        with (ROOT / "MANIFEST.csv").open() as manifest_file:
            manifest = {int(row["address"], 16): row for row in csv.DictReader(manifest_file)}
        for address, (name, source_file, _) in SPECS.items():
            with self.subTest(address=hex(address)):
                row = manifest[address]
                self.assertEqual((row["name"], int(row["size_bytes"])), (name, 14))
                raw = objdump(address, address + 14)
                self.assertRegex(raw, rf"{address:x}:\s+b510\s+push\s+\{{r4, lr\}}")
                self.assertRegex(raw, rf"{address + 2:x}:\s+4604\s+mov\s+r4, r0")
                self.assertRegex(raw, rf"{address + 4:x}:\s+7a13\s+ldrb\s+r3, \[r2, #8\]")
                self.assertRegex(raw, rf"{address + 6:x}:\s+[0-9a-f ]+\s+bl\s+0x9b30")
                self.assertRegex(raw, rf"{address + 10:x}:\s+4620\s+mov\s+r0, r4")
                self.assertRegex(raw, rf"{address + 12:x}:\s+bd10\s+pop\s+\{{r4, pc\}}")

                source = (ROOT / "src" / source_file).read_text()
                start = source.index(f"address:  0x{address:08x}")
                match = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
                end = start + 1 + match.start() if match else len(source)
                entry = source[start:end]
                self.assertIn(f"* name:     {name}", entry)
                self.assertRegex(
                    entry,
                    rf"undefined2 \* {name}\(undefined2 \*param_1,\s*int param_2,\s*undefined4 param_3\)",
                )
                self.assertRegex(
                    entry,
                    r"dispatch_command_by_opcode_table_scan\(param_1,\s*param_2,\s*param_3,\s*"
                    r"\*\(byte \*\)\(param_3 \+ 8\)\);",
                )
                self.assertRegex(entry, r"return\s+param_1;")

    def test_pointer_words_reference_each_wrapper_without_claiming_dispatch(self):
        image = FIRMWARE.read_bytes()
        for address, (name, _, offset) in SPECS.items():
            with self.subTest(address=hex(address)):
                self.assertEqual(struct.unpack_from("<I", image, offset)[0], address | 1)

    def test_full_image_bl_targets_are_only_the_three_wrappers_and_none_call_them_directly(self):
        output = objdump()
        calls_to_target = []
        calls_to_wrappers = {address: [] for address in SPECS}
        for line in output.splitlines():
            match = re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0x([0-9a-f]+)", line, re.I)
            if not match:
                continue
            site, target = int(match.group(1), 16), int(match.group(2), 16)
            if target == 0x9B30:
                calls_to_target.append(site)
            if target in calls_to_wrappers:
                calls_to_wrappers[target].append(site)
        self.assertEqual(calls_to_target, [0x168F2, 0x1748C, 0x174E8])
        self.assertEqual(calls_to_wrappers, {address: [] for address in SPECS})


if __name__ == "__main__":
    unittest.main()
