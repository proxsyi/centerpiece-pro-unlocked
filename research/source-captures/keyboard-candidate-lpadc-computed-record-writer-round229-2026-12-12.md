# Round 229 — candidate computed LPADC record-writer path

**Evidence class:** candidate-static raw-image dataflow and exact-image pointer-word scan. This identifies a computed writer candidate and a conditional SRAM alias; it does not establish the runtime base value, object ownership, dispatch, or execution.

## Pinned image and known record range

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The four previously characterized records occupy `[0x20000990,0x20000a20)`: starts `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc`. Round 228's exact-pointer and `LPADC_SetConvCommandConfig` store audit remains valid for the twelve bounded literal paths it examined. This round follows a distinct computed path; it does not turn Round 228's bounded negative result into a complete writer census.

## Parser write path

Manifest entry `parse_and_initialize_endpoint_descriptor` is bounded to `[0x1889e,0x18918)` (122 bytes). Candidate instructions establish this dataflow:

- `r7 = (byte [r1+4]) & 31`; values above 14 return before the write path.
- `r6 = [r0+16]` is a dynamic context base. A 16-bit field at `[r1+2]` must equal zero before the record is cleared.
- The candidate computes `r6 + 0xb4 + 36*r7` and passes that address to `0x1a94a` at `0x188cc`.
- The bounded helper `[0x1a94a,0x1a95e)` fills 35 bytes beginning at input pointer +1, then stores zero at the original pointer. Thus this call clears a 36-byte slot.
- Later stores set the slot's first byte at `base + 0xb4 + 36*index`, and, on the path whose input bytes 0 and 1 equal `8` and `5`, store a word at `base + 0xb8 + 36*index` (slot offset +4). The final length/type checks occur after the clear, so some rejected descriptor paths may already have cleared a slot if executed.

These are computed writes through the dynamic context pointer, not stored exact pointers to the record interior. The raw path does not itself supply a constant value for `[r0+16]`.

## Bounded LPADC consumer correlation

The separately bounded `apply_lpadc_command_config_under_semaphore_guard` entry begins at `0x18a04`. Its raw setup also loads the context pointer from `[r0+16]`, starts at `base + 0x2ac`, and walks backward in 36-byte steps across 15 candidate slots. On selected branches it saves the current record pointer in a stack local and calls `LPADC_SetConvCommandConfig` at `0x18a74`/`0x1a8ce`.

The parser and consumer therefore use the same per-object field and compatible 36-byte slot formula in candidate code. This is strong candidate-static evidence of a producer/consumer relationship for an LPADC configuration table, but a shared field offset does not establish which runtime object or RAM base either method receives.

## Conditional alias to the four known SRAM records

If the dynamic context base equals `0x200008dc`, then:

`0x200008dc + 0xb4 + 36*index`

maps indices 0–3 exactly to `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc`. The 15-slot candidate table would span `[0x20000990,0x20000bac)` under that same assumption. Only the first four slots are the previously established record range; no ownership claim is made for later addresses.

A whole-image byte-offset scan found no exact stored word `0x200008dc`. Candidate data at `0x223b0` contains Thumb-tagged words `0x1889f` and `0x18a05`, and the table address `0x223b0` occurs at image offset `0x1e598`. This supports a table-shaped reference to the two bounded methods, not proof that a dispatcher calls them. Arithmetic construction, runtime field writes, indirect dispatch, and actual invocation remain unresolved.

## Regression and next work

`tests/test_lpadc_computed_record_writer_round229.py` pins the image hash, parser and consumer instruction windows, 36-byte clear helper, table-shaped references, conditional address arithmetic, and absence of the exact context-base word. Focused characterization: **3 passed**.

Next offline step: trace the initialization/writer chain for the object field at `+0x10`, then determine whether it can resolve to `0x200008dc` (or another base overlapping the four known records). Continue auditing other arithmetic, bulk, DMA, and indirect writers. Do not translate the conditional alias or inferred record values into Rust until the object/base and behavior are supported.

Full Python suite: **355 passed, 0 failed**. Progress: **1,030/1,030** named definitions; **15/38** normal-mode commands historically confirmed live; **259,584/262,144** flash bytes backed up and hash-verified; **0/10** write-class operations hardware-tested. Treemap: **21 modules**. Rust inputs/build configuration unchanged; Round 215 remains the latest host/clippy/Cortex-M33 gate. No hardware/HID access, reset, write, erase, flash, parity, staging, commit, or push occurred.
