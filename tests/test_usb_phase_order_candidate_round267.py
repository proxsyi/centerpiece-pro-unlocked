from __future__ import annotations

import csv
import hashlib
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
    "phase_dispatcher": (
        0x139A4, 0x13A04,
        "a17e2e56d0c7091d909364464efeacc10dd986403849ac2cd42f1795f396a8a4",
    ),
    "thread_entry": (
        0x13A08, 0x13A34,
        "709da32c625bae210001f141fc5e72c0d405668e83f18ef35b4bbd2560322a0e",
    ),
    "phase_boundaries": (
        0x226BC, 0x226D4,
        "eb51817813a29826ee6ee4c0bf2d483bf45f42251a85e554ef72d66f3c6b785c",
    ),
    "phase3_rows": (
        0x1E040, 0x1E1B0,
        "79ed5a30a82f82d09fac6cf617197aec170036b25abc76a79effb8fd5b3e483d",
    ),
    "phase4_rows": (
        0x1E1B0, 0x1E1E8,
        "7ec7b733c72e0d137e4df9f6d2a86193dfa8acc30f537645d38f70086908e8c1",
    ),
    "descriptor_initializer": (
        0xA9A4, 0xA9C8,
        "a6e7accd85538c488fa3bb751aa16b9545d503bdc7df69348ec30eb9ed3018b7",
    ),
    "usb_enable_wrapper": (
        0x9670, 0x9684,
        "7e60505b8e8df072441dcad4e7feaefc880253c02155c00d855427635c52cd6a",
    ),
    "usb_enable": (
        0xA9CC, 0xAAD6,
        "87684070ec3030650516da975237e05e5abe08e992dd14aab58ed70e92dbd157",
    ),
    "descriptor_context_setup": (
        0xA978, 0xA990,
        "0db41272725c3a5547b0e07b3ca8cd49827a9335ceebf9ed6aecdf5cf880fbad",
    ),
    "descriptor_context_literals": (
        0xA990, 0xA9A4,
        "4076a85a971fe67e68036d0d4e226227833768249fe5ffc1eaed4e09a46dd0f0",
    ),
    "walker": (
        0xAB78, 0xAD34,
        "18bc05be4e713c50e291d9619aceb1a0fc2ce8ebc95ae5d1dc1043c84c004682",
    ),
    "walker_literals": (
        0xAD34, 0xAD50,
        "799dfe8bfb817765fb1259fecce30beaadf30c460d909183234a42de979441cd",
    ),
    "descriptor_template": (
        0x25304, 0x253E7,
        "8bfba74e9e6faccc17b33e6e5f6c2e8d6218902c0271181ffd0a14d86da790e6",
    ),
    "interface_rows": (
        0x253E8, 0x25430,
        "f2a3a3471448f0135fcdd2406078d43b75e6ce160439a58b9383a983ef11dd72",
    ),
    "cdc_endpoint_pairs": (
        0x248D0, 0x248E8,
        "a98b5841d1af0984f30c503ec69c437fe63411cbe59a7ed11823cddf9ed2387b",
    ),
    "hid_endpoint_pairs": (
        0x24910, 0x24920,
        "e964f9d550b7e8230bd7747f4cb9ccd28a1e2ca6b3322851b0e05fa4e541c51b",
    ),
    "usb_enable_row_bounds": (
        0xAAE8, 0xAAF0,
        "8250539dce0c5f753edc4125e9e1197ba59b1712c8c62abd04cfc2017f5541a5",
    ),
    "endpoint_callback_setter": (
        0xD918, 0xD946,
        "2c4da5af521bdf569d6d7f0d9eae47403e54684aa5f45d5a854038f5c22585f5",
    ),
    "endpoint_callback_setter_literal": (
        0xD948, 0xD94C,
        "6ee68e2504958a50e692a64dff33067e3031e252f8a581c62e4043af261b6948",
    ),
    "hid_descriptor_registration_callback": (
        0x7E7C, 0x7EAC,
        "9a59993207e8fc5a7f51d441cb4de0a725165f0b62fde3ccdcd837255d85a573",
    ),
    "filesystem_type_1_wrapper": (
        0xCAD4, 0xCADC,
        "ca241db4142e28ede5b759d8ec8f679c468583a61c4e835d07ff0165801333dd",
    ),
    "filesystem_type_1_ops_table_pointer_literal": (
        0xCADC, 0xCAE0,
        "894123cadb8fc0590ae96c5fc8cd5445cb9d3bb2c967e8a469773a8da290e206",
    ),
}
PHASE_BOUNDARY_WORDS = (0x1DFD0, 0x1DFD0, 0x1E038, 0x1E040, 0x1E1B0, 0x1E1E8)
COPY_SOURCE_START = 0x23C3C
COPY_RAM_START = 0x20000000
COPY_RAM_END = 0x20001900


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


def disassemble(start: int, stop: int) -> str:
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(IMAGE),
        ],
        text=True,
    )


def manifest_rows() -> list[dict[str, str]]:
    with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def copied_ram_address(image_offset: int) -> int:
    source_end = COPY_SOURCE_START + COPY_RAM_END - COPY_RAM_START
    if not COPY_SOURCE_START <= image_offset < source_end:
        raise AssertionError(f"image offset outside candidate startup-copy span: {image_offset:#x}")
    return COPY_RAM_START + image_offset - COPY_SOURCE_START


class CandidateUsbPhaseOrderRound267Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_bounded_code_and_table_spans(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

        manifest = {int(row["address"], 16): row for row in manifest_rows()}
        expected_rows = {
            0x139A4: ("invoke_callback_range_and_clamp_status_byte", 96),
            0x13A08: ("candidate_static_thread_entry", 44),
            0xA9A4: ("rebuild_usb_descriptor_endpoint_table", 36),
            0xA978: ("write_5_words_at_0x20007370_from_r0_and_literals_return_zero", 24),
            0x9670: ("usb_enable_with_96bc_callback_pointer_normalize_nonzero_to_minus22", 20),
            0xA9CC: ("usb_enable", 266),
            0xAB78: ("walk_usb_descriptors_and_assign_endpoint_addresses", 444),
            0xD918: ("usb_dc_ep_set_callback", 46),
            0x7E7C: ("bind_device_and_initialize_nested_fields", 48),
            0xCAD4: ("register_filesystem_type_1_with_ops_table_0x222ec", 8),
        }
        for address, expected in expected_rows.items():
            with self.subTest(manifest_address=hex(address)):
                self.assertEqual(
                    (manifest[address]["name"], int(manifest[address]["size_bytes"])),
                    expected,
                )
        self.assertEqual(manifest[0x13A08]["decompile_status"], "raw-reconstructed")
        self.assertEqual(manifest[0xCAD4]["decompile_status"], "raw-reconstructed")

    def test_candidate_thread_entry_orders_phase_three_before_phase_four(self) -> None:
        self.assertEqual(words(self.image, 0x226BC, 6), PHASE_BOUNDARY_WORDS)
        code = disassemble(0x13A08, 0x13A34)
        expected_in_order = (
            "13a0e:\t2003      \tmovs\tr0, #3",
            "13a12:\tf7ff ffc7 \tbl\t0x139a4",
            "13a16:\tf00a f952 \tbl\t0x1dcbe",
            "13a1a:\t2004      \tmovs\tr0, #4",
            "13a1c:\tf7ff ffc2 \tbl\t0x139a4",
        )
        cursor = 0
        for instruction in expected_in_order:
            position = code.find(instruction, cursor)
            self.assertGreaterEqual(position, 0, instruction)
            cursor = position + len(instruction)

        self.assertEqual(
            (PHASE_BOUNDARY_WORDS[3], PHASE_BOUNDARY_WORDS[4]),
            (0x1E040, 0x1E1B0),
        )
        self.assertEqual(
            (PHASE_BOUNDARY_WORDS[4], PHASE_BOUNDARY_WORDS[5]),
            (0x1E1B0, 0x1E1E8),
        )

    def test_phase_rows_route_descriptor_walk_then_usb_enable_wrapper(self) -> None:
        # Each record is {callback, argument}; zero argument selects BLX r3.
        self.assertEqual(words(self.image, 0x1E1A0, 2), (0x0000A9A5, 0))
        self.assertEqual(words(self.image, 0x1E1A8, 2), (0x0000CAD5, 0))
        self.assertEqual(words(self.image, 0x1E1D8, 2), (0x00009671, 0))
        self.assertEqual(words(self.image, 0x1E1E0, 2), (0x00007E7D, 0))
        self.assertEqual((0x1E1A0 - 0x1E040) // 8, 44)
        self.assertEqual((0x1E1A8 - 0x1E040) // 8, 45)
        self.assertEqual((0x1E1D8 - 0x1E1B0) // 8, 5)
        self.assertEqual((0x1E1E0 - 0x1E1B0) // 8, 6)
        self.assertLess(0x1E1A0, 0x1E1B0)
        self.assertLess(0x1E1A8, 0x1E1B0)
        self.assertLess(0x1E1D8, 0x1E1E0)
        self.assertLess(0x1E1E0, 0x1E1E8)

        dispatcher = disassemble(0x139A4, 0x13A04)
        for instruction in (
            "139b8:\te9d5 3400 \tldrd\tr3, r4, [r5]",
            "139bc:\tb304      \tcbz\tr4, 0x13a00",
            "13a00:\t4798      \tblx\tr3",
        ):
            self.assertIn(instruction, dispatcher)

        descriptor_init = disassemble(0xA9A4, 0xA9C8)
        for instruction in (
            "a9ae:\tf000 f8e3 	bl\t0xab78",
            "a9b2:\tb130      \tcbz\tr0, 0xa9c2",
            "a9b4:\tf7ff ffe0 \tbl\t0xa978",
        ):
            self.assertIn(instruction, descriptor_init)

        # A second phase-3 callback follows the descriptor initializer. Its
        # fixed wrapper is now cataloged; the row does not prove invocation.
        wrapper_row = {
            int(row["address"], 16): row for row in manifest_rows()
        }[0xCAD4]
        self.assertEqual(
            (wrapper_row["name"], int(wrapper_row["size_bytes"])),
            ("register_filesystem_type_1_with_ops_table_0x222ec", 8),
        )
        filesystem_type_1_wrapper = disassemble(0xCAD4, 0xCADC)
        for instruction in (
            "cad4:\t2001      \tmovs\tr0, #1",
            "cad6:\t4901      \tldr\tr1, [pc, #4]\t@ (0xcadc)",
            "cad8:\tf7ff bfc8 \tb.w\t0xca6c",
        ):
            self.assertIn(instruction, filesystem_type_1_wrapper)
        self.assertEqual(words(self.image, 0xCADC, 1), (0x000222EC,))

        # The last phase-4 row conditionally registers HID_0 after the
        # usb_enable wrapper's table slot, if earlier callbacks return.
        hid_registration = disassemble(0x7E7C, 0x7EAC)
        for instruction in (
            "7e88:\tb168      \tcbz\tr0, 0x7ea6",
            "7e90:\tf005 f8d8 \tbl\t0xd044",
            "7e98:\tf010 fc99 \tbl\t0x187ce",
            "7e9e:\tf010 fc9b \tbl\t0x187d8",
        ):
            self.assertIn(instruction, hid_registration)

    def test_phase_four_wrapper_stores_the_usb_event_callback_pointer(self) -> None:
        self.assertEqual(words(self.image, 0x9684, 1), (0x000096BD,))
        self.assertEqual(words(self.image, 0xAAD8, 1), (0x20007370,))
        self.assertEqual(self.image[0x9670:0x9678], bytes.fromhex("08b5044801f0aaf9"))
        wrapper = disassemble(0x9670, 0x9684)
        for instruction in (
            "9672:\t4804      \tldr\tr0, [pc, #16]\t@ (0x9684)",
            "9674:\tf001 f9aa \tbl\t0xa9cc",
        ):
            self.assertIn(instruction, wrapper)
        usb_enable = disassemble(0xA9CC, 0xAAD6)
        for instruction in (
            "a9d2:\t4604      \tmov\tr4, r0",
            "a9ee:\t622c      \tstr\tr4, [r5, #32]",
        ):
            self.assertIn(instruction, usb_enable)
        self.assertEqual(words(self.image, 0xA9C8, 1), (0x20007370,))

        # The wrapper establishes r0 as the Thumb callback pointer but leaves
        # r1 unchanged; the phase-table record does not establish that value.

    def test_phase_three_descriptor_result_is_consumed_by_usb_enable(self) -> None:
        # The walker returns its descriptor-template base on its successful
        # terminal path. The pinned literal is the RAM destination of the
        # candidate reset-data copy for source template 0x25304.
        self.assertEqual(words(self.image, 0xAD3C, 1), (0x200016C8,))
        self.assertEqual(copied_ram_address(0x25304), 0x200016C8)
        walker = disassemble(0xAB78, 0xAD34)
        for instruction in (
            "ab9c:\t4867      \tldr\tr0, [pc, #412]",
            "ab9e:\te033      \tb.n\t0xac08",
            "ac0a:\te8bd 8ff0 \tldmia.w\tsp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}",
        ):
            self.assertIn(instruction, walker)

        # On success the walker returns 0x200016c8. The phase-3 initializer
        # forwards that r0 to 0xa978, which stores it at context +0x24.
        context_setup = disassemble(0xA978, 0xA990)
        self.assertIn("a97c:\t6258      \tstr\tr0, [r3, #36]", context_setup)
        self.assertEqual(words(self.image, 0xA990, 1), (0x20007370,))
        usb_enable = disassemble(0xA9CC, 0xAAD6)
        for instruction in (
            "a9d4:\t6a6f      \tldr\tr7, [r5, #36]",
            "aa06:\t787b      \tldrb\tr3, [r7, #1]",
            "aa0c:\t79fb      \tldrb\tr3, [r7, #7]",
        ):
            self.assertIn(instruction, usb_enable)
        # The pointer is the candidate device-descriptor base; this establishes
        # reads of its type and EP0 MPS fields, not configuration delivery.
        self.assertEqual(self.image[0x25304 + 1], 1)
        self.assertEqual(self.image[0x25304 + 7], 0x40)

        # Conditional candidate-static dataflow only; delivery/enumeration is
        # not established by these field loads.

    def test_walker_endpoint_pair_updates_feed_usb_enable_callback_slots(
        self,
    ) -> None:
        self.assertEqual(copied_ram_address(0x253E8), 0x200017AC)
        self.assertEqual(copied_ram_address(0x25430), 0x200017F4)
        self.assertEqual(copied_ram_address(0x248D0), 0x20000C94)
        self.assertEqual(copied_ram_address(0x24910), 0x20000CD4)
        self.assertEqual(words(self.image, 0xAD40, 1), (0x200017AB,))
        self.assertEqual(words(self.image, 0xAD44, 1), (0x200017F4,))
        self.assertEqual(words(self.image, 0xAD48, 1), (0x200017AC,))

        # The two copied interface rows point at the same endpoint-pair arrays
        # that the walker updates and usb_enable later iterates.
        self.assertEqual(words(self.image, 0x253E8 + 0x1C, 2), (3, 0x20000C94))
        self.assertEqual(words(self.image, 0x2540C + 0x1C, 2), (2, 0x20000CD4))
        walker = disassemble(0xAB78, 0xAD34)
        for instruction in (
            "ac26:\t7f2b      \tldrb\tr3, [r5, #28]",
            "ac2c:\t6a29      \tldr\tr1, [r5, #32]",
            "ac9a:\t710a      \tstrb\tr2, [r1, #4]",
            "ac98:\t70a2      \tstrb\tr2, [r4, #2]",
        ):
            self.assertIn(instruction, walker)

        # usb_enable reads the same row bounds and forwards each endpoint
        # address and callback pair to usb_dc_ep_set_callback.
        self.assertEqual(words(self.image, 0xAAE8, 2), (0x200017AC, 0x200017F4))
        usb_enable = disassemble(0xA9CC, 0xAAD6)
        for instruction in (
            "aa54:\t4c24      \tldr\tr4, [pc, #144]",
            "aa56:\tf8df 8094 \tldr.w\tr8, [pc, #148]",
            "aa5a:\t4544      \tcmp\tr4, r8",
            "aaa2:\t6a27      \tldr\tr7, [r4, #32]",
            "aaa4:\t7f22      \tldrb\tr2, [r4, #28]",
            "aaac:\t3424      \tadds\tr4, #36",
            "aaae:\te7d4      \tb.n\t0xaa5a",
            "aab0:\teb07 02c3 \tadd.w\tr2, r7, r3, lsl #3",
            "aab4:\tf857 1033 \tldr.w\tr1, [r7, r3, lsl #3]",
            "aab8:\t7910      \tldrb\tr0, [r2, #4]",
            "aaba:\tf002 ff2d \tbl\t0xd918",
        ):
            self.assertIn(instruction, usb_enable)

        setter = disassemble(0xD918, 0xD946)
        for instruction in (
            "d918:\t09c3      \tlsrs\tr3, r0, #7",
            "d91a:\teb03 0040 \tadd.w\tr0, r3, r0, lsl #1",
            "d91e:\tf000 00ff \tand.w\tr0, r0, #255",
            "d922:\t280b      \tcmp\tr0, #11",
            "d928:\tf893 20b8 \tldrb.w\tr2, [r3, #184]",
            "d92c:\tb142      \tcbz\tr2, 0xd940",
            "d92e:\tf8d3 30b4 \tldr.w\tr3, [r3, #180]",
            "d936:\teb03 03c0 \tadd.w\tr3, r3, r0, lsl #3",
            "d93a:\t6119      \tstr\tr1, [r3, #16]",
        ):
            self.assertIn(instruction, setter)
        self.assertEqual(words(self.image, 0xD948, 1), (0x200049B8,))

        # Conditional candidate-static dataflow only; the phase-3 walker guard,
        # phase-4 state gate, controller state and hardware execution remain
        # separate prerequisites.


if __name__ == "__main__":
    unittest.main()
