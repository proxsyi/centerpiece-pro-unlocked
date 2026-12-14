# Round 294 — configurator's three init-helper calls

**Date:** 2026-12-14 (local)

**Scope:** Offline candidate-static analysis and regression only. No device, USB/HID, reset, write, erase, flash, or parity operation.

**Branch:** `feature/keyboard-firmware`. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Round 293 confirmed the configurator at `[0x13080,0x13164)` computes each per-index record address as `base + index*640` and left its three helper calls (`0x1d3f4`, `0x1d402`, `0x1d508`) and tail call (`0x1316c`) untraced. This round traces the three direct helper calls at the instruction level, using the same computed record base.

**Call sites (all pass the computed record address, not a literal):**

```text
130e0: add.w  r0, r5, #28   ; r0 = record + 28
130e4: add    r0, r4
130e6: bl     0x1d3f4

130ea: add.w  r0, r5, #48   ; r0 = record + 48
130ee: movs   r2, #1
130f0: mov    r1, r8        ; r1 = lock-flag bit extracted earlier (0 or 1)
130f2: add    r0, r4
130f4: bl     0x1d402

130f8: add.w  r0, r5, #72   ; r0 = record + 72
130fc: ldr    r1, [pc, #104] @ (0x13168)   ; r1 = 0x1ce2d (a code address, not a string)
130fe: add    r0, r4
13100: bl     0x1d508
```

**`0x1d3f4` (called with `record+28`):**

```text
1d3f4: mov  r3, r0
1d3f6: movs r0, #0
1d3f8: strd r3, r3, [r3]      ; [record+28] = record+28; [record+32] = record+28
1d3fc: strd r0, r0, [r3, #8]  ; [record+36] = 0;         [record+40] = 0
1d400: bx   lr
```

This writes a two-word self-referential pointer pair at offsets `+28/+32` (a sentinel node pointing to itself — the structural pattern of a doubly-linked-list head initializer, e.g. Zephyr's `sys_dlist_init`), then zeroes `+36/+40`. No argument beyond the base address is taken; the self-link value is fixed by construction, not by the caller.

**`0x1d402` (called with `record+48`, `r1` = the 0/1 lock-flag bit, `r2` = 1):**

```text
1d402: cbz   r2, 0x1d41c              ; fail if r2 == 0
1d404: cmp   r2, r1
1d406: bcc.n 0x1d41c                  ; fail if r2 < r1 (unsigned)
1d408: add.w r3, r0, #16
1d40c: strd  r1, r2, [r0, #8]         ; [record+56]=r1(0/1); [record+60]=1
1d410: strd  r0, r0, [r0]             ; [record+48]=record+48; [record+52]=record+48
1d414: strd  r3, r3, [r0, #16]        ; [record+64]=record+64; [record+68]=record+64
1d418: movs  r0, #0
1d41a: bx    lr
1d41c: mvn.w r0, #21                  ; fail path, returns -22
```

Given the two fixed call-site arguments (`r1` only ever 0 or 1, `r2` hardcoded to 1), the guard `r1<=r2` always holds at this call site, so the fail path (`0x1d41c`) is not reachable from the configurator. The helper writes two more self-referential two-word sentinel pairs at `+48/+52` and `+64/+68`, and a `(value, limit)` pair at `+56/+60`. This is the structural shape of a bounded-count primitive with two embedded wait-queue sentinels (consistent with, but not proven identical to, a Zephyr `k_sem`/`k_queue`-style object); the guard's generality (checked at all, even though unreachable here) suggests the helper is shared with other call sites outside this round's scope.

**`0x1d508` (called with `record+72`, `r1` = literal `0x1ce2d`):**

```text
1d508: push {r3, r4, r5, lr}
1d50a: mov  r4, r0            ; r4 = record+72
1d50c: mov  r5, r1            ; r5 = 0x1ce2d
1d50e: movs r2, #16
1d510: movs r1, #0
1d512: bl   0x1ded6           ; byte-fill loop: memset(record+72, 0, 16)
1d516: str  r5, [r4, #4]      ; [record+76] = 0x1ce2d
1d518: pop  {r3, r4, r5, pc}
```

`0x1ded6` is confirmed (traced directly) to be a plain byte-fill loop (`strb.w r1,[r3],#1` until `r3==r2`), i.e. `memset`. So this call clears 16 bytes at `record+72..+88`, then overwrites word `record+76` with `0x1ce2d`. That address (Thumb-bit set; the actual instruction stream starts at the aligned address `0x1ce2c`: `push {r3, r4, r5, lr}; ldrb.w r3, [r0, #-60]; ...`) is **not** a string — it disassembles as Thumb code — so `record+76` is a function-pointer field, not a name pointer; the field is cleared generically by the helper and then given a caller-specific handler by this call site.

**Tail call `0x1316c`:** reached conditionally (record "type" byte `<=1` branch) with the record base and the configurator's original incoming arguments. Its own body depends on `record+4`, which Round 286 already covers separately; this round traces only the call's entry arguments, not `0x1316c`'s internal semantics, which remain out of scope here.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembler: **GNU objdump 2.47.20260726**, forced-Thumb, `--adjust-vma=0`, bounded windows pinned on the exact hex above.

This is a **bounded trace of three directly-called helpers' instruction-level effect**, using the Round 293 computed record address. It establishes the exact bytes each helper reads/writes relative to the record base, and confirms `0x1ded6` is a byte-fill loop. It does **not** establish: the semantic identity of the record structure (any resemblance to a named RTOS primitive is a structural observation, not a confirmed type); whether these helpers execute at runtime; the full body or semantics of `0x1316c`; a complete writer/reader census of the record; or any live/hardware behavior.

## Regression and verification

Added `tests/test_usbhsd_slot_configurator_init_helpers_round294.py` with image-pinned characterization tests for candidate identity, the three helper call sites' exact instructions/arguments, the three helpers' exact instruction bytes, and the confirmed `0x1ded6` byte-fill loop body.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_slot_configurator_init_helpers_round294.py' -v
```

Result: **focused Round 294 tests passed**; combined with Round 293/289 regression; final serial Python suite recorded in `keyboard-firmware/BUILD-LOG.md`.

## Remaining work

Trace `0x1316c`'s own body against `record+4` (cross-reference with Round 286); screen for other direct or computed callers of `0x1d402`/`0x1d508`/`0x1ded6` to test whether the unreachable fail path at `0x1d41c` is exercised elsewhere. Effective USBHSD `DATABUFSTART`, complete computed/indirect writer coverage, scan mapping, runtime USB delivery, and hardware parity remain unresolved. Separate approval is still required before any device write or flash.
