# Round 280 — candidate mode-6 DATABUFSTART initialization boundary

- **Date:** `2026-12-13`
- **Branch:** `feature/keyboard-firmware`
- **Candidate:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
- **Candidate SHA-256:** `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- **Scope:** offline raw Thumb disassembly, exact-part header correlation, and image-pinned regression. No USB/HID access, device observation, reset, write, erase, flash, or parity operation.

## Finding

The mode-6 candidate initializer at `0x10aa0` selects controller base `0x40094000` (`USBHSD_BASE_NS`) and writes speed byte `1` at context offset `+0x16b` before calling the bounded default-state routine at `0x1b0da`. The corresponding mode-4 arm selects `0x40084000` and speed byte `0`. In the exact LPC5526 `PERI_USBHSD.h` register layout, `DATABUFSTART` is at offset `0x0c`.

Routine `0x1b0da` reads the speed byte and branches at `0x1b120`. Only the zero-speed branch reaches `0x1b158`, which stores the word at `context+4` to `[controllerBase+0x0c]`. On the nonzero-speed path selected by the mode-6 initializer, `0x1b122` reads `[controllerBase+0x0c]`, but `0x1b124` (`movs r3,#0`) clobbers that loaded value in `r3` before the common register stores; this routine contains no `DATABUFSTART` store on that path. The earlier store at `0x1b0f6` uses the separate endpoint-command-list pointer at `context+0x164`, not the controller base. The routine still performs other register accesses, including the `EPLISTSTART` write at offset `+8` and writes at `+0x14`, `+0x18`, `+0x1c`, `+0x20`, and `+0x24`.

A later candidate buffer-selection path at `0x1b15c` reads `[controllerBase+0x0c]` at `0x1b1ae` and uses it in the `0x400000` software-window comparison. A second decoded direct call to `0x1b0da` occurs at `0x1b922`; that caller's execution and the effective speed/context values are not established.

## Bounded evidence

| Span | Use | SHA-256 |
|---|---|---|
| `[0x10aa0,0x10b32)` | Mode-4/mode-6 initializer | `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599` |
| `[0x10b32,0x10b48)` | Initializer literals, including USBHSD/USB0 bases | `7d36ee0fdc4f27f18bec06eb325f8f22ba15c4e8ac7254be76dec11fc4ed173f` |
| `[0x1b0da,0x1b15c)` | Default-state routine | `73464411e9949a865c49ec215646909e2b6c9d940b5a86a7fb9efda1946af6f2` |
| `[0x1b902,0x1b926)` | Second decoded direct callsite to `0x1b0da` | `feca662420de69648bfde6f2622fb44abe9440faa0e01bd8058dfbf5bb351d3c` |
| `[0x1b15c,0x1b240)` | Later buffer-selection consumer (reused Round 279 span) | `42175aea22291738b16c91937b2a5ffc687a50e53047731c04d18898f28149a7` |

A forced-Thumb full-image listing produced direct `BL` decodings to `0x1b0da` at `0x10af6` and `0x1b922`. This is a decoding screen, not proof of a complete caller census: data may also decode as instructions, indirect/computed calls are not excluded, and neither callsite establishes runtime execution.

## Limits and next action

This resolves only the mode-6 initializer's behavior inside `0x1b0da`: that bounded routine does not program `DATABUFSTART` on the nonzero-speed path. It does **not** identify the effective USBHSD register value, another initializer or writer, any external/pre-existing state, or the path by which a value might be established. The bounded callsite search is not a global writer census. It also does not prove that the initializer or either callsite executes, that the buffer-selection branch runs, or that a controller accepts or delivers a transfer.

Next offline step: trace the `0x1b922` caller's dispatch conditions and continue a bounded direct/computed/indirect writer audit for the controller-base `+0x0c` access. Do not infer an effective register value from static candidate bytes. Keep Rust USB transport unwired; hardware read/write activity remains gated by separate approval. Physical scan mapping, effective ADC0 FIFO0 routing, protected-tail recovery, complete USB delivery, and authorized on-device parity remain open.

Regression: `tests/test_usbhsd_databufstart_default_state_round280.py` (five image/span-pinned candidate-static tests).
