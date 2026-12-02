#!/usr/bin/env python3
"""Verify documented flash-backup evidence without publishing the backup."""

from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path

BACKUP_SIZE = 259_584
BACKUP_SHA256 = "74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81"
FIRMWARE_SIZE = 153_296
FIRMWARE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SUFFIX_SHA256 = "764b6db0d89231d416e4347eb67f8b16ab0c0cec326072c8a8d2f11a745e1fb5"
RECORD_OFFSET = 0x3F000
RECORD_SIZE = 0x558
RECORD_DATA_OFFSET = RECORD_OFFSET + 4
CRC_INPUT_SIZE = 0x554
CRC_VALUE = 0x4B06ACEB


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def reflected_crc_state(data: bytes) -> int:
    state = 0
    for byte in data:
        state ^= byte
        for _ in range(8):
            state = (state >> 1) ^ (0xEDB88320 if state & 1 else 0)
    return state


def keycal_payload(capture: str) -> bytes:
    lines = capture.splitlines()
    for index, line in enumerate(lines):
        match = re.match(r"CMD_GET_KEYCAL \(7\): ([0-9a-fA-F]+)\s*$", line)
        if match and index + 1 < len(lines):
            raw = match.group(1) + lines[index + 1].strip()
            require(bool(re.fullmatch(r"[0-9a-fA-F]+", raw)), "malformed captured GET_KEYCAL hex frame")
            frame = bytes.fromhex(raw)
            require(len(frame) >= 4 and frame[:4] == bytes((0x04, 0x17, 0xF1, 0x07)), "unexpected GET_KEYCAL response header")
            payload_length = frame[1] - 2
            require(payload_length == 21 and len(frame) >= 4 + payload_length, "unexpected GET_KEYCAL response length")
            return frame[4 : 4 + payload_length]
    raise ValueError("CMD_GET_KEYCAL response not found in capture")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--backup", required=True, type=Path, help="path to the local-only raw flash backup")
    parser.add_argument(
        "--candidate",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin",
        help="candidate firmware image (defaults to this repository's copy)",
    )
    parser.add_argument(
        "--keycal-capture",
        type=Path,
        default=Path(__file__).resolve().parents[1]
        / "research/source-captures/keyboard-live-keycal-keylut-profile-probe-2026-12-01.txt",
        help="retained live response capture",
    )
    args = parser.parse_args()

    try:
        backup = args.backup.read_bytes()
        candidate = args.candidate.read_bytes()
        capture = args.keycal_capture.read_text(encoding="utf-8")
        require(len(backup) == BACKUP_SIZE, f"backup size mismatch: {len(backup)}")
        require(sha256(backup) == BACKUP_SHA256, "backup SHA-256 mismatch")
        require(len(candidate) == FIRMWARE_SIZE, f"candidate size mismatch: {len(candidate)}")
        require(sha256(candidate) == FIRMWARE_SHA256, "candidate SHA-256 mismatch")
        require(backup[:FIRMWARE_SIZE] == candidate, "candidate is not an exact backup prefix")
        require(sha256(backup[FIRMWARE_SIZE:]) == SUFFIX_SHA256, "readable suffix SHA-256 mismatch")

        record = backup[RECORD_OFFSET : RECORD_OFFSET + RECORD_SIZE]
        require(len(record) == RECORD_SIZE, "ID-2 record is truncated")
        require(record[:4] == bytes.fromhex("0c b0 11 c4"), "ID-2 marker mismatch")
        calculated_crc = reflected_crc_state(record[:CRC_INPUT_SIZE])
        stored_crc = int.from_bytes(record[CRC_INPUT_SIZE:], "little")
        require(calculated_crc == CRC_VALUE == stored_crc, "ID-2 reflected CRC mismatch")

        expected_strings = {
            0x38008: b"littlefs/",
            0x38030: b"settings.dat",
            0x38208: b"littlefs/",
            0x38230: b"settings.dat",
            0x3AC07: b"profiles/0/name=Desktop",
        }
        for offset, value in expected_strings.items():
            require(backup[offset : offset + len(value)] == value, f"byte string mismatch at 0x{offset:x}")

        payload = keycal_payload(capture)
        require(payload[0] == 0x01, "unexpected GET_KEYCAL leading byte")
        first_element = backup[RECORD_DATA_OFFSET : RECORD_DATA_OFFSET + 20]
        require(payload[1:] == first_element, "GET_KEYCAL suffix does not match ID-2 element 0")
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print("PASS: candidate and backup hashes/sizes; exact candidate-prefix equality")
    print("PASS: ID-2 marker and reflected CRC-32 state")
    print("PASS: five documented ID-1/profile string offsets")
    print("PASS: 20-byte GET_KEYCAL response suffix matches ID-2 element 0 at 0x3f004")
    print("Note: leading byte/index semantics and the command's runtime source path remain unresolved.")
    print("The raw backup was read locally and is not copied or uploaded by this tool.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
