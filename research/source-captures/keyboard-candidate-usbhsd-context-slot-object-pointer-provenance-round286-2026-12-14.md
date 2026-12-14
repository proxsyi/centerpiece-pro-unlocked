# Round 286 — bound the indexed slot’s `+4` object-pointer provenance

**Date:** 2026-12-14 (local)

**Scope:** Offline candidate-static disassembly and regression only. No device, USB/HID, reset, write, erase, flash, or parity operation.

**Branch:** `feature/keyboard-firmware`. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`.

## Question and result

Can the value loaded from indexed slot `+4` at `0x1318a` be resolved, so the later store through `[r4+12]` at `0x13232` can be classified relative to USBHSD `DATABUFSTART`?

**Partially, under the candidate reset-copy model.** The existing Round 206 regression pins a candidate reset/startup path into `z_data_copy` and its copy-helper path: if reached, it copies image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)`. The indexed slot `+4` cells are in that initialized-data interval. Mapping each cell through the copy interval gives these candidate initial values:

| Slot base | `slot+4` cell | Image source offset | Copied pointer value | If `0x13232` is reached with that unchanged value: store address / stored value |
|---|---|---:|---:|---|
| `0x20000d00` | `0x20000d04` | `0x24940` | `0x20000690` | `0x2000069c` / `0x200006e2` |
| `0x20000f80` | `0x20000f84` | `0x24bc0` | `0x200007e8` | `0x200007f4` / `0x2000083a` |

The corresponding copied object words at `0x20000690` are `0x1e278, 0x1e290, 0, 0, 0, 0`; at `0x200007e8` they are `0x1e260, 0x1e260, 0, 0, 0, 0`. The bounded configurator initializes other slot fields but does not store to slot `+4`. Its helper at `0x1316c` loads `r4=[slotBase+4]`, calls `storage_device_pointer_valid` on the first two words through `r4`, then computes `r4+82` and stores it at `[r4+12]`; it also stores the slot base at `[r4+76]`.

Thus, **for the bounded direct caller and only if the candidate reset copy ran and neither slot cell was later overwritten**, the `0x13232` store address is in the SRAM data interval rather than USBHSD `DATABUFSTART` (`0x4009400c`). This does not establish reset execution, helper invocation, the store's conditional branch being taken, or current runtime values; it does not exclude later writes, aliases, or other indirect/computed paths. The effective register value and complete writer census remain unresolved.

## Bounded references and fields

A full-image forced-Thumb direct-`BL` screen found these instruction-shaped direct call references:

| Target | Direct caller(s) | Bounded role |
|---|---|---|
| `0x13014` | `0x1ce8c` | Return indexed slot base when its `+0x18` bit is set |
| `0x13038` | `0x138e4` | Map the slot base or slot-1 base back to index 0/1 |
| `0x13080` | `0x5f0c` | Configure the selected indexed slot |
| `0x1316c` | `0x1313a` | Helper called by the slot configurator |

This is a direct forced-Thumb `BL` screen only. It does not rule out computed or indirect references, establish execution, or constitute a complete writer census.

In the bounded `0x13080` setup, index is restricted to 0 or 1 and the slot base is `0x20000d00 + index*640`. The body initializes the lock at `+0x18`, calls mutex/semaphore/work initializers with slot-relative addresses `+0x1c`, `+0x30`, and `+0x48`, clears queue words at `+0x274/+0x278`, and stores to `+0x0d`, `+0x14`, and `+0x27c`. It does not store to `+4`. This describes that bounded body and its visible call arguments; indirect callees and initialization paths outside the inspected extents remain open.

The getter at `0x13014` computes the slot base from the same literal and stride. Its only direct caller found is `0x1ce8c`; the bounded queue consumer uses the returned base at `+0x274/+0x278`, not `+4`. The mapper at `0x13038` compares against slot 0 and slot 1 and returns an index; its only direct caller found is `0x138e4`. Neither bounded consumer resolves the pointer value in the slot’s `+4` cell.

The pointer-cell addresses for the two slots are `0x20000d04` and `0x20000f84`; neither occurs as a full-word literal in the candidate. Their initial values are instead established conditionally through the bounded startup data-copy map and the source bytes above. The literal scan does not rule out later arithmetic, table-based, callback, or indirect writes.

## Pinned evidence

Candidate length is 153,296 bytes; candidate SHA-256 is `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

| Span | Length | SHA-256 |
|---|---:|---|
| `[0x13014,0x13034)` getter | 32 | `d4f15d37b840d2a3fb32e9f3b7327a7523ab20032f8b83b137f4a12c8fd0e708` |
| `[0x13038,0x13054)` mapper | 28 | `1adf0200d1ea8544dd21c7eb2fe17d1f90efbe4206444b35181afa686044e17f` |
| `[0x13080,0x1316c)` bounded configurator | 236 | `b38ebcb4821fd70bccf88565ea0242903d83c1e8e0b72e92af3f4955ed7cc007` |
| `[0x1316c,0x132bc)` helper bytes and trailing pool boundary | 336 | `5c0b427a0396ff30aa46dd3945a50140c84930b68408ed0e2bde155939d728f9` |
| `[0x138d2,0x13920)` dispatcher queue-path excerpt | 78 | `fc5201e41bf7029d28931433584330f65683ba459f6af9d8381bac159528e945` |
| `[0x1ce88,0x1cebc)` queue consumer | 52 | `37115025d116f5475692b687d3fd343a7507875fbb05361963bf2f30de7d8448` |
| `[0x1d220,0x1d236)` `storage_device_pointer_valid` | 22 | `e8856bce08341e8e001d1a153390aea95729d5a73b0dda04222103fff9a4697c` |
| `[0x24940,0x24944)` slot-0 pointer initializer | 4 | `8bd2208e5c64e9363f9b3e973867f6a74571b8c7783a645cc8e602d743cd081f` |
| `[0x24bc0,0x24bc4)` slot-1 pointer initializer | 4 | `64f7753e815fe217adb1a519c8c9a712afc539950f8633252b5fa8501e5fc11f` |
| `[0x242cc,0x242e4)` slot-0 pointed-object initial fields | 24 | `e5025b8b27a952250283c9b19c7656820e1edf5f60c0779d4b14abb3c3b8755c` |
| `[0x24424,0x2443c)` slot-1 pointed-object initial fields | 24 | `2966999b671a152bdac81852f04b1315da065147137f7aab7b004dddd80b6e47` |

The `[0x1316c,0x132bc)` span is a pinned inspection window in a manifest gap, not a claim that the image’s executable function boundary has been fully cataloged. Forced-Thumb decoding can include non-code bytes.

## Regression and verification

Added `tests/test_usbhsd_context_slot_object_pointer_provenance_round286.py` with seven image/span-pinned tests for candidate identity, the immediate-`#4` screen, the direct-call screen, the bounded slot setup, conditional initialized values for both `slot+4` cells, the helper's pointer use, and the queue/mapping consumers. The existing `tests/test_lpadc_record_initial_values_round206.py` independently pins the reset/startup-to-copy path and its source/destination constants.

Focused command:

```text
python3 -m unittest discover -s tests -p 'test_usbhsd_context_slot_object_pointer_provenance_round286.py' -v
```

Results: **7 Round 286 tests passed** and **4 Round 206 startup-copy tests passed**. The Round 286 tests pin the four newly mapped raw data spans, compute the conditional store destinations from the copied pointer values, and reproduce the bounded full-image screen. The final serial Python suite passed **517/517**.

## Limits and next offline step

A follow-up full-image forced-Thumb screen parsed **57,940 instruction-shaped lines**. Of these, **369** matched the bounded `STR`-family immediate-offset form `,[base,#4]` (including `rN`, `sp`, `lr`, `pc`, `sl`, `fp`, and `ip` bases); **85** matching starts are outside positive-size manifest extents. The normalized hit-list SHA-256 is `8cda930e70ba3d5b0a9881f5bf2016263025cb8b4f1d3378b02dc7bdc28a5ba5`. The parser is pinned against the recognized `strb.w r6, [sp, #4]` line at `0x131da`; this screen excludes post-indexed and register-indexed forms and is not a writer census or address-provenance result. Forced-Thumb decoding can include non-code bytes. Continue tracing any later writes to `0x20000d04`/`0x20000f84` and aliases of their pointees, then expand computed/indirect USBHSD writer coverage. Effective `DATABUFSTART`, runtime execution, controller acceptance, host delivery, and hardware parity remain unverified. Device write/flash still requires separate approval.
