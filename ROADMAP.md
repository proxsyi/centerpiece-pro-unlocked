# Roadmap

Six phases, in order. Each has to be real before we move to the next — no
phase is marked done on vibes, only on verified evidence linked below.

| # | Phase | Status |
|---|---|---|
| 1 | [Clone the software](#1-clone-the-software) | 🟡 In progress |
| 2 | [Know the hardware](#2-know-the-hardware) | 🟢 Substantially complete |
| 3 | [Build the website](#3-build-the-website) | ⚪ Not started |
| 4 | [Change settings like XPanel can](#4-change-settings-like-xpanel-can) | ⚪ Not started |
| 5 | [Ship a first community update from the website](#5-ship-a-first-community-update-from-the-website) | ⚪ Not started |
| 6 | [Open source release](#6-open-source-release) | 🟡 Repo public, work ongoing |

🟢 substantially complete · 🟡 in progress · ⚪ not started · 🔴 blocked

---

## 1. Clone the software

**Goal:** go from a decompiled read of the firmware to an actual buildable
codebase we can modify, extend, and reflash.

**Where we are:** the firmware binary is Ghidra-decompiled into `src/*.c`
(see [`PROGRESS.md`](PROGRESS.md) for the live function-naming count). That
pseudocode is explicitly *not* vendor source — it doesn't compile, has no
build system, and most functions are still unnamed Ghidra placeholders
(`FUN_xxxxxxxx`). The firmware's own build tag (`cp-pro-zmk_...`) strongly
suggests it's built on **Zephyr RTOS + ZMK**, which is open source — the
realistic path to a buildable clone is standing up a ZMK board definition
for this hardware and reimplementing behavior we've confirmed (protocol
framing, dispatcher commands, kscan/rapid-trigger pipeline) against it,
rather than trying to compile Ghidra's pseudocode directly.

**Next concrete steps:** name more of the 850 still-unnamed functions in
`src/`, confirm the Zephyr/ZMK hypothesis against the decompiled RTOS
primitives, and scope a minimal ZMK board/shield definition for the MCU.

## 2. Know the hardware

**Goal:** understand the physical device well enough that nothing about
sending it a command is a guess.

**Where we are:** see [`docs/HARDWARE-SOFTWARE-MAP.md`](docs/HARDWARE-SOFTWARE-MAP.md)
and [`HARDWARE.md`](HARDWARE.md) for the full spec sheet. Confirmed live:
NXP LPC55-family silicon, USB VID/PID in all three modes, flash
size/sectoring/security state, the vendor HID protocol framing, and 7 of 38
normal-mode dispatcher commands (including `CMD_BOOTLOADER`). Still open:
exact silicon/board revision, debug protection state, and whether any
write-class command is accepted.

## 3. Build the website

**Goal:** a web-based configuration tool for the keyboard — our own, in the
spirit of what XPanel does for the vendor.

**Where we are:** not started.

## 4. Change settings like XPanel can

**Goal:** confirm we can actually *change* device state (profiles, rapid
trigger, actuation points, SOCD config), not just read it.

**Where we are:** not started live. Every live command sent so far has been
deliberately read-only (see [`PROGRESS.md`](PROGRESS.md)). Static analysis
has candidate `SET_*` commands mapped in the dispatcher table, but none has
been sent to the device. The next planned step is testing exactly one
low-risk setter live, with explicit authorization, and confirming the
change is both acknowledged and persists.

## 5. Ship a first community update from the website

**Goal:** build, sign (if required), and push a firmware update — bug fixes
and performance only, nothing feature-additive yet — through the website
built in phase 3, and prove it actually took effect on real hardware.

**Where we are:** not started. This phase is gated behind phases 1 and 4,
and behind closing the write-side gates in
[`docs/UPDATE-READINESS.md`](docs/UPDATE-READINESS.md) (artifact trust,
write/atomicity model, independent recovery path, post-write verification).
**No write, erase, or flash-modifying command has ever been sent to this
device.**

## 6. Open source release

**Goal:** make this a public, community project.

**Where we are:** the repository is public, carries an MIT license scoped
to original work only (see [`NOTICE.md`](NOTICE.md) — the vendor firmware
binary and its decompiled pseudocode are explicitly excluded from the
license grant), and keeps a clean, documented commit history. Ongoing work:
everything in phases 1, 3, 4, and 5 above.
