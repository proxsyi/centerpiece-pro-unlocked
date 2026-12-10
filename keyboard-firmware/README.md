# CPro replacement keyboard firmware

Original, clean-room firmware for the Finalmouse Centerpiece Pro keyboard
MCU (NXP LPC55-family, Cortex-M33 — see `../docs/HARDWARE-SOFTWARE-MAP.md`
for the independently verified hardware behavior map this project is
informed by). This is **not** a reproduction, port, or derivative of the
decompiled vendor pseudocode in `../src/` — no code or data from that
reverse-engineering effort is reused here. It is new code written with
knowledge of the *verified behavior* (analog Hall-effect key sensing, a
monotonic sensor-distance calibration curve, per-key actuation/release
points with optional rapid trigger, a standard USB HID boot-protocol
keyboard report) and the public USB HID specification.

**Device bring-up is explicitly deferred.** Nothing in this tree has been
flashed to, or run on, real hardware. Every module is developed and
verified in two stages — host unit/simulation tests, then a Cortex-M33
cross-build with artifact inspection — and only gets flashed once the
keyboard is physically back on Rita. See `BUILD-LOG.md` for the exact,
real commands and output for every verified step so far, and its
"dependency order for remaining modules" section for what's planned next.

## Layout

```
keyboard-firmware/
├── Cargo.toml              workspace root (profile.release lives here)
├── BUILD-LOG.md            verified build/test log, append-only
├── crates/
│   ├── kb-core/            #![no_std] key-actuation-to-report pipeline;
│   │                       host-testable, zero hardware dependency
│   └── kb-mcu/             Cortex-M33 (thumbv8m.main-none-eabihf) binary;
│                           links kb-core, no hardware I/O yet
```

## Working on this

```bash
# Host unit + simulation tests (the default, fast inner loop):
cargo test -p kb-core

# Lint:
cargo clippy -p kb-core --all-targets -- -D warnings

# Cortex-M33 cross-build (proves the target actually links; requires
# `rustup target add thumbv8m.main-none-eabihf` once):
cd crates/kb-mcu && cargo build --release
```

`kb-mcu` is excluded from the workspace's `default-members`, so a plain
`cargo build`/`cargo test` at the workspace root only touches `kb-core` —
no embedded toolchain required for everyday host-side development.

## Branch

Developed on `feature/keyboard-firmware`, off `main`, in a dedicated git
worktree. Not merged to `main`.
