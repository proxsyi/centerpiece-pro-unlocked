# Round 230 — ADC registry row and descriptor-table base

Date: 2026-12-12\
Evidence class: candidate-static raw-image data, bounded Thumb disassembly, and startup-copy template mapping.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
Size: 153,296 bytes\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred. All conclusions below are conditional candidate-static evidence, not authenticated readback or proof that a startup/dispatch path executes.

## Registry-row association

The prior HID registration capture bounds a candidate registry array to `[0x1e1e8,0x1e620)` with 24-byte rows and identifies row field `+0x10` as descriptor-registration storage for `HID_0`. Candidate row `[0x1e590,0x1e5a8)` is aligned within that same array. Its six little-endian words are:

| Offset | Candidate value | Bounded interpretation |
|---:|---:|---|
| `+0x00` | `0x00023add` | pointer to candidate string `adc@a0000` |
| `+0x04` | `0x00022358` | candidate row data/config pointer; semantics not fully resolved here |
| `+0x08` | `0x000223b0` | candidate operation-table pointer |
| `+0x0c` | `0x20001464` | separate RAM pointer; not the field read by the parser/consumer |
| `+0x10` | `0x200002e0` | descriptor-registration object pointer, by the same row layout used in the HID capture |
| `+0x14` | `0` | null word |

The first two words at candidate table `0x223b0` are Thumb-tagged pointers `0x1889f` and `0x18a05`, targeting the bounded parser at `0x1889e` and consumer at `0x18a04`. The table has additional neighboring words; this capture does not claim that it has only two entries or establish a dispatcher. Candidate data pair `[0x1e158,0x1e160)` contains pointer/argument-shaped words `(0x1892f, 0x1e590)`. Its table role and execution are not established; this is data evidence, not proof of startup execution or dispatch.

The candidate body at `0x1892e`, if given row `0x1e590`, loads `[row+0x10]` into `r8`, retains the row pointer in `r6`, and later stores `r6` through `[r8]`. The parser at `0x1889e` and consumer at `0x18a04` each load `[r0+0x10]`. Therefore, **if** those methods receive this same registry row, their base is the row's candidate pointer value `0x200002e0`; this is stronger object/base evidence than Round 229 had, but same-row method arguments and runtime dispatch remain unverified.

## Conditional computed-slot range

With candidate descriptor base `0x200002e0`, the parser formula `base + 0xb4 + 36*index` for indices 0–14 yields slot range `[0x20000394,0x200005b0)`. The consumer starts at `base + 0x2ac` and walks backward in 36-byte steps, consistent with those 15 slots. This range does **not** overlap the four separately characterized LPADC command-record templates in `[0x20000990,0x20000a20)`.

Round 229's arithmetic remains correct: a hypothetical base `0x200008dc` would align computed slots 0–3 with those four known records. The pinned image contains no exact word `0x200008dc`, and the identified `adc@a0000` row instead stores `0x200002e0` at `+0x10`. Thus the `0x200008dc` alias is not supported for this identified row under the same-row argument assumption; it remains only a conditional possibility for another object/base, not a runtime finding.

## Candidate startup-copy template

Round 206 bounds the candidate startup copy as image `[0x23c3c,0x2553c)` to RAM `[0x20000000,0x20001900)`. Under that copy mapping, the 540 bytes corresponding to descriptor slots `[0x20000394,0x200005b0)` come from image `[0x23fd0,0x241ec)` and are all zero in the pinned template. Their source-range SHA-256 is `f7bce5f450d01d8da55246e6c310697e2e1f3f6b90b328177d64d793d06fcea8`. This is candidate initial-state evidence conditional on the copy executing; it is not a live SRAM observation and does not exclude later writes, alternate aliases, bulk operations, or DMA.

## Verification and remaining work

`tests/test_lpadc_registry_descriptor_base_round230.py` pins the image hash, registry row fields, method-table entries, pointer/argument-shaped data pair, both `[r0+0x10]` loads, computed slot range, distinctness from the four known records, and zero startup-copy template. Focused characterization: **2 passed**.

This narrows the base for one statically identified registry-row candidate. It does not prove table dispatch, method invocation, runtime table ownership/mutation, complete writer coverage, LPADC physical channel mapping, USB configuration, or hardware parity. Continue with bounded dispatch/argument provenance and computed, bulk, DMA, and indirect writer audits; keep static evidence separate from runtime and hardware claims. Device writes/flash still require separate user approval.
