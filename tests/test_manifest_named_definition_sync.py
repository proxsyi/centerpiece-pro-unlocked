import csv
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/module_00008000_00009fff.c"
MANIFEST = ROOT / "MANIFEST.csv"
ADDRESS = 0x94B0
NAME = "flush_dirty_keymap_entries_if_changed_then_reset_template"


class ManifestDefinitionSyncTests(unittest.TestCase):
    def test_manifest_header_and_definition_share_the_address_name(self):
        with MANIFEST.open(newline="") as handle:
            rows = [row for row in csv.DictReader(handle)
                    if int(row["address"], 16) == ADDRESS]
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["name"], NAME)

        source = SOURCE.read_text()
        header = re.search(
            r"/\* =+\s+\* address:\s*0x000094b0\s+"
            r"\* name:\s*([^\s*]+)\s+\* size:\s*(\d+) bytes",
            source,
            re.S | re.I,
        )
        if header is None:
            self.fail("manifest source header at 0x94b0 was not found")
        self.assertEqual(header.group(1), NAME)
        self.assertEqual(int(header.group(2)), int(rows[0]["size_bytes"]))

        next_header = source.find("/* ============================================================================", header.end())
        body = source[header.end():next_header if next_header >= 0 else None]
        definition = re.search(r"\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", body, re.S)
        if definition is None:
            self.fail("source definition following the header was not found")
        self.assertEqual(definition.group(1), NAME)

    def test_manifest_names_the_cataloged_thunk_at_0x18008(self):
        source_path = ROOT / "src/module_00018000_00019fff.c"
        expected = "thunk_handle_fatal_error_halt_and_abort_thread"
        with MANIFEST.open(newline="") as handle:
            rows = [row for row in csv.DictReader(handle)
                    if int(row["address"], 16) == 0x18008]
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["name"], expected)

        source = source_path.read_text()
        marker = "* address:  0x00018008"
        address_at = source.find(marker)
        if address_at < 0:
            self.fail("manifest source header at 0x18008 was not found")
        header_start = source.rfind("/*", 0, address_at)
        header_end = source.find("*/", address_at)
        header = source[header_start:header_end]
        self.assertIn("* name:     " + expected, header)
        self.assertIn("* size:     " + str(int(rows[0]["size_bytes"])) + " bytes", header)
        next_header = source.find("/* ============================================================================", header_end)
        body = source[header_end:next_header if next_header >= 0 else None]
        self.assertIn("void " + expected + "(", body)


if __name__ == "__main__":
    unittest.main()
