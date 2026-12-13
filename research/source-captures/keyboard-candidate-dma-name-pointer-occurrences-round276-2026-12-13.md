# Round 276 — screen exact occurrences of the DMA registry name pointer

**Evidence class:** offline candidate-static byte screening of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No hardware, USB/HID, reset, write, erase, flash, or parity operation occurred.

## Bounded probe

Round 254 identifies the DMA registry record at `0x1e218`; its first word is the odd-valued pointer `0x23aff` to the NUL-terminated string `dma-controller@82000`. Here, the raw candidate image was scanned at **every byte offset** for the little-endian 32-bit value `0x23aff`, and separately for the complete NUL-terminated name bytes.

Observed results:

- Exact little-endian word `0x23aff`: one occurrence, at `0x1e218` (the DMA registry record's first word).
- Exact bytes `dma-controller@82000\0`: one occurrence, beginning at `0x23aff`.
- The odd low bit on `0x23aff` belongs to this string address; it is not evidence of a Thumb code pointer.

The single exact pointer occurrence does not establish which code paths consume the DMA record or whether its name is ever used for a lookup. It screens only exact stored-word references and the literal string bytes. It does not exclude a name pointer constructed through PC-relative arithmetic, another computation, a runtime-generated string, dynamic lookup arguments, or indirect calls. The existing Round 254 direct-call census and Round 275's classification of the two gap callers as `EXT_POWER` remain separate evidence; neither is upgraded to a complete lookup/dispatch census.

## Regression and verification

`tests/test_dma_name_pointer_occurrences_round276.py` pins the image hash, verifies the registry name pointer and NUL-terminated bytes, and checks exact occurrences at all byte offsets. The two characterization tests pass without introducing a behavior change.

Related tests: Round 254 lookup boundary, Round 275 EXT_POWER gap, and Round 276 pointer screen. The Round 276 focused test passes 2/2; the related Round 254/275/276 group passes 7/7; the final serial `python3 -m unittest discover -s tests` run passes 462/462. Progress remains 1,038/1,038 definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; the treemap has 21 modules. Progress JSON validation and `git diff --check` pass. No Rust input or hardware/device state changed.

This capture does not claim a caller to DMA API slot `0x223ec[0]`, a path from object `0x1e218` through dispatcher `0x1858`, or effective ADC0 FIFO0 request routing.
