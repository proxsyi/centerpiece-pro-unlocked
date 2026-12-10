# Round 90: indexed-context lookup and queue insertion

Date: 2026-12-06

Static/offline analysis only. No device interaction, firmware execution/build, flash, reset, commit, or push.

## `0x13014`: `get_indexed_context_if_word18_bit0_set`

Corrected the previous 22-byte extent to `[0x13014,0x13034)` (32 bytes). The raw leaf routine accepts only indices 0 and 1, computes `context_base = 0x20000d00 + index*0x280`, performs an acquire load rendered as `LDA` from `context_base+0x18`, and returns the base only if bit 0 of that loaded word is set; otherwise it returns zero. The literal at `0x13034` is the base address, not code.

The sole direct call found is `BL 0x13014` at `0x1ce8c`; the caller byte-truncates its incoming index before the call. This helper leaves `r1` untouched, which is significant because the caller's node pointer remains live in `r1`.

## `0x13038`: `map_indexed_context_base_to_index_or_minus19`

Added the 28-byte entry `[0x13038,0x13054)`, independently separated from the adjacent literal at `0x13054` and next entry at `0x13058`. It maps `0x20000d00` to 0, `0x20000f80` to 1, and any other input to `-19` (`0xffffffed`). Its direct caller at `0x138e4` passes `r4` as `r0`; the returned value is overwritten before any observed use, so no caller-side use is claimed.

## `0x1ce88`: `enqueue_valid_node_in_indexed_queue`

Span `[0x1ce88,0x1cebc)` (52 bytes), ending at the independently cataloged tail-call helper. The raw entry consumes `r0` as an index (truncated to 8 bits) and `r1` as a node pointer. It calls `0x13014`, then returns `-22` if `r1` is null or the signed byte at `node+0x0c` is negative. Otherwise it clears `node+0x0d` and the word at `node`, then appends the node to the queue rooted at the returned context base: an empty queue receives the node at `+0x274` and `+0x278`; a nonempty queue stores the node through the old tail's first word and replaces the tail at `+0x278`. It returns zero. The raw code does not check the returned queue base for null before accessing `+0x278`; no safer invalid-state behavior is inferred.

The only direct caller found is `BL 0x1ce88` at `0x5f18`. Raw setup passes the index in `r0` and `0x20000b64` in `r1`; the call is conditional on a prior configuration routine returning zero. The caller discards the enqueue return value. This register setup corrects the old one-argument source prototype; both arguments are now represented.

## Boundary/scope notes

The Thumb disassembly covers each stated span exactly. Literal pools at `0x13034` and `0x13054` are excluded. These names describe static image behavior only; they do not establish runtime invocation, device behavior, or the meaning/persistence of the queued nodes. No hardware metrics changed.
