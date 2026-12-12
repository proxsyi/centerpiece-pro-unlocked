import csv
import hashlib
import re
import struct
import subprocess
import unittest
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
SOURCE = ROOT / "src/module_0001a000_0001bfff.c"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
CALLBACKS = (
    (0x11A08, 0x1BD73, 0x1BD72, "lfs_alloc_lookahead"),
    (0x11A24, 0x1BDD7, 0x1BDD6, "increment_u32_at_pointer_return_zero"),
)
HELPERS = (0x1ABF8, 0x1AC06, 0x1AC14)


def disassemble(start, stop):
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
            str(FIRMWARE),
        ],
        text=True,
    )


def exact_word_occurrences(image, value):
    needle = struct.pack("<I", value)
    return [offset for offset in range(len(image) - 3) if image[offset : offset + 4] == needle]


@lru_cache(maxsize=None)
def direct_transfer_sites(target):
    output = disassemble(0, FIRMWARE.stat().st_size)
    branch = re.compile(
        r"^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2,8}\s+)+)"
        r"(b(?:\.n|\.w)?|bl(?:\.n|\.w)?)\s+([^\s]+)",
        re.I,
    )
    sites = []
    for line in output.splitlines():
        match = branch.match(line)
        if match is None:
            continue
        operand = match.group(4).lower().split("<", 1)[0].rstrip(",")
        try:
            destination = int(operand.removeprefix("0x"), 16)
        except ValueError:
            continue
        if destination == target:
            sites.append((int(match.group(1), 16), match.group(3).lower()))
    return sites


class BlxSlCallbackTargetsRound238Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        with MANIFEST.open(newline="", encoding="utf-8") as manifest:
            cls.rows = list(csv.DictReader(manifest))
        cls.source = SOURCE.read_text(encoding="utf-8")

    def test_two_known_direct_callers_pass_literal_callbacks_into_blx_sl(self):
        self.assertEqual(len(self.image), 153296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        lfs_alloc = disassemble(0x11944, 0x11A06)
        lfs_fs_size = disassemble(0x11A0C, 0x11A24)
        for output, instruction, immediate, literal, tagged_target in (
            (lfs_alloc, 0x1198C, 120, 0x11A08, 0x1BD73),
            (lfs_fs_size, 0x11A10, 16, 0x11A24, 0x1BDD7),
        ):
            with self.subTest(literal=hex(literal)):
                resolved_pool = ((instruction + 4) & ~3) + immediate
                self.assertEqual(resolved_pool, literal)
                self.assertEqual(struct.unpack_from("<I", self.image, literal)[0], tagged_target)
                self.assertEqual(exact_word_occurrences(self.image, tagged_target), [literal])
                self.assertEqual(tagged_target & ~1, dict((word, target) for _, word, target, _ in CALLBACKS)[tagged_target])

        self.assertRegex(lfs_alloc, r"1198c:\s+491e\s+ldr\s+r1, \[pc, #120\].*@ \(0x11a08\)")
        self.assertRegex(lfs_alloc, r"1198e:\s+f7ff ff33\s+bl\s+0x117f8")
        self.assertRegex(lfs_fs_size, r"11a10:\s+4904\s+ldr\s+r1, \[pc, #16\].*@ \(0x11a24\)")
        self.assertRegex(lfs_fs_size, r"11a16:\s+f7ff feef\s+bl\s+0x117f8")

        traverse = disassemble(0x117F8, 0x11936)
        self.assertRegex(traverse, r"11800:\s+460d\s+mov\s+r5, r1")
        for stack_arg5, callback_arg6, call in (
            (0x1189E, 0x118A4, 0x118AA),
            (0x11900, 0x118F8, 0x1190A),
            (0x1191C, 0x11914, 0x11926),
        ):
            with self.subTest(call=hex(call)):
                self.assertIn(f"{stack_arg5:x}:\t", traverse)
                self.assertIn(f"{callback_arg6:x}:\t", traverse)
                self.assertRegex(traverse, rf"{stack_arg5:x}:.*str\s+r3, \[sp, #0\]")
                self.assertRegex(traverse, rf"{callback_arg6:x}:.*strd\s+r5, r6, \[sp, #4\]")
                self.assertRegex(traverse, rf"{call:x}:.*bl\s+0x1c1b2")

        self.assertEqual(direct_transfer_sites(0x117F8), [(0x1198E, "bl"), (0x11A16, "bl")])
        self.assertEqual(
            direct_transfer_sites(0x1C1B2),
            [(0x118AA, "bl"), (0x1190A, "bl"), (0x11926, "bl")],
        )

        ctz = disassemble(0x1C1B2, 0x1C224)
        self.assertRegex(ctz, r"1c1b2:\s+e92d 4ff0\s+stmdb\s+sp!, \{r4, r5, r6, r7, r8, r9, sl, fp, lr\}")
        self.assertRegex(ctz, r"1c1b6:\s+b089\s+sub\s+sp, #36")
        self.assertRegex(ctz, r"1c1ba:\s+e9dd 0a12\s+ldrd\s+r0, sl, \[sp, #72\]")
        self.assertRegex(ctz, r"1c1d8:\s+4631\s+mov\s+r1, r6")
        self.assertRegex(ctz, r"1c1da:\s+9814\s+ldr\s+r0, \[sp, #80\]")
        self.assertRegex(ctz, r"1c1dc:\s+47d0\s+blx\s+sl")
        self.assertRegex(ctz, r"1c1de:\s+b978\s+cbnz\s+r0, 0x1c200")
        self.assertRegex(ctz, r"1c20a:\s+9814\s+ldr\s+r0, \[sp, #80\]")
        self.assertRegex(ctz, r"1c20c:\s+47d0\s+blx\s+sl")
        self.assertRegex(ctz, r"1c20e:\s+2800\s+cmp\s+r0, #0")
        self.assertRegex(ctz, r"1c210:\s+d1f6\s+bne.n\s+0x1c200")
        self.assertEqual(9 * 4 + 36, 72)
        self.assertEqual(9 * 4 + 36 + 8, 80)

    def test_known_callback_targets_are_distinct_from_inputmux_helpers(self):
        image_targets = tuple(target for _, _, target, _ in CALLBACKS)
        self.assertEqual(image_targets, (0x1BD72, 0x1BDD6))
        self.assertTrue(set(image_targets).isdisjoint(HELPERS))

        for start, stop in ((0x1BD72, 0x1BDA6), (0x1BDD6, 0x1BDE0)):
            with self.subTest(start=hex(start)):
                body = disassemble(start, stop)
                self.assertNotRegex(body, r"\bblx?\b")

        for _, tagged, target, _ in CALLBACKS:
            with self.subTest(target=hex(target)):
                literal = next(pool for pool, word, _, _ in CALLBACKS if word == tagged)
                self.assertEqual(exact_word_occurrences(self.image, tagged), [literal])
                self.assertEqual(exact_word_occurrences(self.image, target), [])
                self.assertEqual(direct_transfer_sites(target), [])

        self.assertEqual(
            self.image[0x1BDD6:0x1BDE0],
            bytes.fromhex("03 68 01 33 03 60 00 20 70 47"),
        )
        increment_leaf = disassemble(0x1BDD6, 0x1BDE0)
        self.assertRegex(increment_leaf, r"1bdd6:\s+6803\s+ldr\s+r3, \[r0, #0\]")
        self.assertRegex(increment_leaf, r"1bdd8:\s+3301\s+adds\s+r3, #1")
        self.assertRegex(increment_leaf, r"1bdda:\s+6003\s+str\s+r3, \[r0, #0\]")
        self.assertRegex(increment_leaf, r"1bddc:\s+2000\s+movs\s+r0, #0")
        self.assertRegex(increment_leaf, r"1bdde:\s+4770\s+bx\s+lr")

    def test_increment_leaf_is_cataloged_with_its_exact_source_body(self):
        entry = 0x1BDD6
        matches = [row for row in self.rows if int(row["address"], 16) == entry]
        self.assertEqual(
            matches,
            [
                {
                    "address": "0x0001bdd6",
                    "name": "increment_u32_at_pointer_return_zero",
                    "size_bytes": "10",
                    "decompile_status": "raw-reconstructed",
                }
            ],
        )

        self.assertEqual(
            [(row["name"], int(row["address"], 16), int(row["size_bytes"])) for row in self.rows if int(row["address"], 16) in (0x1BDBA, 0x1BDD6, 0x1BDE0)],
            [
                ("lfs_fs_preporphans", 0x1BDBA, 28),
                ("increment_u32_at_pointer_return_zero", 0x1BDD6, 10),
                ("lfs_deinit", 0x1BDE0, 44),
            ],
        )
        source_headers = [
            self.source.index(f"address:  0x{address:08x}")
            for address in (0x1BDBA, 0x1BDD6, 0x1BDE0)
        ]
        self.assertEqual(source_headers, sorted(source_headers))

        header = re.search(
            r"/\* =+\s+\* address:\s*0x0001bdd6\s+"
            r"\* name:\s*increment_u32_at_pointer_return_zero\s+"
            r"\* size:\s*10 bytes\s+\* thunk:\s*false\s+"
            r"\* status:\s*raw-reconstructed\s+\* =+\s*\*/",
            self.source,
            re.S,
        )
        if header is None:
            self.fail("raw-reconstructed function header at 0x1bdd6 is missing")
        next_header = self.source.find("/* ============================================================================", header.end())
        body = self.source[header.end() : next_header if next_header >= 0 else None]
        self.assertRegex(
            body,
            r"undefined4 increment_u32_at_pointer_return_zero\(uint \*param_1\)\s*"
            r"\{\s*\*param_1 = \*param_1 \+ 1;\s*return 0;\s*\}",
        )


if __name__ == "__main__":
    unittest.main()
