# Round 124 — Overlap-safe byte mover at `0x1dea2`

## Finding

Cataloged the 52-byte raw entry at `0x1dea2` as `move_bytes_with_overlap_safety_return_destination`. The routine accepts a destination in `r0`, source in `r1`, and byte count in `r2`; it preserves the original `r0` and returns that destination. It computes `source + length` in `r4`. The unsigned comparisons select a forward byte copy if destination is at or below source, or at or beyond the source end. If destination is greater than source but still below `source + length`, it copies from the end toward the beginning to preserve overlapping data.

This is memmove-equivalent behavior, named from the observed algorithm rather than attributed to a particular library or vendor.

```c
undefined4 move_bytes_with_overlap_safety_return_destination(uint dest, uint src, uint length)
{
    uint offset;
    uint src_end = src + length;

    if ((dest > src) && (src_end > dest)) {
        offset = length;
        while (offset != 0) {
            --offset;
            *(undefined1 *)(dest + offset) = *(undefined1 *)(src + offset);
        }
    } else {
        for (offset = 0; offset != length; ++offset)
            *(undefined1 *)(dest + offset) = *(undefined1 *)(src + offset);
    }
    return dest;
}
```

## Boundaries

- Candidate extent: `[0x1dea2,0x1ded6)` (52 bytes).
- The preceding `copy_bytes` entry is `[0x1de88,0x1dea2)` and ends with `pop {r4,pc}` before this entry's initial `cmp r0,r1`.
- Every forward-copy path exits through `pop {r4,pc}` at `0x1deca`; the backward loop at `0x1decc`–`0x1ded4` branches to its in-range comparison at `0x1dec6`. The next cataloged entry begins at `0x1ded6`.
- The first instruction is a compare before the `push {r4,lr}` at `0x1dea4`; the direct-call evidence independently supports `0x1dea2` as an entry.

## Direct callers

| Call site | Raw argument setup | Post-call result |
|---|---|---|
| `0x7010` | `r0=r4`, `r1=r8`, `r2=r7` | overwritten before use |
| `0x91e6` | `r0`/`r1` pointers and `r2` length formed by conditional arithmetic immediately before the call | overwritten with zero before return |
| `0x9266` | `r0` and `r1` are adjacent addresses derived from `r4` and the prior index; `r2` is the remaining byte count | overwritten with zero |
| `0x929e` | `r0`/`r1` are adjacent addresses derived from `r6` and the prior index; `r2` is the byte count | overwritten with zero |

All four are raw direct `bl` instructions. Their enclosing caller addresses are outside the current cataloged extents; no caller names or dispatch claims are made. The ignored caller result does not alter the target's observed `r0`-preserving return behavior.

## Census and safety

- The exact `0x1dea2`–`0x1ded6` interval is fully occupied by instructions and matches the adjacent boundaries; no literal pool is present in this extent.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push.
- The overall raw function census remains provisional.
