# Round 279 — candidate endpoint prime/completion path and USB1 HS-device correlation

Date: 2026-12-13
Branch: `feature/keyboard-firmware`
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
Scope: offline raw Thumb/dataflow analysis and image-pinned regression only. No USB/HID access, hardware execution, reset, write, erase, flash, or parity operation.

## Finding

Round 278 ended at controller operation-table slot `+8` (Thumb entry `0x1b336`). This round continues that exact candidate-static chain: `0x1b336` stores the supplied buffer/length into the selected endpoint-state record and branches to transaction routine `0x1b240`; for the EP0-IN internal row (1) the transaction takes its control-endpoint arm to `0x1b15c`; `0x1b15c` computes the actual buffer/length (with a `DATABUFSTART` range test) and calls endpoint-prime `0x1afc0`; `0x1afc0` writes an ACTIVE command word into the endpoint command/status list at `[context+0x164]` indexed by `base | endpointIndex<<3 | odd<<2`. Completion routine `0x1b37c` later clears the same list entries and touches controller registers through `[context+0x160]`.

The mode-6 initializer (`0x10aa0`, the only path `usb_dc_attach` calls) stores literal `0x40094000` at global context `+0x2cc` and speed byte `1` at `+0x2d7`. Because `usb_dc_attach` passes context pointer `base+0x16c`, downstream `+0x160/+0x164/+0x16b` accesses resolve to those mode-6 fields. Exact-part LPC5526 headers identify `0x40094000` as `USBHSD_BASE_NS` / USB1, IRQ 47; the NXP LPC55S2x/LPC552x data sheet identifies USB1 as the high-speed host/device interface and documents a USB1 device controller (section 7.23.2.1). The mode-4 arm stores `0x40084000` (`USB0_BASE_NS`, IRQ 28), which is the separate full-speed USB0 device controller. Thus mode 6 selects the LPC5526 USB1 high-speed device block, not a host-only block. The shared register offsets used here (`EPLISTSTART` 0x8, `DATABUFSTART` 0xC, `EPSKIP` 0x14, `EPINUSE` 0x18, `EPBUFCFG` 0x1C, `INTSTAT` 0x20, `INTEN` 0x24) support the device-driver correlation. The register field layouts differ: USB0 `DATABUFSTART` is `0xFFC00000`, while USBHSD's is `0xFFFFFFFF`; USB0 `EPLISTSTART` uses the combined `0xFFFFFF00` mask, while USBHSD splits the same combined mask into programmable `0x000FFF00` and fixed `0xFFF00000` portions. The candidate's `0x400000` buffer-range check is software logic and by itself does not prove a register-field mismatch. This corrects the earlier shorthand that treated USBHSD as host-only; runtime execution and exact integration still remain unproved.

## Conditional path

1. **Selected method stores the request and branches to `0x1b240`.** `0x1b336` computes the internal row `((endpoint<<1)&30)|(endpoint>>7)` (EP0-IN `0x80` → row 1, accepted when `<=12`), loads the endpoint-state record at `context + row*28`, checks the transferring bit at `+0x21`, and on the clear path stores buffer/length with `strd r6, r3, [r4,#12]` before `b.w 0x1b240`. The operation-table word at `0x22348` remains `0x0001b337`.

2. **Transaction guards stalls and dispatches control endpoints once.** `0x1b240` masks BASEPRI, tests the stalled bit (`[epState+0x15] & 0x10`; set → returns 1, marking `stallPrimed` for non-control endpoints), then requires `transferPrimedLength < transferLength || transferLength == 0`. With internal index `>>1 == 0` (rows 0 and 1, i.e. EP0 OUT/IN) it tail-branches to `0x1b15c` at `0x1b2e6`; non-control endpoints loop `bl 0x1b15c` while `doubleBufferBusy` allows.

3. **Buffer selection checks `DATABUFSTART` range, then primes.** `0x1b15c` computes remaining length and `min(remaining, maxPacketSize)` (maxPacketSize is the low 12 bits at `[epState+20]`), forms `actualBuffer = transferBuffer + transferPrimedLength`, and tests 64-byte alignment plus `(DATABUFSTART ^ actualBuffer) < 0x400000` where `DATABUFSTART` is read through `[[context+0x160]+12]`. Unless the inhibit byte at `context+0x169` is set, it calls `0x1afc0` with `(context, epState, endpointIndex, actualBuffer, length)`; if inhibited it returns 1 without priming.

4. **EndpointPrime sets transferring and writes the ACTIVE command.** `0x1afc0` sets bit `0x20` at `[epState+0x15]`, adds length to `[epState+12]`, updates the double-buffer fields for non-control endpoints, records `transactionLength`, then writes to `[[context+0x164] | endpointIndex<<3 | odd<<2]` a word combining the buffer-address field, length, configure bits (`<<26`), and ACTIVE bit `0x80000000`. The speed byte at `context+0x16b` selects the shift: `0` → `length<<16` with 16-bit address field (`0x1b078`); nonzero → `length<<11` with 11-bit field (`0x1b03c`). For the mode-6 context the speed byte is 1, so the HS form is the candidate-static selection — conditional on that context being the one constructed and passed.

5. **Completion clears list entries and acknowledges interrupts.** `0x1b37c` re-derives the internal row, waits for the `[context+0x164]` entries to clear ACTIVE, toggles `EPINUSE` (`[base+0x18]`) and `EPSKIP` (`[base+0x14]`) through `[[context+0x160]]`, writes both list entries to `0x40000000` (DISABLE), updates endpoint-state bits, writes the endpoint bit to `INTSTAT` (`[base+0x20]`, `str r2,[r7,#32]` at `0x1b4d2`), and notifies via `USB_DeviceNotificationTrigger`. This is static register-touch evidence only; no completion was observed.

6. **ISR candidate remains unnamed.** A direct tail branch at `0xd22a` reaches `0x1b956`, whose body scans endpoint state and calls the transaction/prime/completion helpers. Round 31 rejected the NXP `USB_DeviceLpc3511IpInterruptToken` name because its ABI (one context argument, 12-endpoint scan/record flow) does not match the pinned source's four-argument handler. This round pins its extent only and does not rename or attribute it.

## Pinned candidate spans

All hashes are SHA-256 over half-open image-offset ranges.

| Span | Purpose | SHA-256 |
|---|---|---|
| `[0x1afc0,0x1b080)` | `USB_DeviceLpc3511IpEndpointPrime` candidate body | `b47dd757f0afa6f6b532bdc2aaae782d21b2908f60b39aca55eb314fd732c96c` |
| `[0x1b15c,0x1b240)` | `USB_DeviceLpc3511IpGetActualBufferAndPrime` candidate body | `42175aea22291738b16c91937b2a5ffc687a50e53047731c04d18898f28149a7` |
| `[0x1b240,0x1b2ea)` | `USB_DeviceLpc3511IpTransaction` candidate body | `6b2e6b7fdbb793485db6ab86cfdd62058d162398e45fb495de7aedae69dc67f3` |
| `[0x1b336,0x1b378)` | selected controller operation method | `c7cca8f04dc69ed912df05a2ea8f92a3946300aa477a3a151eb7052be9d85fb2` |
| `[0x1b37c,0x1b522)` | endpoint completion/notification candidate body | `7e63b21a6f1a2afd2393b74a70061e6c6ed26f542fbd35ee9bbacb071dd4414c` |
| `[0x1b956,0x1bcf0)` | ISR candidate body (pinned, not renamed) | `4afdf90b6e90e99b7244e0f3f2b798939fffd5f948f5de77d766b50129ffc246` |
| `[0x10aa0,0x10b32)` | mode-4/mode-6 context initializer | `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599` |
| `[0x10b32,0x10b48)` | initializer literal pool (incl. `0x40094000`, `0x40084000`) | `7d36ee0fdc4f27f18bec06eb325f8f22ba15c4e8ac7254be76dec11fc4ed173f` |
| `[0x22340,0x22358)` | candidate controller operation table | `7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf` |
| `[0xd22a,0xd230)` | tail branch to ISR candidate `0x1b956` | `09d1923b22a0ae737c18ec2ed47139f4e0580e9189e2762a39966bcf50459cd8` |

The 7-test image-pinned regression is `tests/test_usbhsd_endpoint_prime_completion_round279.py`.

## Limits and next step

No transfer was executed and no register was observed. Startup execution of the mode-6 initializer, the actual context pointer passed to `0x1b336`, SRAM endpoint-state contents, controller acceptance of the ACTIVE command, interrupt generation, and host receipt remain unverified. The base classification is no longer open: mode 6 points to USB1's high-speed device controller in the LPC5526 headers/data sheet, and the bytes use it if this conditional path executes with that context. Still open are startup/runtime reachability, the candidate controller's exact register programming semantics against the USBHSD field definitions, controller acceptance, interrupt completion, bus delivery, host receipt, and enumeration. The software 4 MiB buffer-range check is not itself evidence of a hardware-layout error.

Next offline step: compare the complete mode-6 initialization and candidate writes to USBHSD register definitions, including the distinct `EPLISTSTART` programmable/fixed fields, and trace startup reachability from `usb_dc_attach` through the phase callbacks. Keep Rust USB transport unwired. Physical scan mapping, effective ADC0 FIFO0 routing, protected-tail recovery, complete USB delivery, and authorized on-device parity remain open.
