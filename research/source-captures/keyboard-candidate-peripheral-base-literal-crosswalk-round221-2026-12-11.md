# Candidate peripheral-base literal crosswalk — Round 221 (2026-12-11)

## Scope and provenance

Read-only analysis of candidate firmware `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256:

`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

This follow-up classifies the whole-image forced-Thumb PC-relative literal-load decodings to `0x4000xxxx` noted during the DMA request-writer audit. It separates peripheral-base decodings from the ten `0x40006000` decodings already bounded in Round 211. Forced-Thumb decodings remain candidate-static; this is not a complete census of computed or indirect MMIO accesses.

The Round 221 regression test pins 14 such literal-load decodings and their pool words:

| Base word | Load sites | Candidate interpretation |
|---|---|---|
| `0x40006000` | `0x31f4`, `0x6196`, `0x61a0`, `0x61aa`, `0xd18a`, `0xd196`, `0xd19c`, `0xd9be`, `0xdd4e`, `0xdd5c` | INPUTMUX base; bounded separately in Round 211 |
| `0x40009000` | `0x567a`, `0x56bc`, `0x56dc` | Exact-part `CTIMER1_BASE_NS` |
| `0x40008000` | `0xb9b8` | Exact-part `CTIMER0_BASE_NS` |

Pool locations for the four non-INPUTMUX base loads are `0x56b8`, `0x56d8`, `0x56e8`, and `0xb9f4`, respectively; each stores the word little-endian (`00 90 00 40` for `0x40009000`; `00 80 00 40` for `0x40008000`). The other pool locations are hash-pinned in the regression test.

## Bounded extents and raw evidence

Manifest-bounded code extents relevant to the non-INPUTMUX decodings:

- `attach_clock_then_configure_peripheral_descriptor`: `[0x5674,0x56b8)`.
- `set_then_clear_bit1_and_set_bit0_at_offset4`: `[0x56bc,0x56d8)`.
- `clear_bit0_in_u32_at_0x40009004`: `[0x56dc,0x56e8)`.
- `classify_address_region_by_fixed_offsets`: `[0xb9b8,0xb9f4)`.
- `enable_clock_reset_peripheral_and_configure_descriptor_by_region`: `[0xba14,0xba5a)`.
- `pack_channel_config_bits_and_enable_irq_if_region_valid`: `[0xbad0,0xbb62)`.

The first routine loads the candidate CTIMER1 base and passes it to two bounded helpers:

```text
0x567a  4d0f       ldr  r5, [pc, #60]    ; pool 0x56b8 = 0x40009000
0x568a  4628       mov  r0, r5
0x568e  f006 f9c1  bl   0xba14
...
0x56a0  4628       mov  r0, r5
0x56b0  f006 fa0e  bl   0xbad0
```

Within `[0x56bc,0x56d8)`, the literal-loaded base is used for read-modify-write operations at offset `+4`:

```text
0x56bc  4b06       ldr  r3, [pc, #24]    ; pool 0x56d8 = 0x40009000
0x56be  685a       ldr  r2, [r3, #4]
0x56c0  f042 0202  orr.w r2, r2, #2
0x56c4  605a       str  r2, [r3, #4]
0x56c6  685a       ldr  r2, [r3, #4]
0x56c8  f022 0202  bic.w r2, r2, #2
0x56cc  605a       str  r2, [r3, #4]
0x56ce  685a       ldr  r2, [r3, #4]
0x56d0  f042 0201  orr.w r2, r2, #1
0x56d4  605a       str  r2, [r3, #4]
```

The separate bounded helper `[0x56dc,0x56e8)` clears bit 0 at the same offset:

```text
0x56dc  4a02       ldr  r2, [pc, #8]     ; pool 0x56e8 = 0x40009000
0x56de  6853       ldr  r3, [r2, #4]
0x56e0  f023 0301  bic.w r3, r3, #1
0x56e4  6053       str  r3, [r2, #4]
```

The routine at `0xb9b8` loads `0x40008000`, compares its input to that base and several fixed offsets, and returns a small selector. The bounded extent contains no store instruction; it does not access memory through the loaded base:

```text
0xb9b8  4b0e       ldr  r3, [pc, #56]    ; pool 0xb9f4 = 0x40008000
0xb9ba  4298       cmp  r0, r3
0xb9be  f503 5380  add.w r3, r3, #4096
0xb9c2  4298       cmp  r0, r3
0xb9c6  f503 33f8  add.w r3, r3, #126976
0xb9ca  4298       cmp  r0, r3
0xb9ce  f503 5380  add.w r3, r3, #4096
0xb9d2  4298       cmp  r0, r3
0xb9d6  f503 5380  add.w r3, r3, #4096
0xb9da  4298       cmp  r0, r3
...
0xb9e2  4770       bx   lr
```

The bounded `0xba14` helper copies its input base from `r0` to `r5`, calls the classifier, and performs configuration writes through that base, including offsets `+0x70` and `+0x0c`. The `0xbad0` helper similarly uses the base supplied in `r0`, with stores at `+0x14`, `+0x3c`, and a register-derived offset. These are helper paths reached by the candidate `0x5674` code with `0x40009000`; no write through either base is a write to INPUTMUX.

The exact-part LPC5526 SDK defines `CTIMER0_BASE_NS = 0x40008000` and `CTIMER1_BASE_NS = 0x40009000` in `keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h`. The classification is based on these exact-part definitions, not a generic SDK template.

## Conclusion and limits

The three bounded `0x40009000` literal paths are CTIMER1 paths: one passes CTIMER1 to timer-descriptor helpers, while two directly access CTIMER1 offset `+4`. The `0x40008000` use is a bounded address classifier and is CTIMER0's exact-part base. These findings resolve the identity of these four candidate literal-load decodings; they are not evidence of INPUTMUX request-enable writes.

This does **not** establish a complete writer census. It does not exclude computed aliases, alternate bases, indirect calls, block copies, DMA effects, unbounded/false Thumb decodings, or runtime behavior. Effective ADC0 FIFO0 DMA request-enable routing remains unresolved. No conclusion is made about LPADC record writers, physical pin mapping, or hardware execution.

## Verification and safety

- Focused: `python3 -m unittest tests.test_peripheral_base_literal_crosswalk_round221 -v` — **2 passed**.
- Full: `python3 -m unittest discover -s tests` — **335 passed, 0 failed**.
- Added regression coverage: `tests/test_peripheral_base_literal_crosswalk_round221.py`.
- No Rust source/build inputs changed; Rust gates were not rerun.
- No hardware, HID, reset, write, erase, flash, or parity operation was performed. Mixed staged/unstaged/untracked state was preserved; no staging, commit, or push.
