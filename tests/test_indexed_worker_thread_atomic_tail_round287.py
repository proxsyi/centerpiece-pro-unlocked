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
FUNCTION_START = 0x13A54
FUNCTION_END = 0x13AB8
FUNCTION_SHA256 = "ee017c3cb6c4b13630312aae1ba8f03b6974ffe0e5d386eee69b7b748c43f54a"
LITERAL_WORDS = {
    0x13AB8: 0x20005038,
    0x13ABC: 0x20007D10,
    0x13AC0: 0x2000DF18,
    0x13AC4: 0x0001D3CD,
    0x13AC8: 0x2000D718,
    0x13ACC: 0x20007D0C,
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


def manifest_rows() -> dict[int, dict[str, str]]:
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return {int(row["address"], 16): row for row in csv.DictReader(handle)}


def instructions(raw: str) -> dict[int, tuple[str, str]]:
    parsed = {}
    pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
        re.MULTILINE,
    )
    for match in pattern.finditer(raw):
        parsed[int(match.group(1), 16)] = (
            match.group(2).lower(),
            match.group(3).split("\t")[0].strip(),
        )
    return parsed


def direct_bl_callers(target: int) -> list[int]:
    parsed = instructions(disassemble(0, len(IMAGE.read_bytes())))
    return [
        address
        for address, (mnemonic, operands) in parsed.items()
        if mnemonic == "bl" and f"0x{target:x}" in operands.lower()
    ]


class IndexedWorkerThreadAtomicTailRound287Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_raw_function_extent_includes_exclusive_increment_retry_loop(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        raw_bytes = self.image[FUNCTION_START:FUNCTION_END]
        self.assertEqual(len(raw_bytes), 100)
        self.assertEqual(hashlib.sha256(raw_bytes).hexdigest(), FUNCTION_SHA256)

        raw = disassemble(FUNCTION_START, FUNCTION_END)
        decoded = instructions(raw)
        self.assertEqual(decoded[0x13A8A], ("bl", "0x13c48"))
        self.assertEqual(decoded[0x13AA0], ("str", "r3, [r5, #4]"))
        self.assertEqual(decoded[0x13AA4], ("str", "r6, [r5, #12]"))
        self.assertEqual(decoded[0x13AA6], ("ldaex", "r1, [r3]"))
        self.assertEqual(decoded[0x13AAA], ("adds", "r1, #1"))
        self.assertEqual(decoded[0x13AAC], ("stlex", "r2, r1, [r3]"))
        self.assertEqual(decoded[0x13AB0], ("cmp", "r2, #0"))
        self.assertEqual(decoded[0x13AB2], ("bne.n", "0x13aa6"))
        self.assertEqual(decoded[0x13AB6], ("pop", "{r4, r5, r6, pc}"))
        self.assertEqual(direct_bl_callers(FUNCTION_START), [0x13B78])

        rows = manifest_rows()
        row = rows[FUNCTION_START]
        self.assertEqual(row["name"], "setup_indexed_worker_thread")
        self.assertEqual(int(row["size_bytes"]), 100)
        self.assertEqual(row["decompile_status"], "raw-reconstructed")

        source = (ROOT / "src/module_00012000_00013fff.c").read_text()
        start = source.index("* address:  0x00013a54")
        end = source.index("/* ============================================================================", start + 1)
        function = source[start:end]
        self.assertIn("* size:     100 bytes", function)
        self.assertIn("* status:   raw-reconstructed", function)
        self.assertIn("__ldaex((uint *)0x20007d0c)", function)
        self.assertIn("__stlex", function)
        self.assertNotIn("halt_baddata", function)
        self.assertNotIn("WARNING: Control flow encountered bad instruction data", function)

    def test_literal_backed_thread_record_store_is_not_the_indexed_slot_cell(self) -> None:
        for address, expected in LITERAL_WORDS.items():
            with self.subTest(literal=hex(address)):
                self.assertEqual(struct.unpack_from("<I", self.image, address)[0], expected)

        raw = disassemble(0x13A54, 0x13AB8)
        self.assertIn("ldr\tr6, [pc, #92]\t@ (0x13ab8)", raw)
        self.assertIn("ldr\tr5, [pc, #64]\t@ (0x13abc)", raw)
        self.assertIn("mla\tr6, r3, r0, r6", raw)
        self.assertIn("mla\tr5, r3, r0, r5", raw)
        self.assertIn("add.w\tr3, r3, r4, lsl #11", raw)

        # z_cstart's sole direct setup call supplies index zero. Under that
        # bounded caller path, [r5,#4] is 0x20007d14, not either indexed slot+4
        # cell; this does not prove runtime execution or a complete writer set.
        caller = disassemble(0x13AD0, 0x13B7C)
        decoded = instructions(caller)
        self.assertEqual(decoded[0x13AE0], ("movs", "r4, #0"))
        self.assertEqual(decoded[0x13B76], ("mov", "r0, r4"))
        self.assertEqual(decoded[0x13B78], ("bl", "0x13a54"))
        self.assertEqual(0x20007D10 + 4, 0x20007D14)
        self.assertNotIn(0x20007D14, (0x20000D04, 0x20000F84))


if __name__ == "__main__":
    unittest.main()
