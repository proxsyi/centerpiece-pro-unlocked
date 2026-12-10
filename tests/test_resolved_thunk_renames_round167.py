import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

# (thunk_address, old_name, new_name, target_address, target_name)
THUNKS = [
    (0x17AF4, "thunk_FUN_000140e4", "thunk_z_impl_k_sem_take", 0x140E4, "z_impl_k_sem_take"),
    (0x17AF8, "thunk_FUN_00014098", "thunk_z_impl_k_sem_give", 0x14098, "z_impl_k_sem_give"),
    (0x18462, "thunk_FUN_0001401c", "thunk_z_impl_k_mutex_unlock", 0x1401C, "z_impl_k_mutex_unlock"),
    (0x1CCE4, "thunk_FUN_0001bde0", "thunk_lfs_deinit", 0x1BDE0, "lfs_deinit"),
    (0x1CD12, "thunk_FUN_000125e4", "thunk_lfs_file_opencfg_", 0x125E4, "lfs_file_opencfg_"),
    (0x1CD16, "thunk_FUN_0001ccb2", "thunk_lfs_file_close_", 0x1CCB2, "lfs_file_close_"),
    (0x1CD1A, "thunk_FUN_0001cc1e", "thunk_lfs_file_sync_", 0x1CC1E, "lfs_file_sync_"),
    (0x1CD4C, "thunk_FUN_0001c8aa", "thunk_lfs_file_write_", 0x1C8AA, "lfs_file_write_"),
    (0x1CD50, "thunk_FUN_0001cb70", "thunk_lfs_file_seek_", 0x1CB70, "lfs_file_seek_"),
    (0x1CE1C, "thunk_FUN_00011a0c", "thunk_lfs_fs_size_", 0x11A0C, "lfs_fs_size_"),
    (0x1D8AC, "thunk_FUN_00014c58", "thunk_sys_clock_tick_get", 0x14C58, "sys_clock_tick_get"),
]


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return list(csv.DictReader(handle))


def all_source_text():
    text = ""
    for path in (ROOT / "src").rglob("*.c"):
        text += path.read_text()
    return text


class ResolvedThunkRenamesRound167Tests(unittest.TestCase):
    def test_raw_bytes_are_four_byte_unconditional_branches_to_named_targets(self):
        rows = {int(r["address"], 16): r["name"] for r in manifest_rows()}
        for address, _old, _new, target, target_name in THUNKS:
            raw = objdump(address, address + 4)
            self.assertIn(f"b.w\t{target:#x}", raw)
            self.assertEqual(rows.get(target), target_name)

    def test_manifest_renamed_for_all_eleven_thunks(self):
        rows = {int(r["address"], 16): r for r in manifest_rows()}
        for address, _old, new, _target, _target_name in THUNKS:
            self.assertEqual(rows[address]["name"], new)
            self.assertEqual(int(rows[address]["size_bytes"]), 4)
            self.assertEqual(rows[address]["decompile_status"], "ok")

    def test_old_placeholder_names_removed_from_all_source(self):
        text = all_source_text()
        for _address, old, new, _target, _target_name in THUNKS:
            self.assertNotIn(old, text)
            self.assertIn(new, text)


if __name__ == "__main__":
    unittest.main()
