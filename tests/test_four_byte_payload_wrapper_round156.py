import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x162D4
END = 0x162EA
NAME = "call_0x6c3c_with_first_arg_9_and_r0_as_4_byte_payload_return_r0"
OLD_NAME = "FUN_000162d4"
CALLER = 0x6AE4
CALLER_END = 0x6AFC
CALLER_NAME = "store_input_if_less_than_7_then_call_0x162d4"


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


def bounded_entry(source, address):
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        raise AssertionError(f"next source header not found after {address:#x}")
    return source[start + 1:start + 1 + next_header.start()]


class FourBytePayloadWrapperRound156Tests(unittest.TestCase):
    def test_manifest_and_source_model_match_the_one_argument_wrapper(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next(row for row in rows if int(row["address"], 16) == ADDRESS)
        self.assertEqual((row["name"], int(row["size_bytes"])), (NAME, 22))

        source_path = ROOT / "src/module_00016000_00017fff.c"
        source = source_path.read_text()
        entry = bounded_entry(source, ADDRESS)
        self.assertIn(f"* name:     {NAME}", entry)
        self.assertRegex(entry, rf"uint\s+{NAME}\(undefined4 param_1\)")
        self.assertIn("return build_and_emit_escaped_crc16_framed_packet(9,(undefined1 *)&param_1,4);", entry)
        self.assertNotIn("uStack_8", entry)
        self.assertNotIn(OLD_NAME, source)

    def test_raw_wrapper_stacks_r0_builds_payload_and_propagates_r0(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("07b5042201900deb02010920f0f7acfc03b05df804fb"),
        )
        raw = objdump(ADDRESS, END)
        for fragment in (
            "push\t{r0, r1, r2, lr}", "movs\tr2, #4", "str\tr0, [sp, #4]",
            "add.w\tr1, sp, r2", "movs\tr0, #9", "bl\t0x6c3c",
            "add\tsp, #12", "ldr.w\tpc, [sp], #4",
        ):
            self.assertIn(fragment, raw)

        target_image = FIRMWARE.read_bytes()
        self.assertEqual(
            target_image[0x6C3C:0x6C48],
            bytes.fromhex("73b5204b04461b780d461646"),
        )
        target = objdump(0x6C3C, 0x6C48)
        self.assertIn("ldr\tr3, [pc, #128]", target)
        self.assertIn("ldrb\tr3, [r3, #0]", target)
        self.assertNotIn("r3, r0", target)

    def test_only_raw_caller_passes_r0_and_source_forwards_param_1(self):
        output = objdump()
        sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
            output, re.M,
        )
        self.assertEqual(sites, ["6aee"])

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        site = int(sites[0], 16)
        owners = [
            row for row in rows
            if int(row["address"], 16) <= site < int(row["address"], 16) + int(row["size_bytes"])
        ]
        self.assertEqual(len(owners), 1)
        self.assertEqual((int(owners[0]["address"], 16), owners[0]["name"]), (CALLER, CALLER_NAME))

        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[CALLER:0x6AF2],
            bytes.fromhex("062808b505d8044a10600ff0f1fb"),
        )
        caller_raw = objdump(CALLER, CALLER_END)
        self.assertIn("str\tr0, [r2, #0]", caller_raw)
        self.assertIn("bl\t0x162d4", caller_raw)
        self.assertIn("movs\tr0, #0", caller_raw)

        caller_path = ROOT / "src/module_00006000_00007fff.c"
        caller_source = caller_path.read_text()
        caller_entry = bounded_entry(caller_source, CALLER)
        self.assertIn(f"{NAME}(param_1);", caller_entry)
        self.assertNotIn(OLD_NAME, caller_source)


if __name__ == "__main__":
    unittest.main()
