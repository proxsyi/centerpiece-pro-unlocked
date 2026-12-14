# Round 295 — instruction-level trace of helper `0x1316c`

**Date:** 2026-12-14 (local)

**Scope:** Offline candidate-static instruction trace of one already-identified helper and its regression; no Rust source or hardware interaction.

**Branch:** `feature/keyboard-firmware`. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Round 286 summarized helper `0x1316c` at a high level: "loads `r4=[slotBase+4]`, calls `storage_device_pointer_valid` on the first two words through `r4`, then computes `r4+82` and stores it at `[r4+12]`; it also stores the slot base at `[r4+76]`." Round 294 traced the configurator's tail call into `0x1316c` only at its entry arguments and left the body out of scope. This round traces the full bounded body `[0x1316c,0x132bc)` at the instruction level, confirms every part of the Round 286 summary exactly, and adds one new finding Round 286 did not report: a conditional baud/divisor-style computation written to `[r4+8]`.

**Entry and argument layout (confirmed):**

```text
1316c: sub    sp, #16
1316e: stmdb  sp!, {r0, r1, r4, r5, r6, r7, r8, lr}
13172: mov    r5, r0                       ; r5 = slot base (Round 293/294's record pointer)
13174: add    r0, sp, #36
13176: stmia.w r0, {r1, r2, r3}            ; spill incoming r1,r2,r3 to stack
1317a: ldrb.w r3, [sp, #36]                ; r3 = incoming r1 byte  (mode/type)
1317e: ldr    r7, [sp, #48]                ; r7 = caller's stack arg (baud-like value)
13180: cmp    r3, #1
13182: ldrb.w r6, [sp, #52]                ; r6 = caller's stack arg
13186: ldrb.w r8, [sp, #53]                ; r8 = caller's stack arg
1318a: ldr    r4, [r5, #4]                 ; r4 = [slot base + 4]  (Round 286's pointer cell)
1318c: bhi.w  0x132b6                      ; mode > 1 -> error path (returns -133)
```

**Pointer-validity checks (confirmed, matches Round 286 exactly):**

```text
13190: strb   r3, [r5, #12]
13192: ldr    r0, [r4, #0]
13194: bl     0x1d220                      ; storage_device_pointer_valid([r4+0])
13198: cbnz   r0, 0x131aa                  ; if valid, check the second word
1319a: mvn.w  r6, #18                      ; else return -19
...
131aa: ldr    r0, [r4, #4]
131ac: bl     0x1d220                      ; storage_device_pointer_valid([r4+4])
131b0: cmp    r0, #0
131b2: beq.n  0x1319a                      ; invalid -> return -19
```

This confirms Round 286's "calls `storage_device_pointer_valid` on the first two words through `r4`" at the exact instructions `0x13194` and `0x131ac`.

**New finding — conditional divisor computation at `[r4+8]`:**

```text
13208: ldrd   r3, r0, [r4]
1320c: cmp    r3, r0
1320e: bne.n  0x1325a                      ; [r4] != [r4+4] -> alternate validity path (calls through [r3+8][+12])
13210: cmp.w  r7, #38400
13214: bls.n  0x1326c                      ; r7 <= 38400 -> compute divisor
13216: movw   r3, #1002                    ; r7 > 38400 -> clamp to fixed value 1002
1321a: str    r3, [r4, #8]
...
1326c: ldr    r3, [pc, #84] @ (0x132c4)    ; r3 = 0x024b76a0
1326e: udiv   r3, r3, r7                   ; r3 = 0x024b76a0 / r7
13272: b.n    0x1321a                      ; str r3, [r4, #8]
```

`r7` is a caller-supplied stack argument compared against the literal `38400` and, when at or below it, divided into the fixed constant `0x024b76a0` (38,500,000 decimal) to produce the value stored at `[r4+8]`; above that threshold, a fixed `1002` is stored instead. The threshold and the shape of "constant / rate, clamped above a cutoff" resemble a baud-rate-to-divisor calculation, but no caller is traced in this round to confirm `r7` is actually a baud rate, and the record's own type/role beyond Round 286's bounded interpretation is not established here.

**Pointer-field writes (confirmed, matches Round 286 exactly):**

```text
1321c: ldr    r7, [r5, #4]                 ; re-read [slot base+4] (same value as r4)
1321e: ldr    r3, [r7, #16]
...
1322e: add.w  r3, r4, #82
13232: str    r3, [r4, #12]                ; [r4+12] = r4+82   -- matches Round 286 exactly
...
13250: str    r5, [r4, #76]                ; [r4+76] = slot base  -- matches Round 286 exactly
```

Immediately before the `+12`/`+76` writes, the function compares `[r4]`/`[r4+4]` (word-equal check, `0x13234`/`0x13238`) and, if unequal, takes an error/alternate branch (`0x132a4`) that calls through a pointer loaded from `[r3+8]`/`[+12]` before retrying. On the equal path it calls `0x1cf62` (with `r1` = literal `0x1d02f`, `r2` = slot base) and `0x1d93a` (with `r1` = literal `0x1cecb`, `r2` = `0`, `r0` = `r4+24`), then performs the `+76` store and a final call to `0x1cfb0` with `r0 = [r5+4]` before returning success (`b.n 0x1319e` with `r6` left at its prior value).

**Other branches (bounded, not traced further):** `0x13220`/`0x13222` test `[r7+16]`/`[r7+20]` (fields of the object loaded through the slot's `+4` pointer) via `storage_device_pointer_valid` (`0x1d220`) and a second validity call `0x1ced6`; failing either returns `-4` (`0x1327c`). The `[r4]`-vs-`[r4+4]` mismatch path (`0x1325a`) calls through a pointer loaded from the object at `r0` and retries at `0x13210` or falls through to the shared error return.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembler: **GNU objdump 2.47.20260726**, forced-Thumb, `--adjust-vma=0`, bounded `[0x1316c,0x132bc)` matching Round 286's pinned window.

This is a **bounded instruction-level confirmation of Round 286's existing summary, plus one new conditional computation**. It establishes the exact instructions and literal/constant values for every claim above. It does **not** establish: whether `r7` is actually a baud rate or the semantic identity of the `[r4+8]` field; the callees `0x1cf62`, `0x1d93a`, `0x1cfb0`, and `0x1ced6`'s own bodies (called with the arguments noted above, but not traced); whether this function executes at runtime, with what arguments, or how often; or any live/hardware behavior. The `[r4]`/`[r4+4]` mismatch branch and the `+16`/`+20` validity-check branch are described only at the bounded level shown; their own callees are not traced.

## Regression and verification

Added `tests/test_usbhsd_configurator_helper_body_round295.py` with image-pinned characterization tests for candidate identity, the entry/argument layout, the two `storage_device_pointer_valid` calls, the conditional divisor computation and its literal constant, the confirmed `+12`/`+76` writes, and the error-path mnemonic/immediate values.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_configurator_helper_body_round295.py' -v
```

Result: **focused Round 295 tests passed**; final serial Python suite recorded in `keyboard-firmware/BUILD-LOG.md`.

## Remaining work

Trace callees `0x1cf62`, `0x1d93a`, `0x1cfb0`, and `0x1ced6`, and the `[r4]`/`[r4+4]` mismatch and `+16`/`+20` validity branches, for further record-offset writes; screen for other callers of `0x1316c` beyond the Round 294 configurator tail call to test whether the `r7`/baud-divisor path is reachable from elsewhere. Continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.
