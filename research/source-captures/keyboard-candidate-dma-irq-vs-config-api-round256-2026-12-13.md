# Candidate DMA IRQ template is not API dispatch — Round 256 (2026-12-13)

## Scope and evidence boundary

Offline, candidate-static analysis only. Candidate image is
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, Thumb
load base 0. No USB/HID access, device reset, report, write, erase, flash, or
hardware parity operation occurred.

This round classifies the exact data occurrence of DMA object `0x1e218` at
`0x24e88`. It does not establish runtime execution or resolve every path to
`dma_mcux_lpc_configure` (`0xdae4`).

## Candidate IRQ-template ownership and consumer

A full-image little-endian scan finds `0x1e218` at `0x1e00c` and `0x24e88`
only. The first is the argument in the phase-1 init record `(0xd999,0x1e218)`;
the second is the first word of the pair `[0x24e88,0x24e90)`:

| Flash range | Argument | Handler word | Candidate role |
| --- | ---: | ---: | --- |
| `[0x24e80,0x24e88)` | `0` | `0x1801d` | IRQ slot 0 template; handler target is the fatal-halt wrapper at `0x1801c` |
| `[0x24e88,0x24e90)` | `0x1e218` | `0x18dcf` | IRQ slot 1 template; Thumb handler entry `0x18dce` |

The candidate startup data-copy path maps source `[0x23c3c,0x2553c)` to RAM
`[0x20000000,0x20001900)` if that reset path executes. Under this mapping,
the DMA0 pair at `0x24e88` maps to `[0x2000124c,0x20001254)`. The IRQ wrapper
at `0xc198` reads IPSR, subtracts 16, scales by eight, loads `{r0,r3}` from
the computed slot, and executes `BLX r3`. Exact-part `DMA0_IRQn=1` therefore
selects slot 1 at `0x2000124c` under the candidate vector calculation.

This classifies the words as a candidate IRQ-vector argument/handler pair,
separate from the device API table. It is not a runtime claim: the reset copy,
exception, wrapper, and target handler have not been observed on hardware.

## Bounded handler flow and separation from API slot 0

The candidate DMA object at `0x1e218` has `+4 = 0x223d8` (context) and
`+8 = 0x223ec` (API table); API-table slot 0 contains Thumb pointer `0xdae5`
for candidate entry `0xdae4`. The IRQ stub at `0x18dce` loads `[r0+4]`, then
loads `[r3]` into `r0`, and tail-branches to `DMA_IRQHandle` at `0x10220`.
Conditionally supplying object `0x1e218` gives context `0x223d8` and base
`0x40082000`. The three-instruction stub does not load object `+8` or dispatch
through the API table.

The bounded 200-byte `DMA_IRQHandle` entry has three dynamic callback calls
(`BLX r5` at `0x10288`, `0x102b6`, and `0x102e4`). No direct call or
unconditional branch in the stub or handler targets generic dispatcher
`0x1858` or configure entry `0xdae4`. The callback targets depend on the
runtime DMA-channel records; this round does not establish their contents,
registration, or execution. Earlier candidate tracing identifies one
configuration callback registration to a semaphore callback, but that does
not rule out other computed or indirect routes elsewhere in the image.

Accordingly, the `0x24e88` word is not evidence that API slot `0x223ec[0]`
was called. The generic object-to-dispatcher path and invocation of
`dma_mcux_lpc_configure` remain unresolved. Do not transfer these candidate
settings into the Rust implementation without further evidence.

## Verification and references

- New regression: `tests/test_dma_irq_path_not_configure_dispatch_round256.py`.
- Related DMA/dispatch regressions: **28 passed** (Rounds 207, 208, 214,
  234, 235, 253, 254, and 256).
- Supporting earlier evidence: `tests/test_dma_irq_vector_table_consumer_round214.py`,
  `tests/test_dma_irq_stub_context_round207.py`, and
  `tests/test_dma_driver_object_dispatch_boundary_round253.py`.
- The broader ADC0 FIFO0 request-enable route, alternate/computed callers,
  actual CPro USB configuration descriptors, physical scan map, protected-tail
  recovery, and authorized on-device parity remain open.
- Separate approval is still required before device write or flash.
