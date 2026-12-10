# Round 98 — context field update helper

- Address: `0x1d1f0`
- Extent: 34 bytes, `[0x1d1f0, 0x1d212)`.
- Name: `write_context_fields_and_increment_counter`.

Raw instructions store the incoming low byte of `r1` at `r0+0x166`; load, increment, and store the halfword at `r0+0x26c`; set bit 7 in the byte at `r0+0x165`; and store halfword `1` at `r0+0x162`. The function then returns without changing `r0`, so the source reconstruction preserves the input context pointer as the raw return value. The preceding cataloged function ends exactly at `0x1d1f0`, and the next distinct cataloged entry starts at `0x1d21e`; bytes `[0x1d212,0x1d21e)` form a separate 12-byte zeroing helper, not part of this function.

Raw direct callers are present at `0x133a8` and `0x13916`. At `0x133a8`, the caller sets `r0=r4` and `r1=3`; at `0x13916`, it sets `r0=r4` while `r1` retains a byte previously loaded from `[r7+0x0d]`. The raw full-image instruction scan found no Thumb pointer literal to this entry. The label describes only the bounded body's observed writes; field meanings and runtime path semantics remain unknown.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
