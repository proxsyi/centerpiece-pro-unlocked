# Round 99 — context zeroing helper recovered

- Address: `0x1d212`
- Extent: 12 bytes, `[0x1d212, 0x1d21e)`.
- Name: `zero_context_fields_268_26c_270`.

Raw code sets a zero register value, stores it as two consecutive words beginning at input `+0x268` (therefore offsets `+0x268` and `+0x26c`), stores a zero halfword at `+0x270`, and returns with `r0` unchanged. This 12-byte bounded body is between the 34-byte entry ending at `0x1d212` and the independent 2-byte return stub at `0x1d21e`.

Direct calls were verified at `0x13154` and `0x13774`; both set `r0` to the context pointer before the call. Their following instructions do not consume the returned `r0`. The reconstructed `0x13080` source caller was updated to use the descriptive symbol; the second raw caller lies in a source gap and has no corresponding named source callsite.

Static/offline only. No device interaction, firmware build, flash/reset, commit, or push.
