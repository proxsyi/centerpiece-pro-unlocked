from __future__ import annotations

import hashlib
import re
import shutil
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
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
    "initialize_usb_device_context": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "initialize_usb_device_context_literals": (
        0x10B34,
        0x10B48,
        "ab5947564e2ca55b83eafca8f8c069375ead7c402a516e2017f1715b1396c529",
    ),
    "usb_dc_ep_write_dispatch": (
        0xD77C,
        0xD7BA,
        "710b77a43ffa4bf8d7a72a68b94ab04c85aa278ba3ff6c8a660c94462b086233",
    ),
    "usb_dc_ep_write_root_literal": (
        0xD7BC,
        0xD7C0,
        "6ee68e2504958a50e692a64dff33067e3031e252f8a581c62e4043af261b6948",
    ),
    "response_builder": (
        0x15C5C,
        0x15C90,
        "20af1726da8d63fae52003175669493fb47d13f14a91b6671dc81fb0e1118f10",
    ),
    "report_queue_submit": (
        0x4324,
        0x433C,
        "39a8bd2cb2871848278c25dc2195f7476e9b7ac6558016f2e2bda5e0482e7c2b",
    ),
    "msgq_put": (
        0x13DC4,
        0x13E70,
        "fad36c0582b16fdf681eb7681c268fec144d63cf9f96ee1f68204f044879d38b",
    ),
    "response_queue_descriptor": (
        0x251CC,
        0x251FC,
        "77c750b8fbb0412ae16301e64eceb661890f50ee90e967b7e37c10c678fca696",
    ),
    "response_queue_consumer": (
        0x42B0,
        0x431A,
        "50b42a14dd702d959812b065eb4c21e9f521cb5ab45532f912b8845f6f6da590",
    ),
    "msgq_get": (
        0x13E74,
        0x13F24,
        "4b178773c2d48793038f528b89da4ba0330a1bd448c2bda25bb043cb111cc3e7",
    ),
    "guarded_response_handler": (
        0x7ED4,
        0x7F5C,
        "d3530c4485a9b41d1c33e000edcd44d7f63d89b4d7b9ad1695b66a9e7f46a981",
    ),
    "endpoint_write_gate": (
        0x187EC,
        0x1880C,
        "fcd101153542b7d3b2b75637a82dc89fa60d400a86c0079f3f900c07143b2707",
    ),
    "endpoint_write_retry": (
        0x17C4C,
        0x17C7C,
        "d9da6fd303aa3714f33a1dfa385517b882b98a1969b54354f325d2bd7e373549",
    ),
}
QUEUE_DESCRIPTOR = (
    0x20001590,
    0x20001590,
    0x40,
    0x40,
    0x2000FC58,
    0x20010C58,
    0x2000FC58,
    0x2000FC58,
    0,
    0x200015B4,
    0x200015B4,
    0,
)


def disassemble(start: int, stop: int) -> str:
    objdump = shutil.which("arm-none-eabi-objdump") or "/opt/homebrew/bin/arm-none-eabi-objdump"
    return subprocess.check_output(
        [
            objdump,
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
            str(FIRMWARE),
        ],
        text=True,
    )


class Round265ResponseUsbContextTrace(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()

    def test_candidate_identity_exact_spans_and_context_literals(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, stop, expected) in SPANS.items():
            with self.subTest(span=name):
                data = self.image[start:stop]
                self.assertEqual(len(data), stop - start)
                self.assertEqual(hashlib.sha256(data).hexdigest(), expected)

        self.assertEqual(
            struct.unpack_from("<3I", self.image, 0xD494),
            (0x200049B8, 0x20007674, 0x00022340),
        )
        self.assertEqual(struct.unpack_from("<I", self.image, 0x10B34)[0], 0x20007A34)
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD7BC)[0], 0x200049B8)
        self.assertEqual(0x20007A34 + 0x16C, 0x20007BA0)

    def test_response_builder_routes_marker_to_candidate_queue_with_64_byte_items(self):
        builder = disassemble(0x15C5C, 0x15C90)
        queue_submit = disassemble(0x4324, 0x433C)
        msgq_put = disassemble(0x13DC4, 0x13E70)
        self.assertRegex(builder, r"(?mi)^\s*15c6e:.*strb\.w\s+r3,\s*\[sp,\s*#2\]")
        self.assertRegex(builder, r"(?mi)^\s*15c86:.*bl\s+0x4324")
        self.assertRegex(queue_submit, r"(?mi)^\s*4328:.*cmp\s+r3,\s*#3")
        self.assertRegex(queue_submit, r"(?mi)^\s*4336:.*ldrhi\s+r0,\s*\[pc,\s*#8\]")
        self.assertRegex(queue_submit, r"(?mi)^\s*4338:.*b\.w\s+0x13dc4")
        self.assertRegex(msgq_put, r"(?mi)^\s*13df0:.*ldr\s+r2,\s*\[r4,\s*#8\]")
        self.assertRegex(msgq_put, r"(?mi)^\s*13e1e:.*ldr\s+r2,\s*\[r4,\s*#8\]")
        self.assertRegex(msgq_put, r"(?mi)^\s*13e18:.*bl\s+0x1de88")

        descriptor = struct.unpack_from("<12I", self.image, 0x251CC)
        self.assertEqual(descriptor, QUEUE_DESCRIPTOR)
        self.assertEqual(struct.unpack_from("<2I", self.image, 0x433C), (0x20001560, 0x20001590))
        self.assertEqual((descriptor[2], descriptor[3]), (64, 64))

    def test_consumer_and_write_gates_make_queue_to_dispatch_conditional(self):
        consumer = disassemble(0x42B0, 0x431A)
        msgq_get = disassemble(0x13E74, 0x13F24)
        guarded = disassemble(0x7ED4, 0x7F5C)
        gate = disassemble(0x187EC, 0x1880C)
        retry = disassemble(0x17C4C, 0x17C7C)
        self.assertRegex(consumer, r"(?mi)^\s*42e8:.*bl\s+0x13e74")
        self.assertRegex(consumer, r"(?mi)^\s*42f6:.*bl\s+0x13e74")
        self.assertRegex(consumer, r"(?mi)^\s*42e6:.*add\s+r1,\s*sp,\s*#40")
        self.assertRegex(consumer, r"(?mi)^\s*42f4:.*add\s+r1,\s*sp,\s*#40")
        self.assertRegex(consumer, r"(?mi)^\s*4310:.*movs\s+r1,\s*#64")
        self.assertRegex(consumer, r"(?mi)^\s*4314:.*bl\s+0x7ed4")
        self.assertRegex(msgq_get, r"(?mi)^\s*13e94:.*ldr\s+r2,\s*\[r4,\s*#8\]")
        self.assertRegex(guarded, r"(?mi)^\s*7f3e:.*bl\s+0x187ec")
        self.assertRegex(gate, r"(?mi)^\s*187f4:.*cbz\s+r5,\s*0x18804")
        self.assertRegex(gate, r"(?mi)^\s*18800:.*b\.w\s+0x17c4c")
        self.assertRegex(retry, r"(?mi)^\s*17c58:.*movs\s+r5,\s*#11")
        self.assertRegex(retry, r"(?mi)^\s*17c62:.*bl\s+0xd77c")
        self.assertRegex(retry, r"(?mi)^\s*17c66:.*cmn\.w\s+r0,\s*#11")
        self.assertRegex(retry, r"(?mi)^\s*17c6c:.*bne\.n\s+0x17c76")

    def test_attach_conditionally_passes_root_plus_eight_as_context_output(self):
        attach = disassemble(0xD444, 0xD494)
        for fragment in (
            "ldrb.w\tr3, [r4, #184]",
            "cbnz\tr3, 0xd48a",
            "movs\tr0, #6",
            "mov\tr1, r4",
            "add.w\tr2, r4, #8",
            "str\tr3, [r4, #12]",
            "bl\t0x10aa0",
        ):
            self.assertIn(fragment, attach)

        initializer = disassemble(0x10AA0, 0x10B32)
        for fragment in (
            "cmp\tr0, #6",
            "add.w\tr4, r4, #364",
            "str\tr4, [r5, #0]",
        ):
            self.assertIn(fragment, initializer)

    def test_endpoint_dispatch_reuses_candidate_context_but_does_not_claim_delivery(self):
        dispatch = disassemble(0xD77C, 0xD7BA)
        for fragment in (
            "cmp\tr4, #11",
            "bhi.n\t0xd7ae",
            "bpl.n\t0xd7ae",
            "ldr\tr3, [r4, #12]",
            "ldr\tr7, [r3, #8]",
            "ldr\tr0, [r4, #8]",
            "blx\tr7",
        ):
            self.assertIn(fragment, dispatch)

        note = ROOT / "research/source-captures/keyboard-candidate-response-usb-context-trace-round265-2026-12-13.md"
        protocol = ROOT / "docs/PROTOCOL.md"
        note_text = note.read_text()
        protocol_text = protocol.read_text()
        self.assertIn("candidate-static", note_text)
        self.assertIn("host receipt", note_text)
        self.assertIn(note.name, protocol_text)
        self.assertIn("does not establish USB configuration descriptors or host receipt", protocol_text)


if __name__ == "__main__":
    unittest.main(verbosity=2)
