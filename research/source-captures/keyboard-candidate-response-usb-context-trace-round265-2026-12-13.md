# Candidate response USB-context trace — Round 265 (2026-12-13)

Offline, candidate-image static analysis only. This is candidate-static evidence, not a device session. No USB/HID access, reset, write, erase, flash, or parity operation occurred.

## Evidence identity and bounded spans

Candidate input: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

| Candidate range | Length | SHA-256 | Role in this trace |
|---|---:|---|---|
| `[0xd444,0xd494)` | 80 | `f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb` | candidate `usb_dc_attach` code |
| `[0xd494,0xd4a0)` | 12 | `2ece3615ad592142b7d8d66b12a2a41666626e2ec4fefd565e8526ae750d6634` | root, table, and operation-table literals |
| `[0x10aa0,0x10b32)` | 146 | `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599` | mode-4/mode-6 context initializer |
| `[0x10b34,0x10b48)` | 20 | `ab5947564e2ca55b83eafca8f8c069375ead7c402a516e2017f1715b1396c529` | initializer literals |
| `[0xd77c,0xd7ba)` | 62 | `710b77a43ffa4bf8d7a72a68b94ab04c85aa278ba3ff6c8a660c94462b086233` | candidate endpoint-write selector gate and indirect dispatch |
| `[0xd7bc,0xd7c0)` | 4 | `6ee68e2504958a50e692a64dff33067e3031e252f8a581c62e4043af261b6948` | dispatcher root-pointer literal |
| `[0x15c5c,0x15c90)` | 52 | `20af1726da8d63fae52003175669493fb47d13f14a91b6671dc81fb0e1118f10` | response-envelope builder |
| `[0x4324,0x433c)` | 24 | `39a8bd2cb2871848278c25dc2195f7476e9b7ac6558016f2e2bda5e0482e7c2b` | response queue selector |
| `[0x13dc4,0x13e70)` | 172 | `fad36c0582b16fdf681eb7681c268fec144d63cf9f96ee1f68204f044879d38b` | candidate message-queue insertion |
| `[0x251cc,0x251fc)` | 48 | `77c750b8fbb0412ae16301e64eceb661890f50ee90e967b7e37c10c678fca696` | candidate response-queue template |
| `[0x42b0,0x431a)` | 106 | `50b42a14dd702d959812b065eb4c21e9f521cb5ab45532f912b8845f6f6da590` | dual-queue consumer |
| `[0x13e74,0x13f24)` | 176 | `4b178773c2d48793038f528b89da4ba0330a1bd448c2bda25bb043cb111cc3e7` | candidate message-queue retrieval |
| `[0x7ed4,0x7f5c)` | 136 | `d3530c4485a9b41d1c33e000edcd44d7f63d89b4d7b9ad1695b66a9e7f46a981` | gated response worker path |
| `[0x187ec,0x1880c)` | 32 | `fcd101153542b7d3b2b75637a82dc89fa60d400a86c0079f3f900c07143b2707` | endpoint-write flag gate |
| `[0x17c4c,0x17c7c)` | 48 | `d9da6fd303aa3714f33a1dfa385517b882b98a1969b54354f325d2bd7e373549` | endpoint-write retry wrapper |

The half-open ranges distinguish code from adjacent literals. These are candidate-image byte spans, not authenticated source or proof of installed-image identity.

## Bounded context dataflow

1. Candidate response builder `[0x15c5c,0x15c90)` writes marker `0xf1` at local buffer offset `+2` and calls `report_queue_submit` at `0x4324` with that stack buffer. The builder's behavior and its uninitialized unused local area are separately bounded in the Round 264 capture; this trace does not infer the source or value of undeclared response bytes.
2. `report_queue_submit` reads `[buffer+2]`, compares it with `3`, and selects queue literal `0x20001560` for values `<=3` or `0x20001590` for values `>3`. Thus the response marker `0xf1` selects candidate queue `0x20001590`; it passes zero in the remaining queue-send arguments and branches to `0x13dc4`.
3. Candidate image template `[0x251cc,0x251fc)` contains the queue descriptor at `0x20001590`, with item size `0x40` and capacity `0x40`. The checked-in `research/source-captures/keyboard-candidate-key-event-queue-initial-config-2026-11-29.txt` documents the conditional startup copy from image `[0x23c3c,0x2553c)` to RAM `[0x20000000,0x20001900)`. `z_impl_k_msgq_put` loads item size from queue `+8`; if that copied initial size remains unchanged and insertion or a waiting-consumer handoff succeeds, it copies 64 bytes from the builder buffer. Queue-full/no-wait failure is possible, so the enqueue wrapper does not establish success or runtime contents.
4. Consumer `0x42b0` attempts a get from queue `0x20001560` before `0x20001590`, using the same worker-local output buffer at `sp+0x28`; each call passes zero in `r2`/`r3`. On a successful get it sets the worker length to 64 and calls `0x7ed4`. The get helper uses queue item size at `+8`; q0 priority and the q1 response path are candidate control flow, not proof of task execution or queue state.
5. Worker `0x7ed4` has mode/state and semaphore branches before its call to `0x187ec`. That helper rejects some device-flag states; its accepted path enters retry wrapper `0x17c4c`, which calls `0xd77c` and retries only when the return is `-11` (with at most 11 attempts). These conditional branches do not establish successful endpoint transfer.
6. Candidate `usb_dc_attach` loads root `0x200049b8` and table base `0x20007674`; it stores the table base at root `+0xb4`. If state byte `root+0xb8` is already nonzero, the function skips context initialization. Otherwise it prepares mode `6`, passes the root as argument 2, passes `root+8` as the initializer's output pointer, stores operation-table address `0x22340` at root `+0x0c`, and calls `0x10aa0`. The bounded initializer loads context base `0x20007a34`, adds `0x16c`, and stores the resulting pointer through its output argument: under this path, `root+8` receives `0x20007ba0`. It also stores the passed root pointer in the context record. The existing Round 151 regression independently covers the initializer's mode paths and literal values.
7. Endpoint-write dispatcher `0xd77c` loads the same root pointer `0x200049b8`. It rejects selector values failing its bounded index/high-bit checks; on the accepted path it loads the operation-table pointer from root `+0x0c`, loads that table's slot `+8`, loads the context pointer from root `+8`, and invokes the slot indirectly with the selector, buffer, length, and output argument. The actual dynamic target and its USB endpoint/report meaning are not resolved here.

This joins a candidate response builder/queue path to a candidate context-installation and indirect endpoint-write path. It is **not** proof that any path executes on the keyboard, that queue insertion or a callback succeeds, or that a report reaches the host. The selector-to-descriptor mapping, actual configuration/interface/endpoint descriptor bytes, USB runtime state, physical controller identity, and host receipt remain unestablished. The report-ID-4 descriptor shape is only a shape comparison, not an endpoint mapping or parity result.

## Regression and verification

`tests/test_response_usb_context_trace_round265.py` pins the image, all bounded queue/context code and literal spans, and the initial queue template; it checks the response-builder-to-queue-to-consumer-to-endpoint-dispatch dataflow and guards the documentation against a host-delivery claim. The focused Round 265 regression passed 5/5; the existing Round 151 context-initializer regression passed 3/3; the final serial Python suite passed 421/421; and `git diff --check` passed on the final Round 265 documentation/test changes. No Rust inputs changed, so Round 263 remains the latest verified Rust gate.
