from __future__ import annotations

import bisect
import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
INPUTMUX_NS = 0x40006000
DIRECT_HELPER_CALLS = (0x3210, 0x61A2, 0x61AC, 0xD198, 0xDD52, 0xDD64)
EXPECTED_MANIFEST_STORE12_COUNT = 87
EXPECTED_MANIFEST_STORE12_SHA256 = "77659f371a7971fe5f420c5ccd6db57d2561592546edb03bcca73eccada7441c"
USB_MANIFEST_STORE12 = (
    (0xD45E, "str"),
    (0xD532, "str.w"),
    (0xD542, "str"),
    (0x1AFE0, "str"),
    (0x1B0F6, "str"),
    (0x1B158, "str"),
)
SPANS = {
    "mode_initializer": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "initializer_literals": (
        0x10B34,
        0x10B48,
        "ab5947564e2ca55b83eafca8f8c069375ead7c402a516e2017f1715b1396c529",
    ),
    "usb_dc_attach": (
        0xD444,
        0xD494,
        "f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb",
    ),
    "usb_dc_ep_configure": (
        0xD4C8,
        0xD5A6,
        "c3e4f5ac3533c99d83cac3ef58dc592eb21ca9b5ff6c1c3638ce7827cad5b792",
    ),
    "indexed_helper": (
        0x1AC06,
        0x1AC14,
        "694e3c0eb2d04ad8cc2c4cd35eaa6bd956b13c2c810b7eb93cbdbcbdb89f3a09",
    ),
    "endpoint_prime": (
        0x1AFC0,
        0x1B080,
        "b47dd757f0afa6f6b532bdc2aaae782d21b2908f60b39aca55eb314fd732c96c",
    ),
    "default_state": (
        0x1B0DA,
        0x1B15C,
        "73464411e9949a865c49ec215646909e2b6c9d940b5a86a7fb9efda1946af6f2",
    ),
    "buffer_selector": (
        0x1B15C,
        0x1B240,
        "42175aea22291738b16c91937b2a5ffc687a50e53047731c04d18898f28149a7",
    ),
    "transfer_method_outside_manifest": (
        0x1B336,
        0x1B378,
        "c7cca8f04dc69ed912df05a2ea8f92a3946300aa477a3a151eb7052be9d85fb2",
    ),
    "endpoint_write_dispatch": (
        0xD77C,
        0xD7BA,
        "710b77a43ffa4bf8d7a72a68b94ab04c85aa278ba3ff6c8a660c94462b086233",
    ),
    "dma_caller": (
        0x31E0,
        0x3260,
        "00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc",
    ),
    "kscan_caller": (
        0x6154,
        0x63CC,
        "d6c9dd162002f492da173c5bb0f0d53fc98e141eb3b7ca8d53c3a7d32249572b",
    ),
    "output_channel_caller": (
        0xD140,
        0xD1BA,
        "5201c74de19c1215174024f3d858abff08c9b9b936d385ccced5afa7c80bd492",
    ),
    "dma_configure_caller": (
        0xDAE4,
        0xDE9C,
        "a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90",
    ),
}
INSTRUCTION_LINE = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
    r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
    re.MULTILINE,
)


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


def word(image: bytes, address: int) -> int:
    return struct.unpack_from("<I", image, address)[0]


def all_word_offsets(image: bytes, value: int) -> tuple[int, ...]:
    needle = value.to_bytes(4, "little")
    offsets: list[int] = []
    start = 0
    while (offset := image.find(needle, start)) >= 0:
        offsets.append(offset)
        start = offset + 1
    return tuple(offsets)


def in_manifest(address: int, starts: list[int], ends: list[int], prefix_max_end: list[int]) -> bool:
    index = bisect.bisect_right(starts, address) - 1
    while index >= 0 and prefix_max_end[index] > address:
        if starts[index] <= address < ends[index]:
            return True
        index -= 1
    return False


def assert_in_order(test: unittest.TestCase, text: str, patterns: tuple[str, ...]) -> None:
    offset = 0
    for pattern in patterns:
        match = re.search(pattern, text[offset:])
        test.assertIsNotNone(match, f"missing or out-of-order pattern: {pattern}")
        assert match is not None
        offset += match.end()


class CandidateUsbhsdDatabufstartWriterCensusRound283Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()
        cls.listing = disassemble(0, len(cls.image))
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            cls.manifest = list(csv.DictReader(handle))
        intervals = sorted(
            (
                int(row["address"], 16),
                int(row["address"], 16) + int(row["size_bytes"]),
            )
            for row in cls.manifest
            if int(row["size_bytes"]) > 0
        )
        cls.starts = [start for start, _ in intervals]
        cls.ends = [end for _, end in intervals]
        cls.prefix_max_end: list[int] = []
        current_max = 0
        for end in cls.ends:
            current_max = max(current_max, end)
            cls.prefix_max_end.append(current_max)

    def test_candidate_identity_and_pinned_code_spans(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

        rows = {int(row["address"], 16): row for row in self.manifest}
        expected_manifest_rows = {
            0x10AA0: (0x10B32, "initialize_usb_device_context_for_mode_4_or_6", "ok"),
            0xD444: (0xD494, "usb_dc_attach", "ok"),
            0xD4C8: (0xD5A6, "usb_dc_ep_configure", "ok"),
            0x1AC06: (
                0x1AC14,
                "store_masked_low20_value_with_high12_byte_offset_at_indexed_word",
                "ok",
            ),
            0x1AFC0: (0x1B080, "USB_DeviceLpc3511IpEndpointPrime", "ok"),
            0x1B0DA: (0x1B15C, "USB_DeviceLpc3511IpSetDefaultState", "ok"),
            0x1B15C: (0x1B240, "USB_DeviceLpc3511IpGetActualBufferAndPrime", "ok"),
            0xD77C: (0xD7BA, "usb_dc_ep_write", "ok"),
        }
        for start, expected in expected_manifest_rows.items():
            row = rows[start]
            with self.subTest(manifest_start=hex(start)):
                self.assertEqual(
                    (start + int(row["size_bytes"]), row["name"], row["decompile_status"]),
                    expected,
                )
        self.assertFalse(
            any(
                int(row["address"], 16) <= 0x1B336
                and int(row["address"], 16) + int(row["size_bytes"]) >= 0x1B378
                for row in self.manifest
            ),
            "the selected transfer-method span remains a manifest gap",
        )

    def test_manifest_owned_immediate_offset12_store_screen_is_pinned(self) -> None:
        hits: list[tuple[int, str]] = []
        for match in INSTRUCTION_LINE.finditer(self.listing):
            address = int(match.group(1), 16)
            mnemonic = match.group(2).lower()
            operands = match.group(3)
            if (
                in_manifest(address, self.starts, self.ends, self.prefix_max_end)
                and mnemonic.startswith("str")
                and re.search(r",\s*\[r\d+,\s*#(?:12|0xc)\]", operands)
            ):
                hits.append((address, mnemonic))
        self.assertEqual(len(hits), EXPECTED_MANIFEST_STORE12_COUNT)
        encoded = "\n".join(f"{address:08x}:{mnemonic}" for address, mnemonic in hits)
        self.assertEqual(hashlib.sha256(encoded.encode("ascii")).hexdigest(), EXPECTED_MANIFEST_STORE12_SHA256)

        usb_hits = tuple(
            (address, mnemonic)
            for address, mnemonic in hits
            if 0xD444 <= address < 0xD5A6 or 0x1AFC0 <= address < 0x1BCF0
        )
        self.assertEqual(usb_hits, USB_MANIFEST_STORE12)
        # This is a forced-Thumb screen over MANIFEST.csv extents, not a proof
        # that every decoded line is an instruction or that indirect aliases
        # are absent. The known gap method at 0x1b336 is pinned separately.

    def test_default_state_separates_controller_base_from_endpoint_list_pointer(self) -> None:
        body = disassemble(0x1B0DA, 0x1B15C)
        assert_in_order(
            self,
            body,
            (
                r"1b0dc:.*ldr\.w\s+r2,\s*\[r0,\s*#356\]",
                r"1b0f6:.*str\s+r3,\s*\[r2,\s*#12\]",
                r"1b0fa:.*ldr\.w\s+r2,\s*\[r0,\s*#356\]",
                r"1b0fe:.*str\s+r1,\s*\[r2,\s*r3\]",
                r"1b100:.*adds\s+r3,\s*#4",
                r"1b102:.*cmp\s+r3,\s*#96",
                r"1b104:.*bne\.n\s+0x1b0fa",
                r"1b106:.*ldr\.w\s+r2,\s*\[r0,\s*#352\]",
                r"1b11c:.*ldr\.w\s+r3,\s*\[r0,\s*#352\]",
                r"1b120:.*cbz\s+r2,\s*0x1b156",
                r"1b122:.*ldr\s+r3,\s*\[r3,\s*#12\]",
                r"1b124:.*movs\s+r3,\s*#0",
                r"1b156:.*ldr\s+r2,\s*\[r0,\s*#4\]",
                r"1b158:.*str\s+r2,\s*\[r3,\s*#12\]",
            ),
        )
        self.assertEqual(word(self.image, 0x10B3C), 0x40094000)
        self.assertEqual(word(self.image, 0x10B44), 0x40084000)

        initializer = disassemble(0x10AA0, 0x10B32)
        assert_in_order(
            self,
            initializer,
            (
                r"10aa0:.*subs\s+r3,\s*r0,\s*#6",
                r"10aa2:.*cmp\s+r3,\s*#1",
                r"10aaa:.*bhi\.n\s+0x10b10",
                r"10abc:.*ldr\s+r3,\s*\[pc,\s*#124\]",
                r"10abe:.*add\.w\s+r4,\s*r4,\s*#364",
                r"10ac2:.*str\.w\s+r3,\s*\[r4,\s*#352\]",
                r"10ac8:.*strb\.w\s+r3,\s*\[r4,\s*#363\]",
                r"10b0c:.*str\s+r4,\s*\[r5,\s*#0\]",
                r"10b1c:.*str\.w\s+r3,\s*\[r4,\s*#356\]",
            ),
        )
        mode6_region = disassemble(0x10AB0, 0x10B10)
        self.assertNotRegex(
            mode6_region,
            r"(?m)^\s*[0-9a-f]+:.*\bstr\w*\s+[^\n]*\[r4,\s*#356\]",
        )

        linker = (
            ROOT
            / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/gcc/LPC5526_flash.ld"
        ).read_text()
        self.assertRegex(
            linker,
            r"m_usb_sram\s+\(RW\)\s*:\s*ORIGIN\s*=\s*0x40100000,\s*LENGTH\s*=\s*0x00004000",
        )
        usb_sram_pointer = word(self.image, 0x10B40)
        self.assertEqual(usb_sram_pointer, 0x40100100)
        self.assertTrue(0x40100000 <= usb_sram_pointer < 0x40104000)
        # The mode-4 branch explicitly points +0x164 into dedicated USB SRAM.
        # The mode-6 branch does not set +0x164 here; its runtime value and any
        # alias with USBHSD_BASE_NS remain unresolved, so 0x1b0f6 is not excluded.

    def test_usb_glue_offset12_stores_are_context_or_endpoint_records(self) -> None:
        attach = disassemble(0xD444, 0xD494)
        configure = disassemble(0xD4C8, 0xD5A6)
        self.assertEqual(word(self.image, 0xD494), 0x200049B8)
        self.assertEqual(word(self.image, 0xD498), 0x20007674)
        self.assertEqual(word(self.image, 0xD49C), 0x22340)
        self.assertEqual(word(self.image, 0xD5A8), 0x200049B8)
        self.assertRegex(attach, r"(?m)^\s*d45e:.*str\s+r3,\s*\[r4,\s*#12\]")
        self.assertRegex(attach, r"(?m)^\s*d446:.*ldr\s+r4,.*\(0xd494\)")

        assert_in_order(
            self,
            configure,
            (
                r"d4ce:.*ldr\s+r5,.*\(0xd5a8\)",
                r"d4d6:.*and\.w\s+r1,\s*r3,\s*#255",
                r"d4da:.*ldr\.w\s+r6,\s*\[r5,\s*#180\]",
                r"d4e6:.*add\.w\s+r6,\s*r6,\s*r3,\s*lsl\s*#3",
                r"d4f2:.*cmp\s+r1,\s*#11",
                r"d504:.*bhi\.n\s+0xd59a",
                r"d528:.*ldr\s+r1,\s*\[r6,\s*#12\]",
                r"d532:.*str\.w\s+r8,\s*\[r6,\s*#12\]",
                r"d542:.*str\s+r0,\s*\[r6,\s*#12\]",
            ),
        )
        endpoint_array_base = word(self.image, 0xD498)
        max_endpoint_index = 11
        last_record = endpoint_array_base + 24 * max_endpoint_index
        self.assertTrue(0x20000000 <= endpoint_array_base <= last_record + 16 < 0x20018000)
        # usb_dc_attach supplies the internal-SRAM endpoint-record array; these
        # stores are not through the USBHSD register base.

    def test_indexed_store_helper_direct_callers_use_inputmux_base(self) -> None:
        calls = []
        for match in INSTRUCTION_LINE.finditer(self.listing):
            if match.group(2).lower() not in ("bl", "bl.w"):
                continue
            target = re.search(r"\b0x([0-9a-fA-F]+)\b", match.group(3))
            if target and int(target.group(1), 16) == 0x1AC06:
                calls.append(int(match.group(1), 16))
        self.assertEqual(tuple(calls), DIRECT_HELPER_CALLS)
        for literal in (0x326C, 0x63AC, 0xD1C4, 0xDEB0):
            with self.subTest(literal=hex(literal)):
                self.assertEqual(word(self.image, literal), INPUTMUX_NS)

        dma_setup = disassemble(0x31E0, 0x3260)
        kscan = disassemble(0x6154, 0x63CC)
        output_channel = disassemble(0xD140, 0xD1BA)
        dma_configure = disassemble(0xDAE4, 0xDE9C)
        self.assertRegex(dma_setup, r"(?m)^\s*31f4:.*ldr\s+r5,.*\(0x326c\)")
        self.assertRegex(dma_setup, r"(?m)^\s*320a:.*mov\s+r0,\s*r5")
        self.assertRegex(kscan, r"(?m)^\s*61a0:.*ldr\s+r0,.*\(0x63ac\)")
        self.assertRegex(kscan, r"(?m)^\s*61aa:.*ldr\s+r0,.*\(0x63ac\)")
        self.assertRegex(output_channel, r"(?m)^\s*d196:.*ldr\s+r0,.*\(0xd1c4\)")
        self.assertRegex(dma_configure, r"(?m)^\s*dd4e:.*ldr\s+r0,.*\(0xdeb0\)")
        self.assertRegex(dma_configure, r"(?m)^\s*dd5c:.*ldr\s+r0,.*\(0xdeb0\)")

        helper = disassemble(0x1AC06, 0x1AC14)
        assert_in_order(
            self,
            helper,
            (
                r"1ac06:.*ubfx\s+r3,\s*r2,\s*#0,\s*#20",
                r"1ac0a:.*add\.w\s+r0,\s*r0,\s*r1,\s*lsl\s*#2",
                r"1ac0e:.*lsrs\s+r2,\s*r2,\s*#20",
                r"1ac10:.*str\s+r3,\s*\[r0,\s*r2\]",
            ),
        )
        self.assertEqual(word(self.image, 0x3270), 0x0E000013)
        self.assertEqual(INPUTMUX_NS + 4 * 1 + (word(self.image, 0x3270) >> 20), 0x400060E4)
        # The six decoded direct calls all receive INPUTMUX_NS as helper base;
        # dynamic/computed/indirect non-call paths remain a separate open screen.

    def test_unmanifested_transfer_method_strd_targets_endpoint_state_record(self) -> None:
        method = disassemble(0x1B336, 0x1B378)
        self.assertEqual(word(self.image, 0x22348), 0x1B337)
        assert_in_order(
            self,
            method,
            (
                r"1b340:.*orr\.w\s+r2,\s*r4,\s*r1,\s*lsr\s*#7",
                r"1b344:.*cmp\s+r2,\s*#12",
                r"1b348:.*movs\s+r4,\s*#28",
                r"1b34e:.*mla\s+r4,\s*r4,\s*r2,\s*r0",
                r"1b35e:.*strd\s+r6,\s*r3,\s*\[r4,\s*#12\]",
                r"1b368:.*b\.w\s+0x1b240",
            ),
        )
        # Round 278 pins the selected method call with r0 as the initialized
        # state/context pointer and the endpoint/buffer/length in r1-r3.
        # Here r4=context+28*row, row<=12; this STRD stores record fields in
        # SRAM and is not a write to context[+0x160]+DATABUFSTART.
        state_base = 0x20007A34 + 0x16C
        endpoint_row_limit = 12
        last_state_record = state_base + 28 * endpoint_row_limit
        self.assertTrue(0x20000000 <= state_base <= last_state_record + 16 < 0x20018000)

    def test_literal_and_movw_movt_screens_do_not_find_databufstart_constants(self) -> None:
        self.assertEqual(all_word_offsets(self.image, 0x40094000), (0x10B3C,))
        self.assertEqual(all_word_offsets(self.image, 0x40084000), (0x10B44,))
        self.assertEqual(all_word_offsets(self.image, 0x4009400C), ())
        self.assertEqual(all_word_offsets(self.image, 0x4008400C), ())

        movw = 0
        movt = 0
        for match in INSTRUCTION_LINE.finditer(self.listing):
            mnemonic = match.group(2).lower()
            movw += mnemonic == "movw"
            movt += mnemonic == "movt"
        self.assertEqual((movw, movt), (158, 0))
        initializer = disassemble(0x10AA0, 0x10B32)
        self.assertRegex(initializer, r"(?m)^\s*10abc:.*ldr\s+r3,\s*\[pc,\s*#124\].*\(0x10b3c\)")
        self.assertRegex(initializer, r"(?m)^\s*10b20:.*ldr\s+r3,\s*\[pc,\s*#32\].*\(0x10b44\)")
        # Exact words plus this forced-Thumb MOVT screen do not exclude other
        # arithmetic, pointer-field aliases, or indirect writes.


if __name__ == "__main__":
    unittest.main()
