# Round 71: indexed context-table callbacks and census gaps

Date: 2026-12-06

Static/offline only. No device interaction, firmware build, flash, reset, commit, or push.

## Change

Verified the contiguous callback cluster `[0x19126,0x19190)` and named five local mechanics:

- `0x19126` (`20` bytes): `read_u32_from_indexed_table_slot_0x840`.
- `0x1913a` (`32` bytes): newly cataloged `write_inverted_value_clear_slot_0x820_and_store_r2_at_0x860`.
- `0x1915a` (`18` bytes): `store_u32_to_indexed_table_slot_0x880`.
- `0x1916c` (`18` bytes): `store_u32_to_indexed_table_slot_0x8a0`.
- `0x1917e` (`18` bytes): newly cataloged `store_u32_to_indexed_table_slot_0x8c0`.

The manifest had no rows or source headers at `0x1913a` and `0x1917e`; both exact entries are now added. The other three unnamed catalog entries were renamed. The corresponding source definitions and manifest rows were updated together.

## Raw boundaries and mechanics

Each range ends at the next verified entry and ends in `bx lr`. The 32-byte body at `0x1913a` computes the indexed word locations from the context at `r0`, complements the value in `r1`, writes that complemented value to slot `index + 0x820`, writes `r2` to slot `index + 0x860`, then writes zero to the first slot; it returns zero in `r0`. The `0x19126` body loads slot `index + 0x840` through `r1` as an output pointer and returns zero. The three store helpers write `r1` to the respective indexed slots `0x880`, `0x8a0`, and `0x8c0`, returning zero.

The firmware contains Thumb function pointers to all five entries in the table at `0x22464`–`0x22478` (`0x19127`, `0x1913b`, `0x1915b`, `0x1916d`, `0x1917f`). This is the available callback mapping. No indirect dispatch site or runtime caller register setup was identified, so the names intentionally stay at the exact read/write mechanics; no domain or table-field semantics are claimed.

## Census/validation

Adding the two omitted functions raises the manifest/source catalog size by two; it is not evidence that the raw firmware census is now complete. Regenerated progress, test results, and full manifest/source reconciliation are recorded in the canonical project status after verification.
