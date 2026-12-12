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
DMA_SOURCE = ROOT / "src/module_00018000_00019fff.c"
IRQ_SOURCE = ROOT / "src/module_00010000_00011fff.c"


def word(image, address):
    return struct.unpack_from("<I", image, address)[0]


def disassemble(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def entry_at(source, address):
    marker = re.compile(rf"(?m)^\s*\* address:\s+0x{address:08x}\s*$")
    match = marker.search(source)
    if match is None:
        return ""
    next_header = re.search(r"(?m)^\s*\* address:\s+0x[0-9a-fA-F]{8}\s*$", source[match.end():])
    end = match.end() + next_header.start() if next_header else len(source)
    return source[match.start():end]


class DmaApiAndIrqBoundaryRound203Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.dma_source = DMA_SOURCE.read_text()
        cls.irq_source = IRQ_SOURCE.read_text()
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            cls.manifest = {
                int(row["address"], 16): row
                for row in csv.DictReader(handle)
            }

    def test_candidate_image_identity_is_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), EXPECTED_SHA256)

    def test_candidate_table_like_words_include_bounded_channel_start_method(self):
        self.assertEqual(word(self.image, 0x1E220), 0x223EC)
        self.assertEqual(word(self.image, 0x223F4), 0x18D8F)
        self.assertEqual(word(self.image, 0x223F8), 0x18D0F)
        row = self.manifest.get(0x18D8E)
        if row is None:
            self.fail("candidate table target 0x18d8e needs a catalog row")
        self.assertEqual((row["name"], int(row["size_bytes"]), row["decompile_status"]),
                         ("mark_mapped_dma_channel_active_and_start", 42, "raw-reconstructed"))

    def test_channel_start_method_uses_signed_map_and_starts_selected_handle(self):
        raw = disassemble(0x18D8E, 0x18DB8)
        self.assertRegex(raw, r"(?m)^\s*18d96:.*ldrsb\s+r3,\s*\[r3,\s*r1\]")
        self.assertRegex(raw, r"(?m)^\s*18d98:.*mov\.w\s+r1,\s*#304")
        self.assertRegex(raw, r"(?m)^\s*18da2:.*strb\.w\s+r1,\s*\[r2,\s*#300\]")
        self.assertRegex(raw, r"(?m)^\s*18dac:.*add\.w\s+r0,\s*r0,\s*#256")
        self.assertRegex(raw, r"(?m)^\s*18db0:.*bl\s+0x1aba6")
        self.assertRegex(raw, r"(?m)^\s*18db4:.*movs\s+r0,\s*#0")
        entry = entry_at(self.dma_source, 0x18D8E)
        self.assertIn("mark_mapped_dma_channel_active_and_start", entry)
        self.assertIn("*(uint *)(param_1 + 0x10)", entry)
        self.assertIn("*(int *)(uVar1 + 8)", entry)
        self.assertIn("(signed char *)(iVar2 + param_2)", entry)
        self.assertIn("(uint)iVar2 * 0x130U", entry)
        self.assertIn("*(byte *)(iVar3 + uVar1 + 0x12c) = 1", entry)
        self.assertIn("DMA_StartTransfer(iVar3 + uVar1 + 0x100)", entry)
        self.assertIn("return 0", entry)

    def test_callback_record_targets_a_context_forwarding_tail_stub(self):
        self.assertEqual(word(self.image, 0x24E88), 0x1E218)
        self.assertEqual(word(self.image, 0x24E8C), 0x18DCF)
        self.assertEqual(word(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(word(self.image, 0x223D8), 0x40082000)
        raw = disassemble(0x18DCE, 0x18DD6)
        self.assertRegex(raw, r"(?m)^\s*18dce:.*ldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(raw, r"(?m)^\s*18dd0:.*ldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(raw, r"(?m)^\s*18dd2:.*b\.w\s+0x10220")
        # The tail target's residual r0 return is not modeled by current C pseudocode.
        # Keep this as raw/dataflow characterization, not a source catalog entry.

    def test_dma_init_forwards_controller_base_to_instance_lookup(self):
        raw = disassemble(0x1007C, 0x10084)
        self.assertRegex(raw, r"(?m)^\s*1007e:.*mov\s+r4,\s*r0")
        self.assertRegex(raw, r"(?m)^\s*10080:.*bl\s+0x10060")
        entry = entry_at(self.irq_source, 0x1007C)
        self.assertIn("DMA_GetInstance((int)param_1)", entry)

    def test_irq_handler_uses_incoming_base_and_preserves_incoming_r3_for_callback(self):
        row = self.manifest.get(0x10220)
        if row is None:
            self.fail("DMA_IRQHandle manifest row is missing")
        self.assertEqual(int(row["size_bytes"]), 200)
        raw = disassemble(0x10220, 0x10290)
        self.assertRegex(raw, r"(?m)^\s*10220:.*stmdb\s+sp!,\s*\{r3,\s*r4,\s*r5,\s*r6,\s*r7,\s*r8,\s*r9,\s*lr\}")
        self.assertRegex(raw, r"(?m)^\s*10224:.*bl\s+0x10060")
        self.assertRegex(raw, r"(?m)^\s*10280:.*movs\s+r3,\s*#2")
        self.assertRegex(raw, r"(?m)^\s*10286:.*ldr\s+r1,\s*\[r4,\s*#4\]")
        self.assertRegex(raw, r"(?m)^\s*10288:.*blx\s+r5")
        entry = entry_at(self.irq_source, 0x10220)
        self.assertRegex(entry, r"void\s+DMA_IRQHandle\s*\(\s*int\s+param_1\s*,\s*undefined4\s+param_2\s*,\s*undefined4\s+param_3\s*,\s*undefined4\s+in_r3\s*\)")
        self.assertIn("DMA_GetInstance(param_1)", entry)
        self.assertIn("(*(code *)*puVar3)(puVar3,puVar3[1],1,0,in_r3)", entry)

    def test_new_source_entries_remain_in_address_order(self):
        addresses = [
            int(value, 16)
            for value in re.findall(r"(?m)^\s*\* address:\s+0x([0-9a-fA-F]{8})\s*$", self.dma_source)
        ]
        self.assertEqual(addresses, sorted(addresses))
        self.assertIn(0x18D8E, addresses)


if __name__ == "__main__":
    unittest.main()
