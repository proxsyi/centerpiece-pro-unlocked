# Candidate DMA configure-table dispatch cross-check — Round 213 (2026-12-11)

## Scope and evidence boundary

This is a bounded offline reference/callsite audit for the candidate DMA instance table and generic dispatcher. It distinguishes exact pointer-word occurrences from forced-Thumb direct-BL decodings. It does not establish that a data record is owned, that a dispatcher receives the DMA object, or that the configure method executes at runtime.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact pointer-word occurrences

A whole-image little-endian word scan found:

| Value | Exact candidate offsets | Bounded observation |
|---|---|---|
| `0x00001858` / Thumb `0x00001859` | none | No stored exact dispatcher pointer word; computed or otherwise indirect references remain possible. |
| `0x0001e218` | `0x1e00c`, `0x24e88` | Two candidate data references to the DMA instance object; neither alone proves dispatch. |
| `0x000223ec` | `0x1e220` | The object at `0x1e218` has the table pointer at `+8`. |
| `0x0000dae5` | `0x223ec` | Thumb-tagged table entry for configure candidate `0xdae4`. |
| `0x0000da4d` | `0x223f0` | Thumb-tagged next table entry for candidate `0xda4c`. |

The exact occurrence tests do not detect arithmetic construction, altered pointers, or register-derived calls.

## Known direct dispatcher callsites

A whole-image forced-Thumb pass produced two direct `BL` decodings to `0x1858`, at `0x19274` and `0x192b4`. Both bytes lie inside separate bounded manifest entries:

- `0x19274` is in `[0x19238,0x1927c)`, 68 bytes, `set_pwm_period_pulse_ns_with_overflow_check`; immediately before the call it loads `r0` from `[r5,r6]`.
- `0x192b4` is in `[0x1927c,0x192c4)`, 72 bytes, `set_pwm_duty_cycle_percent`; immediately before the call it loads `r0` from `[r7,r8]`.

The previously bounded manager example rooted at `0x1e608` selects child object `0x1e5d8`, whose `+8` table pointer is `0x22518`, not the DMA object's `0x223ec`. These two direct callsites therefore do not establish that `0x1858` receives `0x1e218`. The manager-chain result is pinned by `tests/test_dma_api_dispatch_table_round201.py`; exact occurrence and whole-image direct-BL assertions are in `tests/test_dma_dispatch_target_occurrence_round213.py`.

Round 212 separately found no whole-image forced-Thumb direct `BL` decoding to `0xdae4`. The object still contains the Thumb-tagged method pointer, so an indirect path is not excluded. No complete indirect-caller census or runtime path from either data reference to the dispatcher has been established.

## Result and next offline work

This cross-check narrows the directly observed dispatcher examples and exact stored pointer references; it does not prove absence of computed/indirect dispatch. At the Round 213 checkpoint, the remaining next steps were to trace the owner/consumer path for record `0x24e84` and the conditional stub/handler path through `0x18dce`/`0x10220`, while keeping `0xdae4` invocation, dynamic INPUTMUX destinations, alternate-base writers, and ADC0 FIFO0 request-enable routing unresolved. Do not copy an unverified route into Rust.

**Follow-up (Rounds 214, 253, and 256):** the former `0x24e84`/`0x24e88` owner/consumer lead is now classified as candidate IRQ-vector data, not a generic operation-table record. The startup data-copy trace maps the template into RAM conditionally; the exact-part DMA0 vector calculation selects slot 1 `(0x1e218, 0x18dcf)`, and `_isr_wrapper` loads that pair before `BLX r3`. The `0x18dce` stub reads the object context at `+4` and tail-branches to `DMA_IRQHandle`; the bounded stub/handler have no direct transfer to `0x1858` or `0xdae4`. This closes only the bounded table-ownership/consumer classification. It does not prove the reset copy, IRQ, dynamic callback, or API configuration executes, and it does not exclude other computed/indirect routes. See `research/source-captures/keyboard-candidate-dma0-irq-vector-consumer-round214-2026-12-11.md`, `research/source-captures/keyboard-candidate-dma-irq-vs-config-api-round256-2026-12-13.md`, and `tests/test_dma_irq_path_not_configure_dispatch_round256.py`.

## Verification record (2026-12-11)

- Focused `python3 -m unittest tests.test_dma_dispatch_target_occurrence_round213 -v`: **3 passed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**; `python3 tools/treemap.py`: **21 modules**. Bookkeeping metrics only.
- Full `python3 -m unittest discover -s tests`: **315 passed, 0 failed**.
- No Rust source/build input changed; Rust gates were not rerun. Round 211 remains the prior Rust verification checkpoint.
- No device access, report, reset, write, erase, flash, or parity test occurred. No staging, commit, or push occurred.
