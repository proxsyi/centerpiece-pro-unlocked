# Round 289 — indexed slot-base literal-reference screen

**Date:** 2026-12-14 (local)

**Scope:** Offline candidate-static analysis and regression only. No device, USB/HID, reset, write, erase, flash, or parity operation.

**Branch:** `feature/keyboard-firmware`. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Does the full forced-Thumb candidate decode contain additional PC-relative literal loads of the indexed slot-base word `0x20000d00` beyond the bounded getter, mapper/check, and configurator routines?

**Observed direct literal-load result:** The exact little-endian word `0x20000d00` occurs four times, at pool offsets `0x13034`, `0x13054`, `0x1307c`, and `0x13164`. Each pool word has exactly one instruction-shaped PC-relative `LDR` reference in the full forced-Thumb decode:

| Load instruction | Raw operand / pool | Loaded word | Bounded local use |
|---:|---|---:|---|
| `0x13022` | `LDR r2, [pc, #16]` / `0x13034` | `0x20000d00` | Indexed getter adds `index*640` to the slot base |
| `0x13038` | `LDR r3, [pc, #24]` / `0x13054` | `0x20000d00` | Slot mapper compares the first base and then the base plus 640 |
| `0x1305a` | `LDR r5, [pc, #32]` / `0x1307c` | `0x20000d00` | Bounded two-slot check reads fields at base and base plus 640 |
| `0x130be` | `LDR r4, [pc, #164]` / `0x13164` | `0x20000d00` | Configurator combines the base with `index*640` |

The full image contains no exact little-endian literal word for slot-1 base `0x20000f80`, nor for cells `0x20000d04` and `0x20000f84`. This is compatible with the bounded code computing slot 1 as base plus 640; absence of those exact words is not evidence that other arithmetic, table, alias, or indirect paths do not exist.

Within the bounded paths already captured in Round 286, the configurator initializes other slot fields and does not store to slot `+4`; its helper loads `[slotBase+4]` and later stores through the loaded pointer, not back to the pointer cell. This round adds only a full-image direct literal-reference screen. It does **not** prove that every access to either pointer cell is represented by one of these four base literals, and it does not close the computed/indirect writer census.

## Pinned method and limits

Candidate length: **153,296 bytes**. Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembler: **GNU objdump 2.47.20260726**.

The regression runs:

```text
arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0 firmware/cp-pro-mcu-0.6.2-362dfdd.bin
```

Its parser identifies instruction-shaped lines using a bounded mnemonic/operand regex, then matches `LDR`-family lines whose objdump annotation names one of the four exact pool offsets. The full decode contained **57,940 instruction-shaped lines**. The test also searches the raw image for exact little-endian words and verifies the four pool values. Forced-Thumb decoding can include data as instruction-shaped lines; this screen covers annotated PC-relative literal loads only, not other address-generation forms, stores through aliases, indirect accesses, or runtime execution.

The prior Round 286 immediate-offset screen's 369 `STR`-family `[base,#4]` syntax matches are not reclassified as address-specific writes by this result. Round 286's bounded direct-call and helper analysis remains in `research/source-captures/keyboard-candidate-usbhsd-context-slot-object-pointer-provenance-round286-2026-12-14.md`.

## Regression and verification

Added `tests/test_usbhsd_slot_literal_references_round289.py` with two image-pinned characterization tests for candidate identity, exact slot-base literal locations, the absent exact slot-1/cell words, full-decode instruction count, and the complete four-entry literal-load reference set. These checks establish static byte/reference properties only.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_slot_literal_references_round289.py' -v
```

Result: **2 Round 289 tests passed**.

## Remaining work

Continue the writer investigation from def-use of computed slot bases and alternative aliases, and keep the mode-6 context trace separate. Effective USBHSD `DATABUFSTART`, complete computed/indirect writer coverage, scan mapping, runtime USB delivery, and hardware parity remain unresolved. Separate approval is still required before any device write or flash.
