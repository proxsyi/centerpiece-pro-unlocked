# Candidate DMA0 IRQ vector-table consumer — Round 214 (2026-12-11)

## Scope and evidence boundary

This round follows the candidate data record through its startup initializer, vector slot, generic ISR wrapper, and DMA IRQ stub. All firmware conclusions are candidate-static. The startup-copy path is conditional on the candidate reset path executing; the analysis does not show a live DMA interrupt, callback invocation on the physical keyboard, or ADC request routing. No code behavior is copied into the Rust firmware.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Candidate data-template to RAM mapping

The prior Round 206 startup-copy trace pins a candidate copy from image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` if that reset path executes. The table template begins at image offset `0x24e80`; its offset from the copy source is `0x1244`, so the corresponding RAM base is `0x20001244`.

The two adjacent 8-byte slots are:

| Candidate image range | Runtime RAM range | Argument word | Thumb handler word | Static interpretation |
|---|---|---:|---:|---|
| `[0x24e80,0x24e88)` | `[0x20001244,0x2000124c)` | `0x00000000` | `0x0001801d` | IRQ slot 0 template |
| `[0x24e88,0x24e90)` | `[0x2000124c,0x20001254)` | `0x0001e218` | `0x00018dcf` | IRQ slot 1 template |

The exact LPC5526 SDK header `LPC5526_COMMON.h` defines `DMA0_IRQn = 1`. The candidate vector word at offset `0x44` is `0x0000c199`, the Thumb-tagged address of `_isr_wrapper` at `0xc198`; offset `0x44` is vector index `16 + DMA0_IRQn` times four bytes.

## Static consumer path

At `[0xc198,0xc1b6)`, `_isr_wrapper` reads IPSR, subtracts 16, shifts the result left by three, loads table base `0x20001244`, adds the scaled index, loads the slot's two words into `r0` and `r3`, and executes `BLX r3`. Thus, for exception/IRQ index 1, the wrapper selects RAM slot `[0x2000124c,0x20001254)`: argument `0x1e218` and handler pointer `0x18dcf` (Thumb entry `0x18dce`). This supplies static consumer evidence for the object/callback pair; it is not proof the candidate reset copy or vector path executes on the unit.

The existing Round 207 raw trace pins the stub at `0x18dce`: given object `0x1e218`, it loads the context pointer at object `+4` (`0x223d8`), loads candidate DMA0 base `0x40082000` from that context, and tail-branches to handler `0x10220`. The bounded handler's callback path can pass the saved context word as its fifth AAPCS32 argument. This ties the slot to the candidate DMA0 IRQ-handling path at the static instruction/data-flow level; runtime DMA activity and subsequent callback registration/invocation remain unverified.

## Writer cross-check and limits

`store_word_pair_at_index_stride_8` at `0xbb50` writes one word at `base + 8*index` and the second at `+4`. Its observed direct call is through wrapper `0x18024`. The only whole-image forced-Thumb direct `BL` decoding to `0x18024` is `0x6386`, inside cataloged `[0x6154,0x63cc)` (`configure_sctimer_channels_for_kscan_adc`); that site sets `r0=12`, with literal handler `0x5f35` and argument `0x1e5c0`, not the DMA0 slot-1 entry. This is a bounded direct-call observation only: computed/indirect calls and alternate stores/aliases to the table have not been exhaustively ruled out.

A full-image forced-Thumb decode also prints branch-like instructions within the `[0x23c3c,0x2553c)` initialized-data source range. Those bytes are startup data-template bytes, not validated instruction boundaries; such decodings are excluded from caller/reachability claims.

## Verification and unresolved work

- `tests/test_dma_irq_vector_table_consumer_round214.py` pins the candidate hash, data-template slot words and relocation, exact-part `DMA0_IRQn`, vector word, ISR-wrapper instructions, writer body, and the bounded direct caller.
- Focused verification also runs Round 207 stub, Round 206 startup-copy, and Round 213 dispatcher-reference tests.
- The host USB inventory check in this work session returned zero `system_profiler` USB entries; the passive IORegistry output exposed host controllers but no device vendor/product properties. No device descriptor or live parity evidence was obtained. This is an observation of that host inventory check, not proof the keyboard can never enumerate.
- No reset, HID report, endpoint access, write, erase, flash, parity test, stage, commit, or push was performed.

The static ISR consumer path for the DMA0 table entry is now supported, but candidate startup/runtime execution, all table writers, `0xdae4` execution, effective ADC0 FIFO0 request-enable routing, physical pin/channel mapping, actual CPro USB descriptors, and on-device parity remain unresolved.
