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


def disassemble(start=0, stop=None):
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
    ]
    if start:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


def transfers_to(listing, target):
    transfer = re.compile(
        r"\b(bl(?:\.w)?|b\.(?:n|w))\s+0x0*([0-9a-f]+)\b", re.IGNORECASE
    )
    sites = []
    for line in listing.splitlines():
        address = re.match(r"\s*([0-9a-f]+):", line, re.IGNORECASE)
        instruction = transfer.search(line)
        if address and instruction and int(instruction.group(2), 16) == target:
            sites.append((int(address.group(1), 16), instruction.group(1).lower()))
    return sites


class SctimerInitCandidatePathsRound244Tests(unittest.TestCase):
    def test_candidate_kscan_path_reaches_sctimer_init_and_clears_table(self):
        image = FIRMWARE.read_bytes()
        self.assertEqual(len(image), 153296)
        self.assertEqual(hashlib.sha256(image).hexdigest(), IMAGE_SHA256)

        listing = disassemble()
        self.assertEqual(
            transfers_to(listing, 0x10408),
            [(0x6192, "bl"), (0x193FC, "bl")],
        )
        self.assertEqual(transfers_to(listing, 0x6154), [(0xEB30, "b.w")])
        self.assertEqual(
            transfers_to(listing, 0xEB14),
            [
                (0x3CCA, "bl"),
                (0x43FC, "bl"),
                (0x6E8C, "bl"),
                (0x6EC6, "bl"),
                (0x15BC0, "bl"),
            ],
        )
        self.assertEqual(transfers_to(listing, 0x193C6), [])

        with MANIFEST.open(newline="", encoding="utf-8") as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual(
            [(row["name"], int(row["size_bytes"]))
             for row in rows if int(row["address"], 16) == 0xEB14],
            [("kscan_adc_init", 36)],
        )
        expected_owners = {
            0x3CCA: "dispatch_command11_cal",
            0x43FC: "dispatch_command9",
            0x6E8C: "main",
            0x6EC6: "main",
        }
        for site, expected_name in expected_owners.items():
            with self.subTest(site=hex(site)):
                owners = [
                    row for row in rows
                    if int(row["address"], 16) <= site
                    < int(row["address"], 16) + int(row["size_bytes"])
                ]
                self.assertEqual([row["name"] for row in owners], [expected_name])
        self.assertEqual(
            [
                row for row in rows
                if int(row["address"], 16) <= 0x15BC0
                < int(row["address"], 16) + int(row["size_bytes"])
            ],
            [],
        )

        kscan = disassemble(0xEB14, 0xEB38)
        for pattern in (
            r"eb16:\s+4b07\s+ldr\s+r3, \[pc, #28\].*@ \(0xeb34\)",
            r"eb18:\s+7a1a\s+ldrb\s+r2, \[r3, #8\]",
            r"eb1a:\s+b102\s+cbz\s+r2, 0xeb1e",
            r"eb1c:\s+bd08\s+pop\s+\{r3, pc\}",
            r"eb22:\s+811a\s+strh\s+r2, \[r3, #8\]",
            r"eb24:\s+f7f4 fb5c\s+bl\s+0x31e0",
            r"eb28:\s+f7f4 fbbe\s+bl\s+0x32a8",
            r"eb30:\s+f7f7 bb10\s+b\.w\s+0x6154",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(kscan, pattern)
        self.assertEqual(struct.unpack_from("<I", image, 0xEB34)[0], 0x20007808)

        kscan_config = disassemble(0x6154, 0x63CC)
        for pattern in (
            r"6186:\s+4c88\s+ldr\s+r4, \[pc, #544\].*@ \(0x63a8\)",
            r"6188:\s+a80b\s+add\s+r0, sp, #44",
            r"618a:\s+f014 fd54\s+bl\s+0x1ac36",
            r"618e:\s+a90b\s+add\s+r1, sp, #44",
            r"6190:\s+4620\s+mov\s+r0, r4",
            r"6192:\s+f00a f939\s+bl\s+0x10408",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(kscan_config, pattern)
        self.assertEqual(struct.unpack_from("<I", image, 0x63A8)[0], 0x40085000)

        init = disassemble(0x10408, 0x104A2)
        for pattern in (
            r"1045a:\s+b96b\s+cbnz\s+r3, 0x10478",
            r"10478:\s+79e3\s+ldrb\s+r3, \[r4, #7\]",
            r"1047c:\s+652b\s+str\s+r3, \[r5, #80\]",
            r"10480:\s+2240\s+movs\s+r2, #64",
            r"10486:\s+4621\s+mov\s+r1, r4",
            r"10494:\s+f00d fd1f\s+bl\s+0x1ded6",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(init, pattern)
        self.assertEqual(struct.unpack_from("<I", image, 0x104B4)[0], 0x200079F4)
        self.assertEqual(
            [offset for offset in range(len(image) - 3)
             if image.startswith(struct.pack("<I", 0x193C7), offset)],
            [0x1E168],
        )

        for pattern in (
            r"3cc4:\s+f00a ff60\s+bl\s+0xeb88",
            r"3cc8:\s+b908\s+cbnz\s+r0, 0x3cce",
            r"43f4:\s+f7ff fc0a\s+bl\s+0x3c0c",
            r"43f8:\s+2800\s+cmp\s+r0, #0",
            r"43fa:\s+d057\s+beq\.n\s+0x44ac",
            r"6e7e:\s+f7fc fedf\s+bl\s+0x3c40",
            r"6e82:\s+b178\s+cbz\s+r0, 0x6ea4",
            r"6ebe:\s+b120\s+cbz\s+r0, 0x6eca",
            r"6ec0:\s+f007 fe62\s+bl\s+0xeb88",
            r"6ec4:\s+b908\s+cbnz\s+r0, 0x6eca",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(listing, pattern)

        pwm_init = disassemble(0x193C6, 0x19438)
        for pattern in (
            r"193e8:\s+bb00\s+cbnz\s+r0, 0x1942c",
            r"193ea:\s+a801\s+add\s+r0, sp, #4",
            r"193ec:\s+f001 fc23\s+bl\s+0x1ac36",
            r"193f2:\s+a901\s+add\s+r1, sp, #4",
            r"193fa:\s+6828\s+ldr\s+r0, \[r5, #0\]",
            r"193fc:\s+f7f7 f804\s+bl\s+0x10408",
        ):
            with self.subTest(pattern=pattern):
                self.assertRegex(pwm_init, pattern)

        for address, name in ((0x6154, "configure_sctimer_channels_for_kscan_adc"),
                              (0x10408, "SCTIMER_Init"),
                              (0x193C6, "mcux_sctimer_pwm_init")):
            with self.subTest(address=hex(address)):
                row = next(row for row in rows if int(row["address"], 16) == address)
                self.assertEqual(row["name"], name)

        # The direct 0x15bc0 decoding is an unowned gap lead; the one word at
        # 0x1e168 is pointer-shaped data, not invocation proof.


if __name__ == "__main__":
    unittest.main()
