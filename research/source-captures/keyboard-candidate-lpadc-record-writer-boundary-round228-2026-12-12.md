# Round 228 — bounded LPADC record-writer audit

**Evidence class:** candidate-static raw-image cross-reference and exact-part API correlation. This is not a complete writer census, runtime SRAM observation, or hardware parity evidence.

## Pinned artifact and scope

The audited image is `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The four candidate LPADC configuration records occupy the contiguous half-open interval `[0x20000990,0x20000a20)`, each 36 bytes: `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc`.

A whole-image scan of every byte-offset 32-bit word whose value falls anywhere inside `[0x20000990,0x20000a20)` finds exactly twelve occurrences, all equal to one of the four known record-start addresses in the table below. No exact stored pointer to an interior byte of a record was found; this excludes only exact word forms, not arithmetic, indexed, relative, bulk-copy, DMA, or runtime writes.

| Record | Literal-pool offsets | Candidate-static uses |
|---|---|---|
| `0x20000990` | `0x2068`, `0x2450`, `0x24f4`, `0x331c` | Loads at `0x1fc8`, `0x2428`, `0x2480`, `0x32ac` |
| `0x200009b4` | `0x206c`, `0x2454`, `0x24f8` | Loads at `0x1fd2`, `0x2432`, `0x248a` |
| `0x200009d8` | `0x2070`, `0x2458`, `0x24fc` | Loads at `0x1fdc`, `0x243c`, `0x2494` |
| `0x200009fc` | `0x2444`, `0x2fd0` | Loads at `0x2392`, `0x2f0a` |

These are exact pointer references, not writes. The bounded call setups pass the record pointer to `LPADC_SetConvCommandConfig` at `0x1a8ce`; the shared call block for the `0x243c` load is reached through the branch at `0x243e` to `0x2394`. The scanner setup at `0x32ac` loads `0x20000990` and derives the adjacent record pointers at `+36` and `+72` before the three API calls. A separate literal at `0x2e6c` equals `0x20000a20`, exactly one-past the record range; it is not a pointer into a record.

## Setter reads versus stores

The manifest bounds `LPADC_SetConvCommandConfig` to `[0x1a8ce,0x1a94a)` (124 bytes). Raw forced-Thumb disassembly reads configuration values through `r2`, including `[r2,#4]`, `[r2,#8]`, `[r2,#16]`, `[r2,#20]`, `[r2,#21]`, `[r2,#22]`, `[r2,#24]`, `[r2,#28]`, `[r2,#32]`, and `[r2,#33]`. The exact-part LPC5526 SDK identifies offset `+4` as `channelNumber`; this does not identify a physical sensor or pin.

The three stores in this bounded setter are:

| Address | Raw instruction | Destination |
|---|---|---|
| `0x1a8ee` | `f8c5 30f8` — `str.w r3,[r5,#0xf8]` | Command-register address derived as `r5 = r0 + (r1 << 3)` |
| `0x1a932` | `f8c5 30fc` — `str.w r3,[r5,#0xfc]` | Same command-register block |
| `0x1a944` | `f840 3021` — `str.w r3,[r0,r1,lsl #2]` | Indexed output derived from `r0` and `r1` |

None stores through the configuration pointer in `r2`. The twelve bounded record-pointer loads above are followed by calls into this setter (with the one shared-block path as noted); the callers treat the record addresses as API inputs. This establishes no record-field writer in these audited setup/API paths. It does **not** establish that no other direct, computed-alias, bulk-copy, DMA, or runtime writer exists.

## Regression and limits

`tests/test_lpadc_record_writer_boundary_round228.py` pins the image hash, exact pointer-word occurrences, each PC-relative load/pool/value, the bounded call transfers, the one-past-end word, setter extent/name, selected configuration reads, and all three raw store instructions. Focused characterization: 2 tests passed.

The existing startup-copy evidence still establishes only the candidate's initial record templates if its reset/data-copy path executes. It is not live SRAM evidence. Computed aliases, other writers, runtime values, physical LPADC channels, board pin mapping, and runtime execution remain unresolved. No candidate behavior was copied into Rust. No USB/HID or hardware was accessed; no reset, write, erase, flash, or parity operation was performed.
