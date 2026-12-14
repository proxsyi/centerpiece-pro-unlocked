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
    "index_setup": (
        0x13058,
        0x13080,
        "1d4d828fb8f75be3d42af024342b7b7b90d45a78100df9e20922f7dd6b9092ec",
    ),
    "indexed_callback_setup": (
        0x13080,
        0x1316C,
        "b38ebcb4821fd70bccf88565ea0242903d83c1e8e0b72e92af3f4955ed7cc007",
    ),
    "outer_caller": (
        0x5EF4,
        0x5F2A,
        "7fb0e4d085c0b7ecaac1322b326ae411facb34a1282286ab509adaefef440693",
    ),
    "state_callback": (
        0x1CE2C,
        0x1CE88,
        "6550ff43be99dafdf903356b002b3826b1d28b24c38cfcdeef7474becd55d50d",
    ),
    "dispatcher_candidate": (
        0x132CC,
        0x13920,
        "f26dc563ae0e6caf4a9a3d112a34f71f3408a8c827dc810dd57f8655c7d0b201",
    ),
    "mode6_initializer": (
        0x10AA0,
        0x10B32,
        "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599",
    ),
    "work_initializer": (
        0x1D508,
        0x1D51A,
        "214b75bb71243c9d458bc49decafcc76c86ad707ae190a37a7d3bdaddacdb4e7",
    ),
}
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


class CandidateUsbhsdContext0164RegistrationProvenanceRound285Tests(unittest.TestCase):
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

    def test_indexed_setup_bounds_slots_and_registers_work_item_pointer(self) -> None:
        body = disassemble(0x13080, 0x1316C)
        patterns = (
            r"130b0:.*uxtb\s+r7,\s*r0",
            r"130b2:.*cmp\s+r7,\s*#1",
            r"130b6:.*bhi\.n\s+0x130a2",
            r"130b8:.*mov\.w\s+r5,\s*#640",
            r"130bc:.*muls\s+r5,\s*r7",
            r"130be:.*ldr\s+r4,.*\(0x13164\)",
            r"130f8:.*add\.w\s+r0,\s*r5,\s*#72",
            r"130fc:.*ldr\s+r1,.*\(0x13168\)",
            r"130fe:.*add\s+r0,\s*r4",
            r"13100:.*bl\s+0x1d508",
        )
        cursor = 0
        for pattern in patterns:
            found = re.search(pattern, body[cursor:])
            self.assertIsNotNone(found, pattern)
            assert found is not None
            cursor += found.end()

        self.assertEqual(struct.unpack_from("<I", self.image, 0x13164)[0], 0x20000D00)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x13168)[0], 0x0001CE2D)

    def test_only_bounded_direct_setup_caller_and_callback_field_store(self) -> None:
        calls = []
        for match in INSTRUCTION.finditer(disassemble()):
            if match.group(2).lower() == "bl" and re.search(
                r"\b0x13080\b", match.group(3)
            ):
                calls.append(int(match.group(1), 16))
        self.assertEqual(calls, [0x5F0C])

        caller = disassemble(0x5EF4, 0x5F2A)
        self.assertRegex(caller, r"(?m)^\s*5efa:.*subs\s+r4,\s*r0,\s*#0")
        self.assertRegex(caller, r"(?m)^\s*5f0a:.*mov\s+r0,\s*r4")
        self.assertRegex(caller, r"(?m)^\s*5f0c:.*bl\s+0x13080")

        setup = disassemble(0x13058, 0x13080)
        self.assertRegex(setup, r"(?m)^\s*1305c:.*mov\s+r4,\s*r0")
        self.assertRegex(setup, r"(?m)^\s*1307a:.*pop.*pc")

        work_initializer = disassemble(0x1D508, 0x1D51A)
        self.assertRegex(work_initializer, r"(?m)^\s*1d50a:.*mov\s+r4,\s*r0")
        self.assertRegex(work_initializer, r"(?m)^\s*1d50c:.*mov\s+r5,\s*r1")
        self.assertRegex(work_initializer, r"(?m)^\s*1d516:.*str\s+r5,\s*\[r4,\s*#4\]")

        callback = disassemble(0x1CE2C, 0x1CE88)
        self.assertRegex(callback, r"(?m)^\s*1ce36:.*sub\.w\s+r5,\s*r0,\s*#72")
        self.assertRegex(callback, r"(?m)^\s*1ce64:.*mov\s+r0,\s*r5")
        self.assertRegex(callback, r"(?m)^\s*1ce66:.*bl\s+0x132cc")
        body = disassemble(0x132CC, 0x13358)
        self.assertRegex(body, r"(?m)^\s*132dc:.*mov\s+r4,\s*r0")
        self.assertRegex(body, r"(?m)^\s*13342:.*strb\.w\s+r5,\s*\[r4,\s*#356\]")
        self.assertRegex(body, r"(?m)^\s*13346:.*strb\.w\s+r8,\s*\[r4,\s*#357\]")
        # Registration and matching pointer arithmetic are static evidence,
        # not proof the callback executes or receives this work-item pointer.

    def test_bounded_object_field_does_not_alias_mode6_context_field(self) -> None:
        storage_base = struct.unpack_from("<I", self.image, 0x13164)[0]
        mode6_root = struct.unpack_from("<I", self.image, 0x10B34)[0]
        mode6_body = disassemble(0x10AA0, 0x10B32)
        self.assertRegex(mode6_body, r"(?m)^\s*10abe:.*add\.w\s+r4,\s*r4,\s*#364")
        self.assertRegex(mode6_body, r"(?m)^\s*10ac2:.*str\.w\s+r3,\s*\[r4,\s*#352\]")
        self.assertRegex(mode6_body, r"(?m)^\s*10ac8:.*strb\.w\s+r3,\s*\[r4,\s*#363\]")
        self.assertNotRegex(
            disassemble(0x10AB0, 0x10B10),
            r"(?m)^\s*[0-9a-f]+:.*\bstr\w*\s+[^\n]*\[r4,\s*#356\]",
        )

        mode6_context = mode6_root + 364
        mode6_field = mode6_context + 0x164
        candidate_fields = tuple(storage_base + index * 640 + 0x164 for index in (0, 1))
        self.assertEqual(mode6_context, 0x20007BA0)
        self.assertEqual(mode6_field, 0x20007D04)
        self.assertEqual(candidate_fields, (0x20000E64, 0x200010E4))
        self.assertTrue(all(address != mode6_field for address in candidate_fields))
        # This comparison is conditional on the bounded callback setup and
        # argument relationship above; other aliases and indirect stores remain open.


if __name__ == "__main__":
    unittest.main()
