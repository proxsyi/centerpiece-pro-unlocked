# Round 293 — configurator confirms the computed slot stride

**Date:** 2026-12-14 (local)

**Scope:** Offline candidate-static analysis and regression only. No device, USB/HID, reset, write, erase, flash, or parity operation.

**Branch:** `feature/keyboard-firmware`. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Round 289 found four direct PC-relative literal loads of slot base `0x20000d00` (getter, mapper, two-slot check, configurator) and noted that slot 1 (`0x20000f80`) has no exact literal word anywhere in the image, "compatible with" the bounded code computing it as base plus 640 — an assumption, not yet traced. This round traces the configurator's own computed-offset dataflow and confirms that assumption from the instruction stream itself, not from absence of a literal.

**Bounded configurator extent:** `[0x13080, 0x13164)` (228 bytes), consumer of the Round 289 literal pool at `0x13164` (`LDR r4, [pc, #164]` at `0x130be`), terminating at the next literal pool word (the same `0x20000d00` value, consistent with Round 289's pinned set). Shared return epilogue at `0x130a6`.

**Observed computed-stride instructions:**

```text
130b8: mov.w  r5, #640        @ 0x280
130bc: muls   r5, r7          ; r5 = index * 640   (index = r7, from uxtb r7, r0 at 130b0)
130be: ldr    r4, [pc, #164]  @ (0x13164)          ; r4 = 0x20000d00 (slot base)
130c0: add.w  r6, r5, #24
130c4: add.w  sl, r5, r4      ; r10 = base + index*640        (record base)
130c8: add    r6, r4          ; r6  = base + index*640 + 24   (lock word)
130ca: ldaex  r8, [r6]
130ce: orr.w  r2, r8, #1
130d2: stlex  r1, r2, [r6]    ; acquire: set bit 0 of the lock word, retry on failure
...
13106: strd   r8, r8, [sl, #628]  ; record+628/+632 cleared to the pre-lock snapshot
1310c: strb.w r8, [sl, #13]       ; record+13
13140: mov.w  r3, #640
13144: mla    r4, r3, r7, r4      ; r4 = (640 * index) + base   -- second, independent computed form
1314c: strb.w r3, [r4, #636]      ; record+636
13150: str.w  fp, [r4, #20]       ; record+20
```

The configurator computes the per-index record address **twice**, independently: once as `add.w sl, r5, r4` (`r5` already holding `index*640`), and again later as `mla r4, r3, r7, r4` (recomputing `640 * r7 + r4` from the original base register, after `r4` was reused as a scratch pointer for the three helper calls at `0x1d3f4`/`0x1d402`/`0x1d508`). Both computed forms use the same multiplier, **640**, and the same base register value loaded from the Round 289 literal pool (`0x20000d00`). This is the bounded code itself computing slot 1 as `0x20000d00 + 1*640 = 0x20000f80`, which is why Round 289 found no literal word for `0x20000f80` — the candidate never materializes it as a constant; it is always a register sum.

The lock-word offset (`+24`) matches the bounded getter at `0x1301c` (Round 289's first table row), which also computes `index*640 + base + 24` and performs a plain `LDA` check against the same bit, before this configurator's `LDAEX`/`STLEX` read-modify-write acquire/release pair on the identical address form. This is consistent layout reuse across two independently-disassembled routines, not a new structure definition.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembler: **GNU objdump 2.47.20260726**, forced-Thumb, `--adjust-vma=0`, bounded `--start-address`/`--stop-address` windows pinned on the exact hex above.

This result is a **bounded instruction-level confirmation of computed addressing within one already-identified routine**. It establishes:

- The stride is **640** bytes per slot, by direct computation in the image, not by inference from an absent literal.
- Slot 1's address is `0x20000f80`, by the same computation.
- Record offsets `+13`, `+20`, `+24`, `+628`, `+632`, and `+636` are touched by this configurator at a computed base.

It does **not** establish: the semantic meaning of any record field; whether this configurator executes at runtime, under what caller, or with what index; whether any other routine reaches record offsets not listed here; a complete writer/reader census of the slot structure; effective USBHSD `DATABUFSTART`; or any live/hardware behavior. The three `bl` targets (`0x1d3f4`, `0x1d402`, `0x1d508`) and the tail call to `0x1316c` are not traced by this round.

## Regression and verification

Added `tests/test_usbhsd_slot_configurator_computed_stride_round293.py` with image-pinned characterization tests for candidate identity, the bounded configurator extent, the two independent computed-address instruction sequences, and the confirmed literal pool value shared with Round 289.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_slot_configurator_computed_stride_round293.py' -v
```

Result: **focused Round 293 tests passed**; combined with Round 289 regression; final serial Python suite recorded in `keyboard-firmware/BUILD-LOG.md`.

## Remaining work

Trace the three helper calls (`0x1d3f4`, `0x1d402`, `0x1d508`) and the tail call `0x1316c` for further record-offset writes; extend the computed-address screen to the getter/mapper/check routines beyond their Round 289 literal-load sites; keep the mode-6 context trace (Rounds 287/288) separate absent a proven link. Effective USBHSD `DATABUFSTART`, complete computed/indirect writer coverage, scan mapping, runtime USB delivery, and hardware parity remain unresolved. Separate approval is still required before any device write or flash.
