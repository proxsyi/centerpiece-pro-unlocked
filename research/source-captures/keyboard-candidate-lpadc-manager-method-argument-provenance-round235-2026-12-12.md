# Round 235 — caller-proven manager argument on one dispatcher path

Date: 2026-12-12\
Evidence class: candidate-static raw-image words and bounded forced-Thumb disassembly.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred.

## Exact stored manager-object references

An unaligned byte-offset scan of the complete 153,296-byte candidate finds the exact little-endian word `0x0001e608` at offsets `0x6534`, `0x66e8`, and `0x1e19c` only. The literal at `0x6534` is consumed by `LDR r0,[PC,#20]` at `0x651e` inside bounded entry `clamp_3_to_100_store_byte_and_invoke_callback`, `[0x650c,0x6530)`. The word at `0x66e8` is loaded at `0x66b2` by a different function, which calls `storage_device_pointer_valid` at `0x1d220`; the data pair at `[0x1e198,0x1e1a0)` is `(0x192f3,0x1e608)` and is not assigned a role here.

## Bounded manager-method call path

At `0x651e`, the caller loads manager object `0x1e608` into `r0`; at `0x6520` it loads the object's `+8` method-table pointer `0x224ac`; at `0x6522` it loads table slot `+16`, whose candidate word is Thumb-tagged `0x1927d` (entry `0x1927c`). On the non-null method path, `0x6526` sets `r1=0` and `0x6528` tail-branches through `r3`. The caller thus supplies the concrete candidate object and zero index to the method.

Entry `0x1927c` loads the descriptor from manager `+4` (`0x22494`), obtains candidate count 1, and checks `count <= index`; with this caller's `index=0`, the bounds branch is not taken. The method loads child-array pointer `0x2249c`, scales the index by 16, loads its sole child `0x1e5d8` into `r0`, and calls dispatcher `0x1858` at `0x192b4`. The child object's `+8` table pointer is `0x22518`, with first words `(0x19565,0x1952f)`, distinct from the ADC registry row's table `0x223b0`, which starts `(0x1889f,0x18a05)`.

This upgrades one known direct-dispatch path: for the literal-backed non-null path in `0x650c`, the method's incoming object/index and selected child are established candidate-statically, rather than merely conditional on `r0=0x1e608`. It does not identify the runtime state of the method-table slot, prove execution, exclude other callers/objects, or establish complete LPADC record writers. The other exact manager-pointer occurrences at `0x66e8` and `0x1e19c` are not traced into this dispatcher by this evidence.

## Regression

`tests/test_lpadc_manager_method_argument_provenance_round235.py` pins the image hash, every byte-offset occurrence of `0x1e608`, literal-backed caller instructions, manager/method/descriptor/child words, and the method's index-zero path into `0x1858`. Focused test: **1 passed**.
