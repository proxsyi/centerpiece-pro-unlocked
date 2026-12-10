# Round 153 — 64-byte bitmap-run clearing helper

## Scope and exact evidence

Static analysis only of the public update-candidate firmware `0.6.2-362dfdd`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No device access or firmware execution was performed.

The entry at `0x10a38` is 94 bytes, exact interval `[0x10a38,0x10a96)`, raw-byte SHA-256 `7ad2d6b737c36133a1433d6a97b0d4823ed5346b8bca07ed140825ecb7802020`. The literal at `0x10a98` is `0x40100180`, the lower bound and address base. The literal at `0x10a9c` is bitmap base `0x20009c77`. Its upper-exclusive pointer bound is `0x40103580` (`0x40100180 + 0x3400`), corresponding to 208 64-byte units.

## Reconstructed behavior

For pointer `p` and byte size `n`:

1. Return without touching the bitmap unless `0x40100180 <= p < 0x40103580`.
2. Compute the starting bitmap slot from `(p - 0x40100180) >> 6` and the requested unit count from `(n + 63) >> 6` using 32-bit arithmetic.
3. For each observed loop counter value, clear the corresponding bit in the byte map at `0x20009c77`: byte offset `slot >> 3`, mask bit `slot & 7`.
4. Return from the critical section after restoring the saved `BASEPRI` value.

The raw critical section is `MRS BASEPRI`, `MSR BASEPRI_MAX,#0x20`, `ISB`, bitmap updates, `MSR BASEPRI,saved`, `ISB`. The source now models the unconditional `BASEPRI_MAX` write and saved-priority restoration; the prior privilege-mode checks and conditional ordinary `BASEPRI` write were unsupported by the instructions and were removed.

The raw function does not restore `r0`; all four observed direct callers overwrite or discard it, so the source models a `void` helper. Its range guard checks only the start pointer: the code does not check 64-byte alignment or that the requested run ends within the bitmap's 208-slot region. For a misaligned in-range pointer, the starting slot is the containing 64-byte unit. An oversized in-range request can therefore clear beyond the nominal bitmap range. The loop compares an 8-bit counter against the rounded unit count; a request requiring 256 or more units does not reach the exit comparison. These are code-level limitations, not claims that an observed caller exercises them.

## Direct callers and ABI

A full-image scan found exactly four direct `BL` sites to `0x10a38`:

- `0x10b7e`, `0x10b86`, `0x10b8e`, inside `reset_r0_plus_0x160_fields_and_release_three_64_byte_buffers`. Each passes one of the first three input words in `r0` and `0x40` in `r1`.
- `0x1b560`, inside the cataloged function beginning at `0x1b522` in `src/queue_scheduler.c`. It passes the pointer loaded from `[r4 + 0x10]` in `r0`; `r1` is `((length & 0xfff) + 63) & ~63`, then shifted left once. The next instruction overwrites `r0`, so the callee's incidental register value is ignored.

The queue-record length is bounded by its low 12 bits, so its observed formula requests at most 128 64-byte units; the other three calls request one unit each. This describes caller setup only, not runtime allocation or deallocation success.

## Verification and limits

`tests/test_bitmap_release_round153.py` checks the exact raw extent/hash, both literal words, range and bitmap operations, BASEPRI save/raise/restore, the four full-image call sites, and source ABI/caller references. `tests/test_context_release_round152.py` separately checks the three fixed-size releases and that `0x10b48` has no direct `BL` caller. Focused results: Round 152 2/2; Round 153 3/3. The related allocator at `0x109b8` uses the same returned-address base and bitmap base, supporting the local bitmap-helper interpretation; no claim is made about runtime use, hardware behavior, or the complete firmware census.
