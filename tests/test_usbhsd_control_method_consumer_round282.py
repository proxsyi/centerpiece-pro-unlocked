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
    "candidate_isr_manifest_extent": (
        0x1B956,
        0x1BCF0,
        "4afdf90b6e90e99b7244e0f3f2b798939fffd5f948f5de77d766b50129ffc246",
    ),
    "tag_0x10_gate_and_record": (
        0x1B988,
        0x1B9C0,
        "7fc61661a6976ec032d086c18230e175f954ce53e136e36198268d0b9ee92fbe",
    ),
    "tag_0x10_producer_block": (
        0x1B9A0,
        0x1B9C0,
        "efc4184d7c4dc669d1f6ce557e6fe8f7b0c23ad5dbaef00d03c88bf721fc9968",
    ),
    "notification_trigger": (
        0xD984,
        0xD994,
        "f1595f3e015c908b5a532922dd451130a1316577bd8626354792fd048db6fbaa",
    ),
    "notification_queue_literal": (
        0xD994,
        0xD998,
        "5a5cebaef4180cc87fb51f516cd05b0d9fde3658c5332cb3e6c3faf1b8066c12",
    ),
    "msgq_put": (
        0x13DC4,
        0x13E70,
        "fad36c0582b16fdf681eb7681c268fec144d63cf9f96ee1f68204f044879d38b",
    ),
    "worker_main": (
        0xD298,
        0xD430,
        "b084be658b7574603ec2ecfc092b6c3cc2698691bb2e330112d88380e38c0464",
    ),
    "queue_pop": (
        0x13E74,
        0x13F24,
        "4b178773c2d48793038f528b89da4ba0330a1bd448c2bda25bb043cb111cc3e7",
    ),
    "worker_selector_load_and_tbb": (
        0xD2B0,
        0xD2C0,
        "e57de3da3feb69f1e7ed74048a60f4fb9553f0d65649be4a9d5e871e82e311f7",
    ),
    "tbb_instruction": (
        0xD2BC,
        0xD2C0,
        "0e9befa7782c3648cbf8a5e5dab99efc3f55b80a42fbaaa45896f8c88b8b71cb",
    ),
    "tbb_table": (
        0xD2C0,
        0xD2C6,
        "56159fad2dcb0d8d23b819cec1bf9a33f3f7283123d959a125993c25645ddad8",
    ),
    "control_call_register_setup": (
        0xD2C6,
        0xD2D8,
        "fab3c798621c8756137cc5ce3ae3dc99c4dd1f31406ec4dc8d4293076e630555",
    ),
    "worker_queue_and_context_literals": (
        0xD438,
        0xD440,
        "46eafdeabb6dc69ae39f3a896be387d54cbe79657653db97ae54aff546751135",
    ),
    "usb_dc_attach": (
        0xD444,
        0xD494,
        "f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb",
    ),
    "attach_literals": (
        0xD494,
        0xD4A0,
        "2ece3615ad592142b7d8d66b12a2a41666626e2ec4fefd565e8526ae750d6634",
    ),
    "mode_6_initializer": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "initializer_literals": (
        0x10B34,
        0x10B48,
        "ab5947564e2ca55b83eafca8f8c069375ead7c402a516e2017f1715b1396c529",
    ),
    "copy_bytes": (
        0x1DE88,
        0x1DEA2,
        "0d5c4b465e140f90dbb75f744244d741b359fc0816fd7970d6c7c850c7dd38ae",
    ),
    "queue_descriptor": (
        0x2525C,
        0x25280,
        "852a6184949e777ec3b43cb32ae3dd1b2e5130de837100e26d715b988ccd7d5b",
    ),
    "method_table": (
        0x22340,
        0x22358,
        "7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf",
    ),
}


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


class CandidateUsbhsdControlMethodConsumerRound282Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_image_and_bounded_consumer_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

    def test_candidate_queue_item_carries_byte_read_by_worker(self) -> None:
        copy_source = 0x23C3C
        queue_ram = 0x20001620
        queue_template = copy_source + (queue_ram - 0x20000000)
        self.assertEqual(queue_template, 0x2525C)
        words = struct.unpack_from("<9I", self.image, queue_template)
        self.assertEqual(words, (0x20001620, 0x20001620, 12, 10, 0x20011178, 0x200111F0, 0x20011178, 0x20011178, 0))
        message_size, capacity, buffer_start, buffer_end, read_ptr, write_ptr, used = words[2:9]
        self.assertEqual(message_size * capacity, buffer_end - buffer_start)
        self.assertEqual((read_ptr, write_ptr, used), (buffer_start, buffer_start, 0))
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD438)[0], queue_ram)

        queue_helper = disassemble(0x13E74, 0x13F24)
        assert_in_order(
            self,
            queue_helper,
            (
                r"13e76:.*mov\s+r4, r0",
                r"13e78:.*mov\s+r0, r1",
                r"13e7a:.*add\.w\s+r7, r4, #8",
                r"13e8e:.*ldr\s+r1, \[r4, #32\]",
                r"13e90:.*cmp\s+r1, #0",
                r"13e92:.*beq\.n\s+0x13efa",
                r"13e94:.*ldr\s+r2, \[r4, #8\]",
                r"13e96:.*ldr\s+r1, \[r4, #24\]",
                r"13e98:.*bl\s+0x1de88",
            ),
        )
        copy = disassemble(0x1DE88, 0x1DEA2)
        assert_in_order(
            self,
            copy,
            (
                r"1de88:.*add\s+r2, r1",
                r"1de94:.*ldrb\.w\s+r4, \[r1\], #1",
                r"1de9a:.*strb\.w\s+r4, \[r3, #1\]!",
            ),
        )

        worker = disassemble(0xD298, 0xD2C0)
        assert_in_order(
            self,
            worker,
            (
                r"d29a:.*ldr\s+r5, \[pc, #412\].*0xd438",
                r"d29c:.*ldr\s+r4, \[pc, #412\].*0xd43c",
                r"d2a0:.*mov\.w\s+r2, #4294967295",
                r"d2a4:.*mov\.w\s+r3, #4294967295",
                r"d2a8:.*mov\s+r0, r5",
                r"d2aa:.*add\s+r1, sp, #12",
                r"d2ac:.*bl\s+0x13e74",
                r"d2b0:.*ldrb\.w\s+r2, \[sp, #20\]",
            ),
        )
        self.assertEqual(20 - 12, 8)
        # On the queued-data path, item byte +8 is copied to [sp+20]. The
        # worker does not test k_msgq_get's r0 before reading; Round 282 traces
        # one candidate producer but not successful enqueue or runtime data.

    def test_candidate_notification_trigger_supplies_tag_0x10(self) -> None:
        producer = disassemble(0x1B988, 0x1B9C0)
        assert_in_order(
            self,
            producer,
            (
                r"1b988:.*bpl\.n\s+0x1b9c0",
                r"1b990:.*ldrb\.w\s+r3, \[r4, #363\]",
                r"1b994:.*cbz\s+r3, 0x1b9a6",
                r"1b996:.*ldr\.w\s+r2, \[r4, #352\]",
                r"1b99a:.*ldr\s+r3, \[r2, #0\]",
                r"1b99c:.*ubfx\s+r3, r3, #22, #2",
                r"1b9a0:.*cmp\s+r3, #2",
                r"1b9a2:.*bne\.w\s+0x1bbec",
                r"1b9a6:.*strb\.w\s+r3, \[r4, #362\]",
                r"1b9aa:.*movs\s+r3, #0",
                r"1b9ac:.*strd\s+r3, r3, \[sp, #28\]",
                r"1b9b0:.*movs\s+r3, #16",
                r"1b9b2:.*strh\.w\s+r3, \[sp, #36\]",
                r"1b9b6:.*ldr\.w\s+r0, \[r4, #348\]",
                r"1b9ba:.*add\s+r1, sp, #28",
                r"1b9bc:.*bl\s+0xd984",
            ),
        )
        record_start_sp = 28
        tag_store_sp = 36
        tag_byte_offset = tag_store_sp - record_start_sp
        self.assertEqual(tag_byte_offset, 8)
        written_prefix = bytes(8) + struct.pack("<H", 0x10)
        self.assertEqual(len(written_prefix), 10)
        self.assertEqual(written_prefix[tag_byte_offset], 0x10)
        # The queue copy is 12 bytes; this producer span does not establish
        # the last two copied bytes.

        trigger = disassemble(0xD984, 0xD994)
        assert_in_order(
            self,
            trigger,
            (
                r"d984:.*push\s+\{r3, lr\}",
                r"d986:.*movs\s+r2, #0",
                r"d988:.*movs\s+r3, #0",
                r"d98a:.*ldr\s+r0, \[pc, #8\].*0xd994",
                r"d98c:.*bl\s+0x13dc4",
                r"d990:.*movs\s+r0, #0",
                r"d992:.*pop\s+\{r3, pc\}",
            ),
        )
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD994)[0], 0x20001620)

        put = disassemble(0x13DC4, 0x13E44)
        assert_in_order(
            self,
            put,
            (
                r"13dc8:.*mov\s+r4, r0",
                r"13dca:.*mov\s+r6, r1",
                r"13de0:.*ldr\s+r5, \[r0, #32\]",
                r"13de2:.*ldr\s+r1, \[r0, #12\]",
                r"13de4:.*cmp\s+r5, r1",
                r"13de6:.*bcs\.n\s+0x13e4e",
                r"13dec:.*mov\s+r1, r6",
                r"13df0:.*ldr\s+r2, \[r4, #8\]",
                r"13e16:.*ldr\s+r0, \[r4, #28\]",
                r"13e18:.*bl\s+0x1de88",
                r"13e3a:.*adds\s+r3, #1",
                r"13e3c:.*str\s+r3, \[r4, #32\]",
                r"13e42:.*movs\s+r0, #0",
            ),
        )
        full_queue = disassemble(0x13E4E, 0x13E70)
        assert_in_order(
            self,
            full_queue,
            (
                r"13e4e:.*orrs\.w\s+r1, r2, r3",
                r"13e52:.*beq\.n\s+0x13e6a",
                r"13e6a:.*mvn\.w\s+r0, #34",
                r"13e6e:.*b\.n\s+0x13e44",
            ),
        )
        # The wrapper submits the stack record with zero timeout words and
        # discards the queue-put status before returning zero. Enqueue success,
        # interrupt firing, and worker execution remain unproved.

    def test_attach_conditionally_installs_method_table_and_context_output(self) -> None:
        attach = disassemble(0xD444, 0xD494)
        assert_in_order(
            self,
            attach,
            (
                r"d446:.*ldr\s+r4, \[pc, #76\].*0xd494",
                r"d44e:.*ldrb\.w\s+r3, \[r4, #184\]",
                r"d452:.*cbnz\s+r3, 0xd48a",
                r"d454:.*ldr\s+r3, \[pc, #68\].*0xd49c",
                r"d456:.*mov\s+r1, r4",
                r"d458:.*movs\s+r0, #6",
                r"d45a:.*add\.w\s+r2, r4, #8",
                r"d45e:.*str\s+r3, \[r4, #12\]",
                r"d460:.*bl\s+0x10aa0",
                r"d464:.*mov\s+r5, r0",
                r"d466:.*cbnz\s+r0, 0xd48e",
                r"d472:.*movs\s+r0, #47",
                r"d474:.*bl\s+0xc024",
                r"d478:.*movs\s+r3, #1",
                r"d47a:.*strb\.w\s+r3, \[r4, #184\]",
                r"d47e:.*ldr\s+r3, \[r4, #12\]",
                r"d480:.*mov\s+r2, r5",
                r"d482:.*mov\s+r1, r5",
                r"d484:.*ldr\s+r3, \[r3, #20\]",
                r"d486:.*ldr\s+r0, \[r4, #8\]",
                r"d488:.*blx\s+r3",
            ),
        )
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD494)[0], 0x200049B8)
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD49C)[0], 0x22340)
        self.assertEqual(struct.unpack_from("<I", self.image, 0xD43C)[0], 0x200049B8)

        initializer = disassemble(0x10AA0, 0x10B32)
        assert_in_order(
            self,
            initializer,
            (
                r"10aa6:.*mov\s+r6, r1",
                r"10aa8:.*mov\s+r5, r2",
                r"10aac:.*cmp\s+r0, #6",
                r"10ab0:.*ldr\s+r4, \[pc, #128\].*0x10b34",
                r"10abe:.*add\.w\s+r4, r4, #364",
                r"10ac2:.*str\.w\s+r3, \[r4, #352\]",
                r"10ac8:.*strb\.w\s+r3, \[r4, #363\]",
                r"10afa:.*movs\s+r0, #0",
                r"10b0c:.*str\s+r4, \[r5, #0\]",
                r"10b0e:.*pop\s+\{r4, r5, r6, pc\}",
            ),
        )
        global_base = struct.unpack_from("<I", self.image, 0xD494)[0]
        state_base = struct.unpack_from("<I", self.image, 0x10B34)[0] + 0x16C
        self.assertEqual(global_base, 0x200049B8)
        self.assertEqual(global_base + 8, 0x200049C0)
        self.assertEqual(global_base + 12, 0x200049C4)
        self.assertEqual(state_base, 0x20007BA0)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x10B3C)[0], 0x40094000)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x22354)[0], 0x0001B591)

    def test_queued_tag_0x10_selects_control_slot_and_supplies_r0_r1(self) -> None:
        worker = disassemble(0xD2B0, 0xD2D8)
        assert_in_order(
            self,
            worker,
            (
                r"d2b0:.*ldrb\.w\s+r2, \[sp, #20\]",
                r"d2b4:.*sub\.w\s+r3, r2, #16",
                r"d2b8:.*cmp\s+r3, #5",
                r"d2ba:.*bhi\.n\s+0xd394",
                r"d2bc:.*tbb\s+\[pc, r3\]",
                r"d2c6:.*movs\s+r6, #0",
                r"d2c8:.*ldr\s+r3, \[r4, #12\]",
                r"d2ce:.*mov\s+r2, r6",
                r"d2d0:.*movs\s+r1, #14",
                r"d2d2:.*ldr\s+r3, \[r3, #20\]",
                r"d2d4:.*ldr\s+r0, \[r4, #8\]",
                r"d2d6:.*blx\s+r3",
            ),
        )
        table_bytes = self.image[0xD2C0:0xD2C6]
        entries = tuple(table_bytes)
        pc_base = 0xD2C0
        targets = tuple(pc_base + 2 * entry for entry in entries)
        self.assertEqual(entries, (3, 0x60, 0x65, 0x6A, 0x6A, 0x5B))
        self.assertEqual(targets, (0xD2C6, 0xD380, 0xD38A, 0xD394, 0xD394, 0xD376))
        queued_tag = 0x10
        branch_index = queued_tag - 16
        self.assertEqual(branch_index, 0)
        self.assertEqual(targets[branch_index], 0xD2C6)

        method_table = struct.unpack_from("<6I", self.image, 0x22340)
        self.assertEqual(method_table[5], 0x0001B591)
        self.assertEqual(method_table[5] & ~1, 0x1B590)
        self.assertEqual(method_table[5], struct.unpack_from("<I", self.image, 0x22354)[0])
        # Conditional candidate-static callsite only. The producer body is
        # traced, but runtime queueing, worker startup, attach execution, and
        # live table/context values are not established.


if __name__ == "__main__":
    unittest.main()
