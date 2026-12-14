# Round 292 — configuration template updates versus EP0 response path

Date: 2026-12-14  
Branch: `feature/keyboard-firmware`  
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)  
Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`  
Scope: offline candidate-static cross-round trace and image-pinned regression. No USB/HID access, hardware execution, reset, write, erase, flash, or parity operation.

## Finding

Conditional phase order places the `usb_enable` wrapper before the `HID_0` registration callback. The first callback is at phase-4 row `[0x1e1d8,0x1e1e0)` and calls `usb_enable` at `0xa9cc`; the next row `[0x1e1e0,0x1e1e8)` calls the `HID_0` binder at `0x7e7c`. In its non-null branch, that binder queues the 152-byte report descriptor, then calls helpers which conditionally write `bInterfaceProtocol=1` and HID `wDescriptorLength=152` into the same configuration-template region under the recorded startup-copy mapping.

Separately, the Round 278 candidate-static EP0 path installs a standard request handler using the descriptor pointer returned by the phase-3 walker. For a modeled GET_DESCRIPTOR(Configuration, index 0), that handler searches the linked descriptor chain, returns the selected descriptor pointer and reads `wTotalLength` from offset `+2`; the callback clamps the send length against setup `wLength` and passes the pointer to the EP0-IN writer. Thus the later phase-4 field updates are within the candidate configuration-template bytes that the modeled response path can return, assuming the startup copy, callbacks, row guards, and descriptor walk all succeed.

This ordering creates a **timing question**, not proof of a race: candidate-static evidence here does not establish whether EP0 setup handling or a host request can interleave with phase dispatch before the following `HID_0` callback finishes. It also does not establish final SRAM bytes, a captured setup packet, controller acceptance, transfer completion, host receipt, enumeration, or parity. The complete computed/indirect writer census remains open; this is a bounded cross-round linkage, not proof that these are the only writers.

## Bounded evidence

- Thread entry `[0x13a08,0x13a34)` dispatches phase 3, invokes helper `0x1dcbe`, then dispatches phase 4. Phase-4 table rows are 8 bytes; their callback words are `0x00009671` (Thumb entry `0x9670`) followed by `0x00007e7d` (Thumb entry `0x7e7c`), each with zero second word.
- Wrapper `[0x9670,0x9684)` calls `usb_enable` at `0xa9cc`.
- Binder `[0x7e7c,0x7eac)` calls enqueue helper `0xd044` and then nested field helpers `0x187ce` and `0x187d8`. The bounded helper stores at interface-descriptor `+7` and interface-base `+16/+17`; Round 291 corrects `+7` to `bInterfaceProtocol` and maps `+16/+17` to HID descriptor-relative `+7/+8`.
- Candidate row pointer `0x20001725` maps, under image `[0x23c3c,0x2553c)` → RAM `[0x20000000,0x20001900)`, to image offset `0x25361`. Its template starts `09 04 00 00 01 03 01 00 00` and `09 21 11 01 00 01 22 00 00`; the relevant interface `+7/+8` and HID length bytes are initially zero in the image.
- Round 278 pins the conditional phase-3 handler install, modeled configuration-request selection, pointer/length return, EP0 send clamping, and controller-method dispatch. Its conclusions remain candidate-static and conditional.

## Regression and next step

The image-pinned regression is `tests/test_usb_config_template_phase_order_round292.py`. It checks the phase table order, candidate instructions, template crosswalk, EP0 response use of the walked descriptor pointer/length, and this capture's evidence boundary.

Next offline action: continue the bounded writer/reader census for the configuration descriptor and its linked interface rows, including computed/indirect stores, then reconcile any later writes with the modeled EP0 response path. Keep the live configuration descriptor, startup execution, setup delivery, host enumeration, scan mapping, and hardware parity explicitly unverified. Separate user approval remains required before any device write or flash.
