# Round 283 — extend the candidate USBHSD `DATABUFSTART` writer screen

**Date:** 2026-12-13

**Scope:** offline, candidate-static analysis only; no device, USB/HID, reset, write, erase, or flash operation.

**Branch context:** `feature/keyboard-firmware`; candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question

Does extending the Round 281 immediate-offset screen across every positive-size `MANIFEST.csv` extent, then tracing the USB-region hits, indexed helper calls, and one selected manifest-gap method, establish every possible USBHSD `DATABUFSTART` writer?

## Result

No. This narrows several candidate stores and rules out the six observed direct helper calls to one indexed helper as USBHSD writes. It does **not** complete a writer census. In particular, the candidate mode-6 state pointer at context `+0x164` is not initialized by the bounded mode-6 initializer, so the pointer consumed by a separate indexed store at `0x1b0f6` remains unresolved. Register aliases, computed/indirect paths, manifest gaps, and runtime state are not ruled out. The effective USBHSD `DATABUFSTART` value remains unknown.

## Pinned image and method

- Candidate size: 153,296 bytes.
- Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Disassembler: `arm-none-eabi-objdump`, GNU Binutils `2.47.20260726`, forced Thumb mode.
- The bounded inventory parsed 57,940 instruction-shaped lines across 1,035 positive-size manifest intervals. This is a decoder/pattern screen, not proof that each decoded line is executable code.
- Screened manifest-owned `STR`-family instructions whose immediate base operand is a general-purpose register and whose displacement is `#12`/`#0xc`. It found 87; normalized hit-list SHA-256: `77659f371a7971fe5f420c5ccd6db57d2561592546edb03bcca73eccada7441c`.
- Six hits lie in the selected USB glue/USB-device-controller ranges: `0xd45e`, `0xd532`, `0xd542`, `0x1afe0`, `0x1b0f6`, and `0x1b158`. The regression pins both the six-address list and its instruction families.

## Bounded findings

### USB glue and endpoint-state records

`usb_dc_attach` stores a value at `[r4,#12]` at `0xd45e`; the bounded sequence loads `r4` from the literal at `0xd494`, whose word is `0x200049b8`. This is an internal-SRAM global/context pointer in this code path, not evidence that `r4` is the USBHSD register base.

`usb_dc_ep_configure` loads the same global root from literal `0xd5a8` (`0x200049b8`), reads the endpoint-record-array pointer at root offset `0xb4`, and scales the endpoint index by 24 bytes. Its stores at `0xd532` and `0xd542` target `[r6,#12]` in that array. The attach literal `0xd498` supplies array base `0x20007674`; the selected endpoint bound is 0–11, placing these record fields in internal SRAM. These stores do not establish a controller-register write.

### Default-state routine and context `+0x164`

In `USB_DeviceLpc3511IpSetDefaultState` `[0x1b0da,0x1b15c)`, the store at `0x1b0f6` is `str r3,[r2,#12]` after `r2` is loaded from `[r0,#356]` (context `+0x164`). The following indexed store writes through that same pointer at offsets 16, 20, …, 92. This pointer is distinct from the controller base loaded from context `+0x160` later in the routine. Mode 4 explicitly supplies `0x40100100` for context `+0x164`; the repository's LPC5526 linker script places USB SRAM at `0x40100000..0x40104000`. That SDK linker layout is supporting context, not proof of the vendor image's link layout.

The bounded mode-6 initializer `[0x10aa0,0x10b32)` selects USBHSD base `0x40094000` and speed byte 1, but has no store to context `+0x164`. Thus the effective value of `+0x164` for a mode-6 context, and whether it could alias a controller register base, remain unknown. The `0x1b0f6` store is not excluded as an indirect/computed candidate on the evidence here.

The store at `0x1b158` is reached only through the zero-speed branch in this bounded routine. On that branch, `r3` still holds the controller base loaded from context `+0x160`; `0x1b156` loads `r2` from context `+4`, and `0x1b158` stores that value to `[controllerBase+0x0c]` before branching to the common continuation. With the mode-6 initializer's speed byte 1, execution instead takes the nonzero-speed path, reads `[controllerBase+0x0c]` into `r3` at `0x1b122`, and then sets `r3` to zero at `0x1b124`; it does not execute the `0x1b158` store. This explains only the bounded local branch behavior and does not establish that the routine is called with this exact context or the controller's runtime state.

### Other USB-region immediate-`#12` hits

`0x1afe0` updates a field in the endpoint state used by the endpoint-prime path. At `0xd532`/`0xd542`, the targets are endpoint-record fields described above. None of these local target calculations establishes the USBHSD base.

### Indexed helper `0x1ac06`

The helper span `[0x1ac06,0x1ac14)` computes an indexed address from its arguments and stores the low 20 bits of the packed value: `base + 4*index + (packed >> 20)`, with payload `packed & 0x000fffff`. The full-image direct-`BL` scan found six callsites: `0x3210`, `0x61a2`, `0x61ac`, `0xd198`, `0xdd52`, and `0xdd64`. Their bounded caller spans load helper bases from literals `0x326c`, `0x63ac`, `0xd1c4`, and `0xdeb0`; each literal contains `INPUTMUX_NS` (`0x40006000`). The call setups in those spans supply that base. The prior Round 270 caller-bound analysis constrains these six direct paths: fixed targets include `0x40006004`, `0x40006008`, and `0x400060e4`; the output-channel maximum is `0x400064bc`; the two DMA-configure maxima are `0x400073f7` and `0x400071fb`. All are below USBHSD base `0x40094000`. Thus these six bounded direct calls do not identify a USBHSD `DATABUFSTART` writer. This excludes only those call paths under their analyzed guards/argument bounds; it does not cover computed addresses, aliases, indirect calls, or other helpers. See `tests/test_inputmux_direct_writer_bounds_round270.py` and `tests/test_dma_dynamic_context_record_round212.py`.

### Selected transfer-method manifest gap

The word at `0x22348` is `0x1b337`, selecting Thumb entry `0x1b336`; the method span `[0x1b336,0x1b378)` is outside the current manifest extents. Its bounded path checks a row index against 12, computes `r4 = r0 + 28*row`, and uses `STRD` at `0x1b35e` to write two endpoint-state record fields at offset 12. The Round 278 callsite supplies the initialized state/context pointer in `r0`. The selected calculation lies in internal SRAM for the bounded row range and is not a direct write to `[context+0x160]+0x0c`. This is one selected gap path, not a complete gap audit.

### Exact constants and instruction-form limits

The image contains the exact word `0x40094000` only at `0x10b3c`, and `0x40084000` only at `0x10b44`; exact words `0x4009400c` and `0x4008400c` are absent. The full forced-Thumb listing contains 158 `MOVW`-shaped instructions and no `MOVT`-shaped instruction. These searches do not exclude a base-plus-offset construction, register alias, loaded pointer, helper, table dispatch, or indirect store.

## Regression and verification

Added `tests/test_usbhsd_databufstart_writer_census_round283.py` with seven candidate-image-pinned tests. It pins the candidate identity, relevant function extents and raw-byte hashes, manifest rows/gap, immediate-store hit count/list digest, selected mode-6/default-state branches, both USB glue roots and endpoint-record bounds, indexed-helper callsites/arguments, and the exact-constant screens.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_databufstart_writer_census_round283.py' -v
```

Result: **7 tests passed**. This test suite verifies static bytes, decoded patterns, and bounded calculations only. It does not exercise firmware or hardware.

## Limits and next offline step

The full effective `DATABUFSTART` value and all writer paths remain unresolved. Continue by tracing all producers of mode-6 context `+0x164`, expanding computed/indirect stores and relevant initialization callsites, and auditing selected manifest gaps before making any whole-image writer claim. Keep USB Rust transport unwired until controller, descriptor, board, and runtime facts are established. No runtime initialization, IRQ/queue behavior, controller acceptance/completion, bus delivery, host receipt, enumeration, physical scan/ADC mapping, protected-tail recovery, or hardware parity is established here. Separate approval is still required before any device write or flash.
