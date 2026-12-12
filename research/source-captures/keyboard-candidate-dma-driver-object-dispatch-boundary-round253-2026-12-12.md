# Round 253 — separate DMA device initialization from IRQ dispatch

**Evidence class:** offline candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. This correlates two distinct references to DMA object `0x1e218`: a candidate phase-1 init entry and a DMA0 IRQ-vector slot. It does not establish runtime execution. No USB/HID access, reset, write, erase, flash, or parity operation occurred.

## Phase-1 driver initialization path

- `z_cstart` at `[0x13ad0,0x13ba2)` calls `invoke_callback_range_and_clamp_status_byte` at `0x139a4` with indices 0, 1, and 2. The dispatcher loads adjacent bounds from the table pointer at `0x226bc`, then walks 8-byte `{callback, argument}` pairs and calls a nonzero callback with the second word in `r0`.
- For index 1, the bounds are `[0x1dfd0,0x1e038)`. This contains the pair at `[0x1e008,0x1e010)`: callback `0x0000d999` and argument/object `0x0001e218`.
- Callback entry `0xd998` loads the object's configuration pointer from `object+4` (`0x223d8`), loads the configured peripheral base `0x40082000`, and calls `DMA_Init` at `0x1007c`. This is the candidate-static init path; it does not show `dma_mcux_lpc_configure` being called.
- The object at `0x1e218` stores API-table pointer `0x223ec` at `+8`. Its first Thumb-tagged entry is `0x0000dae5`, targeting `dma_mcux_lpc_configure` at `0xdae4`; the following slot targets `0xda4c`. A bounded direct-transfer scan across manifest function spans found no direct call/branch to `0xdae4`. Indirect dispatch through the API table remains possible but no caller selecting this object and slot has been established.

## IRQ-vector table is a separate consumer

The words at `[0x24e80,0x24e90)` are two 8-byte `{argument, handler}` slots, not one three-field initialization record:

| Slot | Candidate words | Meaning supported by bounded consumer |
|---|---|---|
| 0 | `(0, 0x1801d)` | IRQ slot 0 template; `0x1801d` is Thumb entry `0x1801c` |
| 1 | `(0x1e218, 0x18dcf)` | DMA0 candidate argument/object and Thumb handler `0x18dce` |

The prior Round 206 startup-data-copy trace maps source `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` conditionally on that reset path. Within the copied template, table base `0x24e80` maps to `0x20001244`. Exact-part `DMA0_IRQn=1` selects vector word offset `0x44`; `_isr_wrapper` at `0xc198` computes `(IPSR-16)*8`, loads the pair at the selected RAM slot into `r0`/`r3`, and executes `BLX r3`. For DMA0, the candidate slot is `[0x2000124c,0x20001254)`, containing argument `0x1e218` and handler `0x18dcf` (`0x18dce`). The bounded handler stub then loads the object's configured DMA base and tail-branches to `DMA_IRQHandle` at `0x10220`.

The slot-0 handler is not an init function: `0x1801c` sets `r1=0`, `r0=1`, and tail-branches through `0x18008` to `0x13974`, the candidate fatal-halt/abort path. The table words at `0x24e80` are outside the known `z_cstart` init ranges. This corrects the tempting but unsupported interpretation of `0x1801d, 0x1e218, 0x18dcf` as a single init record.

## Limits and next trace

These correlations establish candidate-static ownership/dataflow only. They do not prove the startup data copy ran, the DMA0 interrupt fired, the callback was installed or invoked, or `dma_mcux_lpc_configure` was dynamically called. The actual generic caller/dispatch path for API slot `0x223ec[0]` remains unresolved, as do effective ADC0 FIFO0 request routing and hardware behavior. Do not copy this candidate configuration into Rust.

Regression: `tests/test_dma_driver_object_dispatch_boundary_round253.py` pins the image and relevant spans, init bounds/record, callback ABI, object/API table, vector-slot pairing, and the fatal-wrapper path. Existing `tests/test_dma_irq_vector_table_consumer_round214.py` covers the relocated IRQ-slot consumer and DMA0 vector selection.
