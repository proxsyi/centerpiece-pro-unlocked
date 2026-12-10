# Round 136: keymap root callback metadata initializer

## Scope

Static/offline analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` only (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction or firmware execution.

## `0x16992` — `initialize_keymap_root_callback_metadata`

The raw Thumb body is 38 bytes, exactly `[0x16992,0x169b8)`. It begins with `PUSH {r3,r4,r5,lr}` and ends at `0x169b6` with a branch to the shared `POP {r3,r4,r5,pc}` at `0x169ae`. The next cataloged entry begins at `0x169b8`; the body has no literal pool.

The function receives a metadata pointer in `r0`. It writes zero to the word at `+8` and 20 to the word at `+12`, then calls `read_u8_at_0x20009bff_plus_index_or_0xff` for indices 0 through 3. That helper reads the indexed byte from the layer-order table at `0x20009bff`. If the first `0xff` is found at index `i`, the function stores `4 - i` at `+8`; if no index returns `0xff`, the `+8` word stays zero. The raw `r0` return is the last helper result (the `0xff` sentinel when found, otherwise the byte read at index 3). The three raw callers overwrite/discard that return.

A full-image raw disassembly found direct calls at `0x7c4c`, `0x7cc8`, and `0x7d3c`. Each sets `r0` to a stack metadata record; the subsequent code overwrites `r0` before using it. The registered `getKeymap` handler at `0x7d2c` contains the `0x7d3c` call. The containing boundaries of the other two call sites are not cataloged here. The `+8` value may represent available layer capacity in the schema context, but that intended meaning remains an inference; the name and source model describe the observed metadata initialization.

## `0x169b8` — `return_zero_0x169b8`

The existing four-byte entry has raw instructions `MOVS r0,#0; BX lr`, exact extent `[0x169b8,0x169bc)`. A full-image raw branch/call scan found no direct branch or call to it. The word at image offset `0x256c4` is `0x169b9`, a Thumb-tagged pointer reference only; it does not establish registration or invocation.

Nearby words at `0x256b4`, `0x256c0`, and `0x256c8` reference Thumb addresses `0x1698f`, `0x169c1`, and `0x169bd`. These remain leads, not proof of dispatch. The adjacent code at `0x1698e` is a four-byte tail branch to `0x94b0`; `0x169bc` is another four-byte return-zero body, and code begins at `0x169c0`. No direct branch/call to these pointer targets was found, and table ownership/dispatch remains unresolved, so they are not added or named based on pointer words alone. This preserves the raw-census limitation rather than inferring entries from references alone.

## Verification

Reproduction: raw Thumb disassembly around `0x1698e–0x169f0`; full-image raw branch/call scan for `0x16992`, `0x169b8`, and adjacent leads; little-endian pointer scan at image offsets `0x256b4–0x256c8`; source and manifest cross-check. Validation: all 976 manifest/source headers reconcile by address/name/size/order; tests 1/1; treemap 21 modules; `git diff --check` clean; firmware SHA-256 unchanged. The adjacent-extent sweep remains provisional at 544 positive gaps/29 overlaps/33,854 uncovered bytes. Static/offline only; no device interaction, firmware build, flash, reset, commit, or push.
