import csv
import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ADDRESS = 0x1D248
NEW_NAME = "invoke_arch_system_halt_noreturn"


class HaltWrapperRound141Tests(unittest.TestCase):
    def test_manifest_names_exact_six_byte_halt_wrapper(self):
        with (ROOT / "MANIFEST.csv").open(newline="") as f:
            rows = list(csv.DictReader(f))
        row = next(r for r in rows if int(r["address"], 16) == ADDRESS)
        self.assertEqual(row["name"], NEW_NAME)
        self.assertEqual(int(row["size_bytes"]), 6)

    def test_raw_thumb_bytes_call_the_nonreturning_halt_entry(self):
        firmware = (ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin").read_bytes()
        self.assertEqual(firmware[ADDRESS : ADDRESS + 6], bytes.fromhex("08 b5 ff f7 f4 ff"))
        self.assertEqual(int.from_bytes(firmware[0x1D24A:0x1D24E], "little"), 0xFFF4F7FF)

    def test_full_image_has_one_direct_caller_with_cataloged_containment(self):
        import subprocess

        firmware = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
        disassembly = subprocess.check_output(
            [
                "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
                "-M", "force-thumb", "--adjust-vma=0", str(firmware),
            ],
            text=True,
            errors="replace",
        )
        sites = [
            int(m.group(1), 16)
            for m in re.finditer(r"(?m)^\s*([0-9a-fA-F]+):.*\bbl(?:\.w)?\s+0x1d248\b", disassembly)
        ]
        self.assertEqual(sites, [0x1398A])
        with (ROOT / "MANIFEST.csv").open(newline="") as f:
            rows = list(csv.DictReader(f))
        callers = [
            r for r in rows
            if int(r["address"], 16) <= sites[0] < int(r["address"], 16) + int(r["size_bytes"])
        ]
        self.assertEqual(len(callers), 1)
        self.assertEqual(int(callers[0]["address"], 16), 0x13974)

    def test_source_replaces_the_false_pointer_copy_tail(self):
        source = (ROOT / "src/module_0001c000_0001dfff.c").read_text()
        match = re.search(r"(?m)^void invoke_arch_system_halt_noreturn\(void\)\s*\{.*?^\}", source, re.S)
        if match is None:
            self.fail("raw-model function not found")
        body = match.group(0)
        self.assertRegex(body, r"arch_system_halt\(\)")
        self.assertNotIn("extraout_r2", body)
        self.assertNotIn("puVar1", body)

    def test_all_source_references_use_the_verified_wrapper_name(self):
        paths = list((ROOT / "src").rglob("*.c"))
        stale = [p.name for p in paths if re.search(r"\bFUN_0001d248\b", p.read_text())]
        self.assertEqual(stale, [])
        sources = "\n".join(p.read_text() for p in paths)
        self.assertEqual(len(re.findall(rf"\b{NEW_NAME}\s*\(\s*\)", sources)), 2)


if __name__ == "__main__":
    unittest.main()
