import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"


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


class CandidatePintselRound199Tests(unittest.TestCase):
    def test_candidate_entry_encodes_pintsel_offset_and_selector(self):
        entry = objdump(0xD140, 0xD1BA)
        # Address-anchored checks pin the allocation branch and mapping store.
        for pattern in (
            r"cmp\s+r0,\s*#64",
            r"bhi\.n\s+0xd1b4",
            r"ldrb\s+r4,\s*\[r2,\s*r0\]",
            r"d150:\s+2cff\s+cmp\s+r4,\s*#255",
            r"d152:\s+d10e\s+bne\.n\s+0xd172",
            r"mov\s+r7,\s*r0",
            r"movs\s+r4,\s*#0",
            r"d15e:\s+0640\s+lsls\s+r0,\s*r0,\s*#25",
            r"d160:\s+d505\s+bpl\.n\s+0xd16e",
            r"d162:\s+3401\s+adds\s+r4,\s*#1",
            r"d164:\s+2c08\s+cmp\s+r4,\s*#8",
            r"d166:\s+d1f7\s+bne\.n\s+0xd158",
            r"d16e:\s+b2e4\s+uxtb\s+r4,\s*r4",
            r"d170:\s+55d4\s+strb\s+r4,\s*\[r2,\s*r7\]",
            r"mov\s+r1,\s*r4",
            r"ldr\s+r0,\s*\[pc,\s*#44\]\s*@\s*\(0xd1c4\)",
            r"add\.w\s+r2,\s*r7,\s*#201326592\s*@\s*0xc000000",
            r"bl\s+0x1ac06",
            r"bl\s+0x1ac14",
            r"bl\s+0x10384",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(entry, pattern)

        image = FIRMWARE.read_bytes()
        self.assertEqual(int.from_bytes(image[0xD1C4:0xD1C8], "little"), 0x40006000)

        writer = objdump(0x1AC06, 0x1AC14)
        for pattern in (
            r"ubfx\s+r3,\s*r2,\s*#0,\s*#20",
            r"add\.w\s+r0,\s*r0,\s*r1,\s*lsl\s*#2",
            r"lsrs\s+r2,\s*r2,\s*#20",
            r"str\s+r3,\s*\[r0,\s*r2\]",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(writer, pattern)

        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(common, r"#define INPUTMUX_BASE_NS\s+\(0x40006000u\)")
        self.assertIn("#define INPUTMUX_PINTSEL_COUNT                    8u", inputmux)
        self.assertRegex(
            inputmux,
            r"PINTSEL\[INPUTMUX_PINTSEL_COUNT\].*array offset: 0xC0, array step: 0x4",
        )
        self.assertRegex(inputmux, r"#define INPUTMUX_PINTSEL_INTPIN_MASK\s+\(0x7FU\)")

        # This validates the allocation range; existing-map table contents and
        # all other writers to that table remain unverified.
        for slot in range(8):
            for selector in range(65):
                encoded = selector + 0x0C000000
                byte_offset = encoded >> 20
                payload = encoded & 0x000FFFFF
                address = 0x40006000 + 4 * slot + byte_offset
                self.assertEqual(byte_offset, 0xC0)
                self.assertEqual(payload, selector)
                self.assertEqual(address, 0x400060C0 + 4 * slot)

    def test_candidate_fill_call_covers_64_bytes_but_selector_64_reads_next_byte(self):
        # The raw call is in an unverified enclosing-code boundary; characterize
        # its fixed operands without claiming the path is reachable.
        init = objdump(0xD0F2, 0xD108)
        for pattern in (
            r"d0fa:\s+2240\s+movs\s+r2,\s*#64",
            r"d0fc:\s+21ff\s+movs\s+r1,\s*#255",
            r"d0fe:\s+4802\s+ldr\s+r0,\s*\[pc,\s*#8\]\s+@\s*\(0xd108\)",
            r"d100:\s+f010 fee9\s+bl\s+0x1ded6",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(init, pattern)

        image = FIRMWARE.read_bytes()
        mapping_base = int.from_bytes(image[0xD108:0xD10C], "little")
        entry_table_base = int.from_bytes(image[0xD1BC:0xD1C0], "little")
        self.assertEqual(mapping_base, 0x20009C1A)
        self.assertEqual(entry_table_base, mapping_base)

        fill = objdump(0x1DED6, 0x1DEE6)
        for pattern in (
            r"add\s+r2,\s*r0",
            r"mov\s+r3,\s*r0",
            r"cmp\s+r3,\s*r2",
            r"bne\.n\s+0x1dee0",
            r"bx\s+lr",
            r"strb\.w\s+r1,\s*\[r3\],\s*#1",
            r"b\.n\s+0x1deda",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(fill, pattern)

        entry = objdump(0xD140, 0xD1BA)
        self.assertRegex(entry, r"cmp\s+r0,\s*#64")
        self.assertRegex(entry, r"bhi\.n\s+0xd1b4")
        self.assertRegex(entry, r"ldr\s+r2,\s*\[pc,\s*#112\]\s+@\s*\(0xd1bc\)")
        self.assertRegex(entry, r"ldrb\s+r4,\s*\[r2,\s*r0\]")

        disable = objdump(0xD1C8, 0xD1F2)
        self.assertRegex(disable, r"cmp\s+r0,\s*#64")
        self.assertRegex(disable, r"bhi\.n\s+0xd1f0")
        self.assertRegex(disable, r"ldr\s+r3,\s*\[pc,\s*#36\]\s+@\s*\(0xd1f4\)")
        self.assertRegex(disable, r"ldrb\s+r1,\s*\[r3,\s*r0\]")

        image = FIRMWARE.read_bytes()
        disable_table_base = int.from_bytes(image[0xD1F4:0xD1F8], "little")
        self.assertEqual(disable_table_base, mapping_base)

        update = objdump(0xD1FC, 0xD21E)
        for pattern in (
            r"cmp\s+r0,\s*#64",
            r"bhi\.n\s+0xd21a",
            r"ldr\s+r3,\s*\[pc,\s*#28\]\s+@\s+\(0xd220\)",
            r"ldrb\s+r3,\s*\[r3,\s*r0\]",
            r"cmp\s+r3,\s*#255",
            r"beq\.n\s+0xd21a",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(update, pattern)
        update_table_base = int.from_bytes(image[0xD220:0xD224], "little")
        self.assertEqual(update_table_base, mapping_base)

        # The fill covers [base, base+64); selector 64 reads base+64.
        fill_length = 64
        largest_accepted_selector = 64
        fill_exclusive_end = mapping_base + fill_length
        selector_64_address = mapping_base + largest_accepted_selector
        self.assertEqual(selector_64_address, fill_exclusive_end)

    def test_candidate_reset_zero_range_covers_selector_64_entry(self):
        image = FIRMWARE.read_bytes()
        reset_vector = int.from_bytes(image[4:8], "little")
        self.assertEqual(reset_vector, 0x0000BE8D)
        reset = objdump(0xBE8C, 0xBEB6)
        self.assertRegex(reset, r"beb2:\s+f000 f8c5\s+bl\s+0xc040")

        startup = objdump(0xC040, 0xC092)
        self.assertRegex(startup, r"c082:\s+f007 fcdb\s+bl\s+0x13a3c")
        self.assertRegex(startup, r"c086:\s+f008 fca7\s+bl\s+0x149d8")

        clear = objdump(0x13A3C, 0x13A4C)
        for pattern in (
            r"ldr\s+r0,\s*\[pc,\s*#12\]\s+@\s+\(0x13a4c\)",
            r"ldr\s+r2,\s*\[pc,\s*#12\]\s+@\s+\(0x13a50\)",
            r"movs\s+r1,\s*#0",
            r"subs\s+r2,\s*r2,\s*r0",
            r"bl\s+0x1d24e",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(clear, pattern)

        thunk = objdump(0x1D24E, 0x1D252)
        self.assertRegex(thunk, r"b\.w\s+0x1ded6")

        zero_start = int.from_bytes(image[0x13A4C:0x13A50], "little")
        zero_end = int.from_bytes(image[0x13A50:0x13A54], "little")
        mapping_base = int.from_bytes(image[0xD108:0xD10C], "little")
        selector_64_address = mapping_base + 64
        self.assertEqual(mapping_base, 0x20009C1A)
        self.assertEqual(selector_64_address, 0x20009C5A)
        self.assertEqual(zero_start, 0x20001A00)
        self.assertEqual(zero_end, 0x20009C94)
        self.assertLessEqual(zero_start, mapping_base)
        self.assertLess(selector_64_address, zero_end)

        data_copy = objdump(0x149D8, 0x149E6)
        for pattern in (
            r"ldr\s+r0,\s*\[pc,\s*#24\]\s+@\s+\(0x149f4\)",
            r"ldr\s+r2,\s*\[pc,\s*#24\]\s+@\s+\(0x149f8\)",
            r"ldr\s+r1,\s*\[pc,\s*#28\]\s+@\s+\(0x149fc\)",
            r"bl\s+0x1d252",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(data_copy, pattern)
        data_start = int.from_bytes(image[0x149F4:0x149F8], "little")
        data_end = int.from_bytes(image[0x149F8:0x149FC], "little")
        self.assertEqual((data_start, data_end), (0x20000000, 0x20001900))
        self.assertFalse(data_start <= selector_64_address < data_end)

    def test_adjacent_helper_is_fixed_syscon_ahbclkctrl_clear_store(self):
        helper = objdump(0x1AC14, 0x1AC22)
        self.assertRegex(helper, r"mov\.w\s+r3,\s*#1073741824\s*@\s*0x40000000")
        self.assertRegex(helper, r"mov\.w\s+r2,\s*#2048\s*@\s*0x800")
        self.assertRegex(helper, r"str\.w\s+r2,\s*\[r3,\s*#576\]\s*@\s*0x240")
        self.assertRegex(helper, r"bx\s+lr")

        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        syscon = (SDK / "cmsis/periph/PERI_SYSCON.h").read_text()
        self.assertRegex(common, r"#define SYSCON_BASE_NS\s+\(0x40000000u\)")
        self.assertRegex(
            syscon,
            r"AHBCLKCTRLCLR\[SYSCON_AHBCLKCTRLCLR_COUNT\].*array offset: 0x240, array step: 0x4",
        )
        self.assertEqual(0x40000000 + 0x240, 0x40000240)


if __name__ == "__main__":
    unittest.main()
