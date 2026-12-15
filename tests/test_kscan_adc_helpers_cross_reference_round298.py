"""Round 298: cross-reference test. Verifies the three functions Round 297
flagged as "untraced" (0x10768, 0x15f56, 0x5f70) are already named and
decompiled in src/*.c, that their key claims hold verbatim in those files,
that the independent 2026-11-30 capture exists and states compatible
facts, and that this round's own capture states its hedges.
"""

import hashlib
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IMG = ROOT / "firmware" / "cp-pro-mcu-0.6.2-362dfdd.bin"
CAPTURE = (
    ROOT
    / "research/source-captures/keyboard-candidate-kscan-adc-helpers-cross-reference-round298-2026-12-14.md"
)
PRIOR_CAPTURE = (
    ROOT
    / "research/source-captures/keyboard-candidate-kscan-adc-scanner-threshold-event-path-2026-11-30.txt"
)
SRC_10768 = ROOT / "src/module_00010000_00011fff.c"
SRC_15f56 = ROOT / "src/module_00014000_00015fff.c"
SRC_5f70 = ROOT / "src/module_00004000_00005fff.c"

EXPECTED_LEN = 153296
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"


class TestCandidateIdentity(unittest.TestCase):
    def test_image_length_and_hash(self):
        data = IMG.read_bytes()
        self.assertEqual(len(data), EXPECTED_LEN)
        self.assertEqual(hashlib.sha256(data).hexdigest(), EXPECTED_SHA256)


class TestRead_u32_at_0x200079ec(unittest.TestCase):
    def test_named_and_present(self):
        text = SRC_10768.read_text()
        self.assertIn("address:  0x00010768", text)
        self.assertIn("name:     read_u32_at_0x200079ec", text)
        self.assertIn("return *DAT_00010770;", text)


class TestScheduleTwoEventsAndLinkMasks(unittest.TestCase):
    def test_named_and_present(self):
        text = SRC_15f56.read_text()
        self.assertIn("address:  0x00015f56", text)
        self.assertIn("name:     schedule_two_events_and_link_masks", text)
        self.assertIn("size:     170 bytes", text)
        self.assertEqual(text.count("SCTIMER_CreateAndScheduleEvent"), 2)
        self.assertIn("param_1 + param_2 * 8", text)


class TestConfigureSctimerPwmEdgeEventAndOutputs(unittest.TestCase):
    def test_named_and_present(self):
        text = SRC_5f70.read_text()
        self.assertIn("address:  0x00005f70", text)
        self.assertIn("name:     configure_sctimer_pwm_edge_event_and_outputs", text)
        self.assertIn("size:     292 bytes", text)
        self.assertEqual(text.count("read_u32_at_0x200079ec"), 2)
        self.assertIn("0x40085300", text)
        self.assertIn("0x40085308", text)
        self.assertIn("param_1 = param_1 * 8;", text)
        self.assertIn("0x2400", text)

    def test_literal_pool_address_matches_292_byte_size(self):
        # 0x5f70 + 292 = 0x6094, the exact DAT_ literal the function
        # itself references -- reconciles the 292 (code+pool) vs
        # 250 (code-only, per the 2026-11-30 capture) byte figures.
        self.assertEqual(0x5F70 + 292, 0x6094)
        text = SRC_5f70.read_text()
        self.assertIn("DAT_00006094", text)


class TestPriorIndependentCapture(unittest.TestCase):
    def test_capture_exists_and_states_compatible_facts(self):
        text = PRIOR_CAPTURE.read_text()
        self.assertIn("9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43", text)
        self.assertIn("0x40085000", text)
        self.assertIn("0x2400", text)
        self.assertIn("0x2800", text)
        self.assertIn("0x15f56", text)
        self.assertIn("0x5f70", text)
        self.assertIn("0x10750", text)


class TestRound298CaptureHedging(unittest.TestCase):
    def test_capture_exists_and_hedges(self):
        text = CAPTURE.read_text()
        self.assertIn("read_u32_at_0x200079ec", text)
        self.assertIn("schedule_two_events_and_link_masks", text)
        self.assertIn("configure_sctimer_pwm_edge_event_and_outputs", text)
        self.assertIn("does not establish", text.lower())
        self.assertIn("SCT0_OUT1", text)
        self.assertIn("no vendored", text.lower())


if __name__ == "__main__":
    unittest.main()
