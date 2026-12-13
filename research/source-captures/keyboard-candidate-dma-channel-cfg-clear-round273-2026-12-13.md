# Round 273 — candidate DMA channel-clear paths and signed-index boundary

**Date:** 2026-12-13
**Scope:** Offline, candidate-static analysis only. No firmware behavior was changed and no device or hardware was accessed.

## Pinned inputs

- Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- `dma_mcux_lpc_configure`: `[0xdae4,0xde9c)`, 952 bytes, SHA-256 `a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90`.
- `set_bit_in_context_bitmap`: `[0x18ca8,0x18cc4)`, 28 bytes, SHA-256 `eea437480d0d8bbac94329d9a4f310adf419cd810918c6653468968a443b3042`.

The direct object-data chain is candidate-static: word `0x1e21c` contains `0x223d8`, and word `[0x223d8]` contains `0x40082000`. If the configure entry receives object `0x1e218` as its first argument, its load at `[r6,#4]` followed by a dereference can therefore supply the LPC5526 non-secure DMA0 base. The object-to-entry invocation and runtime pointer value remain unproved.

## Two selected channel-CFG clear paths

At `0xdc1c`–`0xdc4e`, the candidate loads a signed-byte index, skips this path when it equals `-1`, compares the paired table byte with the saved selector, calls helper `0x18ca8` on a match, then reads the computed channel CFG, clears mask `0x2` with `BIC`, and stores it. The address expression is `base + 16*index + 0x400`. No visible check on this selected index against `DMA_CHANNEL_COUNT` (23) appears in the bounded path; the `-1` and table-match predicates are not an upper-bound check.

At `0xdcc0`–`0xdd08`, a second signed-byte index is compared with `-1`. If it is `-1`, execution branches to `0xdce4`; the following selector comparison at `0xdce4` must be equal for execution to fall through `0xdce6` into the helper and CFG update. A mismatch branches to `0xdd0c` and skips both. The index is spilled across the helper call and reloaded for the same `base + 16*index + 0x400` address calculation and `BIC #2` clear. No visible `0..22` range validation appears in this sequence.

Exact-part `PERI_DMA.h` defines `DMA_CHANNEL_CFG.HWTRIGEN` as bit 1 (`0x2`), `DMA_CHANNEL_COUNT=23`, `DMA0_BASE_NS=0x40082000`, the channel array at `+0x400`, and 16-byte channel stride. Thus both bounded `BIC`/store pairs target `CHANNEL[index].CFG.HWTRIGEN` only conditionally on DMA0 base and a valid channel index. The raw sequence is candidate-static; neither selected branch nor MMIO effect was observed at runtime.

## Indexed helper and conditional signed `-1` case

The raw helper at `0x18ca8` adds `0x28` to its base, selects word `(index[7:5])`, reads it, forms `1 << index[4:0]`, ORs the bit, and stores the word. This is generic indexed word-array arithmetic; “context bitmap” is a caller-dependent label, not an intrinsic target identity.

For valid LPC5526 DMA channel indices 0–22 and a DMA0 base, group is zero. The helper address is `DMA0 + 0x28`, which exact-part `PERI_DMA.h` labels `COMMON[0].ENABLECLR`; its payload is the channel bit. This differs from `COMMON[0].ENABLESET` at `+0x20`. The candidate performs a raw read/OR/store sequence; this does not establish how a read of the hardware `__O` register behaves or that any bit is cleared on-device.

A specific out-of-range scenario is also statically derivable from the `0xdd08` path, but only under its branch condition:

1. The signed-byte index at `0xdcc0` is `-1`, so `BEQ` reaches `0xdce4`.
2. At `0xdce4`, `r9 == r2`; otherwise `BNE 0xdd0c` skips the helper and CFG store.
3. On equality, `r1` remains `-1` through the call at `0xdcf0`; it is also spilled/reloaded around that call.
4. Under the conditional DMA0-base assumption, the helper's extracted group is 7 and its mask is `0x80000000`, yielding address `0x40082044` (`COMMON[0].RESERVED_4`, with only one common group defined).
5. The following direct address calculation uses `base + 0x400 + 16*(-1)`, yielding `0x400823f0`, within the DMA struct's `RESERVED_1` gap `[base+0x7c, base+0x400)` and before `CHANNEL`.

These arithmetic results identify reserved offsets in the exact LPC5526 layout if the base is DMA0. They do **not** establish that this branch executes, that an invalid index occurs at runtime, that these writes reach hardware, or that the object is passed to the function. Other signed indexes outside 0–22 also lack an explicit local range check in the bounded sequences.

## Boundaries and open questions

- This covers only the selected calls/stores at `0xdc38`, `0xdcf0`, `0xdc4e`, and `0xdd08`, not every possible DMA CFG/ENABLE writer.
- It does not prove `dma_mcux_lpc_configure` invocation, DMA-base provenance at runtime, configuration validity, or on-device behavior.
- It does not resolve `INPUTMUX.DMA0_REQ_ENA_SET` bit 21 or ADC0 FIFO0 routing. ADC FIFO DMA enable, DMA channel enable, `TCTRL[6]`, and INPUTMUX request-enable remain distinct.
- Computed/indirect writer paths, physical scan mapping, USB/HID delivery, protected-tail recovery, and on-device parity remain open.
- No USB/HID access, reset, write, erase, or flash occurred; separate approval is still required for device writes/flashing.

Regression: `tests/test_dma_channel_cfg_clear_round273.py`.
