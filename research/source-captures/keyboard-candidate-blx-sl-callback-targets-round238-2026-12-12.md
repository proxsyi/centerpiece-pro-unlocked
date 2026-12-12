# Candidate BLX-sl callback-target follow-up — Round 238 (2026-12-12)

## Scope and image identity

This bounded candidate-static trace follows the two literal-backed callback
arguments passed into `lfs_fs_traverse_` from the Round 237 provenance work.
It does not claim runtime dispatch or hardware behavior. Candidate image:
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Callback arguments into `lfs_fs_traverse_`

At `0x1198c`, the `lfs_alloc` path loads the word at `0x11a08` (`0x0001bd73`)
into `r1`, then calls `lfs_fs_traverse_` at `0x1198e`. Its Thumb-cleared entry
is `0x1bd72`, the existing `lfs_alloc_lookahead` manifest entry. The callback
is forwarded by the three bounded calls from `lfs_fs_traverse_` to
`lfs_ctz_traverse` at `0x118aa`, `0x1190a`, and `0x11926`; Round 237 traces
those callbacks to the two local `BLX sl` sites.

At `0x11a10`, the `lfs_fs_size_`-named source extent loads the word at
`0x11a24` (`0x0001bdd7`) into `r1`, then calls `lfs_fs_traverse_` at `0x11a16`.
The Thumb-cleared target is `0x1bdd6`. Exact-byte inspection at that address
shows a ten-byte leaf:

```text
0x1bdd6  ldr  r3, [r0, #0]
0x1bdd8  adds r3, #1
0x1bdda  str  r3, [r0, #0]
0x1bddc  movs r0, #0
0x1bdde  bx   lr
```

Raw bytes are `03 68 01 33 03 60 00 20 70 47`. This supports the narrow
behavior description “increment the 32-bit value addressed by `r0`, return
zero.” The entry occupies the manifest gap `[0x1bdd6,0x1bde0)` between
`lfs_fs_preporphans` `[0x1bdba,0x1bdd6)` and `lfs_deinit` `[0x1bde0,0x1be0c)`;
it is cataloged as `raw-reconstructed`, not as a fully verified source routine.

The exact Thumb-tagged word `0x1bdd7` occurs once in the image, at literal pool
`0x11a24`; the exact untagged word `0x1bdd6` has no stored-word occurrence.
A forced-Thumb exact-instruction-start scan finds the bounded direct callers
to `lfs_fs_traverse_` at `0x1198e` and `0x11a16`, and to `lfs_ctz_traverse`
at `0x118aa`, `0x1190a`, and `0x11926`. These are bounded decoded-transfer
results, not a proof that computed/indirect callers do not exist.

## Limits

This evidence links one literal-backed callback argument from the
`lfs_fs_size_`-named extent through `lfs_fs_traverse_` to a cataloged leaf whose
local instructions increment the word addressed by `r0`. It does not establish
that either traversal or callback executes at runtime; prove all callers or
callback sources; identify the pointed-to object's semantic role; or resolve
any other indirect-call target. The inferred helper name is descriptive, not a
recovered original symbol. No INPUTMUX relationship, board mapping, USB
behavior, or physical-device parity is inferred.

The image-pinned regression is `tests/test_blx_sl_callback_targets_round238.py`.
No device/HID access, reset, write, erase, flash, or parity operation occurred.
