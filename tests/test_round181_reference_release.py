import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"


def objdump(start, stop):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
        f"--start-address={start:#x}", f"--stop-address={stop:#x}",
        str(FIRMWARE),
    ]
    return subprocess.check_output(command, text=True)


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return {int(r["address"], 16): r for r in __import__("csv").DictReader(handle)}


class Round181ReferenceReleaseTests(unittest.TestCase):
    def test_9fc8_renamed_body_unchanged(self):
        raw = objdump(0x9FC8, 0xA056)
        self.assertIn("bl\t0x17ae8", raw)  # atomic_load_word_and_test_bit
        self.assertIn("pop\t{r3, r4, r5, r6, r7, pc}", raw)
        rows = manifest_rows()
        self.assertEqual(rows[0x9FC8]["name"], "release_reference_and_run_callback_or_schedule_work")
        self.assertEqual(int(rows[0x9FC8]["size_bytes"]), 142)

    def test_a05c_boundary_fix_and_recursive_arg(self):
        # Real extent includes the sem-take-failure tail block that the
        # old 234-byte claim cut off.
        raw = objdump(0xA05C, 0xA156)
        self.assertIn("bl\t0xa05c", raw)  # genuine recursion, confirmed by raw
        self.assertIn("mvn.w\tr4, #10", raw)
        rows = manifest_rows()
        self.assertEqual(
            rows[0xA05C]["name"],
            "release_reference_chain_recursively_and_run_callback_or_schedule_work",
        )
        self.assertEqual(int(rows[0xA05C]["size_bytes"]), 250)
        text = (ROOT / "src/module_0000a000_0000bfff.c").read_text()
        start = text.index(
            "release_reference_chain_recursively_and_run_callback_or_schedule_work(int param_1)"
        )
        body = text[start:start + 3000]
        # The recursive call must pass the real argument (puVar4[0x18]),
        # not a dropped/empty call.
        self.assertIn(
            "release_reference_chain_recursively_and_run_callback_or_schedule_work(puVar4[0x18])",
            body,
        )
        self.assertNotIn("halt_baddata", body)

    def test_a05c_has_external_caller_in_cataloged_758c(self):
        raw = subprocess.check_output(
            ["arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
             "-M", "force-thumb", "--adjust-vma=0", str(FIRMWARE)],
            text=True,
        )
        hits = [l for l in raw.splitlines() if "bl\t0xa05c" in l]
        # One recursive self-call plus the verified external call at 0x75d0.
        self.assertEqual(len(hits), 2)
        rows = manifest_rows()
        self.assertEqual(
            rows[0x758C]["name"], "replace_global_pointer_0x20006548_with_0x20878"
        )
        self.assertEqual(int(rows[0x758C]["size_bytes"]), 110)
        entry = (ROOT / "src/module_00006000_00007fff.c").read_text()
        start = entry.index("address:  0x0000758c")
        end = entry.index("address:  0x0000760c", start)
        self.assertIn(
            "release_reference_chain_recursively_and_run_callback_or_schedule_work((int)pvVar3)",
            entry[start:end],
        )

    def test_no_stale_fun_names_remain(self):
        for name, pat in (
            ("rpc_registry.c", "FUN_00009fc8"),
            ("module_0000a000_0000bfff.c", "FUN_0000a05c"),
        ):
            text = (ROOT / "src" / name).read_text()
            self.assertNotIn(pat, text)


if __name__ == "__main__":
    unittest.main()
