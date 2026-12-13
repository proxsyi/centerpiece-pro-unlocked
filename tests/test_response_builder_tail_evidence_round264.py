import hashlib
import re
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
HARDWARE_MAP = ROOT / "docs/HARDWARE-SOFTWARE-MAP.md"
PROTOCOL = ROOT / "docs/PROTOCOL.md"
KEYCAL_CAPTURE = (
    ROOT / "research/source-captures/keyboard-live-keycal-keylut-profile-probe-2026-12-01.txt"
)
PING_VERSION_CAPTURE = (
    ROOT / "research/source-captures/keyboard-live-cmd-ping-version-probe-2026-12-01.txt"
)
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
BUILDER_START = 0x15C5C
BUILDER_STOP = 0x15C90
BUILDER_SHA256 = "20af1726da8d63fae52003175669493fb47d13f14a91b6671dc81fb0e1118f10"


def disassemble(start, stop):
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


def live_response_frame(text, command):
    lines = text.splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith(command))
    response = next(
        i for i in range(start, len(lines))
        if "Response (report ID 4):" in lines[i]
    )
    chunks = [lines[response].split(":", 1)[1].strip()]
    for line in lines[response + 1 :]:
        candidate = line.strip()
        if not re.fullmatch(r"[0-9a-fA-F]+", candidate):
            break
        chunks.append(candidate)
    return bytes.fromhex("".join(chunks))


def captured_frame(text, command):
    lines = text.splitlines()
    index = next(i for i, line in enumerate(lines) if line.startswith(command))
    first = lines[index].split(":", 1)[1].strip()
    chunks = [first]
    for line in lines[index + 1 :]:
        candidate = line.strip()
        if not re.fullmatch(r"[0-9a-fA-F]+", candidate):
            break
        chunks.append(candidate)
    return bytes.fromhex("".join(chunks))


class ResponseBuilderTailEvidenceRound264Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.image = FIRMWARE.read_bytes()
        cls.builder = disassemble(BUILDER_START, BUILDER_STOP)
        cls.hardware_map = HARDWARE_MAP.read_text()
        cls.protocol = PROTOCOL.read_text()
        cls.keycal_capture = KEYCAL_CAPTURE.read_text()
        cls.ping_version_capture = PING_VERSION_CAPTURE.read_text()

    def test_candidate_builder_is_pinned_and_only_copies_declared_prefix(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        span = self.image[BUILDER_START:BUILDER_STOP]
        self.assertEqual(len(span), BUILDER_STOP - BUILDER_START)
        self.assertEqual(hashlib.sha256(span).hexdigest(), BUILDER_SHA256)

        for address, instruction in (
            ("15c60", r"cmp\s+r2,\s*#60"),
            ("15c62", r"sub\s+sp,\s*#68"),
            ("15c68", r"strb\.w\s+r3,\s*\[sp\]"),
            ("15c6e", r"strb\.w\s+r3,\s*\[sp,\s*#2\]"),
            ("15c74", r"strb\.w\s+r0,\s*\[sp,\s*#3\]"),
            ("15c78", r"strb\.w\s+r3,\s*\[sp,\s*#1\]"),
            ("15c7c", r"cbz\s+r1,\s*0x15c84"),
            ("15c80", r"bl\s+0x1de88"),
            ("15c84", r"mov\s+r0,\s*sp"),
            ("15c86", r"bl\s+0x4324"),
        ):
            with self.subTest(address=address):
                self.assertRegex(
                    self.builder,
                    rf"(?mi)^\s*{address}:.*{instruction}",
                )

        calls = re.findall(
            r"(?mi)^\s*[0-9a-f]+:.*?\tbl\s+0x([0-9a-f]+)", self.builder
        )
        self.assertEqual(calls, ["1de88", "4324"])

    def test_captured_response_tails_are_not_uniform(self):
        ping = live_response_frame(self.ping_version_capture, "CMD_PING")
        version = live_response_frame(self.ping_version_capture, "CMD_VERSION")
        keycal = captured_frame(self.keycal_capture, "CMD_GET_KEYCAL")
        keylut = captured_frame(self.keycal_capture, "CMD_GET_KEYLUT")
        self.assertEqual((len(ping), len(version), len(keycal), len(keylut)), (64, 64, 64, 64))
        self.assertEqual(ping[17:], version[17:])
        self.assertNotEqual(keycal[25:], ping[25:])

        keycal_payload_length = keycal[1] - 2
        keylut_payload_length = keylut[1] - 2
        keycal_tail = keycal[4 + keycal_payload_length :]
        keylut_tail = keylut[4 + keylut_payload_length :]
        self.assertEqual((keycal_payload_length, len(keycal_tail)), (21, 39))
        self.assertEqual((keylut_payload_length, len(keylut_tail)), (60, 0))

    def test_documentation_limits_padding_and_pointer_provenance_claims(self):
        self.assertNotIn("stale/leftover scratch-buffer bytes", self.hardware_map)
        self.assertNotIn("all carried identical leftover tail bytes", self.hardware_map)
        self.assertIn(
            "bytes after the declared payload = undeclared report bytes; origin unknown",
            self.hardware_map,
        )
        self.assertIn("origin of undeclared bytes observed on the wire", self.hardware_map)

        exchange = next(
            line for line in self.protocol.splitlines()
            if line.startswith("- **Live command exchange")
        )
        self.assertIn(
            "the match alone does not establish that this callback buffer supplied the response bytes",
            exchange,
        )
        self.assertIn("stronger provenance", self.ping_version_capture)
        self.assertIn("interpretation is withdrawn", self.ping_version_capture)


if __name__ == "__main__":
    unittest.main()
