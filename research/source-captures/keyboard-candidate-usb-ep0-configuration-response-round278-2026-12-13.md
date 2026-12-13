# Round 278 — candidate EP0 configuration-descriptor response path

Date: 2026-12-13
Branch: `feature/keyboard-firmware`
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
Scope: offline raw Thumb/dataflow analysis and image-pinned regression only. No USB/HID access, hardware execution, reset, write, erase, flash, or parity operation.

## Finding

The candidate contains a bounded, conditional path from the EP0 setup callback to a configuration-descriptor buffer and the controller's endpoint-write method. Unlike the earlier phase-order trace, the handler-table edge is now pinned: successful phase-3 descriptor walking reaches `0xa978`, which stores Thumb pointer `0x0000a541` at `0x20007370+0x28`; the request dispatcher selects that slot for a modeled device-recipient request with `bmRequestType=0x80`. The resulting candidate handler can find descriptor type 2 / index 0, publish its pointer and `wTotalLength`, and return to a callback that clamps the transfer to setup `wLength` and calls the EP0-IN write path. That path reaches controller operation-table slot `+8`, whose candidate word points to `0x1b336`.

This is candidate-static control/dataflow, conditional on startup-copy state and preceding callbacks. It does not prove that a setup packet was received, that the branch executes, that the transfer method accepts or primes a transaction, or that a host receives/enumerates the descriptor. The modeled request values below are control-flow inputs, not a captured USB frame.

## Conditional path

1. **Phase 3 installs the descriptor and request handlers.** The previously traced initializer `[0xa9a4,0xa9c8)` skips when byte `[0x20007370+0xb8]` is nonzero. Otherwise it calls walker `0xab78`; a zero return exits with an error, while a nonzero return is passed to `0xa978`. The writer stores the walker result at context `+0x24`, Thumb handler pointer `0x0000a541` at `+0x28`, additional handler pointers at `+0x2c`/`+0x30`, and interface-request hook pointer `0x0000a285` at `+0x18`. Its literals pin context base `0x20007370` and those entries. This handler-table initialization is a new static link from the existing Round 267 successful-walk path.

2. **The registered EP0 callback reads and dispatches a setup packet.** `usb_enable` uses callback pointer `0x0000a885` (Thumb entry `0xa884`) for endpoint selectors `0x00` and `0x80`; the callback pointer is in the pinned literal at `0xaae4`. In the zero-endpoint branch, `0xa884` calls `usb_dc_ep_read` `0x18832` for 8 bytes, copies the two setup-packet words into context `0x20007370`, and calls dispatcher `0xa394`. The dispatcher extracts bits 5–6 of `bmRequestType`, adds 10, loads that context-relative function-table slot, and calls it indirectly. For modeled `bmRequestType=0x80`, the selector is 0 and the selected slot is context `+0x28`, populated above with Thumb pointer `0xa541` to handler entry `0xa540`. The dispatcher converts handler status 0 to a nonzero handled/success result; a missing handler returns zero.

3. **The interface-request hook does not intercept the modeled configuration request under the candidate complete-walk model.** Handler `0xa540` calls context hook `0xa285` first. The hook checks the candidate interface rows and can invoke a row callback when its descriptor's interface number matches setup `wIndex`, or when its class byte is 1. Under the Round 266 complete-walk model, the row at `0x200017ac` has no hook callback; the row at `0x200017d0` points to the HID interface descriptor and callback `0x0000ce5d`, but its rewritten interface ordinal is 2 and its class is 3. For modeled configuration `wIndex=0`, neither callback condition selects a callback. The hook reaches its `-134` no-match return; `0xa540` treats nonzero hook status as a reason to continue its built-in request path. This no-intercept result depends on the conditional RAM-copy/walk model and unchanged row fields; it is not a runtime observation.

4. **The candidate standard handler can select configuration descriptor type 2/index 0.** For modeled `bRequest=6` and `wValue=0x0200`, `0xa540` obtains descriptor type 2 and index 0. Its unsigned `type-4`/`BLS` filter rejects types 4–5, while the following `type>7`/`BHI` filter also permits type 2. It scans the descriptor chain rooted at context `+0x24`, advancing by each `bLength`, and compares descriptor type and same-type ordinal. On a type-2/index-0 match, it stores the descriptor pointer through context `+8`, loads the word at descriptor `+2` (`wTotalLength`), stores that length through context `+16`, and returns success. The conditional Round 266 template-walk model patches configuration `wTotalLength` to 107; the raw template begins with this field zero, so 107 is not a live or unconditionally present value.

5. **The callback limits the transfer and calls the EP0-IN writer.** On a nonzero dispatcher result, `0xa884` compares setup `wLength` at context `+6` against the candidate response length at `+16`, stores the smaller value at `+12`, and calls `usb_data_to_host` at `0xa824`. That routine supplies endpoint address `0x80`, the response pointer at context `+8`, and the selected length to `usb_write` at `0x17c4c`. `usb_write` calls `usb_dc_ep_write` at `0xd77c` and retries a `-11` result up to its bounded loop count.

6. **The endpoint-write wrapper reaches the selected controller operation.** `usb_dc_attach` `[0xd444,0xd494)` stores operation-table pointer `0x22340` at root `0x200049b8+0x0c` and calls the mode-6 initializer with output at root `+8`. For EP0-IN `0x80`, `0xd77c` passes its endpoint-index/direction checks, loads operation-table slot `+8`, and calls it with context, endpoint, buffer, and length in `r0`–`r3`. Candidate word `0x22348` is `0x0001b337`, selecting Thumb entry `0x1b336`. That method stores the buffer and length into its endpoint-state record and branches to `0x1b240`. This pins the candidate method entry and argument flow, not controller acceptance, completion, or host receipt.

## Pinned candidate spans

All hashes are SHA-256 over half-open image-offset ranges. Code, inline jump table, literal pools, and alignment bytes are kept separate.

| Span | Purpose | SHA-256 |
|---|---|---|
| `[0xa284,0xa2d8)` | interface-request hook code | `b194ecfc3fa25d5720420a66502e78ecea67037609402b32c2b837ae88e6af91` |
| `[0xa2d8,0xa2e4)` | hook literal pool | `b2b8588a80531738a292d629513941f9eb6104f07a948dab73099e1a58873957` |
| `[0xa394,0xa3ba)` | request dispatcher code | `b060406872d35d7e4475c321122464d79215dd455bca77d95b0b2547feb37a50` |
| `[0xa3bc,0xa3c0)` | dispatcher context literal `0x20007370` | `381dbbf08aae9915da35f2366e4019f3373cb113d24ef7bedcdfd0b73c9db588` |
| `[0xa540,0xa5e0)` | standard-request handler prefix | `26ee4e6754b689cfd9460f4e457a25da45596e2f2d68b58614e02dffd1ea0137` |
| `[0xa5e0,0xa604)` | embedded request jump table | `0ca9c068980e71879781ba474522a757fca314582c0af7cfcd9745067ceab99a` |
| `[0xa604,0xa7d8)` | standard-request handler code | `3336cea023dff08664d2727ba1d7ec1334add2e0e044559563e38a8561363366` |
| `[0xa7d8,0xa7e0)` | handler literal pool | `c980efad10aee9788a805c55ec28281ce503d1475c0a7b51a1ea5b9f6e8cda85` |
| `[0xa7e0,0xa822)` | standard-request handler code | `9dfe6e6d6eafc0f1ae19302667220fde4629a5d8474b876fb2ceccb28c762ff7` |
| `[0xa822,0xa824)` | alignment | `b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4` |
| `[0xa824,0xa87e)` | EP0 data-to-host code | `879bf68d0e8be4decfac5f37169f0bb36aa1c2996344ab72e99bd9021704b8f2` |
| `[0xa87e,0xa880)` | alignment | `b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4` |
| `[0xa880,0xa884)` | EP0 data-to-host context literal | `381dbbf08aae9915da35f2366e4019f3373cb113d24ef7bedcdfd0b73c9db588` |
| `[0xa884,0xa95c)` | EP0 control callback code | `f5dc136ea6aa7a9856e31a3965724398952e8effcda2394950f64739499cfd7b` |
| `[0xa95c,0xa960)` | callback context literal `0x20007370` | `381dbbf08aae9915da35f2366e4019f3373cb113d24ef7bedcdfd0b73c9db588` |
| `[0xa978,0xa990)` | descriptor/handler-table installer | `0db41272725c3a5547b0e07b3ca8cd49827a9335ceebf9ed6aecdf5cf880fbad` |
| `[0xa990,0xa9a4)` | installer literal pool | `4076a85a971fe67e68036d0d4e226227833768249fe5ffc1eaed4e09a46dd0f0` |
| `[0xa9a4,0xa9c8)` | conditional phase-3 wrapper | `a6e7accd85538c488fa3bb751aa16b9545d503bdc7df69348ec30eb9ed3018b7` |
| `[0x17c4c,0x17c7c)` | `usb_write` retry wrapper | `d9da6fd303aa3714f33a1dfa385517b882b98a1969b54354f325d2bd7e373549` |
| `[0xd444,0xd494)` | USB controller attach code | `f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb` |
| `[0xd494,0xd4a0)` | attach literal pool | `2ece3615ad592142b7d8d66b12a2a41666626e2ec4fefd565e8526ae750d6634` |
| `[0xd77c,0xd7ba)` | endpoint-write dispatch code | `710b77a43ffa4bf8d7a72a68b94ab04c85aa278ba3ff6c8a660c94462b086233` |
| `[0xd7ba,0xd7bc)` | alignment | `b35429818002e6e8ced180b98b8273bd2fc11f8ed0b0ff54eade7a5920a15ed4` |
| `[0xd7bc,0xd7c0)` | endpoint-write root literal `0x200049b8` | `6ee68e2504958a50e692a64dff33067e3031e252f8a581c62e4043af261b6948` |
| `[0x22340,0x22358)` | candidate controller operation table | `7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf` |
| `[0x1b336,0x1b378)` | selected operation-method code | `c7cca8f04dc69ed912df05a2ea8f92a3946300aa477a3a151eb7052be9d85fb2` |

The 6-test image-pinned regression is `tests/test_usb_ep0_configuration_response_round278.py`.

## Limits and next step

No setup packet or configuration descriptor was captured from the host/device in this round. The installed image may match the readable candidate bytes, but candidate execution, startup-copy success, phase callback success, final SRAM rows, interface-hook behavior, request dispatch, endpoint-write acceptance, USB transfer completion, host enumeration, and host-visible descriptor bytes remain unverified. No Rust USB transport was changed or connected; do not treat this static analysis as permission for USB/HID access or device writes.

Next offline step: continue the exact downstream trace from `0x1b240` through the endpoint-prime/completion path, validating any IP3511 source match against the LPC5526 target and preserving ABI/branch differences. Keep Rust USB transport unwired until controller, board, and descriptor behavior are independently established. Physical scan mapping, effective ADC0 FIFO0 routing, protected-tail recovery, complete USB delivery, and authorized on-device parity remain open.
