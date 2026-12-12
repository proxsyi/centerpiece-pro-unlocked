import csv
import hashlib
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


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


def source_entry(path, address):
    text = path.read_text()
    marker = f"* address:  0x{address:08x}"
    position = text.find(marker)
    if position < 0:
        return ""
    start = text.rfind("/* ============================================================================", 0, position)
    end = text.find("/* ============================================================================", position)
    return text[start:end if end >= 0 else None]


class WorkItemGuardSplitRound200Tests(unittest.TestCase):
    def test_17b88_is_a_32_byte_guard_wrapper_that_tailcalls_a15c(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        raw = disassemble(0x17B88, 0x17BA8)
        for instruction in (
            "push\t{r3, lr}",
            "ldr\tr0, [r0, #20]",
            "movs\tr1, #8",
            "adds\tr0, #100",
            "bl\t0x17ae8",
            "ldmia.w\tsp!, {r3, lr}",
            "b.w\t0xa15c",
            "pop\t{r3, pc}",
        ):
            self.assertIn(instruction, raw)

        row = manifest_rows()[0x17B88]
        self.assertEqual(row["name"], "guard_work_item_on_flag8_then_tailcall_handler")
        self.assertEqual(row["size_bytes"], "32")
        self.assertEqual(row["decompile_status"], "raw-reconstructed")

        wrapper = source_entry(ROOT / "src/storage.c", 0x17B88)
        self.assertIn("guard_work_item_on_flag8_then_tailcall_handler", wrapper)
        self.assertIn("* size:     32 bytes", wrapper)
        self.assertIn("* status:   raw-reconstructed", wrapper)
        self.assertIn("atomic_load_word_and_test_bit", wrapper)
        self.assertIn("run_pending_work_item_under_semaphore_guard(param_1,8)", wrapper)

        dispatcher = source_entry(ROOT / "src/module_00012000_00013fff.c", 0x139A4)
        self.assertIn("guard_work_item_on_flag8_then_tailcall_handler(iVar4)", dispatcher)
        self.assertNotIn("run_pending_work_item_under_semaphore_guard(iVar4)", dispatcher)

    def test_guard_forwards_r1_eight_through_bit_test_and_restores_r3(self):
        wrapper = " ".join(disassemble(0x17B88, 0x17BA8).split())
        for instruction in (
            "push {r3, lr}",
            "movs r1, #8",
            "bl 0x17ae8",
            "mov r0, r3",
            "ldmia.w sp!, {r3, lr}",
            "b.w 0xa15c",
        ):
            self.assertIn(instruction, wrapper)

        helper = " ".join(disassemble(0x17AE8, 0x17AF4).split())
        self.assertIn("asrs r0, r1", helper)
        self.assertNotIn("r1,", helper)

        ordered = (
            wrapper.index("movs r1, #8"),
            wrapper.index("bl 0x17ae8"),
            wrapper.index("mov r0, r3"),
            wrapper.index("ldmia.w sp!, {r3, lr}"),
            wrapper.index("b.w 0xa15c"),
        )
        self.assertEqual(tuple(sorted(ordered)), ordered)

    def test_a15c_is_a_bounded_work_item_handler_with_two_literal_words(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        raw = disassemble(0xA15C, 0xA1F4)
        for instruction in (
            "push\t{r3, r4, r5, r6, r7, lr}",
            "bl\t0x17ad8",
            "bl\t0x17ae8",
            "ldaex\tr3, [r6]",
            "stlex\tr2, r3, [r6]",
            "pop\t{r3, r4, r5, r6, r7, pc}",
        ):
            self.assertIn(instruction, raw)
        next_entry = disassemble(0xA1F4, 0xA1F8)
        self.assertIn("push\t{r4, r5, r6, lr}", next_entry)
        self.assertEqual(int.from_bytes(image[0xA1EC:0xA1F0], "little"), 0x20009C91)
        self.assertEqual(int.from_bytes(image[0xA1F0:0xA1F4], "little"), 0x00017B2F)

        rows = manifest_rows()
        self.assertTrue(0xA15C in rows, "the raw handler entry is not cataloged")
        row = rows[0xA15C]
        self.assertEqual(row["name"], "run_pending_work_item_under_semaphore_guard")
        self.assertEqual(row["size_bytes"], "152")
        self.assertEqual(row["decompile_status"], "raw-reconstructed")

        handler = source_entry(ROOT / "src/module_0000a000_0000bfff.c", 0xA15C)
        self.assertIn("run_pending_work_item_under_semaphore_guard", handler)
        self.assertIn("* size:     152 bytes", handler)
        self.assertIn("* status:   raw-reconstructed", handler)
        self.assertIn("test_context_offset14_atomic_bit6", handler)
        self.assertIn("old | 0x20", handler)
        self.assertIn("while (__stlex(old | 0x20,flag_word) != 0)", handler)
        self.assertIn("k_work_init_delayable", handler)

    def test_bit6_helper_is_one_word_and_sem_timeout_uses_r2_r3(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        helper_raw = disassemble(0x17AD8, 0x17AE8)
        self.assertIn("ubfx\tr0, r0, #6, #1", helper_raw)
        self.assertNotIn("bl\t0x17ae8", helper_raw)
        self.assertNotRegex(helper_raw, r"(?m)^\s*[0-9a-f]+:.*\br1\b")

        caller_raw = disassemble(0xA166, 0xA182)
        for instruction in (
            "bl\t0x17ad8",
            "mov.w\tr2, #4294967295",
            "mov.w\tr3, #4294967295",
            "adds\tr0, r4, #4",
            "bl\t0x17af4",
        ):
            self.assertIn(instruction, caller_raw)

        sem_take_raw = disassemble(0x140E4, 0x1412E)
        self.assertIn("orrs.w\tr4, r2, r3", sem_take_raw)
        self.assertIn("strd\tr2, r3, [sp]", sem_take_raw)

        helper = source_entry(ROOT / "src/module_00016000_00017fff.c", 0x17AD8)
        self.assertIn("uint test_context_offset14_atomic_bit6(int param_1)", helper)
        self.assertIn("return uVar1;", helper)
        self.assertIn("r1 is preserved by the", helper)
        self.assertIn("raw helper, not returned", helper)
        self.assertIn("__atomic_load_n((uint *)(iVar2 + 0x64),__ATOMIC_ACQUIRE)", helper)
        self.assertNotIn("atomic_load_word_and_test_bit(", helper)

        handler = source_entry(ROOT / "src/module_0000a000_0000bfff.c", 0xA15C)
        self.assertIn("uint gate_result;", handler)
        self.assertIn("gate_result = test_context_offset14_atomic_bit6(param_1);", handler)
        self.assertIn("thunk_z_impl_k_sem_take(context + 1,param_2,", handler)
        self.assertIn("r2/r3 as the timeout words", handler)

        registry = source_entry(ROOT / "src/rpc_registry.c", 0x9F30)
        self.assertIn("gate_result = test_context_offset14_atomic_bit6(param_1);", registry)
        self.assertIn("iVar2 = param_2;", registry)


if __name__ == "__main__":
    unittest.main()
