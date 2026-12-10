import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x10AA0
END = 0x10B32
NAME = "initialize_usb_device_context_for_mode_4_or_6"
CALLER = 0xD460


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


class Round151UsbContextInitializerTests(unittest.TestCase):
    def test_raw_extent_mode_paths_literals_and_return_values(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(END - ADDRESS, 146)
        self.assertEqual(len(image[ADDRESS:END]), 146)
        expected_literals = {
            0x10B34: "347a0020",  # 0x20007a34: global context base
            0x10B38: "00001040",  # 0x40100000
            0x10B3C: "00400940",  # 0x40094000
            0x10B40: "00011040",  # 0x40100100
            0x10B44: "00400840",  # 0x40084000
        }
        for address, expected in expected_literals.items():
            with self.subTest(literal=hex(address)):
                self.assertEqual(image[address:address + 4].hex(), expected)
        raw = disassemble(ADDRESS, 0x10B48)
        for fragment in (
            "subs\tr3, r0, #6", "cmp\tr3, #1", "bhi.n\t0x10b10",
            "cmp\tr0, #6", "cmp\tr0, #4", "movs\tr0, #6",
            "movs\tr0, #0", "bl\t0x109b8", "bl\t0x1b0da",
            "str\tr4, [r5, #0]", "pop\t{r4, r5, r6, pc}",
        ):
            self.assertIn(fragment, raw)
        for pool_address in ("0x10b34", "0x10b38", "0x10b3c", "0x10b40", "0x10b44"):
            self.assertIn(f"({pool_address})", raw)

    def test_full_image_direct_caller_passes_mode_context_and_output_pointer(self):
        full = disassemble()
        sites = [
            int(match.group(1), 16)
            for line in full.splitlines()
            if (match := re.match(r"\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x10aa0\b", line))
        ]
        self.assertEqual(sites, [CALLER])
        caller = disassemble(0xD444, 0xD494)
        for fragment in (
            "movs\tr0, #6", "mov\tr1, r4", "add.w\tr2, r4, #8",
            "str\tr3, [r4, #12]", "bl\t0x10aa0",
        ):
            self.assertIn(fragment, caller)
        callee = disassemble(ADDRESS, ADDRESS + 8)
        self.assertIn("subs\tr3, r0, #6", callee)  # incoming r3 is overwritten before use

    def test_manifest_source_behavior_and_three_argument_caller_model(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = list(csv.DictReader(stream))
        row = next((item for item in rows if int(item["address"], 16) == ADDRESS), None)
        if row is None:
            self.fail("verified entry at 0x10aa0 is not cataloged")
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, END - ADDRESS))

        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index(f"address:  0x{ADDRESS:08x}")
        next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
        if next_header is None:
            self.fail("next module source header was not found")
        entry = source[start + 1:start + 1 + next_header.start()]
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, re.compile(
            rf"int {NAME}\(uint param_1,undefined4 param_2,undefined4 \*param_3\).*?"
            r"param_1 != 6.*?param_1 != 4.*?"
            r"claim_first_fit_run_of_64_byte_units_for_size\(0x40\).*?"
            r"puVar3\[0x57\] = param_2;.*?\*param_3 = puVar3;.*?return 0;", re.S
        ))
        self.assertNotIn("FUN_00010aa0", source)

        caller_source = (ROOT / "src/endpoint_dispatch.c").read_text()
        caller_start = caller_source.index("address:  0x0000d444")
        caller_end = re.search(r"\* address:  +0x[0-9a-f]+", caller_source[caller_start + 1:])
        if caller_end is None:
            self.fail("next usb_dc_attach source header was not found")
        caller_entry = caller_source[caller_start:caller_start + 1 + caller_end.start()]
        self.assertIn(f"{NAME}(6,iVar1,iVar1 + 8)", caller_entry)
        self.assertNotIn(f"{NAME}(6,iVar1,iVar1 + 8,", caller_entry)
        self.assertNotIn("in_r3", caller_entry)
        self.assertNotIn("uVar2", caller_entry)


if __name__ == "__main__":
    unittest.main()
