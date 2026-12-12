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


def c_string(image, address):
    return image[address:].split(b"\0", 1)[0]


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


class DmaDeviceLookupBoundaryRound254Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.whole_image = disassemble(0, len(cls.image))
        cls.binding = disassemble(0x13920, 0x1396C)
        cls.hid_lookup = disassemble(0x7E7C, 0x7E84)
        cls.ext_power_lookup_a = disassemble(0x81E4, 0x81EC)
        cls.ext_power_lookup_b = disassemble(0x823C, 0x8244)

    def test_device_lookup_registry_uses_twenty_four_byte_records_and_contains_dma_object(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        self.assertEqual((u32(self.image, 0x1396C), u32(self.image, 0x13970)), (0x1E1E8, 0x1E620))
        self.assertRegex(self.binding, r"(?m)^\s*1392a:.*ldr\s+r4, \[pc, #64\]")
        self.assertRegex(self.binding, r"(?m)^\s*1392c:.*ldr\s+r6, \[pc, #64\]")
        self.assertRegex(self.binding, r"(?m)^\s*1392e:.*cmp\s+r4, r6")
        self.assertRegex(self.binding, r"(?m)^\s*13930:.*bcc\.n\s+0x1393e")
        registry_start, registry_end = 0x1E1E8, 0x1E620
        self.assertEqual((registry_end - registry_start) % 24, 0)
        self.assertRegex(self.binding, r"(?m)^\s*1394c:.*adds\s+r4,\s*#24")
        self.assertRegex(self.binding, r"(?m)^\s*1394e:.*b\.n\s+0x1392e")

        dma_object = 0x1E218
        self.assertTrue(registry_start <= dma_object and dma_object + 24 <= registry_end)
        self.assertEqual((dma_object - registry_start) // 24, 2)
        name_pointer = u32(self.image, dma_object)
        self.assertEqual(name_pointer, 0x23AFF)
        self.assertEqual(c_string(self.image, name_pointer), b"dma-controller@82000")
        self.assertEqual(u32(self.image, dma_object + 4), 0x223D8)
        self.assertEqual(u32(self.image, dma_object + 8), 0x223EC)
        self.assertEqual(u32(self.image, 0x223EC), 0xDAE5)

    def test_direct_device_lookup_call_decodings_request_hid_or_external_power_not_dma(self):
        call_sites = []
        pattern = re.compile(r"^\s*([0-9a-f]+):.*\bbl(?:\.w)?\s+0x([0-9a-f]+)\b", re.I)
        for line in self.whole_image.splitlines():
            match = pattern.match(line)
            if match and int(match.group(2), 16) == 0x13920:
                call_sites.append(int(match.group(1), 16))
        self.assertEqual(call_sites, [0x7E80, 0x81E6, 0x823E])

        literal_words = {
            0x7EAC: (0x236FB, b"HID_0"),
            0x822C: (0x237F2, b"EXT_POWER"),
            0x826C: (0x237F2, b"EXT_POWER"),
        }
        for literal_address, (string_address, expected_name) in literal_words.items():
            with self.subTest(literal=hex(literal_address)):
                self.assertEqual(u32(self.image, literal_address), string_address)
                self.assertEqual(c_string(self.image, string_address), expected_name)

        self.assertRegex(self.hid_lookup, r"(?m)^\s*7e80:.*bl\s+0x13920")
        self.assertRegex(self.ext_power_lookup_a, r"(?m)^\s*81e6:.*bl\s+0x13920")
        self.assertRegex(self.ext_power_lookup_b, r"(?m)^\s*823e:.*bl\s+0x13920")
        with MANIFEST.open(newline="") as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        owners = {
            site: [
                row
                for row in rows
                if int(row["address"], 0) <= site < int(row["address"], 0) + int(row["size_bytes"])
            ]
            for site in call_sites
        }
        self.assertEqual(
            [(row["address"], row["name"]) for row in owners[0x7E80]],
            [("0x00007e7c", "bind_device_and_initialize_nested_fields")],
        )
        for site in (0x81E6, 0x823E):
            with self.subTest(call_site=hex(site)):
                self.assertEqual(owners[site], [])
                preceding_ends = [
                    int(row["address"], 0) + int(row["size_bytes"])
                    for row in rows
                    if int(row["address"], 0) + int(row["size_bytes"]) <= site
                ]
                following_starts = [
                    int(row["address"], 0)
                    for row in rows
                    if int(row["address"], 0) > site
                ]
                self.assertEqual((max(preceding_ends), min(following_starts)), (0x81B2, 0x827C))

        self.assertEqual(c_string(self.image, 0x23AFF), b"dma-controller@82000")
        # The two out-of-manifest direct decodings are leads, not validated
        # function callers. This lookup audit cannot exclude indirect/computed
        # access to the object or prove invocation of API slot 0x223ec[0].


    def test_lfs_iterator_dispatch_uses_api_slot_0x10_not_dma_configure_slot_zero(self):
        iterator = disassemble(0x1900E, 0x19024)
        self.assertRegex(iterator, r"(?m)^\s*19014:.*ldr\s+r3, \[r0, #8\]")
        self.assertRegex(iterator, r"(?m)^\s*1901c:.*ldr\s+r3, \[r3, #16\]")
        self.assertRegex(iterator, r"(?m)^\s*19022:.*blx\s+r3")

        call_sites = []
        pattern = re.compile(r"^\s*([0-9a-f]+):.*\bbl(?:\.w)?\s+0x([0-9a-f]+)\b", re.I)
        for line in self.whole_image.splitlines():
            match = pattern.match(line)
            if match and int(match.group(2), 16) == 0x1900E:
                call_sites.append(int(match.group(1), 16))
        self.assertEqual(call_sites, [0xCD16])

        selector = disassemble(0xA1F4, 0xA23C)
        self.assertRegex(selector, r"(?m)^\s*a1f8:.*mov\s+r5, r1")
        self.assertRegex(selector, r"(?m)^\s*a214:.*cmp\s+r6, r0")
        self.assertRegex(selector, r"(?m)^\s*a232:.*str\s+r4, \[r5, #0\]")

        registry_selection = disassemble(0xCC90, 0xCCCA)
        self.assertRegex(registry_selection, r"(?m)^\s*cc9c:.*mov\s+r5, r0")
        self.assertRegex(registry_selection, r"(?m)^\s*ccb0:.*ldr\s+r0, \[r5, #20\]")
        self.assertRegex(registry_selection, r"(?m)^\s*ccc2:.*add\.w\s+r1, r4, #236")
        self.assertRegex(registry_selection, r"(?m)^\s*ccc6:.*uxtb\s+r0, r0")
        self.assertRegex(registry_selection, r"(?m)^\s*ccc8:.*bl\s+0xa1f4")

        caller = disassemble(0xCD00, 0xCD20)
        self.assertRegex(caller, r"(?m)^\s*cd04:.*ldr\.w\s+r0, \[r4, #236\]")
        self.assertRegex(caller, r"(?m)^\s*cd0e:.*bl\s+0x17c2a")
        self.assertRegex(caller, r"(?m)^\s*cd12:.*ldr\s+r1, \[pc, #220\]")
        self.assertRegex(caller, r"(?m)^\s*cd14:.*add\s+r2, sp, #8")
        self.assertRegex(caller, r"(?m)^\s*cd16:.*bl\s+0x1900e")
        self.assertEqual(self.image[0x17C2A:0x17C2E], bytes.fromhex("c0 68 70 47"))
        with MANIFEST.open(newline="") as manifest_file:
            rows = list(csv.DictReader(manifest_file))
        owners = [
            row
            for row in rows
            if int(row["address"], 0) <= 0xCD16 < int(row["address"], 0) + int(row["size_bytes"])
        ]
        self.assertEqual(
            [(row["address"], row["name"]) for row in owners],
            [("0x0000cc90", "lfs_storage_mount_or_format")],
        )

        dma_api = u32(self.image, 0x1E218 + 8)
        self.assertEqual(dma_api, 0x223EC)
        self.assertEqual(u32(self.image, dma_api), 0xDAE5)
        self.assertEqual(u32(self.image, dma_api + 0x10), 0)
        # This observed dispatcher selects API slot +0x10, not slot 0. Its
        # dynamic LFS registry object is unresolved; do not infer it is DMA.


if __name__ == "__main__":
    unittest.main()
