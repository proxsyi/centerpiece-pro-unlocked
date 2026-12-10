# Round 152 — Context-field reset and fixed-buffer releases

## Scope and evidence

Static analysis only of the public update-candidate firmware `0.6.2-362dfdd`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device access or firmware execution was performed.

The entry at `0x10b48` is 82 bytes, exact interval `[0x10b48,0x10b9a)`. Its raw-byte SHA-256 is `3404384e8b07fea2a301b9a0d79831e2e862e373278fb81eb0cb7926d13bd676`. The following literal at `0x10b9c` is `0xc000ffff`; the load at `0x10b52` resolves there and supplies the value stored at offset `+0x20` in the structure reached through input `r0 + 0x160`.

## Reconstructed behavior

- Null input returns `3` immediately.
- For non-null input, load the nested pointer at `[r0 + 0x160]`, store `0xc000ffff` at nested offset `+0x20`, and store zero at `+0x24`.
- Reload the nested pointer and clear bits `0..6` of its first word.
- Reload it again and clear mask `0x10200` and then bit `0x80` from that word.
- Call the bitmap helper at `0x10a38` three times with input words at offsets `+0`, `+4`, and `+8`, each paired with size `0x40`.
- Return `0` after the three calls.

The source label `reset_r0_plus_0x160_fields_and_release_three_64_byte_buffers` records only those observed operations; it does not assign an unverified subsystem identity.

## Entry-reference and reachability limits

A little-endian word at image offset `0x22344` is `0x00010b49`, a Thumb-tagged pointer into this entry. A full-image branch-and-link scan found no direct `BL` to `0x10b48`. The pointer is an entry lead, not proof of registration or runtime dispatch. The three calls to `0x10a38` are inside this entry; they do not establish that this entry itself executes.

## Verification

`tests/test_context_release_round152.py` checks the exact extent/hash, literal, raw stores and mask operations, the three fixed-size calls, the complete-image direct-call scan, the pointer-reference distinction, and the manifest/source entry. Focused result: 2/2 passed. The overall function census remains provisional; this evidence concerns the candidate body, not reachability or device behavior.
