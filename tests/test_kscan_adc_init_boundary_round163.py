import csv
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"

GUARD_ADDRESS = 0xEB14
GUARD_END = 0xEB38
GUARD_NAME = "kscan_adc_init"
GUARD_OLD_SIZE = 624

WORKER_ADDRESS = 0x6154
WORKER_END = 0x63CC
WORKER_NAME = "configure_sctimer_channels_for_kscan_adc"

GUARD_CALL_SITES = [0x3CCA, 0x43FC, 0x6E8C, 0x6EC6, 0x15BC0]


def objdump(start=None, stop=None):
    command = [
        "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
        "-M", "force-thumb", "--adjust-vma=0",
    ]
    if start is not None:
        command.append(f"--start-address={start:#x}")
    if stop is not None:
        command.append(f"--stop-address={stop:#x}")
    command.append(str(FIRMWARE))
    return subprocess.check_output(command, text=True)


def bounded_entry(path, address):
    source = path.read_text()
    marker = f"address:  0x{address:08x}"
    start = source.index(marker)
    next_header = re.search(r"\* address:  +0x[0-9a-f]+", source[start + 1:])
    if next_header is None:
        return source[start:], source
    return source[start:start + 1 + next_header.start()], source


def manifest_rows():
    with (ROOT / "MANIFEST.csv").open(newline="") as handle:
        return list(csv.DictReader(handle))


class KscanAdcInitBoundaryRound163Tests(unittest.TestCase):
    def test_guard_raw_extent_ends_at_next_cataloged_entry(self):
        raw = objdump(GUARD_ADDRESS, GUARD_END)
        self.assertIn("ldrb\tr2, [r3, #8]", raw)
        self.assertIn("cbz\tr2, 0xeb1e", raw)
        self.assertIn("pop\t{r3, pc}", raw)
        self.assertIn("bl\t0x31e0", raw)
        self.assertIn("bl\t0x32a8", raw)
        self.assertIn("b.w\t0x6154", raw)
        # The literal pool word at 0xeb34 is the only thing before 0xeb38.
        image = FIRMWARE.read_bytes()
        self.assertEqual(image[0xEB34:0xEB38], (0x20007808).to_bytes(4, "little"))

    def test_worker_raw_extent_tailcalls_back_into_shared_epilogue(self):
        raw = objdump(WORKER_ADDRESS, WORKER_END)
        self.assertIn("stmdb\tsp!, {r4, r5, r6, r7, r8, r9, sl, fp, lr}", raw)
        self.assertIn("bl\t0xf884", raw)  # CLOCK_GetFreq
        self.assertIn("bl\t0x1ac36", raw)  # SCTIMER_GetDefaultConfig
        self.assertIn("bl\t0x10408", raw)  # SCTIMER_Init
        self.assertEqual(raw.count("bl\t0x104c4"), 2)  # SCTIMER_CreateAndScheduleEvent
        self.assertIn("b.n\t0x61d8", raw)  # final fallthrough branch back to shared exit
        self.assertIn("ldmia.w\tsp!, {r4, r5, r6, r7, r8, r9, sl, fp, pc}", raw)

    def test_no_direct_callers_reach_the_worker_only_the_guard_tailcalls_it(self):
        raw = objdump()
        worker_sites = re.findall(
            rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{WORKER_ADDRESS:x}\b", raw, re.M,
        )
        self.assertEqual(worker_sites, [])

        guard_sites = sorted(
            int(site, 16)
            for site in re.findall(
                rf"^\s*([0-9a-f]+):.*\bbl(?:\.w|\.n)?\s+0x{GUARD_ADDRESS:x}\b", raw, re.M,
            )
        )
        self.assertEqual(guard_sites, GUARD_CALL_SITES)

    def test_manifest_boundaries_corrected_and_new_entry_added(self):
        rows = sorted(manifest_rows(), key=lambda row: int(row["address"], 16))
        by_addr = {int(row["address"], 16): row for row in rows}

        self.assertEqual(
            (by_addr[GUARD_ADDRESS]["name"], int(by_addr[GUARD_ADDRESS]["size_bytes"])),
            (GUARD_NAME, GUARD_END - GUARD_ADDRESS),
        )
        self.assertNotEqual(int(by_addr[GUARD_ADDRESS]["size_bytes"]), GUARD_OLD_SIZE)

        self.assertIn(WORKER_ADDRESS, by_addr)
        self.assertEqual(
            (by_addr[WORKER_ADDRESS]["name"], int(by_addr[WORKER_ADDRESS]["size_bytes"])),
            (WORKER_NAME, WORKER_END - WORKER_ADDRESS),
        )

        # The corrected guard extent must no longer overlap its former neighbors.
        self.assertIn(0xEB38, by_addr)
        self.assertEqual(by_addr[0xEB38]["name"], "clear_second_pending_flag_and_release_paired_slots")

    def test_source_models_guard_tailcall_and_worker_body(self):
        source_path = ROOT / "src/module_0000e000_0000ffff.c"
        guard_entry, _ = bounded_entry(source_path, GUARD_ADDRESS)
        self.assertIn(f"* name:     {GUARD_NAME}", guard_entry)
        self.assertRegex(guard_entry, rf"{GUARD_NAME}\(undefined4 param_1\)")
        self.assertIn(f"{WORKER_NAME}(", guard_entry)
        self.assertNotIn("SCTIMER_Init", guard_entry)

        caller_path = ROOT / "src/module_00006000_00007fff.c"
        caller_text = caller_path.read_text()
        worker_entry, _ = bounded_entry(caller_path, WORKER_ADDRESS)
        self.assertIn(f"* name:     {WORKER_NAME}", worker_entry)
        self.assertIn("SCTIMER_Init", worker_entry)
        self.assertIn("SCTIMER_CreateAndScheduleEvent", worker_entry)
        self.assertIn(f"{GUARD_NAME}();", caller_text)


if __name__ == "__main__":
    unittest.main()
