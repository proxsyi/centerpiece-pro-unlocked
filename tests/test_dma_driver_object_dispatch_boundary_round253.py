import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
MANIFEST = ROOT / "MANIFEST.csv"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


def u32(image, address):
    return struct.unpack_from("<I", image, address)[0]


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


class DmaDriverObjectDispatchBoundaryRound253Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.startup = disassemble(0x13AD0, 0x13BA2)
        cls.range_dispatch = disassemble(0x139A4, 0x13A04)
        cls.dma_init_callback = disassemble(0xD998, 0xD9E2)
        cls.fatal_wrapper = disassemble(0x18008, 0x18024)

    def test_candidate_and_relevant_static_spans_are_pinned(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        expected = {
            (0x139A4, 96): "a17e2e56d0c7091d909364464efeacc10dd986403849ac2cd42f1795f396a8a4",
            (0x13AD0, 210): "a5a32ef97585f06152110139a6abb31777108ae051068587f93604d33ff7c032",
            (0xD998, 74): "422353e66c8f31732bce4ee60dfcf04347a0bfe6b3ce077c43965cea192b3d0d",
            (0x1801C, 8): "168b29147e3d9b3d56854928ffa48971ea351f1e64ef3e36f0db9655138031df",
            (0x1E218, 24): "6e2818714569bd63359c8abf300d772a47070115860b01be59942b6c3f758fd4",
            (0x223EC, 20): "9bd8ef8b52cb56baf98577e96b01ae0ee899a85459bf5cf67a0676c96c978c50",
            (0x226BC, 32): "f094dc7ba2b081400c4668a1d6e9fb9db6c9ae2480b2cc0fe236e4742bbc5b96",
            (0x1DFD0, 104): "35a00fe7737e93e6f2ae83a8dd8451207a9eac9e7b024961199862b05aa040fe",
            (0x24E80, 16): "aee6f2592e277acd28b220ec91f3aaa8473e4f29500b0fbe539da74ca37dde91",
        }
        for (address, size), digest in expected.items():
            with self.subTest(address=hex(address)):
                self.assertEqual(hashlib.sha256(self.image[address : address + size]).hexdigest(), digest)

    def test_z_cstart_selects_phase_one_range_containing_dma_init_record(self):
        self.assertEqual(u32(self.image, 0x13A04), 0x226BC)
        self.assertRegex(self.startup, r"(?m)^\s*13ad2:.*movs\s+r0,\s*#0")
        self.assertRegex(self.startup, r"(?m)^\s*13ad6:.*bl\s+0x139a4")
        self.assertRegex(self.startup, r"(?m)^\s*13b34:.*movs\s+r0,\s*#1")
        self.assertRegex(self.startup, r"(?m)^\s*13b36:.*bl\s+0x139a4")
        self.assertRegex(self.startup, r"(?m)^\s*13b3a:.*movs\s+r0,\s*#2")
        self.assertRegex(self.startup, r"(?m)^\s*13b3e:.*bl\s+0x139a4")

        boundaries = [u32(self.image, 0x226BC + 4 * index) for index in range(6)]
        self.assertEqual(boundaries, [0x1DFD0, 0x1DFD0, 0x1E038, 0x1E040, 0x1E1B0, 0x1E1E8])
        phase_one_start, phase_one_end = boundaries[1:3]
        self.assertEqual((phase_one_start, phase_one_end), (0x1DFD0, 0x1E038))
        self.assertTrue(phase_one_start <= 0x1E008 and 0x1E010 <= phase_one_end)
        self.assertEqual((u32(self.image, 0x1E008), u32(self.image, 0x1E00C)), (0xD999, 0x1E218))

    def test_range_dispatch_forwards_record_object_to_selected_callback(self):
        self.assertRegex(self.range_dispatch, r"(?m)^\s*139a8:.*ldr\.w\s+r5,\s*\[r3,\s*r0,\s*lsl\s*#2\]")
        self.assertRegex(self.range_dispatch, r"(?m)^\s*139ae:.*ldr\.w\s+r6,\s*\[r3,\s*r0,\s*lsl\s*#2\]")
        self.assertRegex(self.range_dispatch, r"(?m)^\s*139b8:.*ldrd\s+r3,\s*r4,\s*\[r5\]")
        self.assertRegex(self.range_dispatch, r"(?m)^\s*139d2:.*mov\s+r0,\s*r4")
        self.assertRegex(self.range_dispatch, r"(?m)^\s*139d4:.*blx\s+r3")

    def test_init_callback_loads_dma0_base_from_device_config_and_calls_dma_init(self):
        self.assertRegex(self.dma_init_callback, r"(?m)^\s*d99e:.*ldr\s+r4,\s*\[r0,\s*#4\]")
        self.assertRegex(self.dma_init_callback, r"(?m)^\s*d9b6:.*ldr\s+r3,\s*\[r0,\s*#4\]")
        self.assertRegex(self.dma_init_callback, r"(?m)^\s*d9b8:.*ldr\s+r0,\s*\[r3,\s*#0\]")
        self.assertRegex(self.dma_init_callback, r"(?m)^\s*d9ba:.*bl\s+0x1007c")
        self.assertEqual(u32(self.image, 0x1E21C), 0x223D8)
        self.assertEqual(u32(self.image, 0x223D8), 0x40082000)

    def test_device_api_exposes_configure_method_without_direct_call_evidence(self):
        self.assertEqual(u32(self.image, 0x1E220), 0x223EC)
        self.assertEqual(
            [u32(self.image, address) for address in range(0x223EC, 0x22400, 4)],
            [0xDAE5, 0xDA4D, 0x18D8F, 0x18D0F, 0],
        )
        with MANIFEST.open(newline="") as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        found = []
        for row in rows:
            start = int(row["address"], 0)
            end = start + int(row["size_bytes"])
            if end <= start:
                continue
            listing = disassemble(start, end)
            for line in listing.splitlines():
                if re.search(r"\b(?:bl|blx|b\.w|b\.n|b)\s+0xdae4\b", line, re.I):
                    found.append((row["address"], row["name"], line.strip()))
        self.assertEqual(found, [])
        # This is a bounded direct-transfer check; it cannot rule out a call
        # through the function pointer stored at 0x223ec.

    def test_irq_vector_slots_are_not_init_phase_records_and_slot_zero_handler_is_fatal(self):
        irq_words = [u32(self.image, address) for address in range(0x24E80, 0x24E90, 4)]
        self.assertEqual(irq_words, [0, 0x1801D, 0x1E218, 0x18DCF])
        self.assertEqual(tuple(irq_words[:2]), (0, 0x1801D))
        self.assertEqual(tuple(irq_words[2:]), (0x1E218, 0x18DCF))

        ranges = [
            (u32(self.image, 0x226BC + i * 4), u32(self.image, 0x226BC + (i + 1) * 4))
            for i in range(5)
        ]
        self.assertTrue(all(start <= end for start, end in ranges))
        self.assertFalse(any(start <= 0x24E80 < end for start, end in ranges))
        self.assertRegex(self.fatal_wrapper, r"(?m)^\s*18008:.*b\.w\s+0x13974")
        self.assertRegex(self.fatal_wrapper, r"(?m)^\s*1801c:.*movs\s+r1,\s*#0")
        self.assertRegex(self.fatal_wrapper, r"(?m)^\s*1801e:.*movs\s+r0,\s*#1")
        self.assertRegex(self.fatal_wrapper, r"(?m)^\s*18020:.*b\.w\s+0x18008")
        # The words are two {argument, handler} IRQ slots, not one three-field
        # initialization record. Slot 1 is consumed by the DMA0 vector path.


if __name__ == "__main__":
    unittest.main()
