# Centerpiece Pro MCU — Reverse-Engineering Research

A personal research project to understand how the **Finalmouse Centerpiece Pro**
keyboard's MCU works — its USB/HID protocol, its bootloader, and its firmware
internals — well enough to eventually write and send custom firmware updates to
it safely. This is reverse-engineering of a commercial device the author owns,
for personal interoperability and understanding, not an official or
vendor-sanctioned project.

**Start here:** [`docs/HARDWARE-SOFTWARE-MAP.md`](docs/HARDWARE-SOFTWARE-MAP.md)
is the single consolidated reference for everything currently known — hardware
identity, USB/HID protocol, the command dispatcher, the bootloader protocol,
firmware internals, and exactly what remains unknown. Everything below is a
short orientation; the map is where the real content lives.

## What's actually been confirmed (not just hypothesized)

As of **2026-12-01**, through a short, explicitly authorized, read-only live
session with the physical device (previously this project was static-analysis
only):

- The device's installed firmware is **cryptographically confirmed**, via a
  hash-verified flash backup, to be byte-for-byte identical to the public
  candidate firmware image this project has been analyzing.
- The MCU is confirmed **NXP, LPC55-family** silicon — the bootloader
  self-identifies as `NXP SEMICONDUCTOR INC.` over USB.
- The USB/HID vendor protocol (command/data channels, response framing, the
  `0xF1` response marker) is live-confirmed, not just reconstructed from
  disassembly.
- Flash readout protection is confirmed **off**; a full backup exists for
  99% of the chip's declared flash (the last ~1% is a chip-protected
  factory-config region, excluded by the hardware itself, not by choice).

**No write, erase, or firmware-update command has ever been sent to this
device, at any point in this project.** Every live action is logged with its
exact bytes and the device's exact response in `research/source-captures/`.

## Repository layout

```
README.md                       this file
docs/HARDWARE-SOFTWARE-MAP.md   START HERE — consolidated findings
docs/UPDATE-READINESS.md        the 9-gate safety framework for any future write
docs/KNOWN-UNKNOWNS.md          what is explicitly NOT established yet
docs/BUILD-PROCESS.md           how src/ was generated (Ghidra decompilation)
docs/                           individual deep-dive reports (protocol, storage,
                                 checksum, bootloader, MCU-family correlation, ...)
research/source-captures/       raw evidence: hashes, byte dumps, live-session logs
firmware/                       the public candidate firmware binary (see NOTICE.md)
src/                             Ghidra-decompiled pseudocode (see NOTICE.md and
                                 docs/BUILD-PROCESS.md — this is NOT original source)
offline-model/                  a synthetic, dependency-free Rust model of the
                                 update-state machine (no real device access)
backups/                        gitignored — local flash backups never committed
```

## Scope and safety posture

This project follows an explicit 9-gate framework
([`docs/UPDATE-READINESS.md`](docs/UPDATE-READINESS.md)) before any write-class
operation would even be considered, and treats entering the bootloader or
reading flash as actions requiring their own explicit authorization — separate
from, and smaller in scope than, actually writing to the device. Every
live-device action taken is logged in full, including exact command bytes,
exact device responses, and verification that the device returned to normal
operation afterward.

## License and ownership

See [`LICENSE`](LICENSE) (MIT) and, importantly,
[`NOTICE.md`](NOTICE.md) — the license covers this project's own original
analysis, documentation, and tooling only. It does not apply to, and makes no
ownership claim over, the vendor's firmware binary (`firmware/`) or the
mechanically decompiled pseudocode derived from it (`src/`).
