from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
    "interface_request_hook": (
        0xA284,
        0xA2D8,
        "b194ecfc3fa25d5720420a66502e78ecea67037609402b32c2b837ae88e6af91",
    ),
    "interface_request_hook_literals": (
        0xA2D8,
        0xA2E4,
        "b2b8588a80531738a292d629513941f9eb6104f07a948dab73099e1a58873957",
    ),
    "request_dispatcher": (
        0xA394,
        0xA3BA,
        "b060406872d35d7e4475c321122464d79215dd455bca77d95b0b2547feb37a50",
    ),
    "standard_request_prefix": (
        0xA540,
        0xA5E0,
        "26ee4e6754b689cfd9460f4e457a25da45596e2f2d68b58614e02dffd1ea0137",
    ),
    "standard_request_jump_table": (
        0xA5E0,
        0xA604,
        "0ca9c068980e71879781ba474522a757fca314582c0af7cfcd9745067ceab99a",
    ),
    "standard_request_tail_before_literals": (
        0xA604,
        0xA7D8,
        "3336cea023dff08664d2727ba1d7ec1334add2e0e044559563e38a8561363366",
    ),
    "standard_request_literal_pool": (
        0xA7D8,
        0xA7E0,
        "c980efad10aee9788a805c55ec28281ce503d1475c0a7b51a1ea5b9f6e8cda85",
    ),
    "standard_request_tail_after_literals": (
        0xA7E0,
        0xA822,
        "9dfe6e6d6eafc0f1ae19302667220fde4629a5d8474b876fb2ceccb28c762ff7",
    ),
    "standard_request_alignment": (
        0xA822,
        0xA824,
        "b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4",
    ),
    "ep0_data_to_host_code": (
        0xA824,
        0xA87E,
        "879bf68d0e8be4decfac5f37169f0bb36aa1c2996344ab72e99bd9021704b8f2",
    ),
    "ep0_data_to_host_alignment": (
        0xA87E,
        0xA880,
        "b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4",
    ),
    "ep0_data_to_host_literal": (
        0xA880,
        0xA884,
        "381dbbf08aae9915da35f2366e4019f3373cb113d24ef7bedcdfd0b73c9db588",
    ),
    "ep0_control_callback_literal": (
        0xA95C,
        0xA960,
        "381dbbf08aae9915da35f2366e4019f3373cb113d24ef7bedcdfd0b73c9db588",
    ),
    "descriptor_phase_three_wrapper": (
        0xA9A4,
        0xA9C8,
        "a6e7accd85538c488fa3bb751aa16b9545d503bdc7df69348ec30eb9ed3018b7",
    ),
    "usb_dc_ep_write_alignment": (
        0xD7BA,
        0xD7BC,
        "b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4",
    ),
    "usb_dc_ep_write_root_literal": (
        0xD7BC,
        0xD7C0,
        "6ee68e2504958a50e692a64dff33067e3031e252f8a581c62e4043af261b6948",
    ),
    "ep0_control_callback": (
        0xA884,
        0xA95C,
        "f5dc136ea6aa7a9856e31a3965724398952e8effcda2394950f64739499cfd7b",
    ),
    "descriptor_and_handler_table_installer": (
        0xA978,
        0xA990,
        "0db41272725c3a5547b0e07b3ca8cd49827a9335ceebf9ed6aecdf5cf880fbad",
    ),
    "descriptor_and_handler_table_literals": (
        0xA990,
        0xA9A4,
        "4076a85a971fe67e68036d0d4e226227833768249fe5ffc1eaed4e09a46dd0f0",
    ),
    "usb_write_retry": (
        0x17C4C,
        0x17C7C,
        "d9da6fd303aa3714f33a1dfa385517b882b98a1969b54354f325d2bd7e373549",
    ),
    "usb_dc_attach": (
        0xD444,
        0xD494,
        "f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb",
    ),
    "usb_dc_attach_literals": (
        0xD494,
        0xD4A0,
        "2ece3615ad592142b7d8d66b12a2a41666626e2ec4fefd565e8526ae750d6634",
    ),
    "controller_operation_table": (
        0x22340,
        0x22358,
        "7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf",
    ),
    "selected_controller_method": (
        0x1B336,
        0x1B378,
        "c7cca8f04dc69ed912df05a2ea8f92a3946300aa477a3a151eb7052be9d85fb2",
    ),
    "usb_dc_ep_write_dispatch": (
        0xD77C,
        0xD7BA,
        "710b77a43ffa4bf8d7a72a68b94ab04c85aa278ba3ff6c8a660c94462b086233",
    ),
}


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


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


def assert_in_order(test: unittest.TestCase, text: str, patterns: tuple[str, ...]) -> None:
    offset = 0
    for pattern in patterns:
        match = re.search(pattern, text[offset:])
        test.assertIsNotNone(match, f"missing or out-of-order pattern: {pattern}")
        assert match is not None
        offset += match.end()


class CandidateUsbEp0ConfigurationResponseRound278Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_each_disjoint_code_or_table_span_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

    def test_ep0_callback_reads_setup_dispatches_and_bounds_a_response(self) -> None:
        self.assertEqual(words(self.image, 0xAAE4, 1), (0x0000A885,))
        self.assertEqual(words(self.image, 0xA95C, 1), (0x20007370,))

        callback = disassemble(0xA884, 0xA95C)
        assert_in_order(
            self,
            callback,
            (
                r"a89c:.*add\.w\s+r1, sp, r2",
                r"a8a0:.*bl\s+0x18832",
                r"a8ea:.*bl\s+0xa394",
                r"a8ee:.*cmp\s+r0, #0",
                r"a8f0:.*beq\.n\s+0xa8a8",
                r"a8f2:.*ldrh\s+r2, \[r4, #6\]",
                r"a8f4:.*ldr\s+r3, \[r4, #16\]",
                r"a8fc:.*strgt\s+r3, \[r4, #12\]",
                r"a8fe:.*bl\s+0xa824",
            ),
        )

        dispatcher = disassemble(0xA394, 0xA3BA)
        assert_in_order(
            self,
            dispatcher,
            (
                r"a39a:.*ubfx\s+r3, r3, #5, #2",
                r"a39e:.*adds\s+r3, #10",
                r"a3a0:.*ldr\.w\s+r3, \[r0, r3, lsl #2\]",
                r"a3a6:.*add\.w\s+r2, r0, #8",
                r"a3aa:.*add\.w\s+r1, r0, #16",
                r"a3ae:.*blx\s+r3",
                r"a3b0:.*mvns\s+r0, r0",
                r"a3b2:.*lsrs\s+r0, r0, #31",
            ),
        )

    def test_candidate_standard_handler_can_select_configuration_and_total_length(self) -> None:
        self.assertEqual(self.image[0x25317], 2)
        self.assertEqual(int.from_bytes(self.image[0x25318:0x2531A], "little"), 0)  # before conditional walk
        requested_value = 0x0200  # standard GET_DESCRIPTOR(Configuration, index 0)
        requested_type = (requested_value >> 8) & 0xFF
        requested_index = requested_value & 0xFF
        unsigned_type_minus_four = (requested_type - 4) & 0xFFFFFFFF
        self.assertEqual((requested_type, requested_index), (2, 0))
        self.assertFalse(unsigned_type_minus_four <= 1)  # unsigned BLS filter does not reject type 2
        self.assertFalse(requested_type > 7)  # following BHI filter also does not reject type 2

        prefix = disassemble(0xA540, 0xA5E0)
        tail = disassemble(0xA604, 0xA7D8) + disassemble(0xA7E0, 0xA822)
        handler = prefix + tail
        assert_in_order(
            self,
            handler,
            (
                r"a56c:.*ldrb\s+r1, \[r4, #1\]",
                r"a570:.*cmp\s+r1, #6",
                r"a594:.*ldrh\s+r2, \[r4, #2\]",
                r"a596:.*lsrs\s+r0, r2, #8",
                r"a59a:.*cmp\s+r1, #1",
                r"a59e:.*bls\.n\s+0xa5ac",
                r"a5a0:.*cmp\s+r0, #7",
                r"a5a2:.*bhi\.n\s+0xa5ac",
                r"a5a4:.*ldr\s+r1, \[r6, #36\]",
                r"a5a8:.*ldrb\s+r4, \[r1, #0\]",
                r"a5b4:.*ldrb\s+r6, \[r1, #1\]",
                r"a5ba:.*cmp\s+r2, r3",
                r"a5bc:.*beq\.w\s+0xa7c8",
                r"a7ca:.*str\s+r1, \[r5, #0\]",
                r"a7d0:.*ldrh\s+r3, \[r1, #2\]",
                r"a7d2:.*str\s+r3, \[r7, #0\]",
            ),
        )

    def test_phase_three_installs_standard_get_descriptor_handler(self) -> None:
        installer = disassemble(0xA978, 0xA990)
        assert_in_order(
            self,
            installer,
            (
                r"a97c:.*str\s+r0, \[r3, #36\]",
                r"a97e:.*str\s+r2, \[r3, #40\]",
                r"a98c:.*str\s+r2, \[r3, #24\]",
            ),
        )
        self.assertEqual(words(self.image, 0xA990, 5), (0x20007370, 0x0000A541, 0x0000A245, 0x0000A2E5, 0x0000A285))

        # bmRequestType 0x80 selects index zero; dispatcher index 10 is root+40.
        setup_bm_request_type = 0x80
        selector = (setup_bm_request_type >> 5) & 0x3
        self.assertEqual(selector, 0)
        self.assertEqual(4 * (10 + selector), 0x28)
        self.assertEqual(words(self.image, 0xA3BC, 1), (0x20007370,))
        self.assertEqual(words(self.image, 0xA994, 1), (0x0000A541,))

        dispatcher = disassemble(0xA394, 0xA3BA)
        assert_in_order(
            self,
            dispatcher,
            (
                r"a39a:.*ubfx\s+r3, r3, #5, #2",
                r"a39e:.*adds\s+r3, #10",
                r"a3a0:.*ldr\.w\s+r3, \[r0, r3, lsl #2\]",
                r"a3ae:.*blx\s+r3",
            ),
        )
        phase_three = disassemble(0xA9A4, 0xA9C8)
        assert_in_order(
            self,
            phase_three,
            (r"a9ae:.*bl\s+0xab78", r"a9b2:.*cbz\s+r0, 0xa9c2", r"a9b4:.*bl\s+0xa978"),
        )

    def test_interface_request_hook_falls_through_for_configuration_index_zero(self) -> None:
        hook = disassemble(0xA284, 0xA2D8)
        for pattern in (
            r"a2ae:.*ldr\s+r3, \[r4, #24\]",
            r"a2b2:.*ldrb\s+r0, \[r2, #2\]",
            r"a2b4:.*ldrb\s+r1, \[r5, #4\]",
            r"a2c6:.*ldrb\s+r2, \[r2, #5\]",
            r"a2c8:.*cmp\s+r2, #1",
            r"a29c:.*mvn\.w\s+r0, #133",
        ):
            self.assertRegex(hook, pattern)
        standard_handler = disassemble(0xA540, 0xA5E0)
        assert_in_order(
            self,
            standard_handler,
            (r"a548:.*ldr\s+r3, \[r6, #24\]", r"a58a:.*blx\s+r3", r"a58c:.*cmp\s+r0, #0", r"a58e:.*bne\.n\s+0xa550"),
        )

        # The row table and complete-walk rewrite are candidate-static models,
        # not runtime SRAM observations. Round 266 pins interface ordinal 2.
        row0, row1 = 0x253E8, 0x2540C
        self.assertEqual(words(self.image, row0 + 4, 1), (0x200016EB,))
        self.assertEqual(words(self.image, row0 + 0x18, 1), (0,))
        self.assertEqual(words(self.image, row1 + 4, 1), (0x20001725,))
        self.assertEqual(words(self.image, row1 + 0x18, 1), (0x0000CE5D,))
        hid = bytearray(self.image[0x25361:0x2536A])
        self.assertEqual((hid[2], hid[5]), (0, 3))  # template interface number and HID class
        hid[2] = 2
        self.assertNotEqual(hid[2], 0)  # configuration request wIndex is zero
        self.assertNotEqual(hid[5], 1)  # class fallback does not select this callback

        selected_callbacks = []
        for row_pointer, callback in ((0x200016EB, 0), (0x20001725, 0x0000CE5D)):
            image_offset = 0x23C3C + (row_pointer - 0x20000000)
            descriptor = bytearray(self.image[image_offset : image_offset + 9])
            if row_pointer == 0x20001725:
                descriptor[2] = 2  # complete-walk interface ordinal for this row
            if callback and (descriptor[2] == 0 or descriptor[5] == 1):
                selected_callbacks.append(callback)
        self.assertEqual(selected_callbacks, [])

    def test_candidate_response_reaches_the_ep0_controller_method_slot(self) -> None:
        ep0_sender = disassemble(0xA824, 0xA87E)
        assert_in_order(
            self,
            ep0_sender,
            (
                r"a82c:.*ldr\s+r2, \[r4, #12\]",
                r"a82e:.*add\s+r3, sp, #4",
                r"a830:.*movs\s+r0, #128",
                r"a832:.*ldr\s+r1, \[r4, #8\]",
                r"a836:.*bl\s+0x17c4c",
            ),
        )

        self.assertEqual(words(self.image, 0xD494, 1), (0x200049B8,))
        self.assertEqual(words(self.image, 0xD49C, 1), (0x00022340,))
        attach = disassemble(0xD444, 0xD494)
        assert_in_order(
            self,
            attach,
            (r"d454:.*ldr\s+r3, \[pc, #68\]", r"d45e:.*str\s+r3, \[r4, #12\]", r"d460:.*bl\s+0x10aa0"),
        )
        self.assertEqual(words(self.image, 0x22340, 6)[:3], (0x00010AA1, 0x00010B49, 0x0001B337))
        self.assertEqual(0x0001B337 & ~1, 0x1B336)
        self.assertEqual(words(self.image, 0xD7BC, 1), (0x200049B8,))

        endpoint = 0x80
        internal_row = ((endpoint >> 7) + 2 * endpoint) & 0xFF
        self.assertEqual(internal_row, 1)
        self.assertLessEqual(internal_row, 11)
        dispatcher = disassemble(0xD77C, 0xD7BA)
        assert_in_order(
            self,
            dispatcher,
            (
                r"d77e:.*lsrs\s+r4, r0, #7",
                r"d780:.*add\.w\s+r4, r4, r0, lsl #1",
                r"d784:.*and\.w\s+r4, r4, #255",
                r"d788:.*cmp\s+r4, #11",
                r"d790:.*lsls\s+r3, r0, #24",
                r"d794:.*ldr\s+r4, \[pc, #36\]",
                r"d796:.*ldr\s+r3, \[r4, #12\]",
                r"d798:.*ldr\s+r7, \[r3, #8\]",
                r"d79a:.*mov\s+r3, r2",
                r"d79c:.*mov\s+r2, r1",
                r"d79e:.*mov\s+r1, r0",
                r"d7a0:.*ldr\s+r0, \[r4, #8\]",
                r"d7a2:.*blx\s+r7",
            ),
        )
        method = disassemble(0x1B336, 0x1B378)
        assert_in_order(
            self,
            method,
            (r"1b35e:.*strd\s+r6, r3, \[r4, #12\]", r"1b368:.*b\.w\s+0x1b240"),
        )


if __name__ == "__main__":
    unittest.main()
