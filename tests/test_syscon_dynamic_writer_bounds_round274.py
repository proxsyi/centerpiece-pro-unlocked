import csv
import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
SDK = ROOT / "keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SYSCON_BASE = 0x40000000
INPUTMUX_REQ_ENA_SET = 0x40006748

# Each row pins the manifest extent/hash and the selected scaled-offset store.
# The halfword-derived high byte is bounded to 0..255 before this address math.
STORES = {
    0x1007C: (
        0x100BC, "DMA_Init",
        "9b3d3a05a20b2b5842de3d2c260e3da2264fab5f1ffc07bf3bb389f751262b45",
        0x1008A, 0x10094, 0x1009C, 0x88, "r0", "r1",
    ),
    0x100C8: (
        0x100F2, "DMA_Deinit",
        "3e62f55d97f7fe1fe11fcce94c9c28166333329ee4b1a6db764982c572f72a13",
        0x100DA, 0x100E4, 0x100EC, 0x90, "r0", "r1",
    ),
    0x102EC: (
        0x10310, "enable_clock_bit_and_reset_peripheral_by_index",
        "7419822b1d2e100cf7cdd4d9e1ff8d175d92ed811ba8f33cc675fe2279ece4ef",
        0x102F0, 0x102FA, 0x10302, 0x88, "r1", "r0",
    ),
    0x10790: (
        0x10804, "FLEXCOMM_Init",
        "ef04d68ee8df053a188c22b4c148d6a482004e688be81654747d9cc6de8da810",
        0x1079E, 0x107A8, 0x107B0, 0x88, "r0", "r1",
    ),
    0xBA14: (
        0xBA5A, "enable_clock_reset_peripheral_and_configure_descriptor_by_region",
        "53f8e8e5f8f19848df0fb543d68454d2c0491f02b3b911b661bd1932c5d04ed1",
        0xBA22, 0xBA2C, 0xBA34, 0x88, "r0", "r1",
    ),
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


def instruction_rows(listing):
    rows = {}
    pattern = re.compile(
        r"\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+)+"
        r"([a-z][a-z0-9.]*)\s*(.*)"
    )
    for line in listing.splitlines():
        match = pattern.match(line)
        if match:
            rows[int(match.group(1), 16)] = (
                match.group(2).lower(),
                match.group(3).strip().lower(),
            )
    return rows


class SysconDynamicWriterBoundsRound274Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.listings = {
            start: instruction_rows(objdump(start, values[0]))
            for start, values in STORES.items()
        }

    def test_candidate_image_and_five_manifest_extents_are_pinned(self):
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            manifest = {int(row["address"], 16): row for row in csv.DictReader(handle)}

        for start, values in STORES.items():
            end, name, digest = values[:3]
            with self.subTest(function=name):
                row = manifest[start]
                self.assertEqual(
                    (start + int(row["size_bytes"]), row["name"], row["decompile_status"]),
                    (end, name, "ok"),
                )
                self.assertEqual(
                    hashlib.sha256(self.image[start:end]).hexdigest(), digest
                )

    def test_halfword_derived_scaled_stores_cannot_reach_inputmux_request_enable(self):
        common = (SDK / "cmsis/LPC5526_COMMON.h").read_text()
        inputmux = (SDK / "cmsis/periph/PERI_INPUTMUX.h").read_text()
        self.assertRegex(common, r"#define SYSCON_BASE_NS\s+\(0x40000000u\)")
        self.assertRegex(common, r"#define INPUTMUX_BASE_NS\s+\(0x40006000u\)")
        self.assertRegex(inputmux, r"DMA0_REQ_ENA_SET;[^\n]*offset: 0x748")
        self.assertEqual(INPUTMUX_REQ_ENA_SET, 0x40006000 + 0x748)

        for start, values in STORES.items():
            end, name, _digest, load, add, store, addend, table_index, value_reg = values
            rows = self.listings[start]
            with self.subTest(function=name):
                load_mnemonic, load_operands = rows[load]
                self.assertEqual(load_mnemonic, "ldrh.w")
                self.assertRegex(load_operands, rf"\br3, \[r3, {table_index}, lsl #1\]")
                self.assertEqual(rows[load + 4], ("lsrs", "r2, r3, #8"))
                self.assertEqual(rows[add][0], "add.w")
                self.assertTrue(rows[add][1].startswith(f"r3, r2, #{addend}"))
                self.assertEqual(rows[add + 4][0], "mov.w")
                self.assertTrue(rows[add + 4][1].startswith("r2, #1073741824"))
                self.assertEqual(
                    rows[store],
                    ("str.w", f"{value_reg}, [r2, r3, lsl #2]"),
                )

                # LDRH bounds the source to 0..65535; LSRS #8 therefore
                # yields 0..255. The destination is SYSCON_BASE + 4*(index+C).
                low = SYSCON_BASE + 4 * addend
                high = SYSCON_BASE + 4 * (addend + 0xFF)
                expected = {
                    0x88: (0x40000220, 0x4000061C),
                    0x90: (0x40000240, 0x4000063C),
                }[addend]
                self.assertEqual((low, high), expected)
                self.assertLess(high, INPUTMUX_REQ_ENA_SET)
                self.assertFalse(low <= INPUTMUX_REQ_ENA_SET <= high)

        self.assertEqual(
            {values[6] for values in STORES.values()},
            {0x88, 0x90},
        )
