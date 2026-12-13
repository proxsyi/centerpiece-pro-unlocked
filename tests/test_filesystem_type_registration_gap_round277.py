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
MANIFEST = ROOT / "MANIFEST.csv"
SOURCE = ROOT / "src/module_0000c000_0000dfff.c"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
    "filesystem_type_registry_entry": (
        0xCA6C, 0xCAB6,
        "2d3d3fe33bc8a73a766bd55ff2bbeb7d5f44f8c81cbf9fa549c5dc3c9962be61",
    ),
    "registry_root_literal": (
        0xCAB8, 0xCABC,
        "69377ef297740f9308117ad5da7641c602eed3fdc339d8c2405cf1d58fde51a7",
    ),
    "fs_type_get": (
        0xC748, 0xC76A,
        "3bf509eb429bcfd556ea97aab8042be08d5884c1d8001d8900385a269207e40a",
    ),
    "fs_type_get_registry_literals": (
        0xC76C, 0xC774,
        "ca656313be9a4459df03a8fd0942f3779114ff6def153b1fd3401bc33b70217d",
    ),
    "fs_impl_strip_prefix": (
        0xCABC, 0xCAD0,
        "cb8456e6a365312916ad000c87a46cd3cbdd5f319360f6c00fff1cc2a4a302d9",
    ),
    "strip_prefix_literal": (
        0xCAD0, 0xCAD4,
        "fbbb820ca93f994a3ed2549dfea01fea2878a4bc403e0c0da1bd8c8bca2b67e9",
    ),
    "filesystem_type_1_wrapper": (
        0xCAD4, 0xCADC,
        "ca241db4142e28ede5b759d8ec8f679c468583a61c4e835d07ff0165801333dd",
    ),
    "wrapper_ops_literal": (
        0xCADC, 0xCAE0,
        "894123cadb8fc0590ae96c5fc8cd5445cb9d3bb2c967e8a469773a8da290e206",
    ),
    "next_function_release_file_data": (
        0xCAE0, 0xCB00,
        "6e9762e25d417a7d4a201000000f498f6c95e194f83c52958840fa224c61e6c3",
    ),
}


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


def manifest_rows() -> dict[int, dict[str, str]]:
    with MANIFEST.open(newline="", encoding="utf-8") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


def source_entry(source: str, address: int) -> str:
    marker = f"* address:  0x{address:08x}"
    start = source.index(marker)
    end = source.find("\n/* ============================================================================", start)
    return source[start:end if end >= 0 else None]


class FilesystemTypeRegistrationGapRound277Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()
        cls.source = SOURCE.read_text(encoding="utf-8")
        cls.manifest = manifest_rows()

    def test_image_and_candidate_gap_extents_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, digest) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), digest)

        self.assertEqual(
            (self.manifest[0xC9AC]["name"], int(self.manifest[0xC9AC]["size_bytes"])),
            ("fs_mount", 188),
        )
        self.assertEqual(
            (
                self.manifest[0xCA6C]["name"],
                int(self.manifest[0xCA6C]["size_bytes"]),
                self.manifest[0xCA6C]["decompile_status"],
            ),
            ("register_filesystem_type_in_two_slot_registry", 74, "raw-reconstructed"),
        )
        self.assertEqual(
            (self.manifest[0xCABC]["name"], int(self.manifest[0xCABC]["size_bytes"])),
            ("fs_impl_strip_prefix", 20),
        )
        self.assertEqual(
            (
                self.manifest[0xCAD4]["name"],
                int(self.manifest[0xCAD4]["size_bytes"]),
                self.manifest[0xCAD4]["decompile_status"],
            ),
            ("register_filesystem_type_1_with_ops_table_0x222ec", 8, "raw-reconstructed"),
        )
        self.assertEqual(
            (self.manifest[0xCAE0]["name"], int(self.manifest[0xCAE0]["size_bytes"])),
            ("release_file_data", 32),
        )
        self.assertRegex(source_entry(self.source, 0xCA6C), r"(?m)^ \* size:\s+74 bytes$")
        self.assertRegex(source_entry(self.source, 0xCAD4), r"(?m)^ \* size:\s+8 bytes$")
        self.assertRegex(source_entry(self.source, 0xCAE0), r"(?m)^ \* size:\s+32 bytes$")

        registry_end = 0xCA6C + 74
        fs_impl_start = 0xCABC
        fs_impl_end = fs_impl_start + 20
        self.assertGreaterEqual(0xCA6C, 0xC9AC + 188)
        self.assertLessEqual(registry_end, fs_impl_start)
        self.assertGreaterEqual(0xCAD4, fs_impl_end)
        self.assertLessEqual(0xCADC, 0xCAE0)
        self.assertEqual(self.image[0xCAB6:0xCAB8], b"\x00\xbf")
        self.assertEqual(words(self.image, 0xCAB8, 1), (0x200075C0,))
        self.assertEqual(words(self.image, 0xC76C, 2), (0x200075C0, 0x200075C8))
        self.assertEqual(words(self.image, 0xCAD0, 1), (0x00023A19,))
        self.assertEqual(words(self.image, 0xCADC, 1), (0x000222EC,))
        next_entry = disassemble(0xCAE0, 0xCB00)
        self.assertRegex(next_entry, r"(?m)^\s*cae0:\tb510\s+push\t\{r4, lr\}$")
        self.assertRegex(next_entry, r"(?m)^\s*cafe:\tbd10\s+pop\t\{r4, pc\}$")

    def test_registry_path_locks_checks_two_slots_and_returns_status(self) -> None:
        code = disassemble(0xCA6C, 0xCAB6)
        for instruction in (
            "ca7a:\tf7ff fe89 \tbl\t0xc790",
            "ca80:\tf7ff fe62 \tbl\t0xc748",
            "ca86:\t6843      \tldr\tr3, [r0, #4]",
            "ca88:\tb97b      \tcbnz\tr3, 0xcaaa",
            "ca8a:\t4b0b      \tldr\tr3, [pc, #44]\t@ (0xcab8)",
            "ca8c:\t685a      \tldr\tr2, [r3, #4]",
            "ca90:\t68da      \tldr\tr2, [r3, #12]",
            "ca96:\tf843 4032 \tstr.w\tr4, [r3, r2, lsl #3]",
            "caa0:\t605d      \tstr\tr5, [r3, #4]",
            "caa2:\tf7ff fe7d \tbl\t0xc7a0",
            "caaa:\tf06f 0477 \tmvn.w\tr4, #119",
            "cab0:\tf06f 041b \tmvn.w\tr4, #27",
            "cab4:\te7f5      \tb.n\t0xcaa2",
        ):
            with self.subTest(instruction=instruction):
                self.assertIn(instruction, code)

        lookup = disassemble(0xC748, 0xC76A)
        for instruction in (
            "c74c:\t6859      \tldr\tr1, [r3, #4]",
            "c756:\t68d8      \tldr\tr0, [r3, #12]",
            "c75a:\t6899      \tldr\tr1, [r3, #8]",
            "c766:\t4618      \tmov\tr0, r3",
        ):
            self.assertIn(instruction, lookup)

        registry_source = source_entry(self.source, 0xCA6C)
        for source_fragment in (
            "int register_filesystem_type_in_two_slot_registry(int type_id, int *ops_table)",
            "existing = fs_type_get(type_id);",
            "status = -120;",
            "status = -28;",
            "registry[slot * 2] = type_id;",
            "registry[slot * 2 + 1] = (int)ops_table;",
        ):
            self.assertIn(source_fragment, registry_source, f"missing source fragment: {source_fragment}")

    def test_phase_three_wrapper_supplies_type_and_static_ops_table(self) -> None:
        self.assertEqual(words(self.image, 0x1E1A8, 2), (0x0000CAD5, 0))
        wrapper = disassemble(0xCAD4, 0xCADC)
        for instruction in (
            "cad4:\t2001      \tmovs\tr0, #1",
            "cad6:\t4901      \tldr\tr1, [pc, #4]\t@ (0xcadc)",
            "cad8:\tf7ff bfc8 \tb.w\t0xca6c",
        ):
            self.assertIn(instruction, wrapper)

        wrapper_source = source_entry(self.source, 0xCAD4)
        self.assertIn(
            "int register_filesystem_type_1_with_ops_table_0x222ec(void)",
            wrapper_source,
        )
        self.assertIn(
            "return register_filesystem_type_in_two_slot_registry(1, (int *)0x222ec);",
            wrapper_source,
        )
        headers = [
            int(value, 16)
            for value in re.findall(r"^ \* address:  0x([0-9a-f]{8})$", self.source, re.M)
        ]
        self.assertEqual(headers, sorted(headers))


if __name__ == "__main__":
    unittest.main()
