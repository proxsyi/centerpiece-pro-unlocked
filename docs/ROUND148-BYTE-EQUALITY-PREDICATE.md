# Round 148 — byte-equality predicate at `0x1080c`

## Result

Renamed the existing 14-byte entry at `0x1080c` to `is_0x130010f6_byte_equal_to_3` and corrected all five source call expressions to the zero-argument ABI. The caller at `0x108e8` previously carried three decompiler-inferred arguments; the raw callee reads no argument register, so the source call now passes none.

Pinned image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The exact function extent is `[0x1080c,0x1081a)`; its bytes are `034b93f8f600c31e584258417047` (SHA-256 `0aae9e789ecb54bb12cdbc4fcbc924b19b7a9ce7a2f976810675388f3fd9e3a0`). The word at `0x1081c` decodes little-endian to `0x13001000`.

Raw Thumb behavior:

```text
1080c: ldr     r3, [pc, #12]       ; literal 0x1081c = 0x13001000
1080e: ldrb.w  r0, [r3, #0xf6]     ; read byte at 0x130010f6
10812: subs    r3, r0, #3
10814: rsbs    r0, r3, #0
10816: adcs    r0, r3
10818: bx      lr
```

The `RSBS` carry is set only when the prior subtraction produced zero (`byte == 3`); `ADCS` returns that carry as 0 or 1. The name describes only the observed absolute-byte predicate; it does not claim what the byte semantically represents or identify the MCU/ROM.

## Direct callers and boundary notes

A full-image raw scan found exactly seven direct `BL` sites to `0x1080c`:

- `0x10852` in `FUN_0001084c` (`[0x1084c,0x10876)`)
- `0x10886` in `FUN_00010880` (`[0x10880,0x108aa)`)
- `0x108c8` in `FUN_000108c4` (`[0x108c4,0x108e2)`)
- `0x108ec` in `FUN_000108e8` (`[0x108e8,0x10906)`)
- `0x10912` in `FUN_0001090c` (`[0x1090c,0x10930)`)
- `0x1093a` in a raw entry bounded as `[0x10934,0x10958)`
- `0x10960` in a raw entry bounded as `[0x1095c,0x10984)`

The last two owners lie inside an uncataloged manifest/source gap and remain unnamed/not added to the denominator. Their starts have independent direct `BL` references: `0x10934` from `0x1af24` and `0x1af3a`, and `0x1095c` from `0x5868`. Their `PUSH` prologues, return/tail-call paths, and adjacent literal words at `0x10958` and `0x10984` support the stated local extents. The enclosing caller blocks at `0x1af10` and `0x5828` also lie outside current manifest coverage; runtime registration/dispatch is not claimed.

The existing source model contains the first five callers; all now call the predicate with no arguments. No function or extent was added or resized in this round.

## Validation and limits

- Test-first regression: focused tests **3/3 passed**; full repository suite **44/44 passed**.
- Progress: **718/979 (73.34%)**, 261 unnamed. The provisional 75% threshold is 735, 17 more names at the current denominator. Strict tally excluding 14 `thunk_FUN_########` placeholders: **704/979**.
- Treemap: 21 modules. All **979** manifest rows reconcile to source headers with no duplicates or address/name/size mismatches; source headers are ordered within each file. `git diff --check` is clean.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The 75% notification threshold has not been reached.
