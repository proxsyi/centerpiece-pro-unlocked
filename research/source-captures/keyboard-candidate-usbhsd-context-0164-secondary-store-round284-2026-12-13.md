# Round 284 — trace a secondary candidate context `+0x164` byte store

**Date:** 2026-12-13 (local)

**Scope:** Offline candidate-static analysis only. No device, USB/HID, reset, write, erase, or flash operation.

**Branch context:** `feature/keyboard-firmware`; candidate `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Does the bounded mode-6 initializer provide the only candidate write to context offset `+0x164`, or is there another possible producer that needs alias analysis?

A full-image forced-Thumb decode found two direct immediate-offset `STR`-family instructions with displacement `#356` (`0x164`): the known 32-bit mode-4 initializer store at `0x10b1c`, and a byte store at `0x13342`. The second store is in an unmanifested dispatcher candidate `[0x132cc,0x13920)`. That candidate receives `r0` from its sole bounded direct caller `0x1ce66`; the caller sets `r5 = incoming_r0 - 72`, then moves `r5` into `r0` before the call. The callee copies that argument to `r4`, and on a conditional path stores `r5` (previously loaded as a byte from argument `+0x5e`) to `[r4,#0x164]`, followed by `r8` (a byte loaded from argument `+0x5f`) to `[r4,#0x165]`.

This is a new candidate producer of one byte at offset `+0x164` in the dispatcher argument's object. It does **not** establish that the argument aliases the mode-6 USB controller context used by `USB_DeviceLpc3511IpSetDefaultState`, nor that the candidate path executes. The possible alias/effect on the mode-6 pointer remains unresolved. The `0x10b1c` store is on the separate mode-4 initializer path and writes the full pointer value `0x40100100`; mode 6 still has no `+0x164` store in its bounded initializer. The effective USBHSD `DATABUFSTART` value and complete writer census remain unknown.

## Pinned evidence and method

- Candidate length: 153,296 bytes.
- Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Forced-Thumb disassembly was generated from the full candidate image with GNU `arm-none-eabi-objdump`.
- Full-image immediate `#356` store screen: exactly two decoded hits, `0x10b1c STR.W r3,[r4,#356]` and `0x13342 STRB.W r5,[r4,#356]`. This screen covers only direct immediate-offset store forms; it does not rule out register aliases, indexed/computed addresses, helper stores, indirect paths, or data decoded as instructions.
- Full-image direct-call screen found one direct `BL` to `0x132cc`, at `0x1ce66`. This does not screen computed/indirect calls.
- Raw spans and SHA-256:
  - dispatcher candidate `[0x132cc,0x13920)`, 1,620 bytes: `f26dc563ae0e6caf4a9a3d112a34f71f3408a8c827dc810dd57f8655c7d0b201`;
  - caller `[0x1ce2c,0x1ce88)`, 92 bytes: `6550ff43be99dafdf903356b002b3826b1d28b24c38cfcdeef7474becd55d50d`;
  - mode-4 initializer tail `[0x10b10,0x10b32)`, 34 bytes: `366fb598524ad5f4b5a912ac2ba4c9ffcf8454e790c789bfca8f04d14dd9d892`.
- `MANIFEST.csv` contains no extent covering the dispatcher candidate `[0x132cc,0x13920)`; the caller at `0x1ce2c` is within the existing `route_context_state_callback` extent.

## Regression and verification

Added `tests/test_usbhsd_context_0164_secondary_store_round284.py` with four candidate-image-pinned tests covering image identity and span hashes, the full-image direct immediate-offset `+0x164` store screen, caller-to-callee argument provenance and byte stores, the manifest gap, and the direct `BL` census.

Focused commands and results:

- `python3 -m unittest discover -s tests -p 'test_usbhsd_context_0164_secondary_store_round284.py' -v` — **4 passed**.
- `python3 -m unittest discover -s tests -p 'test_usbhsd_databufstart_writer_census_round283.py' -v` — **7 passed**.
- `python3 -m unittest discover -s tests -p 'test_usbhsd_databufstart_default_state_round280.py' -v` — **5 passed**.

These tests pin static image bytes and bounded disassembly/dataflow only. They do not exercise firmware execution, establish object identity/aliasing or runtime reachability, or validate USB controller behavior.

## Limits and next offline step

The new store shows that an offset-only match is not enough to identify a `DATABUFSTART` list pointer: object provenance and width matter, and the dispatcher argument's relationship to the mode-6 context is not proven. Continue by resolving the caller's input-object construction and any aliases to the mode-6 controller state, then screen non-immediate and indirect stores plus remaining relevant manifest gaps. Do not infer a whole-image writer absence or effective register value from the two-instruction immediate-form screen. Keep runtime initialization, IRQ/thread execution, Rust USB transport, and hardware parity unclaimed; device write/flash remains gated by separate approval.
