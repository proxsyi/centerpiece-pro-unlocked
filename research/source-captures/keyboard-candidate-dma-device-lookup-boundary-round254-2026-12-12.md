# Round 254 — bound candidate DMA lookup and generic dispatch paths

**Evidence class:** offline candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. This traces the bounded `device_get_binding` registry and decoded direct lookup callsites, then checks a separate generic method-table dispatcher path. It does not establish runtime lookup, device identity at the dynamic caller, or API invocation. No USB/HID access, reset, write, erase, flash, or parity operation occurred.

## DMA object and registry

- Candidate `device_get_binding` entry `0x13920` has bounded raw span `[0x13920,0x1396c)`. Its start literal at `0x1396c` is `0x1e1e8` and is loaded to `r4` at `0x1392a`; its exclusive end literal at `0x13970` is `0x1e620` and is loaded to `r6` at `0x1392c`. The code compares `r4`/`r6` at `0x1392e` and branches into the record scan while `r4 < r6` at `0x13930`. Each record step adds 24 bytes at `0x1394c` and returns to the comparison at `0x1394e`.
- The half-open registry interval `[0x1e1e8,0x1e620)` therefore contains 45 24-byte records. DMA object `0x1e218` is record index 2 and its full 24-byte span is within the interval.
- The object's first word is pointer `0x23aff`, whose bytes form the NUL-terminated string `dma-controller@82000`. This is a string pointer despite its low bit being set; it is not being interpreted as a code pointer. The next words are configuration pointer `0x223d8` and API-table pointer `0x223ec`. The first API word is `0x0000dae5`, a Thumb-tagged entry targeting `dma_mcux_lpc_configure` at `0xdae4`.

## Decoded direct lookup callsites

A whole-image forced-Thumb `objdump` scan of the pinned image yielded three `BL` decodings to `device_get_binding` at `0x13920`:

| Call instruction | Name literal source | Name pointer | Decoded NUL-terminated name | Boundary status |
|---|---|---:|---|---|
| `0x7e80` | `0x7eac` | `0x236fb` | `HID_0` | Inside cataloged `[0x7e7c,0x7eac)` `bind_device_and_initialize_nested_fields` |
| `0x81e6` | `0x822c` | `0x237f2` | `EXT_POWER` | Raw call decoding in manifest gap `[0x81b2,0x827c)` |
| `0x823e` | `0x826c` | `0x237f2` | `EXT_POWER` | Raw call decoding in manifest gap `[0x81b2,0x827c)` |

The register-boundary test pins all three decoded call addresses, each literal word and string, the object's name/config/API pointers, the registry stride and bounds, and manifest ownership/gap classification. The two gap decodings remain leads, not independently validated function callers.

## Separate generic method-table dispatcher path

- Candidate dispatcher `iterate_table_entries_and_invoke_callback_with_offset` at `0x1900e` loads the API pointer from object offset `+8`, loads API slot `+0x10`, then executes `BLX r3` (`0x19014`, `0x1901c`, `0x19022`). The whole-image forced-Thumb scan found one direct `BL 0x1900e` decoding, at `0xcd16`, inside the cataloged `lfs_storage_mount_or_format` span `[0xcc90,0xcdee)`.
- At that caller, the bounded conditional path preserves entry `r0` in `r5` (`0xcc9c`), zero-extends the low byte of `[r5+20]` into `r0`, and passes `r4+0xec` in `r1` to lookup routine `0xa1f4` (`0xccc8`). Its raw bounded body compares the selector with each record's first byte and stores the matching record pointer through `r1` at `0xa232`. The caller reloads the record from `[r4+0xec]` at `0xcd04`; `0xcd0e` calls `0x17c2a`, which loads `[record+0xc]` and returns it in `r0`. The subsequent `0xcd12`/`0xcd14` setup changes `r1`/`r2` but preserves that `r0` for `BL 0x1900e`. The selector and chosen record are dynamic, so the actual object remains unresolved.
- DMA object's API table `0x223ec` has zero at slot `+0x10` (`0x223fc`), while slot 0 is `0x0000dae5` (`dma_mcux_lpc_configure`). If this dispatcher received object `0x1e218`, it would load the null `+0x10` slot and issue `BLX` through it; it would not invoke configure slot 0. This is a conditional object/table observation, not evidence that the LFS settings record is or is not the DMA object.
- This path does not resolve the separate `0x1858` dispatcher. Its two previously traced decoded direct callers select PWM object `0x1e5d8` / table `0x22518`, not DMA object `0x1e218` / table `0x223ec`; computed or indirect callers remain possible.

## Bounded conclusion and limits

None of the three decoded direct lookups supplies the DMA object's name `dma-controller@82000`; the cataloged lookup requests `HID_0`, and the two unowned call decodings load `EXT_POWER`. The direct generic dispatch paths reviewed here do not establish a call to DMA API slot 0: the `0x1900e` LFS path selects slot `+0x10` on an unresolved dynamic object, and the two known `0x1858` callers select the separate PWM object. This does **not** exclude computed or indirect lookups/dispatch, other callers, direct references to `0x1e218`, or runtime-generated pointers. The actual caller of `0x223ec[0]` remains unresolved; so do the caller's `param_1`/`param_3` at `0xdae4`, the packed writes at `0xdd52`/`0xdd64`, ADC0 FIFO0 request routing, and hardware behavior. Do not copy candidate-only settings into Rust.

Regression: `tests/test_dma_device_lookup_boundary_round254.py` (3 characterization tests). These are bounded static lookup/dispatch observations, not proof that `dma_mcux_lpc_configure` is unreachable or unused.

The two bounded `0x1858` PWM caller/object-selection observations are cross-referenced to `research/source-captures/keyboard-candidate-lpadc-known-pwm-dispatch-callers-round234-2026-12-12.md` and `research/source-captures/keyboard-candidate-lpadc-manager-method-argument-provenance-round235-2026-12-12.md`, with regression tests `tests/test_lpadc_known_pwm_dispatch_callers_round234.py` and `tests/test_lpadc_manager_method_argument_provenance_round235.py`. Those earlier records constrain only the two observed callers; they do not resolve computed or indirect callers.
