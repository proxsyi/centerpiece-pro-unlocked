import csv
import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"

EXPECTED_MMIO_BASE_LOADS = {
    0x31F4: (0x326C, 0x40006000),
    0x567A: (0x56B8, 0x40009000),
    0x56BC: (0x56D8, 0x40009000),
    0x56DC: (0x56E8, 0x40009000),
    0x6196: (0x63AC, 0x40006000),
    0x61A0: (0x63AC, 0x40006000),
    0x61AA: (0x63AC, 0x40006000),
    0xB9B8: (0xB9F4, 0x40008000),
    0xD18A: (0xD1C4, 0x40006000),
    0xD196: (0xD1C4, 0x40006000),
    0xD19C: (0xD1C4, 0x40006000),
    0xD9BE: (0xD9E4, 0x40006000),
    0xDD4E: (0xDEB0, 0x40006000),
    0xDD5C: (0xDEB0, 0x40006000),
}

PERIPHERAL_EXTENTS = {
    0x5674: (0x56B8, "attach_clock_then_configure_peripheral_descriptor", "ok"),
    0x56BC: (0x56D8, "set_then_clear_bit1_and_set_bit0_at_offset4", "ok"),
    0x56DC: (0x56E8, "clear_bit0_in_u32_at_0x40009004", "ok"),
    0xB9B8: (0xB9F4, "classify_address_region_by_fixed_offsets", "ok"),
    0xBA14: (0xBA5A, "enable_clock_reset_peripheral_and_configure_descriptor_by_region", "ok"),
    0xBAD0: (0xBB62, "pack_channel_config_bits_and_enable_irq_if_region_valid", "ok"),
}


def objdump(start, stop):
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


class PeripheralBaseLiteralCrosswalkRound221Tests(unittest.TestCase):
    """Candidate forced-Thumb literal-load decodings, not a complete writer census."""

    def test_mmio_base_literal_load_census_is_hash_and_pool_pinned(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        full = objdump(0, len(image))
        loads = {}
        for line in full.splitlines():
            match = re.match(
                r"\s*([0-9a-fA-F]+):.*\bldr(?:\.w)?\s+r\d+,\s*"
                r"\[pc,.*@\s*\(0x([0-9a-fA-F]+)\)",
                line,
            )
            if not match:
                continue
            address, pool = (int(value, 16) for value in match.groups())
            if pool + 4 > len(image):
                continue
            value = struct.unpack_from("<I", image, pool)[0]
            if 0x40000000 <= value < 0x40010000:
                loads[address] = (pool, value)
        self.assertEqual(loads, EXPECTED_MMIO_BASE_LOADS)

        expected_pool_words = {
            0x326C: 0x40006000,
            0x56B8: 0x40009000,
            0x56D8: 0x40009000,
            0x56E8: 0x40009000,
            0x63AC: 0x40006000,
            0xB9F4: 0x40008000,
            0xD1C4: 0x40006000,
            0xD9E4: 0x40006000,
            0xDEB0: 0x40006000,
        }
        for pool, value in expected_pool_words.items():
            with self.subTest(pool=hex(pool)):
                self.assertEqual(struct.unpack_from("<I", image, pool)[0], value)

    def test_non_inputmux_base_uses_are_bounded_to_ctimer_paths(self):
        with (ROOT / "MANIFEST.csv").open(newline="", encoding="utf-8") as handle:
            rows = {int(row["address"], 16): row for row in csv.DictReader(handle)}
        for address, (end, name, status) in PERIPHERAL_EXTENTS.items():
            row = rows[address]
            self.assertEqual(
                (address + int(row["size_bytes"]), row["name"], row["decompile_status"]),
                (end, name, status),
            )

        attach = objdump(0x5674, 0x56B8)
        for instruction in (
            r"567a:.*ldr\s+r5,.*\(0x56b8\)",
            r"568a:.*mov\s+r0,\s*r5",
            r"568e:.*bl\s+0xba14",
            r"56a0:.*mov\s+r0,\s*r5",
            r"56b0:.*bl\s+0xbad0",
        ):
            with self.subTest(instruction=instruction):
                self.assertRegex(attach, instruction)

        set_clear = objdump(0x56BC, 0x56D8)
        for instruction in (
            r"56be:.*ldr\s+r2,\s*\[r3,\s*#4\]",
            r"56c4:.*str\s+r2,\s*\[r3,\s*#4\]",
            r"56cc:.*str\s+r2,\s*\[r3,\s*#4\]",
            r"56d4:.*str\s+r2,\s*\[r3,\s*#4\]",
        ):
            with self.subTest(instruction=instruction):
                self.assertRegex(set_clear, instruction)
        clear_bit = objdump(0x56DC, 0x56E8)
        self.assertRegex(clear_bit, r"56e4:.*str\s+r3,\s*\[r2,\s*#4\]")

        classify = objdump(0xB9B8, 0xB9F4)
        for instruction in (
            r"b9b8:.*ldr\s+r3,.*\(0xb9f4\)",
            r"b9ba:.*cmp\s+r0,\s*r3",
            r"b9be:.*add\.w\s+r3,\s*r3,\s*#4096",
            r"b9c6:.*add\.w\s+r3,\s*r3,\s*#126976",
            r"b9dc:.*ite\s+ne",
            r"b9e2:.*bx\s+lr",
        ):
            with self.subTest(instruction=instruction):
                self.assertRegex(classify, instruction)
        self.assertNotRegex(classify, r"\bstr(?:b|h|\.w)?\s")

        clock_config = objdump(0xBA14, 0xBA5A)
        peripheral_config = objdump(0xBAD0, 0xBB62)
        self.assertRegex(clock_config, r"ba16:.*mov\s+r5,\s*r0")
        self.assertRegex(clock_config, r"ba52:.*str\s+r3,\s*\[r5,\s*#112\]")
        self.assertRegex(clock_config, r"ba56:.*str\s+r3,\s*\[r5,\s*#12\]")
        self.assertRegex(peripheral_config, r"bb08:.*str\s+r3,\s*\[r0,\s*#20\]")
        self.assertRegex(peripheral_config, r"bb2a:.*str\s+r3,\s*\[r0,\s*#60\]")
        self.assertRegex(peripheral_config, r"bb30:.*str\.w\s+r3,\s*\[r0,\s*r1,\s*lsl\s*#2\]")

        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        self.assertRegex(common, r"#define CTIMER0_BASE_NS\s+\(0x40008000u\)")
        self.assertRegex(common, r"#define CTIMER1_BASE_NS\s+\(0x40009000u\)")


if __name__ == "__main__":
    unittest.main()
