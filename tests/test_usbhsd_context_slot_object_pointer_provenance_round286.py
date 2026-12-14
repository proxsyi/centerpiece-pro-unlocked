from __future__ import annotations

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
SPANS = {
    "indexed_context_getter": (
        0x13014,
        0x13034,
        "d4f15d37b840d2a3fb32e9f3b7327a7523ab20032f8b83b137f4a12c8fd0e708",
    ),
    "indexed_context_mapper": (
        0x13038,
        0x13054,
        "1adf0200d1ea8544dd21c7eb2fe17d1f90efbe4206444b35181afa686044e17f",
    ),
    "slot_configurator": (
        0x13080,
        0x1316C,
        "b38ebcb4821fd70bccf88565ea0242903d83c1e8e0b72e92af3f4955ed7cc007",
    ),
    "unmanifested_slot_helper": (
        0x1316C,
        0x132BC,
        "5c0b427a0396ff30aa46dd3945a50140c84930b68408ed0e2bde155939d728f9",
    ),
    "context_queue_consumer": (
        0x1CE88,
        0x1CEBC,
        "37115025d116f5475692b687d3fd343a7507875fbb05361963bf2f30de7d8448",
    ),
    "storage_device_pointer_check": (
        0x1D220,
        0x1D236,
        "e8856bce08341e8e001d1a153390aea95729d5a73b0dda04222103fff9a4697c",
    ),
    "dispatcher_queue_path": (
        0x138D2,
        0x13920,
        "fc5201e41bf7029d28931433584330f65683ba459f6af9d8381bac159528e945",
    ),
    "slot0_copy_initializer": (
        0x24940,
        0x24944,
        "8bd2208e5c64e9363f9b3e973867f6a74571b8c7783a645cc8e602d743cd081f",
    ),
    "slot1_copy_initializer": (
        0x24BC0,
        0x24BC4,
        "64f7753e815fe217adb1a519c8c9a712afc539950f8633252b5fa8501e5fc11f",
    ),
    "slot0_pointed_object_initial_fields": (
        0x242CC,
        0x242E4,
        "e5025b8b27a952250283c9b19c7656820e1edf5f60c0779d4b14abb3c3b8755c",
    ),
    "slot1_pointed_object_initial_fields": (
        0x24424,
        0x2443C,
        "2966999b671a152bdac81852f04b1315da065147137f7aab7b004dddd80b6e47",
    ),
}
DATA_RAM_BASE = 0x20000000
DATA_RAM_END = 0x20001900
DATA_IMAGE_BASE = 0x23C3C
EXPECTED_STORE4_SCREEN_COUNT = 369
EXPECTED_STORE4_MANIFEST_GAP_COUNT = 85
EXPECTED_STORE4_SCREEN_SHA256 = "8cda930e70ba3d5b0a9881f5bf2016263025cb8b4f1d3378b02dc7bdc28a5ba5"
INSTRUCTION = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
    r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
    re.MULTILINE,
)


def disassemble(start: int = 0, stop: int | None = None) -> str:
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
    if start:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(IMAGE))
    return subprocess.check_output(command, text=True)


def direct_bl_callers(target: int) -> list[int]:
    callers = []
    for match in INSTRUCTION.finditer(disassemble()):
        if match.group(2).lower() == "bl" and re.search(
            rf"\b0x{target:x}\b", match.group(3), re.IGNORECASE
        ):
            callers.append(int(match.group(1), 16))
    return callers


class CandidateUsbhsdContextSlotObjectPointerRound286Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_candidate_identity_and_raw_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, stop, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(
                    hashlib.sha256(self.image[start:stop]).hexdigest(), digest
                )

    def test_candidate_data_copy_image_seeds_indexed_slot_object_pointers(self) -> None:
        self.assertEqual(
            tuple(
                int.from_bytes(self.image[offset : offset + 4], "little")
                for offset in (0x149F4, 0x149F8, 0x149FC)
            ),
            (DATA_RAM_BASE, DATA_RAM_END, DATA_IMAGE_BASE),
        )

        # Round 206 separately pins the reset-vector/startup call path into
        # z_data_copy and the byte-copy helper. These are initialized-image
        # values only; runtime copying or absence of later writes is not proven.
        slot_objects = (
            (0x20000D00, 0x20000690, 0x0001E278, 0x0001E290),
            (0x20000F80, 0x200007E8, 0x0001E260, 0x0001E260),
        )
        observed_store_addresses = []
        observed_store_values = []
        for slot_base, object_pointer, first_word, second_word in slot_objects:
            slot_pointer_cell = slot_base + 4
            self.assertLessEqual(DATA_RAM_BASE, slot_pointer_cell)
            self.assertLess(slot_pointer_cell + 4, DATA_RAM_END)
            initializer_offset = DATA_IMAGE_BASE + slot_pointer_cell - DATA_RAM_BASE
            self.assertEqual(
                int.from_bytes(
                    self.image[initializer_offset : initializer_offset + 4],
                    "little",
                ),
                object_pointer,
            )

            object_offset = DATA_IMAGE_BASE + object_pointer - DATA_RAM_BASE
            object_words = tuple(
                int.from_bytes(self.image[offset : offset + 4], "little")
                for offset in range(object_offset, object_offset + 24, 4)
            )
            self.assertEqual(
                object_words,
                (first_word, second_word, 0, 0, 0, 0),
            )

            # Given that copied pointer value at the helper's [slotBase+4]
            # load, STR [r4,#12] targets the pointed object's +12 field.
            store_address = object_pointer + 12
            computed_store_value = object_pointer + 82
            self.assertLessEqual(DATA_RAM_BASE, store_address)
            self.assertLess(store_address + 4, DATA_RAM_END)
            self.assertNotEqual(store_address, 0x4009400C)
            observed_store_addresses.append(store_address)
            observed_store_values.append(computed_store_value)

        self.assertEqual(observed_store_addresses, [0x2000069C, 0x200007F4])
        self.assertEqual(observed_store_values, [0x200006E2, 0x2000083A])

    def test_full_image_str_immediate_four_screen_is_pinned(self) -> None:
        parsed = list(INSTRUCTION.finditer(disassemble()))
        self.assertEqual(len(parsed), 57_940)

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        intervals = [
            (int(row["address"], 16), int(row["address"], 16) + int(row["size_bytes"]))
            for row in rows
            if int(row["size_bytes"]) > 0
        ]

        hits: list[tuple[int, str, str]] = []
        for match in parsed:
            mnemonic = match.group(2).lower()
            operands = match.group(3).split("\t")[0].strip()
            if mnemonic.startswith("str") and re.search(
                r",\s*\[(?:r\d+|sp|lr|pc|sl|fp|ip),\s*#(?:4|0x4)\]",
                operands,
                re.IGNORECASE,
            ):
                hits.append((int(match.group(1), 16), mnemonic, operands))

        manifest_gaps = [
            hit
            for hit in hits
            if not any(start <= hit[0] < end for start, end in intervals)
        ]
        self.assertEqual(len(hits), EXPECTED_STORE4_SCREEN_COUNT)
        self.assertEqual(len(manifest_gaps), EXPECTED_STORE4_MANIFEST_GAP_COUNT)
        encoded = "\n".join(
            f"{address:08x}:{mnemonic}:{operands}"
            for address, mnemonic, operands in hits
        )
        self.assertEqual(
            hashlib.sha256(encoded.encode("ascii")).hexdigest(),
            EXPECTED_STORE4_SCREEN_SHA256,
        )
        self.assertIn((0x131DA, "strb.w", "r6, [sp, #4]"), hits)

        # This forced-Thumb, immediate-offset/base-register screen validates
        # matched instruction-shaped lines and syntax only; it is not a store
        # execution census and does not cover indexed, helper, or indirect paths.

    def test_full_image_direct_reference_callers_are_bounded(self) -> None:
        self.assertEqual(direct_bl_callers(0x13014), [0x1CE8C])
        self.assertEqual(direct_bl_callers(0x13038), [0x138E4])
        self.assertEqual(direct_bl_callers(0x13080), [0x5F0C])
        self.assertEqual(direct_bl_callers(0x1316C), [0x1313A])

        # These are direct forced-Thumb BL decodings only; indirect or computed
        # references and runtime invocation remain outside this census.

    def test_bounded_configurator_does_not_store_the_slot_plus_four_field(self) -> None:
        body = disassemble(0x13080, 0x1316C)
        self.assertRegex(body, r"(?m)^\s*130be:.*ldr\s+r4,.*\(0x13164\)")
        self.assertRegex(body, r"(?m)^\s*130c4:.*add\.w\s+sl,\s*r5,\s*r4")
        self.assertRegex(body, r"(?m)^\s*13100:.*bl\s+0x1d508")
        self.assertRegex(body, r"(?m)^\s*13106:.*strd\s+r8,\s*r8,\s*\[sl,\s*#628\]")
        self.assertRegex(body, r"(?m)^\s*1310c:.*strb\.w\s+r8,\s*\[sl,\s*#13\]")
        self.assertRegex(body, r"(?m)^\s*1314c:.*strb\.w\s+r3,\s*\[r4,\s*#636\]")
        self.assertRegex(body, r"(?m)^\s*13150:.*str\.w\s+fp,\s*\[r4,\s*#20\]")
        self.assertNotRegex(
            body,
            r"(?m)^\s*[0-9a-f]+:.*\bstr\w*\s+[^\n]*,\s*\[(?:sl|r4),\s*#4\]",
        )

        # The calls at +0x1c, +0x30, and +0x48 initialize other slot fields;
        # this bounded body does not establish the preexisting value at +4.

    def test_gap_helper_loads_conditional_slot_pointer_and_stores_through_it(self) -> None:
        body = disassemble(0x1316C, 0x132BC)
        self.assertRegex(body, r"(?m)^\s*1318a:.*ldr\s+r4,\s*\[r5,\s*#4\]")
        self.assertRegex(body, r"(?m)^\s*13190:.*strb\s+r3,\s*\[r5,\s*#12\]")
        self.assertRegex(body, r"(?m)^\s*13192:.*ldr\s+r0,\s*\[r4,\s*#0\]")
        self.assertRegex(body, r"(?m)^\s*13194:.*bl\s+0x1d220")
        self.assertRegex(body, r"(?m)^\s*131aa:.*ldr\s+r0,\s*\[r4,\s*#4\]")
        self.assertRegex(body, r"(?m)^\s*131ac:.*bl\s+0x1d220")
        self.assertRegex(body, r"(?m)^\s*1322e:.*add\.w\s+r3,\s*r4,\s*#82")
        self.assertRegex(body, r"(?m)^\s*13232:.*str\s+r3,\s*\[r4,\s*#12\]")
        self.assertRegex(body, r"(?m)^\s*13250:.*str\s+r5,\s*\[r4,\s*#76\]")

        # Candidate startup-copy bytes conditionally seed the slot fields, as
        # pinned in the separate data-copy test. This disassembly does not prove
        # the copy ran, exclude later writes, or establish helper execution.

    def test_direct_context_consumers_do_not_resolve_the_slot_object_value(self) -> None:
        getter = disassemble(0x13014, 0x13034)
        self.assertRegex(getter, r"(?m)^\s*13022:.*ldr\s+r2,.*\(0x13034\)")
        self.assertRegex(getter, r"(?m)^\s*13024:.*adds\s+r0,\s*r3,\s*r2")

        mapper = disassemble(0x13038, 0x13054)
        self.assertRegex(mapper, r"(?m)^\s*1303e:.*add\.w\s+r3,\s*r3,\s*#640")
        self.assertRegex(mapper, r"(?m)^\s*1304a:.*moveq\s+r0,\s*#1")

        queue = disassemble(0x1CE88, 0x1CEBC)
        for pattern in (
            r"1ce8c:.*bl\s+0x13014",
            r"1cea0:.*ldr\.w\s+r3,\s*\[r0,\s*#632\]",
            r"1cea6:.*strd\s+r1,\s*r1,\s*\[r0,\s*#628\]",
            r"1ceb0:.*str\.w\s+r1,\s*\[r0,\s*#632\]",
        ):
            self.assertRegex(queue, rf"(?m)^\s*{pattern}")

        # Pointer-cell addresses are not embedded as literal words. Their
        # candidate reset-copy initial values are pinned separately; the lack
        # of address literals does not constrain later computed/indirect writes.
        for address in (0x20000D04, 0x20000F84):
            self.assertNotIn(struct.pack("<I", address), self.image)


if __name__ == "__main__":
    unittest.main()
