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
