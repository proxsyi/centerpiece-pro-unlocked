# Candidate `BLX fp` slot-writer trace — Round 240 (2026-12-12)

## Scope and source

This bounded offline follow-up asks whether the RAM pointer slot read by the
Round 237 `BLX fp` path has an image-backed writer. Candidate image:
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
All results are candidate-static. They establish neither execution nor live
SRAM contents.

## Exact address-word crosswalk

An unaligned whole-image byte-offset scan finds exact little-endian word
`0x20007360` at only `0x97a8`, `0x98c8`, and `0x99e4`. The words are literal
pools, independently resolved by PC-relative loads at `0x9718`, `0x9840`, and
`0x9998`, respectively:

| Load | Bounded owner | Use established in the bounded extent |
| --- | --- | --- |
| `0x9718` → pool `0x97a8` | `write_escaped_bytes_to_ring_buffer_and_call_chunk_handler`, `[0x9704,0x97a4)` | Loads the slot address into `sl`; `0x9778` reads the pointer from `[sl]`, `0x9784` loads a target from `[r3+8]`, and `0x978e` conditionally reaches `BLX fp`. |
| `0x9840` → pool `0x98c8` | `log_ring_buffer_markers_around_field_serialization`, `[0x9838,0x98c8)` | Loads the same slot address into `r6`; the extent reads `[r6]`, then conditionally calls fields at object offsets `+4` and `+8`. |
| `0x9998` → pool `0x99e4` | `lock_and_evict_mismatched_cached_object`, `[0x998c,0x99e2)` | Loads the slot address into `r4`; its bounded control flow reads and conditionally clears or replaces `[r4]`. |

The scan is only an exact-word screen. It does not exclude computed, split,
indexed, or runtime-built references, and it is not a complete writer census.

## Bounded writer behavior at `0x998c`

The function calls address `0x15e24` with the address of a local pair, then uses
one byte at the local stack base as its comparison value. It passes candidate
address `0x20001524` and an all-ones argument to call target `0x13f28` before
accessing the pointer slot. The same literal address is passed to tail target
`0x1401c` on exit. This round does not independently establish the roles of
the local pair or either target.

Raw flow for the slot at `0x20007360`:

1. `0x99a8` loads its current pointer. If non-null, `0x99ac` reads the first
   byte and compares it with the local comparison byte.
2. On mismatch, the code optionally calls the pointer at object offset `+16`,
   then writes zero to the slot at `0x99ba`.
3. The subsequent bounded scan uses literal bounds `0x000256b8` and
   `0x000256cc`, with a `+0x14` stride (`0x99de`). These bounds span one
   20-byte candidate record. If its first byte matches, `0x99ca` stores that
   record's address into the same slot and the code optionally calls the
   pointer at record offset `+12`.
4. If the existing pointer's first byte matches, control skips the replacement
   scan and retains it. The exit path loads the same literal address
   `0x20001524` and tail-transfers to `0x1401c`; that target's role is not
   independently revalidated here.

This is a bounded static conditional clear/replacement writer. The compared
byte's domain meaning, callback ABIs/values, runtime path, and actual slot
contents remain unknown. The existing function label is not revalidated as an
original vendor symbol by this trace.

## Relation to the Round 237 indirect reader

The literal-backed address at `0x9718` and the writer's literal-backed address
at `0x9998` are the same RAM slot. Thus, if the writer stores an object pointer
and the Round 237 path later reads that slot, the latter loads its indirect
target from object offset `+8`. The `0x9838` extent also accesses offsets `+4`
and `+8` through the same slot. This connects bounded static reads/writes to
one address, but does not prove ordering, registration, a specific object
value, callback target, or runtime invocation.

A separate exact word `0x20007364` occurs at `0x9e28`. Its PC-relative load is
at `0x9dd6`, outside every manifest extent; nearby forced-Thumb decodings
include stores through that loaded address. Keep it as an unowned lead. Its
adjacency does not establish that it is a field or continuation of the
`0x20007360` slot.

## Regression and limits

`tests/test_blx_fp_slot_writer_round240.py` pins the image hash, complete exact
word-hit offsets, literal pool values, containing extents, read/call sites,
conditional clear/replacement stores, one-record bounds, and the unowned
adjacent-address decoding. Forced-Thumb text is used only alongside exact raw
bytes and existing manifest boundaries; it does not establish reachability
where the capture says it is unresolved.

No Rust behavior was changed. No USB/HID access, device reset, write, erase,
flash, or parity operation occurred. The complete callback-slot writer census,
upstream runtime caller values, hardware parity, scan mapping, actual CPro USB
configuration descriptors, and all remaining rebuild milestones are open.
