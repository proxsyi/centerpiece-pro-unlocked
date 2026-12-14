# Round 285 — trace registration provenance for the secondary context store

**Date:** 2026-12-13 (local)

**Scope:** Offline candidate-static analysis and regression only. No firmware execution, device, USB/HID, reset, write, erase, flash, or parity operation.

**Branch:** `feature/keyboard-firmware`. Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Does the Round 284 byte store at `0x13342` belong to the bounded callback object initialized by the candidate's indexed setup path, and does that bounded object field alias the mode-6 USBHSD context's `+0x164` field?

The candidate-static path is: caller `0x5ef6` calls `0x13058`, preserves its returned `r0` as `r4` at `0x5efa`, then passes that value in `r0` to indexed setup `0x13080` at `0x5f0c`. The setup validates its byte-sized index as 0 or 1, forms a slot base from literal `0x20000d00` with stride `0x280` (640), and passes `slotBase+72` plus callback pointer `0x0001ce2d` to `0x1d508`. The bounded `0x1d508` body clears 16 bytes at the first argument and stores the second argument at work-item offset `+4`; it does not invoke the callback. If the callback is later invoked with that work-item pointer in `r0`, `route_context_state_callback` subtracts 72 and passes the resulting slot base to `0x132cc`. The conditional byte store at `0x13342` would then target slot-base `+0x164`.

For the two bounded indices, those byte-field addresses are `0x20000e64` and `0x200010e4`. The mode-6 initializer derives its controller context from `0x20007a34+364 = 0x20007ba0`, placing that context's `+0x164` field at `0x20007d04`. These three field addresses differ. Thus `0x13342` is not a producer for the mode-6 context field on this bounded registered-work-item path, **conditional on the callback receiving the initialized work-item pointer as expected by that path**.

This does not prove callback invocation or its runtime argument, exclude another computed/indirect alias or entry path, establish all mode-6 `+0x164` producers, or determine the effective USBHSD `DATABUFSTART` value. The complete writer census remains open.

## Pinned evidence and method

- Candidate length: 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Forced-Thumb decode used GNU `arm-none-eabi-objdump` against the raw candidate.
- The full-image direct-`BL` scan finds one direct call to `0x13080`, at `0x5f0c`; its caller passes through the return from `0x13058` as the slot index. This does not rule out indirect/computed calls.
- At `0x13080`, `UXTB r7,r0`, `CMP r7,#1`, and unsigned `BHI` reject indices above 1. The accepted slot stride is `640` (`0x280`). Literal `0x13164` is `0x20000d00`; literal `0x13168` is Thumb callback pointer `0x0001ce2d`.
- The bounded initializer passes `r0=0x20000d00+index*640+72` and `r1=0x0001ce2d` to `0x1d508`. The latter stores its second argument at `[firstArgument+4]` after zeroing 16 bytes. This is initialization evidence, not callback invocation evidence.
- The existing callback path `[0x1ce2c,0x1ce88)` computes `r5=r0-72`, moves `r5` back to `r0`, and calls `0x132cc` at `0x1ce66`. That dispatcher copies `r0` into `r4`; its conditional byte stores at `0x13342`/`0x13346` target `[r4+356]` and `[r4+357]`.
- Mode-6 initializer `[0x10aa0,0x10b32)` loads root `0x20007a34`, adds 364 to obtain context `0x20007ba0`, then writes controller base at context `+352` and speed at `+363`. It has no store to context `+356` on the bounded mode-6 branch.
- Pinned spans and SHA-256:
  - `[0x13058,0x13080)`, 40 bytes: `1d4d828fb8f75be3d42af024342b7b7b90d45a78100df9e20922f7dd6b9092ec`;
  - `[0x13080,0x1316c)`, 236 bytes: `b38ebcb4821fd70bccf88565ea0242903d83c1e8e0b72e92af3f4955ed7cc007`;
  - `[0x5ef4,0x5f2a)`, 54 bytes: `7fb0e4d085c0b7ecaac1322b326ae411facb34a1282286ab509adaefef440693`;
  - `[0x1ce2c,0x1ce88)`, 92 bytes: `6550ff43be99dafdf903356b002b3826b1d28b24c38cfcdeef7474becd55d50d`;
  - `[0x132cc,0x13920)`, 1,620 bytes: `f26dc563ae0e6caf4a9a3d112a34f71f3408a8c827dc810dd57f8655c7d0b201`;
  - `[0x10aa0,0x10b32)`, 146 bytes: `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599`;
  - `[0x1d508,0x1d51a)`, 18 bytes: `214b75bb71243c9d458bc49decafcc76c86ad707ae190a37a7d3bdaddacdb4e7`.

## Regression and verification

Added `tests/test_usbhsd_context_0164_registration_provenance_round285.py` with four image/span-pinned tests for the candidate identity, index bound and slot geometry, direct setup caller and callback pointer storage, dispatcher argument adjustment, and conditional field-address comparison. The tests pin static bytes and bounded disassembly; they do not emulate the callback lifecycle or firmware execution.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_context_0164_registration_provenance_round285.py' -v
```

Result: **4 tests passed**.

## Limits and next offline step

The analysis narrows one known candidate byte store but does not complete the producer/alias census. Continue with non-immediate, indexed, helper-mediated, and indirect stores plus relevant manifest gaps, separately tracking effective mode-6 pointer initialization and `DATABUFSTART` value. Do not claim whole-image writer absence, runtime setup, controller state, USB delivery, or hardware parity. Device write/flash still requires separate approval.
