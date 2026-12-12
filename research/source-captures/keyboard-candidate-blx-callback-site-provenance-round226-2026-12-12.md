# Callback-shaped BLX site provenance leads — Round 226 (2026-12-12)

## Scope and pinned image

Read-only analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Round 225 noted candidate `BLX r3` decodings at `0x1d1e4` and `0x1d962` without tracing their target sources. This round follows the bounded register and control flow for each site. It does not resolve the runtime target values or prove invocation.

## Site `0x1d1e4`: nested object field supplies `r3`

The manifest assigns `[0x1d164,0x1d1f0)` (140 bytes) to `copy_payload_append_crc16_and_notify`; the site is inside that exact extent. Forced-Thumb bytes and decodings:

| Address | Bytes | Decoding | Dataflow |
|---:|---|---|---|
| `0x1d1dc` | `20 68` | `ldr r0,[r4,#0]` | Load a nested object pointer |
| `0x1d1de` | `83 68` | `ldr r3,[r0,#8]` | Load its `+8` pointer |
| `0x1d1e0` | `db 69` | `ldr r3,[r3,#28]` | Load candidate callback from nested `+28` |
| `0x1d1e2` | `03 b1` | `cbz r3,0x1d1e6` | Skip if callback word is zero |
| `0x1d1e4` | `98 47` | `blx r3` | Indirect call with target from the two memory loads |

At the call, `r0` remains the nested object pointer loaded at `0x1d1dc`. The site therefore establishes a dynamic object-field target expression, not a statically known handler:

`r3 = *(uint32_t *)(*(uint32_t *)(r0 + 8) + 28)`

The bounded incoming candidate path is `route_context_state_callback` `[0x1ce2c,0x1ce88)`. Its `0x1ce6c` loads `r0=r5`, and after restoring saved registers at `0x1ce6e`, `B.W 0x1ce20` at `0x1ce72` tail-transfers to `tailcall_1d164_when_byte12_at_most_1` `[0x1ce20,0x1ce2c)`. That wrapper compares `[r0+12]` to 1 and, on the at-most-1 path, tail-branches at `0x1ce26` to `0x1d164`. The whole-image forced-Thumb transfer scan found this as the only decoded direct transfer to `0x1d164` (a `B.W`, not a `BL`). These are bounded conditional candidate code paths; entry/reachability of the outer callback and live object contents remain unverified.

No callback-slot producer or complete caller/table provenance for the nested `+8` / `+28` fields was established. Do not infer that this dispatch targets an INPUTMUX helper or a DMA callback.

## Site `0x1d962`: timer object callback field

The manifest assigns `[0x1d952,0x1d98c)` (58 bytes) to `z_impl_k_timer_stop`; the site is inside that extent. The relevant bytes are:

| Address | Bytes | Decoding | Dataflow |
|---:|---|---|---|
| `0x1d95c` | `63 6a` | `ldr r3,[r4,#36]` | Load callback from timer-object offset `0x24` |
| `0x1d95e` | `0b b1` | `cbz r3,0x1d964` | Skip if callback word is zero |
| `0x1d960` | `20 46` | `mov r0,r4` | Pass timer object in `r0` |
| `0x1d962` | `98 47` | `blx r3` | Indirect call through the loaded field |

The handler value is object-dependent: `r3 = *(uint32_t *)(timer + 0x24)`. The pinned whole-image forced-Thumb listing contains one direct `BL 0x1d952`, at `0x18bf4`; in the Round 226 manifest snapshot, that callsite fell in a gap and was only a lead. The checked-in C-like caller did not independently establish its boundary/reachability at that checkpoint. Round 227 later reconciles and extends the containing LPADC entry; see the correction below.

No write/registration path for this timer field, callback value, or runtime invocation was established. This generic timer path is not evidence of an INPUTMUX helper target.

## Verification and limitations

- Added `tests/test_blx_callback_site_provenance_round226.py`, pinning the candidate hash, manifest owners, callsite instructions and nested target dataflow. Its initial gap assertion reflects the Round 226 manifest snapshot and is superseded by Round 227.
- Focused characterization tests: **2 passed**.
- These are forced-Thumb candidate decodings and bounded static dataflow only. They do not prove all instruction boundaries, outer-entry reachability, actual callback registration/value, or execution.
- No Rust/build input changed; no hardware/HID access, reset, write, erase, flash, or parity operation; no staging, commit, or push.

Next offline at the Round 226 checkpoint: locate candidate writers/registrations for the nested object `+8`/`+28` target and timer `+0x24` field, first resolving the then-current manifest gap around `0x18bf4`. Round 227 supersedes that boundary task; callback value/registration and runtime behavior remain unresolved.

## Later boundary reconciliation — Round 227

Round 226's gap classification was accurate for its then-current manifest, which ended `process_lpadc_conversion_result_and_signal_completion` at `0x18bf0`. Round 227 verified that conditional branches at `0x18b9c` and `0x18ba8` reach the block at `0x18bea`; when `[r4+0x90]` is nonzero, execution continues through the timer-stop `BL` at `0x18bf4`. The owning raw-reconstructed extent is now `[0x18b1e,0x18c02)`, so `0x18bf4` is a bounded static caller. This does not establish runtime execution or the timer callback value. The four bytes `[0x18c02,0x18c06)` remain unassigned; a Thumb-tagged word `0x18c03` at `0x223bc` is a separate entry lead, not proof of invocation. See `keyboard-candidate-lpadc-timer-stop-caller-extent-round227-2026-12-12.md` and `tests/test_lpadc_timer_stop_caller_extent_round227.py`.
