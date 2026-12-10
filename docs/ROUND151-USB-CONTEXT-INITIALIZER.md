# Round 151 — USB device-context initializer at `0x10aa0`

## Result

Renamed the existing 146-byte entry at `0x10aa0` to `initialize_usb_device_context_for_mode_4_or_6`. The exact code extent is `[0x10aa0,0x10b32)`; its raw-byte SHA-256 is `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599`. A NOP and five literal-pool words follow the body; the next cataloged entry begins at `0x10b48`.

Raw mode dispatch accepts exactly `r0=4` or `r0=6`; all other values return `6` before the shared initialization and do not write the output pointer. Mode 4 selects context pointer `0x20007a34`; mode 6 selects `0x20007a34 + 0x16c` and writes its mode-specific fields. Both accepted paths allocate three 64-byte runs through the helper at `0x109b8`, clear mask `0x10880` in a context-associated word, call the existing target at `0x1b0da`, set bit 7, save incoming `r1` at context offset `+0x15c`, store the context pointer through incoming `r2`, and return zero.

| Load | Pool address | Bytes | Little-endian value | Raw use |
|---|---:|---|---:|---|
| `0x10ab0: LDR r4,[pc,#128]` | `0x10b34` | `34 7a 00 20` | `0x20007a34` | Global context base |
| `0x10ab2: LDR r3,[pc,#132]` | `0x10b38` | `00 00 10 40` | `0x40100000` | Mode-6 context field at base `+0x2d0` |
| `0x10abc: LDR r3,[pc,#124]` | `0x10b3c` | `00 40 09 40` | `0x40094000` | Mode-6 context field at base `+0x2cc` |
| `0x10b14: LDR r4,[pc,#28]` | `0x10b34` | `34 7a 00 20` | `0x20007a34` | Mode-4 context base |
| `0x10b16: LDR r3,[pc,#40]` | `0x10b40` | `00 01 10 40` | `0x40100100` | Mode-4 context field at base `+0x164` |
| `0x10b20: LDR r3,[pc,#32]` | `0x10b44` | `00 40 08 40` | `0x40084000` | Mode-4 context field at base `+0x160` |

The 64-byte allocations use the allocator verified in Round 150. No claim is made about the physical identity of the literal-derived addresses beyond their raw use.

## Caller and ABI

A full-image direct-`BL` scan found exactly one caller, at `0x0d460` inside cataloged `[0x0d444,0x0d494)` (`usb_dc_attach`). Raw setup is `r0=6`, `r1=r4` (root context), `r2=r4+8` (output slot). The caller separately stores literal-derived `0x22340` at `[r4+12]` before calling. The target's first instruction overwrites incoming `r3` (`SUBS r3,r0,#6`) before reading it, so it is not a fourth argument. Corrected the source call from five inferred arguments to the verified three-register ABI and removed the now-unused `in_r3` and `uVar2` source temporaries.

## Validation and limits

- Test-first regression: focused Round 151 tests **3/3 passed**; full repository suite **53/53 passed**.
- Official progress generator: **721/979 (73.65%)**, 258 unnamed. The provisional 75% threshold remains 735, 14 more at the current denominator. Strict tally excluding 14 `thunk_FUN_########` placeholders: **707/979**.
- Treemap: 21 modules. All 979 manifest rows reconcile to 979 source headers with no duplicates, missing/extra entries, address/name/size mismatches, parse failures, or ordering errors; no stale `FUN_00010aa0` source references remain. `git diff --check` is clean. Firmware SHA-256 is unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- The complete raw census remains provisional; known gaps and overlaps mean manifest/source agreement does not establish binary completeness. Hardware metrics remain 15/38 normal-mode commands live, 259,584/262,144 bytes backed-up/hash-verified, and 0/10 write-class operations tested. No Photon notification because the 75% threshold has not been reached.
- Static/offline only; no device interaction, firmware build, flash, reset, commit, push, or deployment.
