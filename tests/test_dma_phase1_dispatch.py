import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
CALLBACK_START = 0xD998
CALLBACK_END = 0xD9E2
CALLBACK_NAME = "initialize_dma_driver_state_arrays_and_return_zero"


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def u32(image, address):
    return struct.unpack_from("<I", image, address)[0]


class DmaPhaseOneDispatchTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.dispatcher = objdump(0x139A4, 0x13A04)
        cls.startup = objdump(0x13AD0, 0x13BA2)
        cls.callback = objdump(CALLBACK_START, CALLBACK_END)

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)

    def test_startup_phase_one_and_indirect_argument_call_are_bounded(self):
        # Pin both the literal load and the little-endian boundary-table values.
        self.assertRegex(
            self.dispatcher,
            r"(?m)^\s*139a4:.*\bldr\s+r3,\s*\[pc,\s*#92\].*@\s*\(0x13a04\)",
        )
        self.assertEqual(u32(self.image, 0x13A04), 0x226BC)
        boundaries = [u32(self.image, 0x226BC + 4 * i) for i in range(6)]
        self.assertEqual(boundaries[1:3], [0x1DFD0, 0x1E038])
        self.assertGreaterEqual(0x1E008, boundaries[1])
        self.assertLess(0x1E010, boundaries[2])
        self.assertEqual(
            [u32(self.image, 0x1E008), u32(self.image, 0x1E00C)],
            [0x0000D999, 0x0001E218],
        )
        self.assertRegex(self.startup, r"(?m)^\s*13b34:.*\bmovs\s+r0,\s*#1")
        self.assertRegex(self.startup, r"(?m)^\s*13b36:.*\bbl\s+0x139a4\b")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139b8:.*\bldrd\s+r3,\s*r4,\s*\[r5\]")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139bc:.*\bcbz\s+r4,\s*0x13a00")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139d2:.*\bmov\s+r0,\s*r4")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139d4:.*\bblx\s+r3")
        # Candidate-static dispatch only; execution on the keyboard is not implied.

    def test_phase_argument_object_contains_config_and_data_pointers(self):
        object_words = [u32(self.image, 0x1E218 + 4 * i) for i in range(6)]
        self.assertEqual(object_words[1], 0x223D8)
        self.assertEqual(object_words[3], 0x20001468)
        self.assertEqual(u32(self.image, 0x223D8), 0x40082000)

    def test_adjacent_config_words_are_pointer_shaped_not_proven_dispatch_entries(self):
        self.assertEqual(u32(self.image, 0x1E220), 0x223EC)
        candidate_words = [u32(self.image, 0x223EC + 4 * i) for i in range(5)]
        self.assertEqual(candidate_words, [0x0000DAE5, 0x0000DA4D, 0x00018D8F, 0x00018D0F, 0])
        self.assertEqual(candidate_words[0] & ~1, 0xDAE4)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        configure = next(row for row in rows if int(row["address"], 16) == 0xDAE4)
        self.assertEqual(configure["name"], "dma_mcux_lpc_configure")
        transfer = next(row for row in rows if int(row["address"], 16) == 0xDA4C)
        self.assertEqual(transfer["name"], "configure_dma_or_software_channel_transfer")
        # Pointer-shaped values alone do not establish a table or an invocation.

    def test_phase_callback_consumes_config_and_data_then_returns_zero(self):
        self.assertRegex(self.callback, r"(?m)^\s*d99e:.*\bldr\s+r4,\s*\[r0,\s*#4\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9a0:.*\bldr\s+r2,\s*\[r0,\s*#16\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9a2:.*\bldrb\s+r1,\s*\[r4,\s*#13\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9ac:.*\bldrb\s+r1,\s*\[r4,\s*#12\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9ca:.*\bstrb\.w\s+r5,\s*\[r1,\s*r3,\s*lsl\s+#1\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9d4:.*\bstrb\s+r5,\s*\[r1,\s*#1\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9dc:.*\bstrb\s+r5,\s*\[r1,\s*r3\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9b4:.*\bstrb\s+r4,\s*\[r2,\s*#12\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9b8:.*\bldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9ba:.*\bbl\s+0x1007c\b")
        self.assertRegex(self.callback, r"(?m)^\s*d9be:.*\bldr\s+r0,\s*\[pc,\s*#36\].*@\s*\(0xd9e4\)")
        self.assertEqual(u32(self.image, 0xD9E4), 0x40006000)
        self.assertRegex(self.callback, r"(?m)^\s*d9c0:.*\bbl\s+0x1abf8\b")
        self.assertRegex(self.callback, r"(?m)^\s*d9b2:.*\bmovs\s+r4,\s*#0")
        self.assertRegex(self.callback, r"(?m)^\s*d9b6:.*\bldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9c4:.*\bmov\s+r0,\s*r4")
        self.assertRegex(self.callback, r"(?m)^\s*d9c6:.*\bpop\s+\{r3,\s*r4,\s*r5,\s*pc\}")

    def test_callback_extent_includes_loop_targets_after_early_return_path(self):
        self.assertRegex(self.callback, r"(?m)^\s*d9a6:.*\bbgt\.n\s+0xd9c8")
        self.assertRegex(self.callback, r"(?m)^\s*d9b0:.*\bbgt\.n\s+0xd9da")
        self.assertRegex(self.callback, r"(?m)^\s*d9d8:.*\bb\.n\s+0xd9a2")
        self.assertRegex(self.callback, r"(?m)^\s*d9e0:.*\bb\.n\s+0xd9ac")
        # The final loop branch ends at 0xd9e2. The following NOP is not
        # reached by these local paths; ownership remains unassigned.
        self.assertEqual(self.image[0xD9E2:0xD9E4], bytes.fromhex("00bf"))
        self.assertEqual(u32(self.image, 0xD9E4), 0x40006000)
        self.assertEqual(u32(self.image, 0xD9E8), 0x2A04B5F0)

    def test_byte_bounded_loop_compare_matches_signed_bgt_for_all_reachable_indices(self):
        # Each loop's counter starts at zero, increments once per body, and is
        # guarded by a freshly loaded zero-extended byte. It therefore ranges
        # only from 0 through 255; signed BGT and the C unsigned comparison are
        # equivalent throughout that reachable domain.
        self.assertRegex(self.callback, r"(?m)^\s*d99a:.*\bmovs\s+r3,\s*#0")
        self.assertRegex(self.callback, r"(?m)^\s*d9a2:.*\bldrb\s+r1,\s*\[r4,\s*#13\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9a4:.*\bcmp\s+r1,\s*r3")
        self.assertRegex(self.callback, r"(?m)^\s*d9a8:.*\bmovs\s+r3,\s*#0")
        self.assertRegex(self.callback, r"(?m)^\s*d9a6:.*\bbgt\.n\s+0xd9c8")
        self.assertRegex(self.callback, r"(?m)^\s*d9d6:.*\badds\s+r3,\s*#1")
        self.assertRegex(self.callback, r"(?m)^\s*d9d8:.*\bb\.n\s+0xd9a2")
        self.assertRegex(self.callback, r"(?m)^\s*d9ac:.*\bldrb\s+r1,\s*\[r4,\s*#12\]")
        self.assertRegex(self.callback, r"(?m)^\s*d9ae:.*\bcmp\s+r1,\s*r3")
        self.assertRegex(self.callback, r"(?m)^\s*d9b0:.*\bbgt\.n\s+0xd9da")
        self.assertRegex(self.callback, r"(?m)^\s*d9de:.*\badds\s+r3,\s*#1")
        self.assertRegex(self.callback, r"(?m)^\s*d9e0:.*\bb\.n\s+0xd9ac")

        def signed32(value):
            return value - 0x1_0000_0000 if value & 0x8000_0000 else value

        for count in range(256):
            for index in range(256):
                self.assertEqual(count > index, signed32(count) > signed32(index))
        self.assertTrue(255 > 254)
        self.assertFalse(255 > 255)
        self.assertNotEqual(0xFF > 0x8000_0000, signed32(0xFF) > signed32(0x8000_0000))

        source = (ROOT / "src/endpoint_dispatch.c").read_text()
        current = re.search(r"(?m)^\s*\* address:\s+0x0000d998\s*$", source)
        following = re.search(r"(?m)^\s*\* address:\s+0x0000d9e8\s*$", source)
        if current is None or following is None:
            self.fail("callback source boundaries are missing")
        entry = source[current.start():following.start()]
        self.assertIn("Both raw BGT checks are signed", entry)
        self.assertIn("while ((uint)bVar1 > uVar5)", entry)
        self.assertEqual(entry.count("uVar5 = uVar5 + 1;"), 2)

    def test_dispatcher_maps_nonzero_callback_result_to_a_clamped_status_byte(self):
        self.assertRegex(self.dispatcher, r"(?m)^\s*139d6:.*\bldr\s+r3,\s*\[r4,\s*#12\]")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139d8:.*\bcbnz\s+r0,\s*0x139e4")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139e4:.*\bcmp\s+r0,\s*#0")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139e6:.*\bit\s+lt")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139e8:.*\bneglt\s+r0,\s*r0")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139ea:.*\bcmp\s+r0,\s*#255")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139ee:.*\bmovge\s+r0,\s*#255")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139f0:.*\bstrb\s+r0,\s*\[r3,\s*#0\]")

    def test_zero_callback_result_sets_the_completion_bit(self):
        self.assertRegex(self.dispatcher, r"(?m)^\s*139d8:.*\bcbnz\s+r0,\s*0x139e4")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139da:.*\bldrb\s+r2,\s*\[r3,\s*#1\]")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139dc:.*\borr\.w\s+r2,\s*r2,\s*#1")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139e0:.*\bstrb\s+r2,\s*\[r3,\s*#1\]")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139e2:.*\bb\.n\s+0x139ca")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139ca:.*\bmov\s+r0,\s*r4")
        self.assertRegex(self.dispatcher, r"(?m)^\s*139cc:.*\bbl\s+0x17b88\b")

    def test_callback_has_a_bounded_source_entry_matching_the_raw_behavior(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        row = next((row for row in rows if int(row["address"], 16) == CALLBACK_START), None)
        if row is None:
            self.fail("phase-table callback is not cataloged")
        self.assertEqual(row["name"], CALLBACK_NAME)
        self.assertEqual(row["decompile_status"], "raw-reconstructed")
        self.assertEqual(int(row["size_bytes"]), CALLBACK_END - CALLBACK_START)

        source = (ROOT / "src/endpoint_dispatch.c").read_text()
        prior = re.search(r"(?m)^\s*\* address:\s+0x0000d984\s*$", source)
        current = re.search(r"(?m)^\s*\* address:\s+0x0000d998\s*$", source)
        following = re.search(r"(?m)^\s*\* address:\s+0x0000d9e8\s*$", source)
        if prior is None or current is None or following is None:
            self.fail("adjacent source headers for the callback are missing")
        self.assertLess(prior.start(), current.start())
        self.assertLess(current.start(), following.start())
        entry = source[current.start():following.start()]
        self.assertRegex(entry, r"(?m)^\s*\* size:\s+74 bytes\s*$")
        self.assertRegex(entry, r"(?m)^\s*\* status:\s+raw-reconstructed\s*$")
        self.assertIn(f"{CALLBACK_NAME}(int param_1)", entry)
        self.assertIn("*(undefined4 **)(param_1 + 4)", entry)
        self.assertEqual(entry.count("config = *(undefined4 **)(param_1 + 4);"), 2)
        self.assertIn("*(undefined4 **)(param_1 + 16)", entry)
        self.assertIn("DMA_Init((uint *)*config);", entry)
        self.assertIn("write_word_0x800_to_0x40000220();", entry)
        self.assertIn("return 0;", entry)


if __name__ == "__main__":
    unittest.main()
