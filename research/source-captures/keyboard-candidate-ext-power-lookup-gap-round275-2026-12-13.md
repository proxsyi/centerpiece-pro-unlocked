# Candidate EXT_POWER lookup entries in the DMA lookup manifest gap — Round 275

**Evidence class:** offline candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The analyzed instruction spans are gap entries, not current source/manifest symbols. This does not establish registration, execution, device identity at runtime, or hardware behavior. No USB/HID access, reset, write, erase, flash, or parity operation occurred.

## Bounded lookup-entry spans

The current manifest has an entry at `0x81a4` with size 14, ending at `0x81b2`, and the next cataloged entry at `0x827c`. The two direct `device_get_binding` call decodings already identified in Round 254 lie inside that gap. Sequential forced-Thumb disassembly and independent literal-pool resolution support these separate candidate code spans:

| Candidate entry | Half-open code span | Bytes | SHA-256 | Separate pool |
| --- | --- | ---: | --- | --- |
| first lookup path | `[0x81d8,0x822a)` | 82 | `e33396bc5e2cb134da3bd288e949f8c7fb094ea7559793f58ae8468494da84aa` | `[0x822c,0x8230)` = `0x000237f2` |
| second lookup path | `[0x8230,0x826a)` | 58 | `584b062971907665e279a8e98d93d602b3d24c9648d09cacef70a13664b90fe7` | `[0x826c,0x8270)` = `0x000237f2` |

The two intervening two-byte ranges `[0x822a,0x822c)` and `[0x826a,0x826c)` are `00 bf` alignment NOPs, not included in either code hash. Both PC-relative loads resolve to the string `EXT_POWER` at `0x237f2`. The Round 254 lookup test independently pins the decoded lookup sites at `0x81e6` and `0x823e`, their literal pools, and the `EXT_POWER` strings.

### First path `[0x81d8,0x822a)`

At entry, the candidate code copies `r0` to `r5`, calls `device_get_binding` with the `EXT_POWER` string, and returns `-5` if the lookup result is null. It then reads the word at `[r5+4]`:

- value 0 restores the local frame and tail-branches to `0x16c7e`;
- value 1 tail-branches to `0x16c70`;
- value 2 calls `0x16c8c`; a signed `BGT` path tail-branches to `0x16c7e`, otherwise it tail-branches to `0x16c70`;
- other nonzero values reach the `-134` return path.

The behavior of the three helper targets is outside this round. Entry `r2` and `r3` are copied to a local stack area at `0x81e0`, but those local words are not subsequently read in this bounded span; the intended callback ABI and the caller-supplied values remain unresolved.

### Second path `[0x8230,0x826a)`

This entry likewise calls `device_get_binding` with `EXT_POWER`, returning `-5` for a null result. It reads `[r4+4]`; when that word is 2, it calls `0x16c8c`, maps a positive signed return to 0 and a nonpositive return to 1, and stores the result back to `[r4+4]`. Other field values return 0 without that call. Entry `r2` and `r3` are copied to a local stack area at `0x8238`, but those words are not subsequently read in the bounded span. Their ABI meaning remains unresolved.

## Pointer and invocation limits

An all-byte-offset exact-word scan finds Thumb-tagged-looking values `0x8231` at `0x20a08` and `0x81d9` at `0x20a0c`; it finds no exact untagged `0x8230` or `0x81d8` words. A whole-image forced-Thumb decode screen contains no direct `BL` decoding to either candidate entry. These words support candidate data references only: the owning table/object, whether either pointer is selected or registered, and runtime invocation are not established. The screen does not exclude relative/split constants, computed pointers, indirect calls, or decodings at alternate instruction boundaries.

Both direct `device_get_binding` callsites in these spans therefore request `EXT_POWER`, not the DMA object's name `dma-controller@82000`. This closes only the two previously unowned direct lookup leads as non-DMA name arguments; it does not exclude computed or indirect lookup/dispatch routes elsewhere. No path from DMA object `0x1e218` to dispatcher `0x1858` or configure entry `0xdae4` is established, and ADC0 FIFO0 request routing remains unresolved.

## Regression and verification

- `tests/test_dma_ext_power_lookup_gap_round275.py` pins the image hash, verifies both spans remain inside the current manifest gap `[0x81b2,0x827c)`, pins both candidate code-span hashes, NOP and literal-pool bytes, PC-relative string targets, selected instructions, exact tagged/untagged pointer occurrences, and the scoped direct-`BL` decode result.
- Existing `tests/test_dma_device_lookup_boundary_round254.py` continues to pin the registry, the three decoded direct `device_get_binding` callsites, and their name literals.
- Combined focused tests: **5/5 passed**.
- Final serial `python3 -m unittest discover -s tests`: **460/460 passed**.
- No C source or manifest row was added: the evidence supports candidate spans and behavior but not a verified caller ABI or runtime dispatch. No Rust inputs changed; Rust gates were not rerun.
