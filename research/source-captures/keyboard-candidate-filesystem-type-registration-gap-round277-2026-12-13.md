# Candidate filesystem-type registration gap — Round 277

Date: 2026-12-13
Classification: candidate-static reconstruction only; no runtime or hardware observation.

## Image identity and scope

Candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` is 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Disassembly uses ARM Thumb mode with image address zero. This capture classifies the raw span at `0x0000ca6c` and the fixed wrapper at `0x0000cad4`; it does not establish that either function executes.

## Bounded extents and adjacent data

| Range | Size | Candidate interpretation | SHA-256 / value |
| --- | ---: | --- | --- |
| `[0xc9ac,0xca68)` | 188 | Existing `fs_mount` manifest extent | existing row; not re-bounded here |
| `[0xca68,0xca6c)` | 4 | Unassigned interval; no function/data ownership asserted | — |
| `[0xca6c,0xcab6)` | 74 | `register_filesystem_type_in_two_slot_registry` | `2d3d3fe33bc8a73a766bd55ff2bbeb7d5f44f8c81cbf9fa549c5dc3c9962be61` |
| `[0xcab6,0xcab8)` | 2 | `00 bf`, decodes as `nop`; excluded from the function extent | — |
| `[0xcab8,0xcabc)` | 4 | Literal loaded by the registration function | bytes `c0 75 00 20` = `0x200075c0`; SHA-256 `69377ef297740f9308117ad5da7641c602eed3fdc339d8c2405cf1d58fde51a7` |
| `[0xcabc,0xcad0)` | 20 | Existing `fs_impl_strip_prefix` extent | `cb8456e6a365312916ad000c87a46cd3cbdd5f319360f6c00fff1cc2a4a302d9` |
| `[0xcad0,0xcad4)` | 4 | Adjacent literal used by `fs_impl_strip_prefix` | bytes `19 3a 02 00` = `0x00023a19`; SHA-256 `fbbb820ca93f994a3ed2549dfea01fea2878a4bc403e0c0da1bd8c8bca2b67e9` |
| `[0xcad4,0xcadc)` | 8 | `register_filesystem_type_1_with_ops_table_0x222ec` | `ca241db4142e28ede5b759d8ec8f679c468583a61c4e835d07ff0165801333dd` |
| `[0xcadc,0xcae0)` | 4 | Wrapper literal | bytes `ec 22 02 00` = `0x000222ec`; SHA-256 `894123cadb8fc0590ae96c5fc8cd5445cb9d3bb2c967e8a469773a8da290e206` |
| `[0xcae0,0xcb00)` | 32 | Existing `release_file_data` extent; independently checked as the next entry after the wrapper literal | `6e9762e25d417a7d4a201000000f498f6c95e194f83c52958840fa224c61e6c3` |
| `[0xcb00,0xcb08)` | 8 | Adjacent literals used by `release_file_data`; excluded from its function extent | — |

The new code rows are separated from these literal pools and neighboring functions. The 4-byte interval before `0xca6c` and the adjacent `nop` are not assigned to the reconstructed function.

The wrapper's literal at `[0xcadc,0xcae0)` is followed by the existing next entry `[0xcae0,0xcb00)`. Its independently pinned 32-byte hash and disassembly show a prologue at `0xcae0` and return at `0xcafe`; the following pool `[0xcb00,0xcb08)` is kept separate. The Round 277 regression checks this next-entry boundary, the source-header sizes, and the corresponding manifest extents.

## Registration routine

Raw bytes for `[0xca6c,0xcab6)`:

```text
38b504460d464ff0ff304ff0ff31fff789fe2046fff762fe08b143687bb90b4b5a6812b1da686ab9012243f83240002403ebc2035d60fff77dfe204638bd6ff07704f8e76ff01b04f5e7
```

Forced-Thumb disassembly:

```text
ca6c: push    {r3, r4, r5, lr}
ca6e: mov     r4, r0
ca70: mov     r5, r1
ca72: mov.w   r0, #0xffffffff
ca76: mov.w   r1, #0xffffffff
ca7a: bl      0xc790
ca7e: mov     r0, r4
ca80: bl      0xc748
ca84: cbz     r0, 0xca8a
ca86: ldr     r3, [r0, #4]
ca88: cbnz    r3, 0xcaaa
ca8a: ldr     r3, [pc, #44]       ; 0xcab8 -> 0x200075c0
ca8c: ldr     r2, [r3, #4]
ca8e: cbz     r2, 0xca96
ca90: ldr     r2, [r3, #12]
ca92: cbnz    r2, 0xcab0
ca94: movs    r2, #1
ca96: str.w   r4, [r3, r2, lsl #3]
ca9a: movs    r4, #0
ca9c: add.w   r3, r3, r2, lsl #3
caa0: str     r5, [r3, #4]
caa2: bl      0xc7a0
caa6: mov     r0, r4
caa8: pop     {r3, r4, r5, pc}
caaa: mvn.w   r4, #119             ; 0xffffff88 = -120
caae: b.n     0xcaa2
cab0: mvn.w   r4, #27              ; 0xffffffe4 = -28
cab4: b.n     0xcaa2
```

The callee at `0xc748` is the existing `fs_type_get` extent `[0xc748,0xc76a)` (34 bytes; SHA-256 `3bf509eb429bcfd556ea97aab8042be08d5884c1d8001d8900385a269207e40a`). The adjacent halfword `[0xc76a,0xc76c)` is not included in that function. It loads candidate pointers `0x200075c0` and `0x200075c8` from `[0xc76c,0xc774)` (SHA-256 `ca656313be9a4459df03a8fd0942f3779114ff6def153b1fd3401bc33b70217d`). Its bounded loads compare the requested type ID against the records at offsets 0 and 8, and use each record's `+4` field as its non-null/occupied check. The registration routine uses the same root literal, chooses slot 0 when its `+4` field is zero, otherwise slot 1 when its `+12` field is zero, and writes the type ID plus operations pointer at an 8-byte stride. Its explicit return paths are `-120` when lookup finds a record with a non-null operations pointer, `-28` when both operation-pointer fields are nonzero, and `0` after a store. Both error branches converge on the unlock call.

The routine calls the lock wrapper at `0xc790` with `r0=r1=0xffffffff` (64-bit timeout `-1` at the wrapper boundary); the returned status is not checked in this span. It calls the unlock wrapper at `0xc7a0` on success and both error paths. This describes candidate instructions and values only; it says nothing about runtime lock success or current SRAM contents.

## Fixed wrapper and phase-table reference

Raw bytes for `[0xcad4,0xcadc)` are `01 20 01 49 ff f7 c8 bf` (8 bytes). Forced-Thumb disassembly:

```text
cad4: movs    r0, #1
cad6: ldr     r1, [pc, #4]        ; 0xcadc -> 0x000222ec
cad8: b.w     0xca6c
```

The candidate phase-3 row at `0x1e1a8` contains `0x0000cad5` (Thumb entry `0xcad4`); the following word at `0x1e1ac` is zero. The wrapper therefore passes the literal type ID 1 and pointer `0x222ec` to the reconstructed routine in the static image. The word at `0x22318` (`0x222ec + 0x2c`) is `0x0000cc91`, a Thumb pointer to candidate entry `0xcc90` (`lfs_storage_mount_or_format`). This extends the prior phase-order and storage-table findings; it does not show the phase callback, registration, or mount occurred.

## Regression and limits

Regression: `tests/test_filesystem_type_registration_gap_round277.py`. It pins the image hash, bounded code and literal-pool hashes, adjacent extents, disassembly branches/stores, the two registry pointers, wrapper arguments/target, phase-table word, and source/manifest rows. The existing Round 267 regression now expects the wrapper's raw-reconstructed manifest row rather than treating it as unnamed.

This is candidate-static source reconstruction, not semantic-equivalence proof or runtime observation. Startup execution, callback dispatch, mutex state, registry RAM contents, successful filesystem registration, mount success, storage I/O, and physical-device behavior remain unverified. No USB/HID access, reset, write, erase, flash, or device-side test was performed. The protected tail remains unread; this work does not authorize any device mutation.
