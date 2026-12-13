import csv
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MUTEX_WRAPPER = "tailcall_z_impl_k_mutex_lock_r0_plus_0xf0_timeout_minus1_return_status"
CALLBACK_ROWS = {
    "0x000186ac": ("littlefs_mkdir", 52),
    "0x000186e0": ("littlefs_stat", 74),
    "0x0001872a": ("littlefs_statvfs", 86),
}
DIRECT_MUTEX_CALLS = [0x984C, 0x99A4, 0xA9E0, 0xB446, 0xB4B2, 0xB4FE, 0xB6DE, 0x196AE]
GLOBAL_MUTEX_TIMEOUT_WRAPPER = "tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status"
DIRECT_GLOBAL_MUTEX_TIMEOUT_CALLS = [0xC7CC, 0xC86C, 0xC93C, 0xC9DE, 0xCA7A, 0x1836E]


def objdump(start=None, end=None):
    command = [
        "arm-none-eabi-objdump",
        "-D",
        "-b",
        "binary",
        "-m",
        "arm",
        "-M",
        "force-thumb",
        "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if end is not None:
        command.append(f"--stop-address={end:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


def top_level_arg_count(call):
    depth = 0
    commas = 0
    for char in call:
        if char in "([{":
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif char == "," and depth == 0:
            commas += 1
    return 0 if not call.strip() else commas + 1


def call_arguments(text, symbol):
    result = []
    pattern = re.compile(rf"\b{re.escape(symbol)}\s*\(")
    for match in pattern.finditer(text):
        # Exclude a function definition/declaration, but retain actual calls.
        prefix = text[max(0, match.start() - 100):match.start()]
        if re.search(r"\b(?:int|undefined4|void)\s+$", prefix):
            continue
        start = match.end()
        depth = 1
        index = start
        while index < len(text) and depth:
            if text[index] == "(":
                depth += 1
            elif text[index] == ")":
                depth -= 1
            index += 1
        if depth == 0:
            result.append(text[start:index - 1])
    return result


class Round139LittlefsAndMutexTests(unittest.TestCase):
    def test_new_littlefs_callbacks_have_exact_manifest_extents(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = {row["address"]: row for row in csv.DictReader(stream)}
        for address, (name, size) in CALLBACK_ROWS.items():
            self.assertEqual(rows[address]["name"], name)
            self.assertEqual(int(rows[address]["size_bytes"]), size)
            self.assertEqual(rows[address]["decompile_status"], "ok")
        self.assertEqual(rows["0x0001866a"]["name"], "littlefs_rename")
        self.assertEqual(int(rows["0x0001866a"]["size_bytes"]), 66)

    def test_callback_pointer_words_reference_the_three_raw_entries(self):
        image = FIRMWARE.read_bytes()
        expected = {
            0x22328: 0x186AD,
            0x2232C: 0x186E1,
            0x22330: 0x1872B,
        }
        for offset, thumb_pointer in expected.items():
            self.assertEqual(struct.unpack_from("<I", image, offset)[0], thumb_pointer)

    def test_mutex_tail_wrapper_sets_timeout_and_returns_target_status(self):
        raw = objdump(0x18454, 0x18462)
        self.assertRegex(raw, r"18454:\s+f04f 32ff\s+mov\.w\s+r2, #4294967295")
        self.assertRegex(raw, r"18458:\s+f04f 33ff\s+mov\.w\s+r3, #4294967295")
        self.assertRegex(raw, r"1845c:\s+30f0\s+adds\s+r0, #240")
        self.assertRegex(raw, r"1845e:\s+f7fb bd63\s+b\.w\s+0x13f28")
        source = (ROOT / "src/module_00018000_00019fff.c").read_text()
        start = source.index("address:  0x00018454")
        end = source.index("address:  0x00018462", start)
        entry = source[start:end]
        self.assertIn(f"* name:     {MUTEX_WRAPPER}", entry)
        self.assertRegex(entry, rf"int\s+{MUTEX_WRAPPER}\(int param_1\)")
        self.assertIn("return z_impl_k_mutex_lock(param_1 + 0xf0,-1LL);", entry)
        self.assertNotIn("FUN_00018454", source)
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = {row["address"]: row for row in csv.DictReader(stream)}
        self.assertEqual(rows["0x00018454"]["name"], MUTEX_WRAPPER)
        self.assertEqual(int(rows["0x00018454"]["size_bytes"]), 14)

    def test_global_mutex_timeout_trampoline_abi_and_callers(self):
        raw = objdump(0xC790, 0xC79A)
        self.assertRegex(raw, r"c790:\s+4602\s+mov\s+r2, r0")
        self.assertRegex(raw, r"c792:\s+460b\s+mov\s+r3, r1")
        self.assertRegex(raw, r"c794:\s+4801\s+ldr\s+r0, \[pc, #4\]")
        self.assertRegex(raw, r"c796:\s+f007 bbc7\s+b\.w\s+0x13f28")
        image = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", image, 0xC79C)[0], 0x200075D0)

        source_files = list((ROOT / "src").rglob("*.c"))
        source = "\n".join(path.read_text() for path in source_files)
        entry = (ROOT / "src/module_0000c000_0000dfff.c").read_text()
        start = entry.index("address:  0x0000c790")
        end = entry.index("address:  0x0000c7a0", start)
        body = entry[start:end]
        self.assertIn(f"* name:     {GLOBAL_MUTEX_TIMEOUT_WRAPPER}", body)
        self.assertIn("return z_impl_k_mutex_lock(DAT_0000c79c,timeout);", body)
        with (ROOT / "MANIFEST.csv").open(newline="") as stream:
            rows = {row["address"]: row for row in csv.DictReader(stream)}
        self.assertEqual(rows["0x0000c790"]["name"], GLOBAL_MUTEX_TIMEOUT_WRAPPER)
        self.assertEqual(int(rows["0x0000c790"]["size_bytes"]), 10)

        calls = call_arguments(source, GLOBAL_MUTEX_TIMEOUT_WRAPPER)
        self.assertEqual(len(calls), 4)
        self.assertTrue(all(top_level_arg_count(call) == 1 for call in calls))
        registration_start = entry.index("address:  0x0000ca6c")
        registration_end = entry.index("address:  0x0000cabc", registration_start)
        registration = entry[registration_start:registration_end]
        self.assertIn(
            "tailcall_z_impl_k_mutex_lock_at_0x200075d0_with_r0_r1_timeout_return_status(-1LL);",
            registration,
        )
        lines = objdump().splitlines()
        direct_calls = []
        for index, line in enumerate(lines):
            match = re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0xc790\b", line, re.I)
            if match:
                direct_calls.append((int(match.group(1), 16), index))
        self.assertEqual([address for address, _ in direct_calls], DIRECT_GLOBAL_MUTEX_TIMEOUT_CALLS)
        for address, index in direct_calls:
            setup = "\n".join(lines[max(0, index - 4):index])
            self.assertRegex(setup, r"mov\.w\s+r0, #4294967295")
            self.assertRegex(setup, r"mov\.w\s+r1, #4294967295")
        gap_sites = {0xC86C, 0xC93C}
        for address in gap_sites:
            self.assertFalse(any(int(row["address"], 16) <= address < int(row["address"], 16) + int(row["size_bytes"]) for row in rows.values()))

    def test_mutex_target_uses_pointer_and_aligned_64_bit_timeout(self):
        raw = objdump(0x13F28, 0x13F36)
        self.assertRegex(raw, r"13f2c:\s+4604\s+mov\s+r4, r0")
        self.assertRegex(raw, r"13f2e:\s+4617\s+mov\s+r7, r2")
        self.assertRegex(raw, r"13f30:\s+461e\s+mov\s+r6, r3")
        source = (ROOT / "src/module_00012000_00013fff.c").read_text()
        self.assertRegex(source, r"int\s+z_impl_k_mutex_lock\(int \*param_1,\s*long long timeout\)")
        self.assertIn("timeout_bits = (unsigned long long)timeout;", source)
        self.assertIn("timeout_low = (int)(uint)timeout_bits;", source)
        self.assertIn("timeout_high = (int)(uint)(timeout_bits >> 32);", source)
        self.assertIn("timeout_low,timeout_high", source)

    def test_all_eight_direct_mutex_calls_pass_timeout_minus_one(self):
        lines = objdump().splitlines()
        instruction_indices = {}
        for index, line in enumerate(lines):
            match = re.match(r"\s*([0-9a-f]+):", line, re.I)
            if match:
                instruction_indices[int(match.group(1), 16)] = index
        direct_calls = []
        for index, line in enumerate(lines):
            match = re.search(r"^\s*([0-9a-f]+):.*\bbl\s+0x13f28\b", line, re.I)
            if match:
                direct_calls.append((int(match.group(1), 16), index))
        self.assertEqual([address for address, _ in direct_calls], DIRECT_MUTEX_CALLS)
        for address, index in direct_calls:
            setup = "\n".join(lines[max(0, index - 5):index])
            self.assertRegex(setup, r"mov\.w\s+r2, #4294967295")
            self.assertRegex(setup, r"mov\.w\s+r3, #4294967295")

    def test_every_source_call_matches_two_argument_mutex_abi(self):
        source_files = list((ROOT / "src").rglob("*.c"))
        source = "\n".join(path.read_text() for path in source_files)
        calls = call_arguments(source, "z_impl_k_mutex_lock")
        self.assertEqual(len(calls), 11)
        self.assertTrue(all(top_level_arg_count(call) == 2 for call in calls))
        old_calls = call_arguments(source, "FUN_00018454")
        self.assertEqual(old_calls, [])
        wrapper_calls = call_arguments(source, MUTEX_WRAPPER)
        self.assertEqual(len(wrapper_calls), 18)
        self.assertTrue(all(top_level_arg_count(call) == 1 for call in wrapper_calls))

    def test_littlefs_callbacks_preserve_mapped_status_returns(self):
        source = (ROOT / "src/module_00018000_00019fff.c").read_text()
        required = {
            "littlefs_unlink": ("int littlefs_unlink", "return lfs_to_errno(uVar1);"),
            "littlefs_rename": ("int littlefs_rename", "return lfs_to_errno(uVar1);"),
            "littlefs_readdir": ("int littlefs_readdir", "return lfs_to_errno(iVar1);"),
            "littlefs_mkdir": ("int littlefs_mkdir", "return lfs_to_errno(uVar1);"),
            "littlefs_stat": ("int littlefs_stat", "return lfs_to_errno(iVar4);"),
            "littlefs_statvfs": ("int littlefs_statvfs", "return lfs_to_errno(iVar5);"),
        }
        for name, (signature, returned_status) in required.items():
            self.assertIn(signature, source)
            start = source.index(signature)
            end = source.find("/* ============================================================================", start + len(signature))
            body = source[start:end if end >= 0 else None]
            self.assertIn(returned_status, body, name)
        self.assertIn("param_3[3] = param_3[2] - iVar5;", source)

    def test_lfs_fs_size_exposes_only_its_observed_r0_input(self):
        source = (ROOT / "src/module_00010000_00011fff.c").read_text()
        start = source.index("address:  0x00011a0c")
        end = source.index("address:  0x00011a28", start)
        entry = source[start:end]
        self.assertRegex(entry, r"int\s+lfs_fs_size_\(int param_1\)")
        self.assertNotIn("param_2", entry)
        self.assertNotIn("param_3", entry)

    def test_lfs_stat_preserves_lookup_and_info_status(self):
        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        start = source.index("address:  0x0001cce8")
        end = source.index("address:  0x0001cd12", start)
        entry = source[start:end]
        self.assertIn("int lfs_stat_(", entry)
        self.assertIn("uVar1 = lfs_dir_find", entry)
        self.assertIn("uVar1 = lfs_dir_getinfo", entry)
        self.assertIn("return uVar1;", entry)

    def test_lfs_size_thunk_source_matches_its_four_byte_tail_branch(self):
        raw = objdump(0x1CE1C, 0x1CE20)
        self.assertRegex(raw, r"1ce1c:\s+f7f4 bdf6\s+b\.w\s+0x11a0c")
        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        start = source.index("address:  0x0001ce1c")
        end = source.index("address:  0x0001ce20", start)
        entry = source[start:end]
        self.assertRegex(entry, r"int\s+thunk_lfs_fs_size_\(int param_1\)")
        self.assertIn("return lfs_fs_size_(param_1);", entry)
        self.assertNotIn("lfs_fs_traverse_", entry)


if __name__ == "__main__":
    unittest.main()
