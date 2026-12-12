# Candidate BLX callback-table trace — Round 223 (2026-12-11)

## Scope and provenance

Read-only candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256:

`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

This is a bounded trace of one referenced callback object plus a classification pass over forced-Thumb `BLX` decodings. It is not a complete register-indirect target census. Do not infer that every forced-Thumb instruction is a valid boundary, reachable, or executed.

## Whole-image BLX decoding census

The whole-image command `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0` produced 226 lines containing a decoded `BLX` instruction. Operand-register counts from this listing are: `r3` 162, `r5` 20, `r4` 11, `r6` 11, `r7` 8, `r9` 4, `r8` 3, `r2` 3, `sl` 2, `fp` 1, and `sp` 1.

Cross-referencing those candidate decoding addresses against the current 1,025-row `MANIFEST.csv` placed 172 in exactly one listed extent, 52 in gaps, and 2 in overlapping extents. These categories describe only the current manifest crosswalk; they do not validate instruction boundaries or reachability. The two overlap addresses and all gap sites remain unresolved leads, not confirmed callers.

## Bounded callback object/caller trace

The bounded candidate function at `0x3324` has manifest extent `[0x3324,0x344a)` (294 bytes), name `configure_clock_and_pinmux_for_two_peripherals`. Forced-Thumb disassembly yields twelve `BLX r3` sites in that extent:

`0x3340, 0x3364, 0x3378, 0x338c, 0x339e, 0x33b6, 0x33c8, 0x33da, 0x33ec, 0x3402, 0x3418, 0x342e`.

Each instruction's actual two file bytes are `98 47` (objdump encoding field `4798`). The entry loads literal words from pools:

| Pool offset | File bytes | Little-endian word |
|---:|---|---:|
| `0x344c` | `30 e2 01 00` | `0x0001e230` |
| `0x3450` | `48 e2 01 00` | `0x0001e248` |
| `0x3454` | `01 00 02 00` | `0x00020001` |

Static object words establish that `[0x1e230+8]` and `[0x1e248+8]` both contain `0x22464` (word at `0x1e238`: `64 24 02 00`; word at `0x1e250`: `64 24 02 00`). The adjacent records also hold `0x200077f0` at `0x1e240` and `0x200077fc` at `0x1e258`; those words are not helper pointers.

The callback-object words reached by the bounded code are:

| Referenced object offset | File bytes | Word | Thumb-bit-cleared target | Current manifest entry |
|---:|---|---:|---:|---|
| `0x22464` (`+0`) | `67 90 01 00` | `0x00019067` | `0x19066` | `configure_usb_endpoint_control_bits_by_flags` |
| `0x22470` (`+0x0c`) | `5b 91 01 00` | `0x0001915b` | `0x1915a` | `store_u32_to_indexed_table_slot_0x880` |
| `0x22474` (`+0x10`) | `6d 91 01 00` | `0x0001916d` | `0x1916c` | `store_u32_to_indexed_table_slot_0x8a0` |

At the first eight `BLX` sites, the bounded code loads the callback word at offset `+0` from this object. The later four sites select the words at `+0x0c` or `+0x10` using preceding flag-setting tests and conditional loads (`0x33e6`/`0x33e8` are one such pair). Thus, for this particular static object/table path, the candidate targets resolve to `0x19066`, `0x1915a`, or `0x1916c`, not to `0x1abf8`, `0x1ac06`, or `0x1ac14`. The three target addresses are separately cataloged manifest entries; the pointer/table evidence does not prove the function executes.

Separately, the five bounded direct-call extents that contain the Round 211 helper calls—`[0x31e0,0x3260)`, `[0x6154,0x63cc)`, `[0xd140,0xd1ba)`, `[0xd998,0xd9e2)`, and `[0xdae4,0xde9c)`—have no `BLX` decoding in the forced-Thumb interval scans. That is a local finding only; it does not exclude an unrelated indirect path elsewhere.

## Limits and next verification

The bounded trace excludes the three helper entries only from this one referenced callback object and these five direct-helper caller extents. The other whole-image `BLX` sites are not fully register/table-traced here; static or runtime mutation could also change callback slots. The 226 count includes forced-Thumb candidate decodings and does not validate their boundaries or reachability. No conclusion is made about effective ADC0 FIFO0 request routing, a complete MMIO-writer set, or device behavior.

The two independent read-only target-provenance audits completed on 2026-12-12. Their bounded follow-up found an SRAM-indexed `BLX r3` at `0x103f0` reading candidate table base `0x200079f4`; `SCTIMER_Init` at `0x10408` clears 64 bytes there if invoked. The exact helper-pointer scan still finds no stored helper words, but nonzero table writers and runtime targets remain untraced. See `research/source-captures/keyboard-candidate-blx-indexed-dispatch-round236-2026-12-12.md` and its regression test. Continue tracing table writers and the other indirect sites; do not treat this as a complete negative census or proof of execution.

## Verification and safety

- Focused `python3 -m unittest tests.test_blx_callback_table_helper_exclusion_round223 -v`: **3 passed**.
- Full `python3 -m unittest discover -s tests`: **340 passed, 0 failed**.
- No Rust/build input changed; Rust gates not rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Regression coverage: `tests/test_blx_callback_table_helper_exclusion_round223.py`.

## 2026-12-12 census clarification (Round 243)

An independent raw scan using `(halfword & 0xff87) == 0x4780` counts 256
halfword-aligned signatures. Reconciliation against the whole-image forced-
Thumb `objdump` listing finds 226 decoded `BLX` instruction lines; the 30
additional signatures are all second halfwords of 32-bit Thumb instructions.
This reproduces the original 226 listing count and does not broaden the
bounded helper exclusion above. See
`research/source-captures/keyboard-candidate-blx-raw-signature-boundary-reconciliation-round243-2026-12-12.md`
and `tests/test_blx_raw_signature_boundary_reconciliation_round243.py`.