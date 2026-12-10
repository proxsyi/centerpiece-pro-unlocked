import csv
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
ADDRESS = 0x7D6C
NAME = "wait_for_kscan_stop_then_flush_keymap_bindings_and_emit_action_table"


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


class KscanStopWaitFlushTests(unittest.TestCase):
    def test_7d6c_raw_extent_and_control_flow(self):
        raw = disassemble(ADDRESS, 0x7E10)
        self.assertIn("push\t{r0, r1, r2, r3, r4, r5, r6, lr}", raw)
        self.assertIn("bl\t0xeb88", raw)
        self.assertIn("cbnz\tr0, 0x7da6", raw)
        self.assertIn("bl\t0x9308", raw)
        self.assertIn("bl\t0x756c", raw)
        self.assertIn("bl\t0x935c", raw)
        self.assertIn("bl\t0x9a80", raw)
        self.assertIn("bl\t0xeb58", raw)
        self.assertIn("bl\t0x1d8ac", raw)
        self.assertIn("bl\t0xa6c", raw)
        self.assertIn("bl\t0x14f54", raw)
        self.assertIn("bl\t0x148b0", raw)
        self.assertIn("bl\t0x66f8", raw)
        self.assertIn("b.w\t0xeb38", raw)
        self.assertIn("pop\t{r4, r5, r6, pc}", raw)
        self.assertNotIn("7e10:", raw)

    def test_timeout_strings_confirm_kscan_semantics(self):
        data = FIRMWARE.read_bytes()
        self.assertEqual(struct.unpack_from("<I", data, 0x7E14)[0], 0x22E58)
        self.assertEqual(struct.unpack_from("<I", data, 0x7E18)[0], 0x22E7A)
        self.assertTrue(data[0x22E58:0x22E58 + 34].startswith(b"Timeout waiting for kscan to stop"))
        self.assertTrue(data[0x22E7A:0x22E7A + 41].startswith(b"Failed to stop kscan, aborting settings"))

    def test_catalog_extent_and_source(self):
        rows = manifest_rows()
        self.assertEqual((rows[ADDRESS]["name"], int(rows[ADDRESS]["size_bytes"])), (NAME, 164))
        module = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = module.index("address:  0x00007d6c")
        end = module.index("address:  0x00007e28", start)
        body = module[start:end]
        self.assertIn(f"void {NAME}(void)", body)
        self.assertIn("is_pending_slot_transition_armed()", body)
        self.assertIn("validate_binding_flags_and_slot_pairs()", body)
        self.assertIn("write_global_status_byte_to_kv_0x236aa()", body)
        self.assertIn("keymap_flush_dirty_bindings()", body)
        self.assertIn("dispatch_tagged_event_0x22208(0x10005", body)
        self.assertIn("process_pending_slot_transition_and_sleep()", body)
        self.assertIn("thunk_sys_clock_tick_get()", body)
        self.assertIn("__aeabi_uldivmod(", body)
        self.assertIn("if (100 < ", body)
        self.assertIn("write_c_string_and_lf_via_callback(0x22e58)", body)
        self.assertIn("return write_c_string_and_lf_via_callback(0x22e7a)", body)
        self.assertIn("z_impl_k_sleep(10,0)", body)
        self.assertIn("build_and_emit_68_action_codes_for_selector(", body)
        self.assertIn("clear_second_pending_flag_and_release_paired_slots()", body)
        self.assertNotIn("FUN_00007d6c", module)


if __name__ == "__main__":
    unittest.main()
