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
FUNCTIONS = {
    0x1A50: (0x1A50, 0x1B26),
    0x1B40: (0x1B40, 0x1CF4),
    0x1CF4: (0x1CF4, 0x1D04),
    0xDAE4: (0xDAE4, 0xDE9C),
    0x100F8: (0x100F8, 0x10158),
    0x10220: (0x10220, 0x102E8),
    0x18D46: (0x18D46, 0x18D8E),
    0x1AB50: (0x1AB50, 0x1AB56),
}


def disassemble(start, stop):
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
        f"--start-address={start:#x}",
        f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


class DmaCallbackRegistrationRound208Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.disassembly = {
            start: disassemble(start, stop)
            for start, stop in FUNCTIONS.values()
        }
        cls.irq_stub = disassemble(0x18DCE, 0x18DD6)
        cls.second_callback_candidate = disassemble(0x1CF4, 0x1D04)

    def word(self, address):
        return struct.unpack_from("<I", self.image, address)[0]

    def assert_instruction(self, start, address, pattern):
        self.assertRegex(
            self.disassembly[start],
            rf"(?m)^\s*{address:0{4 if address < 0x10000 else 5}x}:.*{pattern}",
        )

    def test_candidate_image_and_function_extents_are_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        by_address = {int(row["address"], 16): row for row in rows}
        for start, (_, stop) in FUNCTIONS.items():
            self.assertIn(start, by_address)
            self.assertEqual(by_address[start]["size_bytes"], str(stop - start))

    def test_handle_creation_and_irq_dispatch_share_the_23_slot_table(self):
        self.assertEqual(self.word(0x10158), 0x20007900)
        self.assertEqual(self.word(0x102E8), 0x20007900)
        self.assert_instruction(0x100F8, 0x10112, r"\bmovs\s+r2,\s*#23\b")
        self.assert_instruction(0x100F8, 0x10114, r"\bmla\s+r2,\s*r2,\s*r6,\s*r4\b")
        self.assert_instruction(0x100F8, 0x1011C, r"\bstr\.w\s+r5,\s*\[r1,\s*r2,\s*lsl\s+#2\]")
        self.assert_instruction(0x10220, 0x10230, r"\bldr\s+r6,\s*\[pc,\s*#180\].*@\s*\(0x102e8\)")
        self.assert_instruction(0x10220, 0x10232, r"\bmla\s+r6,\s*r3,\s*r0,\s*r6\b")
        self.assert_instruction(0x10220, 0x10236, r"\bldr\.w\s+r4,\s*\[r6\],\s*#4")
        self.assert_instruction(0x10220, 0x1028C, r"\bcmp\s+r7,\s*#23\b")
        self.assert_instruction(0x10220, 0x10288, r"\bblx\s+r5\b")

    def test_dma_set_callback_stores_callback_and_user_data_words(self):
        self.assert_instruction(0x1AB50, 0x1AB50, r"\bstrd\s+r1,\s*r2,\s*\[r0\]")
        self.assert_instruction(0x1AB50, 0x1AB54, r"\bbx\s+lr\b")

    def test_mcux_configure_registers_the_channel_event_wrapper(self):
        self.assert_instruction(0xDAE4, 0xDB9E, r"\bmla\s+r4,\s*r1,\s*r2,\s*r4\b")
        self.assert_instruction(0xDAE4, 0xDBA4, r"\badd\.w\s+r3,\s*r4,\s*#256\b")
        self.assert_instruction(0xDAE4, 0xDBA8, r"\bmov\s+r0,\s*r3\b")
        self.assert_instruction(0xDAE4, 0xDBAA, r"\bmov\s+r2,\s*r9\b")
        self.assert_instruction(0xDAE4, 0xDBAC, r"\bldr\s+r1,\s*\[r1,\s*#0\]")
        self.assert_instruction(0xDAE4, 0xDBB0, r"\bbl\s+0x100f8\b")
        self.assert_instruction(0xDAE4, 0xDBB4, r"\bmov\s+r2,\s*r4\b")
        self.assert_instruction(0xDAE4, 0xDBB6, r"\bldr\s+r1,\s*\[pc,\s*#296\].*@\s*\(0xdce0\)")
        self.assert_instruction(0xDAE4, 0xDBB8, r"\bldr\s+r0,\s*\[sp,\s*#12\]")
        self.assert_instruction(0xDAE4, 0xDBBA, r"\bbl\s+0x1ab50\b")
        self.assertEqual(self.word(0xDCE0), 0x18D47)

    def test_ping_pong_setup_uses_a_distinct_callback_registration(self):
        self.assert_instruction(0x1A50, 0x1A58, r"\bmov\s+r8,\s*r3\b")
        self.assert_instruction(0x1A50, 0x1ADA, r"\bmovs\s+r2,\s*#21\b")
        self.assert_instruction(0x1A50, 0x1AE4, r"\bcmp\.w\s+r8,\s*#0\b")
        self.assert_instruction(0x1A50, 0x1AE8, r"\bbeq\.n\s+0x1b20\b")
        self.assert_instruction(0x1A50, 0x1ADC, r"\bldr\s+r0,\s*\[pc,\s*#84\].*@\s*\(0x1b34\)")
        self.assert_instruction(0x1A50, 0x1AE0, r"\bbl\s+0x100f8\b")
        self.assert_instruction(0x1A50, 0x1AEA, r"\bmovs\s+r2,\s*#0\b")
        self.assert_instruction(0x1A50, 0x1AEC, r"\bldr\s+r1,\s*\[pc,\s*#72\].*@\s*\(0x1b38\)")
        self.assert_instruction(0x1A50, 0x1B20, r"\bmov\s+r2,\s*r8\b")
        self.assert_instruction(0x1A50, 0x1B22, r"\bmov\s+r1,\s*r8\b")
        self.assert_instruction(0x1A50, 0x1B24, r"\bb\.n\s+0x1aee\b")
        self.assert_instruction(0x1A50, 0x1AF2, r"\bldr\s+r0,\s*\[pc,\s*#64\].*@\s*\(0x1b34\)")
        self.assert_instruction(0x1A50, 0x1AF4, r"\bbl\s+0x1ab50\b")
        self.assertEqual(self.word(0x1B34), 0x20005560)
        self.assertEqual(self.word(0x1B38), 0x1CF5)
        callback_word = struct.pack("<I", 0x1CF5)
        occurrences = [
            offset
            for offset in range(len(self.image) - len(callback_word) + 1)
            if self.image[offset : offset + len(callback_word)] == callback_word
        ]
        self.assertEqual(occurrences, [0x1B38])

    def test_diagnostic_literals_and_callback_entry_have_disjoint_spans(self):
        self.assert_instruction(0x1B40, 0x1CD2, r"\bb\.w\s+0x14f48\b")
        self.assert_instruction(0x1B40, 0x1CD6, r"\bnop\b")
        self.assert_instruction(0x1B40, 0x1CBE, r"\bldr\s+r0,\s*\[pc,\s*#48\].*@\s*\(0x1cf0\)")
        pool_words = {
            0x1CD8: 0x0001E6F8,
            0x1CDC: 0x0001E778,
            0x1CE0: 0x0001E928,
            0x1CE4: 0x0001E7E8,
            0x1CE8: 0x0001E844,
            0x1CEC: 0x0001E8BC,
            0x1CF0: 0x0001E9A8,
        }
        self.assertEqual({address: self.word(address) for address in pool_words}, pool_words)

        self.assertRegex(self.second_callback_candidate, r"(?m)^\s*1cf4:.*\bcbnz\s+r2,\s*0x1cf8\b")
        self.assertRegex(self.second_callback_candidate, r"(?m)^\s*1cf6:.*\bbx\s+lr\b")
        self.assertRegex(self.second_callback_candidate, r"(?m)^\s*1cf8:.*\bldr\s+r0,\s*\[pc,\s*#4\].*@\s*\(0x1d00\)")
        self.assertRegex(self.second_callback_candidate, r"(?m)^\s*1cfa:.*\bb\.w\s+0x14098\b")
        self.assertRegex(self.second_callback_candidate, r"(?m)^\s*1cfe:.*\bnop\b")
        self.assertEqual(self.word(0x1D00), 0x20001650)

        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            rows = list(csv.DictReader(handle))
        by_address = {int(row["address"], 16): row for row in rows}
        self.assertEqual(by_address[0x1B40]["size_bytes"], "436")
        self.assertEqual(by_address[0x1CF4]["name"], "dma_callback_give_semaphore_when_r2_nonzero")
        self.assertEqual(by_address[0x1CF4]["size_bytes"], "16")
        self.assertEqual(by_address[0x1CF4]["decompile_status"], "raw-reconstructed")
        self.assertEqual(by_address[0x1D04]["size_bytes"], "84")
        self.assertEqual(0x1B40 + int(by_address[0x1B40]["size_bytes"]), 0x1CF4)
        self.assertEqual(0x1CF4 + int(by_address[0x1CF4]["size_bytes"]), 0x1D04)

        source = (ROOT / "src/module_00000000_00001fff.c").read_text()
        markers = [f" * address:  0x{address:08x}" for address in (0x1B40, 0x1CF4, 0x1D04)]
        positions = [source.find(marker) for marker in markers]
        self.assertTrue(all(position >= 0 for position in positions))
        self.assertEqual(positions, sorted(positions))
        callback_end = source.find("/* ============================================================================", positions[1] + len(markers[1]))
        callback_body = source[positions[1]:callback_end if callback_end >= 0 else len(source)]
        self.assertIn("* name:     dma_callback_give_semaphore_when_r2_nonzero", callback_body)
        self.assertIn("* size:     16 bytes", callback_body)
        self.assertIn("* status:   raw-reconstructed", callback_body)
        self.assertRegex(callback_body, r"if\s*\(in_r2\s*!=\s*0\)")
        self.assertIn("z_impl_k_sem_give(0x20001650);", callback_body)

    def test_reconstructed_callback_preserves_tail_target_r0_flow(self):
        source = (ROOT / "src/module_00000000_00001fff.c").read_text()
        marker = " * address:  0x00001cf4"
        start = source.find(marker)
        self.assertGreaterEqual(start, 0)
        next_header = source.find("/* ============================================================================", start + len(marker))
        callback_body = source[start:next_header if next_header >= 0 else len(source)]
        self.assertIn("undefined4 dma_callback_give_semaphore_when_r2_nonzero(", callback_body)
        self.assertIn("undefined4 extraout_r0;", callback_body)
        self.assertIn("return in_r0;", callback_body)
        self.assertIn("return extraout_r0;", callback_body)

    def test_per_channel_callback_and_irq_bridge_are_distinct_entries(self):
        self.assert_instruction(0x18D46, 0x18D72, r"\bldr\.w\s+r6,\s*\[r4,\s*#280\]")
        self.assert_instruction(0x18D46, 0x18D8C, r"\bbx\s+ip\b")
        self.assertRegex(self.irq_stub, r"(?m)^\s*18dce:.*\bldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(self.irq_stub, r"(?m)^\s*18dd0:.*\bldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(self.irq_stub, r"(?m)^\s*18dd2:.*\bb\.w\s+0x10220\b")
        self.assertEqual(self.word(0x24E8C), 0x18DCF)
        self.assertNotEqual(self.word(0xDCE0), self.word(0x24E8C))


if __name__ == "__main__":
    unittest.main()
