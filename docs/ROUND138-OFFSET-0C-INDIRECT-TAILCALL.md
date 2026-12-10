# Round 138 — indirect callback tail-call at `0x1c2a0`

## Scope and boundary

This is static/offline analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device access or firmware execution was performed.

The existing four-byte manifest entry is exactly `[0x1c2a0,0x1c2a4)`. Raw Thumb at `0x1c2a0` is `LDR r3,[r0,#12]`; at `0x1c2a2` it is `BX r3`. The pointer at object offset `+0x0c` becomes the branch target. At callback entry, `r0`, `r1`, `r2`, and SP are unchanged; `r3` is replaced by the target address. The wrapper changes no stack state, so the callback's `r0` result returns directly to the original caller. The preceding cataloged `lfs_dir_alloc` extent ends at `0x1c2a0`; the next entry begins at `0x1c2a4` with a separate push/prologue.

## Direct callers and observed flow

A full-image Thumb disassembly found exactly three direct `BL` instructions to `0x1c2a0`; each lies within a cataloged, reachable caller extent:

| Call site | Caller extent/name | `r0` at call | `r1` at call | Return use |
|---|---|---|---|---|
| `0x11a46` | `[0x11a28,0x11b0c)`, `lfs_file_relocate` | `[r4,#0x68]` | `r8`, loaded from the allocation output slot | Saved from `r0`; tested for zero and `-84` |
| `0x11b76` | `[0x11b10,0x11cee)`, `lfs_dir_compact` | `[r4,#0x68]` | `[r5,#4]` | Tested for zero and `-84` |
| `0x1c570` | `[0x1c474,0x1c6e0)`, `lfs_file_flushedwrite` | `[r6,#0x68]` | `r9`, loaded from the allocation output slot | Saved from `r0`; tested for zero and `-84` |

`r2` also reaches the indirect target unchanged, but its value is not a stable third callback input across these sites: it is allocator residue at `0x11a46` and `0x1c570`, and `0xffffffff` at `0x11b76`. `r3` is overwritten with the callback pointer. The wrapper itself does not set up stack arguments; its unchanged SP is forwarded. The stable source-level callback interface supported by all three callers is the object/value pair in `r0`/`r1`. Target-specific use of residual `r2` or caller stack is unresolved; the C source explicitly labels its two-argument callback expression as an ABI/evidence abstraction rather than a complete model of arbitrary register state.

## Changes and limits

Renamed the existing source/manifest entry to `tailcall_callback_from_r0_plus_0x0c_return_r0`, corrected its source model to return the callback's `r0`, and corrected the `lfs_dir_compact` call to pass the raw `r0` and `r1` values. Added a focused regression test for the raw entry, all three full-image direct call sites, and source/manifest call mapping.

No callback target address, dynamic target implementation, registration path, or runtime invocation is established. This is not evidence of device behavior. The broader function census remains provisional because the established extent sweep still has gaps and overlaps.

Coverage after this rename: 703/976 (72.03%), 273 unnamed. The provisional 75% threshold is 732, requiring 29 more names. Hardware metrics are unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
