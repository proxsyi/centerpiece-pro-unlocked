# Round 281 — candidate USBHSD control-dispatch path to default state

- **Date:** `2026-12-13`
- **Branch:** `feature/keyboard-firmware`
- **Candidate:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
- **Candidate SHA-256:** `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- **Scope:** offline raw Thumb disassembly, bounded full-image store screening, and an image-pinned regression. No USB/HID access, device observation, reset, write, erase, flash, or parity operation.

## Finding

The manifest names `USB_DeviceLpc3511IpControl` at `0x1b590` and declares 924 bytes `[0x1b590,0x1b92c)`. This is not a complete decoded-function boundary: the selector-15 case at `0x1b928` contains a 32-bit `BEQ.W` at `0x1b92a` that ends at `0x1b92e`, straddling the declared end. Treat the span as a manifest range, not proof of a complete function boundary. At entry, `r4` receives `r0`, the context pointer. When `r0==0`, the branch reaches `0x1b936`, which sets `r0=3` and branches to the shared `pop {r3,r4,r5,r6,r7,pc}` at `0x1b6d0`. On the non-null path, `LDR.W r3,[r0,#0x15c]` reads the context field at `0x1b59a` before the selector guard; `r1` remains unchanged. The unsigned `BHI` at `0x1b5a0` sends values above 20 to `0x1b5e8`, which sets `r0=1` and branches to that same return. Seven in-range table entries—selectors 9, 11, 12, 13, 16, 17, and 18—also target this status-1 exit; selector 15 reaches a conditional `BEQ.W` to it when `r2==0`. The `TBH [pc,r1,lsl #1]` at `0x1b5a2` uses PC base `0x1b5a6` and a 21-halfword table at `[0x1b5a6,0x1b5d0)`. Entry 14 is halfword `0x01ae` at `0x1b5c2`, yielding `0x1b5a6 + 2*0x01ae = 0x1b902`; no other in-range table entry targets that block.

The null-context path at `0x1b596` branches to `0x1b936`, outside the manifest span; the four-byte target sets `r0=3` and branches to `0x1b6d0`. The shared status-1 exit at `0x1b5e8` sets `r0=1` and also branches directly to that pop. Both error paths skip the `movs r0,#0` at `0x1b6ce`, retaining their distinct statuses. Selector 14 instead calls `0x1b0da` and branches to `0x1b6ce`, so its return is 0. The short path spans are hash-pinned separately below; they are not all within the manifest-declared span.

At `0x1b902`, the selector-14 block iterates `r5=0..5`. Each iteration passes `r0=r4` and first `r1=0x80+r5`, then `r0=r4` and `r1=r5`, to helper `0x1b522`; this block does not test either helper return value. After the six pairs, `0x1b920` restores `r0=r4` and `0x1b922` calls `USB_DeviceLpc3511IpSetDefaultState` at `0x1b0da`. The call returns to `0x1b926`, which branches to `0x1b6ce`; that shared epilogue sets `r0=0` before returning. Thus, conditional on this control method being invoked with a non-null context and selector 14, the second direct call to `0x1b0da` is reached with the same context pointer supplied in `r0` to the control method, and this case returns status 0 regardless of the callee's returned `r0`.

A Thumb-tagged word `0x0001b591` at candidate table slot `0x22354` points to `0x1b590`. This establishes static table membership only; the table's selection, invocation, incoming selector, and context provenance are not established.

The `0x1b0da` routine reads its context speed byte at `+0x16b`. The selector-14 block supplies the context pointer but does not establish the byte's value. The independent mode-6 initializer evidence in Round 280 does not prove that the context instance arriving through this control method is the same instance or that selector 14 executes. Therefore the effective `DATABUFSTART` value on the second-call path remains unresolved.

## Bounded writer screen

A forced-Thumb full-image listing was screened against manifest-owned function extents for direct word `STR` instructions with immediate offset `+0x0c`, then for an earlier same-register `LDR [rN,#352]` (`context+0x160`) in the same function. The screen found one same-register pair: `LDR.W r3,[r0,#352]` at `0x1b11c` and `STR r2,[r3,#12]` at `0x1b158`, both in `USB_DeviceLpc3511IpSetDefaultState`. Separately, an exact little-endian word scan found no literal `0x4009400c` or `0x4008400c` in the candidate image.

This is a narrow screening result, **not** a complete writer census. The forced-Thumb listing may decode data as instructions; the pairing check is not path-sensitive and only recognizes the listed immediate-load/immediate-store forms and same-register relation inside manifest extents. Other instruction forms, register copies, computed or split addresses, aliased contexts, stores through helper/callback paths, and indirect writes remain open.

## Pinned evidence

| Span / word | Use | SHA-256 / value |
|---|---|---|
| `[0x1b590,0x1b92c)` | Manifest-declared span (924 bytes; ends inside `BEQ.W` at `0x1b92a`) | `2405a33df342fef287a4004576914985f09cd7e3478aecd9a2db0c85a0219366` |
| `[0x1b5a6,0x1b5d0)` | 21-entry TBH table | `4abf0e3ec7da869cfbee167b7670bd11b212b22bae05688ca37a7b8bc3f9a0e9` |
| `[0x1b902,0x1b928)` | Selector-14 block and second `BL 0x1b0da` | `9da0b031d6c6f4f16a8bc24d5cddd8bfe8ef8b076fba233bff5f3061f9b47de8` |
| `[0x22340,0x22358)` | Candidate method table through control slot `0x22354` | `7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf` |
| `[0x1b928,0x1b92e)` | Selector-15 gate; `BEQ.W` crosses manifest-declared end | `ccaec3c089e79aa6bc5dcd98179cc06e043ef36b78095132809619f3441a99ad` |
| `0x22354` | Thumb-tagged pointer to control method | `0x0001b591` |
| `[0x1b5e8,0x1b5ec)` | Shared status-1 exit used by range guard and table cases | `8a9bcab3062fb4d8d98e195431b2d332e0dc41cf3fc6527fb8bc6fce83c1bd89` |
| `[0x1b936,0x1b93a)` | Null-context status 3 and branch to pop; outside manifest extent | `a0060637b9596f3c41a7865691719b90157f295552e9f4aba96f2a641e230623` |
| `[0x1b6ce,0x1b6d2)` | Shared return epilogue (`movs r0,#0; pop`) | `763963ceb4a940b740e64c490b085eb4548dcadd9d4c332dbcc5356e757ba0cf` |

Regression: `tests/test_usbhsd_control_dispatch_round281.py` (seven candidate-static, image/span-pinned tests).

## Limits and next action

This narrows the condition for the second direct call: a candidate control-method invocation with selector 14 and a non-null context. It does not establish a caller that supplies selector 14, runtime execution, context identity/provenance, the speed byte at `context+0x16b`, effective `DATABUFSTART`, all register writers, controller acceptance, bus delivery, host receipt, or enumeration. Keep Rust USB transport unwired.

Next offline step: trace the candidate method-table consumer and `r0`/`r1` argument provenance for this control method; continue the `DATABUFSTART` writer audit beyond the bounded same-register immediate-form screen. No hardware action is authorized by this analysis; separate approval remains required before any device write or flash.
