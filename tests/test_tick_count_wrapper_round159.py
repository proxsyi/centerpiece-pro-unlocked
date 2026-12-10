import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x15BCE
END = 0x15BDE
NAME = "call_0xa6c_with_0x14c58_result_and_10_return_u64"
OLD_NAME = "FUN_00015bce"
THUNK = 0x1D8AC
THUNK_END = 0x1D8B0
TICK = 0x14C58
TICK_END = 0x14C86
CALCULATOR = 0x0A6C
CALCULATOR_END = 0x0A9C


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
        raise AssertionError(f"next source header not found after {address:#x}")
    return source[start:start + 1 + next_header.start()], source


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return list(csv.DictReader(handle))


class TickCountWrapperRound159Tests(unittest.TestCase):
    def test_raw_wrapper_thunk_and_tick_source_bytes(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(
            image[ADDRESS:END],
            bytes.fromhex("08b507f06cfe0a220023eaf748ff08bd"),
        )
        self.assertEqual(image[THUNK:THUNK_END], bytes.fromhex("f7f7d4b9"))
        self.assertEqual(
            image[TICK:TICK_END],
            bytes.fromhex(
                "10b54ff02003eff3118483f31288bff36f8ffff7cffe0346054a"
                "d2e90001181841ebe37184f31188bff36f8f10bd"
            ),
        )

        wrapper_raw = objdump(ADDRESS, END)
        self.assertIn("bl\t0x1d8ac", wrapper_raw)
        self.assertIn("movs\tr2, #10", wrapper_raw)
        self.assertIn("movs\tr3, #0", wrapper_raw)
        self.assertIn("bl\t0xa6c", wrapper_raw)
        self.assertIn("pop\t{r3, pc}", wrapper_raw)
        self.assertIn("b.w\t0x14c58", objdump(THUNK, THUNK_END))

        tick_raw = objdump(TICK, TICK_END)
        self.assertIn("bl\t0x14a0c", tick_raw)
        self.assertIn("ldrd\tr0, r1, [r2]", tick_raw)
        self.assertIn("adc.w\tr1, r1, r3, asr #31", tick_raw)
        self.assertIn("pop\t{r4, pc}", tick_raw)
        calculator_raw = objdump(CALCULATOR, CALCULATOR_END)
        self.assertIn("cbnz\tr3, 0xa84", calculator_raw)
        self.assertIn("cbnz\tr2, 0xa84", calculator_raw)
        self.assertIn("b.w\t0xadc", calculator_raw)
        self.assertIn("bx\tlr", calculator_raw)
        self.assertIn("push\t{r4, r6, r7, lr}", objdump(CALCULATOR_END, CALCULATOR_END + 2))

    def test_candidate_manifest_name_and_exact_extent(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        index = next(i for i, row in enumerate(rows) if int(row["address"], 16) == ADDRESS)
        self.assertEqual((rows[index]["name"], int(rows[index]["size_bytes"])), (NAME, 16))
        self.assertEqual(int(rows[index + 1]["address"], 16), END)
        wrapper, source = bounded_entry(ROOT / "src/module_00014000_00015fff.c", ADDRESS)
        self.assertIn(f"* name:     {NAME}", wrapper)
        self.assertEqual(source.count(OLD_NAME), 0)
        module_zero = (ROOT / "src/module_00000000_00001fff.c").read_text()
        self.assertEqual(module_zero.count(OLD_NAME), 0)

    def test_candidate_source_uses_no_arguments_and_returns_calculator_u64(self):
        wrapper, _ = bounded_entry(ROOT / "src/module_00014000_00015fff.c", ADDRESS)
        self.assertRegex(wrapper, rf"undefined8\s+{NAME}\(void\)")
        self.assertIn("uVar1 = thunk_sys_clock_tick_get();", wrapper)
        self.assertIn(
            "return __aeabi_uldivmod((int)uVar1,(int)((ulonglong)uVar1 >> 0x20),10,0);",
            wrapper,
        )
        self.assertNotIn("in_r3", wrapper)

        tick, _ = bounded_entry(ROOT / "src/module_00014000_00015fff.c", TICK)
        self.assertRegex(tick, r"undefined8\s+sys_clock_tick_get\(void\)")
        calculator, _ = bounded_entry(ROOT / "src/module_00000000_00001fff.c", CALCULATOR)
        self.assertRegex(
            calculator,
            r"undefined8\s+__aeabi_uldivmod\(int param_1,int param_2,int param_3,int param_4\)",
        )

    def test_tail_thunk_source_matches_raw_branch_and_u64_return(self):
        thunk, _ = bounded_entry(ROOT / "src/queue_scheduler.c", THUNK)
        self.assertRegex(thunk, r"undefined8\s+thunk_sys_clock_tick_get\(void\)")
        self.assertIn("return sys_clock_tick_get();", thunk)
        self.assertNotIn("isCurrentModePrivileged", thunk)

    def test_calculator_extent_is_bounded_by_next_entry(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        index = next(i for i, row in enumerate(rows) if int(row["address"], 16) == CALCULATOR)
        self.assertEqual((rows[index]["name"], int(rows[index]["size_bytes"])), ("__aeabi_uldivmod", 48))
        self.assertEqual(int(rows[index + 1]["address"], 16), CALCULATOR_END)
        helper, _ = bounded_entry(ROOT / "src/module_00000000_00001fff.c", CALCULATOR)
        self.assertIn("* size:     48 bytes", helper)
        self.assertIn("bx\tlr", objdump(CALCULATOR, CALCULATOR_END))

    def test_all_eight_raw_call_sites_have_cataloged_owners_and_source_calls(self):
        output = objdump()
        sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{ADDRESS:x}\b",
                output,
                re.M,
            )
        )
        expected = [0x1046, 0x106E, 0x1072, 0x10C2, 0x1510, 0x1610, 0x15BE0, 0x15BF2]
        self.assertEqual(sites, expected)

        rows = manifest_rows()
        expected_owners = {
            0x1046: 0x0FD0,
            0x106E: 0x0FD0,
            0x1072: 0x0FD0,
            0x10C2: 0x0FD0,
            0x1510: 0x14F0,
            0x1610: 0x14F0,
            0x15BE0: 0x15BDE,
            0x15BF2: 0x15BDE,
        }
        for site in sites:
            owners = [
                row for row in rows
                if int(row["address"], 16) <= site <
                int(row["address"], 16) + int(row["size_bytes"])
            ]
            self.assertEqual(len(owners), 1, f"owner of call at {site:#x}")
            self.assertEqual(int(owners[0]["address"], 16), expected_owners[site])

        all_source = "\n".join(path.read_text() for path in (ROOT / "src").rglob("*.c"))
        self.assertEqual(all_source.count(OLD_NAME), 0)
        self.assertEqual(len(re.findall(rf"\b{re.escape(NAME)}\s*\(", all_source)), 9)
        self.assertEqual(all_source.count("thunk_sys_clock_tick_get()"), 13)

        module_zero = ROOT / "src/module_00000000_00001fff.c"
        first_caller, _ = bounded_entry(module_zero, 0x0FD0)
        second_caller, _ = bounded_entry(module_zero, 0x14F0)
        poll_body, _ = bounded_entry(ROOT / "src/module_00014000_00015fff.c", 0x15BDE)
        self.assertEqual(first_caller.count(f"{NAME}();"), 4)
        self.assertEqual(second_caller.count(f"{NAME}();"), 2)
        self.assertIn(f"lVar3 = {NAME}();", poll_body)
        self.assertIn(f"lVar4 = {NAME}();", poll_body)

        poll_raw = objdump(0x15BDE, 0x15C12)
        self.assertIn("mov\tr4, r0", poll_raw)
        self.assertIn("mov\tr5, r1", poll_raw)
        self.assertIn("subs\tr0, r0, r4", poll_raw)
        self.assertIn("sbc.w\tr3, r1, r5", poll_raw)


if __name__ == "__main__":
    unittest.main()
