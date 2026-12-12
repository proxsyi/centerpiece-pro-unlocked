import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
ENTRY = 0x13974
ENTRY_END = 0x139A4
HALT_WRAPPER = 0x1D248
THREAD_ABORT = 0xBEE0


def disassemble(start: int, stop: int) -> str:
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump",
            "-D",
            "-b",
            "binary",
            "-m",
            "arm",
            "-M",
            "force-thumb",
            "--adjust-vma=0",
            f"--start-address={start:#x}",
            f"--stop-address={stop:#x}",
            str(IMAGE),
        ],
        text=True,
    )


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def source_entry(path: Path, address: int) -> str:
    source = path.read_text(encoding="utf-8")
    marker = f"* address:  0x{address:08x}"
    address_at = source.find(marker)
    if address_at < 0:
        raise AssertionError(f"source header for {address:#x} was not found in {path}")
    header_start = source.rfind("/*", 0, address_at)
    header_end = source.find("*/", address_at)
    next_header = source.find("/* ============================================================================", header_end)
    return source[header_start:next_header if next_header >= 0 else None]


class FatalHaltEntryExtentRound249Tests(unittest.TestCase):
    """Pin the halt entry extent, raw fallback, and tail-call ABI model."""

    def test_manifest_and_binary_pin_the_48_byte_extent(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_IMAGE_SHA256)
        span = image[ENTRY:ENTRY_END]
        self.assertEqual(len(span), 48)
        self.assertEqual(
            span.hex(" "),
            "38 b5 4f f0 20 03 ef f3 11 85 83 f3 12 88 bf f3 6f 8f "
            "06 4b 9c 68 09 f0 5d fc 85 f3 11 88 bf f3 6f 8f 20 46 "
            "bd e8 38 40 f8 f7 a0 ba 10 7d 00 20",
        )
        self.assertEqual(
            hashlib.sha256(span).hexdigest(),
            "768d404d7208d21c65c8c66d15a43f70264ead67cc1465b54db5a0e70def5489",
        )
        self.assertEqual(struct.unpack_from("<I", image, 0x139A0)[0], 0x20007D10)
        self.assertEqual(struct.unpack_from("<I", image, 0xBF04)[0], 0x20007D10)

        rows = {int(row["address"], 16): row for row in manifest_rows()}
        self.assertEqual(
            (rows[ENTRY]["name"], rows[ENTRY]["size_bytes"], rows[ENTRY]["decompile_status"]),
            ("handle_fatal_error_halt_and_abort_thread", "48", "raw-reconstructed"),
        )
        self.assertEqual(
            (rows[ENTRY_END]["name"], rows[ENTRY_END]["size_bytes"]),
            ("invoke_callback_range_and_clamp_status_byte", "96"),
        )
        self.assertEqual(image[ENTRY_END:ENTRY_END + 4], bytes.fromhex("17 4b 70 b5"))
        self.assertEqual(ENTRY + int(rows[ENTRY]["size_bytes"]), ENTRY_END)

        source = source_entry(ROOT / "src/module_00012000_00013fff.c", ENTRY)
        self.assertIn("* size:     48 bytes", source)
        self.assertIn("* status:   raw-reconstructed", source)

    def test_raw_entry_and_reconstructed_body_preserve_basepri_and_tail_return(self):
        raw = disassemble(ENTRY, 0x139A0)
        for instruction in (
            "13974:\tb538      \tpush\t{r3, r4, r5, lr}",
            "13976:\tf04f 0320 \tmov.w\tr3, #32",
            "1397a:\tf3ef 8511 \tmrs\tr5, BASEPRI",
            "1397e:\tf383 8812 \tmsr\tBASEPRI_MAX, r3",
            "13982:\tf3bf 8f6f \tisb\tsy",
            "13986:\t4b06      \tldr\tr3, [pc, #24]\t@ (0x139a0)",
            "13988:\t689c      \tldr\tr4, [r3, #8]",
            "1398a:\tf009 fc5d \tbl\t0x1d248",
            "1398e:\tf385 8811 \tmsr\tBASEPRI, r5",
            "13992:\tf3bf 8f6f \tisb\tsy",
            "13996:\t4620      \tmov\tr0, r4",
            "13998:\te8bd 4038 \tldmia.w\tsp!, {r3, r4, r5, lr}",
            "1399c:\tf7f8 baa0 \tb.w\t0xbee0",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, raw)

        source = source_entry(ROOT / "src/module_00012000_00013fff.c", ENTRY)
        self.assertIn("not a recovered C signature", source)
        self.assertIn("proof that the helper returns", source)
        self.assertRegex(
            source,
            r"int handle_fatal_error_halt_and_abort_thread\(undefined4 param_1,\s*"
            r"undefined4 param_2\)",
        )
        for expected in (
            "getBasePriority()",
            "setBasePriorityMax(0x20)",
            "InstructionSynchronizationBarrier(0xf)",
            "*(undefined4 *)(0x20007d10 + 8)",
            "invoke_arch_system_halt_noreturn()",
            "setBasePriority(saved_basepri)",
            "return z_impl_k_thread_abort(current_thread);",
        ):
            with self.subTest(source_fragment=expected):
                self.assertIn(expected, source)
        self.assertNotIn("isCurrentModePrivileged", source)
        self.assertNotIn("getBasePriority(), uVar", source)
        self.assertIn("unreachable", source.lower())

        abort = disassemble(0xBEE0, 0xBF04)
        for instruction in (
            "bee0:\t4b08      \tldr\tr3, [pc, #32]\t@ (0xbf04)",
            "bee2:\t689b      \tldr\tr3, [r3, #8]",
            "bee4:\t4283      \tcmp\tr3, r0",
        ):
            with self.subTest(abort_instruction=instruction):
                self.assertIn(instruction, abort)

    def test_tail_thunks_forward_two_arguments_and_the_raw_return(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_IMAGE_SHA256)
        rows = {int(row["address"], 16): row for row in manifest_rows()}
        expected_rows = {
            0x18008: ("thunk_handle_fatal_error_halt_and_abort_thread", "4"),
            0x1800C: ("tailcall_helper_with_stack_word0_and_stack_pointer", "8"),
            0x1801C: ("tailcall_13974_with_r0_1_r1_0", "8"),
        }
        for address, (name, size) in expected_rows.items():
            row = rows[address]
            self.assertEqual((row["name"], row["size_bytes"], row["decompile_status"]),
                             (name, size, "raw-reconstructed"))

        thunk = source_entry(ROOT / "src/module_00018000_00019fff.c", 0x18008)
        self.assertIn("not a recovered C signature", thunk)
        self.assertIn("does not establish runtime return", thunk)
        self.assertRegex(
            thunk,
            r"int thunk_handle_fatal_error_halt_and_abort_thread\(undefined4 param_1,\s*"
            r"undefined4 param_2\)",
        )
        self.assertIn("return handle_fatal_error_halt_and_abort_thread(param_1, param_2);", thunk)
        self.assertNotIn("isCurrentModePrivileged", thunk)

        helper = source_entry(ROOT / "src/module_00018000_00019fff.c", 0x1800C)
        self.assertIn("not a recovered C signature", helper)
        self.assertIn("does not establish runtime return", helper)
        self.assertIn("int tailcall_helper_with_stack_word0_and_stack_pointer(undefined4 *param_1)", helper)
        self.assertIn("return handle_fatal_error_halt_and_abort_thread(*param_1, param_1);", helper)

        constants = source_entry(ROOT / "src/module_00018000_00019fff.c", 0x1801C)
        self.assertIn("not a recovered C signature", constants)
        self.assertIn("does not establish runtime return", constants)
        self.assertIn("int tailcall_13974_with_r0_1_r1_0(void)", constants)
        self.assertIn("return thunk_handle_fatal_error_halt_and_abort_thread(1, 0);", constants)

        self.assertIn("18008:\tf7fb bcb4 \tb.w\t0x13974", disassemble(0x18008, 0x1800C))
        helper_raw = disassemble(0x1800C, 0x18014)
        for instruction in (
            "1800c:\t4601      \tmov\tr1, r0",
            "1800e:\t6800      \tldr\tr0, [r0, #0]",
            "18010:\tf7fb bcb0 \tb.w\t0x13974",
        ):
            with self.subTest(helper_instruction=instruction):
                self.assertIn(instruction, helper_raw)
        constant_raw = disassemble(0x1801C, 0x18024)
        for instruction in (
            "1801c:\t2100      \tmovs\tr1, #0",
            "1801e:\t2001      \tmovs\tr0, #1",
            "18020:\tf7ff bff2 \tb.w\t0x18008",
        ):
            with self.subTest(constant_instruction=instruction):
                self.assertIn(instruction, constant_raw)

        caller = disassemble(0xBDAA, 0xBDB6)
        for instruction in (
            "bdaa:\t4620      \tmov\tr0, r4",
            "bdac:\ta902      \tadd\tr1, sp, #8",
            "bdae:\tf00c f92b \tbl\t0x18008",
        ):
            with self.subTest(caller_instruction=instruction):
                self.assertIn(instruction, caller)
        original_caller = source_entry(ROOT / "src/module_0000a000_0000bfff.c", 0xBD38)
        self.assertIn(
            "thunk_handle_fatal_error_halt_and_abort_thread(uVar5,auStack_78);",
            original_caller,
        )
        full_disassembly = subprocess.check_output(
            [
                "arm-none-eabi-objdump",
                "-D",
                "-b",
                "binary",
                "-m",
                "arm",
                "-M",
                "force-thumb",
                "--adjust-vma=0",
                str(IMAGE),
            ],
            text=True,
        )
        decoded_calls = re.findall(
            r"(?m)^\s*([0-9a-f]+):.*\bbl(?:\.w)?\s+0x1d248\b",
            full_disassembly,
        )
        self.assertEqual(tuple(int(address, 16) for address in decoded_calls), (0x1398A,))

    def test_svc_wrapper_restores_its_saved_r0_after_the_fatal_helper(self):
        raw = disassemble(0xBFD4, 0xBFFC)
        for instruction in (
            "bff4:\tb501      \tpush\t{r0, lr}",
            "bff6:\tf00c f809 \tbl\t0x1800c",
            "bffa:\tbd01      \tpop\t{r0, pc}",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, raw)

        source = source_entry(ROOT / "src/module_0000a000_0000bfff.c", 0xBfdc)
        self.assertIn(
            "tailcall_helper_with_stack_word0_and_stack_pointer((undefined4 *)iVar1);",
            source,
        )
        self.assertIn("return iVar1;", source)
        self.assertNotIn("return uVar2;", source)

    def test_full_image_forced_thumb_transfer_sites_are_separately_pinned(self):
        whole_image = subprocess.check_output(
            [
                "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
                "-M", "force-thumb", "--adjust-vma=0", str(IMAGE),
            ],
            text=True,
        )

        def sites(target: str, mnemonic: str) -> tuple[int, ...]:
            found = []
            for line in whole_image.splitlines():
                if not re.search(rf"\b{mnemonic}\s+{re.escape(target)}\b", line):
                    continue
                match = re.match(r"\s*([0-9a-f]+):", line)
                self.assertIsNotNone(match, line)
                if match is not None:
                    found.append(int(match.group(1), 16))
            return tuple(found)

        # Whole-image forced-Thumb decodings are transfer candidates, not
        # proof that every containing byte range is reachable at runtime.
        self.assertEqual(sites("0x13974", r"b\.(?:n|w)"), (0x18008, 0x18010))
        self.assertEqual(sites("0x18008", r"bl(?:\.w)?"), (0xBDAE,))
        self.assertEqual(sites("0x18008", r"b\.(?:n|w)"), (0x18020,))
        self.assertEqual(sites("0x1800c", r"bl(?:\.w)?"), (0xBFF6,))
        self.assertEqual(sites("0x1d248", r"bl(?:\.w)?"), (0x1398A,))
        self.assertEqual(sites("0xbee0", r"bl(?:\.w)?"), (0x9F1A,))
        self.assertEqual(sites("0xbee0", r"b\.(?:n|w)"), (0x1399C,))


if __name__ == "__main__":
    unittest.main()
