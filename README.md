# Centerpiece Pro MCU — Reverse-Engineering & Open Firmware Project

![status](https://img.shields.io/badge/status-active-brightgreen)
![license](https://img.shields.io/badge/license-MIT%20(scoped)-blue)
![writes to device](https://img.shields.io/badge/writes%20to%20device-0-critical)
![phase](https://img.shields.io/badge/phase-2%20of%206-yellow)

A community project to understand, and eventually extend, the firmware
running on the **Finalmouse Centerpiece Pro** keyboard's MCU — well enough
to build our own tooling for it and ship our own updates. This is
reverse-engineering of a commercial device the author owns, for personal
interoperability and understanding, not an official or vendor-sanctioned
project.

**Start here:**
[`docs/HARDWARE-SOFTWARE-MAP.md`](docs/HARDWARE-SOFTWARE-MAP.md) is the
single consolidated reference for everything currently known. Then:

| | |
|---|---|
| 🗺️ [`ROADMAP.md`](ROADMAP.md) | The six-phase plan and where each phase actually stands |
| 📊 [`PROGRESS.md`](PROGRESS.md) | Live, mechanically-generated progress metrics |
| 🔧 [`HARDWARE.md`](HARDWARE.md) | Quick-reference hardware spec sheet |
| 🧭 [`docs/HARDWARE-SOFTWARE-MAP.md`](docs/HARDWARE-SOFTWARE-MAP.md) | The full consolidated technical reference |
| ⚠️ [`docs/KNOWN-UNKNOWNS.md`](docs/KNOWN-UNKNOWNS.md) | Exactly what is **not** established yet |
| 🛡️ [`docs/UPDATE-READINESS.md`](docs/UPDATE-READINESS.md) | The 9-gate safety framework for any future write |

## The goal, in six phases

1. **Clone the software** — go from decompiled read to a real, buildable
   codebase.
2. **Know the hardware** — understand the MCU, protocol, and storage well
   enough that nothing is a guess.
3. **Build the website** — our own web-based configuration tool.
4. **Change settings like XPanel can** — confirm we can write, not just
   read, device state.
5. **Ship a first community update** — bug fixes and performance only,
   pushed through the website, proven on real hardware.
6. **Open source, for real** — public repo, documented, licensed correctly,
   built in the open.

Live status, phase by phase, with evidence links: [`ROADMAP.md`](ROADMAP.md).
Live numbers behind the status: [`PROGRESS.md`](PROGRESS.md).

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
ROADMAP.md                      the six-phase plan, status per phase
PROGRESS.md                     live, mechanically-generated progress metrics
HARDWARE.md                     quick-reference hardware spec sheet
progress.json                   machine-readable version of PROGRESS.md
tools/progress.py               regenerates progress.json + PROGRESS.md from src/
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

## Contributing

Not yet formalized — this is an early-stage personal project that just went
public. Issues and discussion are welcome; see [`ROADMAP.md`](ROADMAP.md) for
where help is most useful (phase 1, naming decompiled functions, is the
most approachable entry point right now).

## License and ownership

See [`LICENSE`](LICENSE) (MIT) and, importantly,
[`NOTICE.md`](NOTICE.md) — the license covers this project's own original
analysis, documentation, and tooling only. It does not apply to, and makes no
ownership claim over, the vendor's firmware binary (`firmware/`) or the
mechanically decompiled pseudocode derived from it (`src/`).
