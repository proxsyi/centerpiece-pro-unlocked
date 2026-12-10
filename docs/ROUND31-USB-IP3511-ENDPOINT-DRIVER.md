# Round 31 — USB IP3511 device-controller driver (4 renames)

## Result

Four functions in `src/module_0001a000_0001bfff.c` renamed against the newly-pinned NXP USB device middleware (`refs/mcux-usb`, github `nxp-mcuxpresso/mcux-sdk-middleware-usb` commit `b330ba1`, `device/usb_device_lpcip3511.c`):

| Address | Name |
|---|---|
| `0x0001afc0` | `USB_DeviceLpc3511IpEndpointPrime` |
| `0x0001b0da` | `USB_DeviceLpc3511IpSetDefaultState` |
| `0x0001b15c` | `USB_DeviceLpc3511IpGetActualBufferAndPrime` |
| `0x0001b240` | `USB_DeviceLpc3511IpTransaction` |

`0x0001b2ea` was initially treated as a fifth match based on its four-register argument pattern and the matching copy-buffer logic. Raw Thumb verification exposed an ABI mismatch: the pinned source has five parameters `(lpc3511IpState, epState, length, endpointIndex, odd)`, while this firmware body consumes `r0`–`r3` as `(epState, length, endpointIndex, odd)`. That is not an exact ABI match, so it remains `FUN_0001b2ea` and its callers retain that identifier.

Callers for the four accepted renames were updated in `module_0001a000_0001bfff.c` (internal cross-calls, including inside the still-unnamed `FUN_0001b956`), `module_00010000_00011fff.c`, and `queue_scheduler.c`.

A new skill, `usb-ip3511-struct-matching`, was created during the delegated audit documenting the `usb_device_lpc3511ip_endpoint_state_struct_t` bitfield layout, key constants, and the pitfall that `0x40004000` is `PINT_BASE` (pin-interrupt peripheral) not a USB register — load it before future IP3511 matching work.

## Evidence (independently re-verified, not just trusted from the delegate)

Each rename was independently cross-checked against the pinned source text (not just the delegate's summary):

- **EndpointPrime**: `stateUnion.stateBitField.transferring=1` ↔ `byte(param_2+0x15)|=0x20`; `transferPrimedLength+=length` ↔ `*(param_2+0xc)+=param_5`; double-buffer `producerOdd`/`doubleBufferBusy` update on non-control endpoints; `epBufferStatusUnion[odd].transactionLength=length`; the inlined `USB_LPC3511IP_ENDPOINT_SET_ENDPOINT` macro reproduces the FS/HS shift, `CONFIGURE_BITS_SHIFT`(0x1a), `ACTIVE_MASK`(0x80000000), and command/status-list indexing exactly; `TOGGLE_RESET_MASK` clear-if-set tail matches.
- **SetDefaultState**: `epCommandStatusList[0..3]=0` then `[4..23]=DISABLE_MASK`(0x40000000) matches the source's two loops exactly. The `**(param_1+0x160)&=0xffffff80` line was verified to be the compiler-inlined, constant-folded form of `USB_DeviceLpc3511IpControlPreSetDeviceAddress(state, &usbAddress=0)` (the OR-with-0 term vanishes under constant propagation, collapsing the read-modify-write to a single AND) — confirmed by reading that callee's source directly, not assumed. Register writes (`EPLISTSTART`/`DATABUFSTART`/`EPINUSE`/`EPSKIP`/`EPBUFCFG`/`INTSTAT`/`INTEN`) match in order and value.
- **GetActualBufferAndPrime**: alignment/range checks (`&0x3f==0`, `^DATABUFSTART<0x400000`) and the `destBuffer` calc match field-for-field; calls the confirmed `EndpointPrime`.
- **Transaction**: `stalled`/`stallPrimed` bit tests and the control-vs-non-control dispatch loop (gated on `doubleBufferBusy<2`) match exactly; calls the confirmed `GetActualBufferAndPrime`.
Two further candidates from the delegated audit (`0x0001b080` as `USB_DeviceLpc3511IpTokenUpdate`, `0x0001b956` as `USB_DeviceLpc3511IpInterruptToken`) were not applied. Raw Thumb confirms `0x0001b080` subtracts transaction length unconditionally, unlike the pinned source's explicit underflow clamp. A complete follow-up comparison rejected `0x0001b956`: the firmware candidate's decompiled one-argument context ABI and 12-endpoint scan/record-notification flow do not match the source's four-argument endpoint/isSetup/error handler flow. Both remain firmware-local `FUN_` names.

## Limits

Static/offline only: no device interaction, firmware build, flash, reset, commit, or push. The new `refs/mcux-usb` checkout is a comparison source (official NXP middleware, not this firmware's confirmed exact revision). PINT-peripheral functions (`0x0000d10c`/`0x0000d140`/`0x0000d1c8`/`0x0000df6c`) that were previously mis-grouped with USB by address proximity were explicitly ruled out as non-USB in this round and remain unnamed pending a pinned `fsl_pint.c`.
