# Round 282 — candidate USBHSD control-method consumer trace

- **Date:** `2026-12-13`
- **Branch:** `feature/keyboard-firmware`
- **Candidate:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
- **Candidate SHA-256:** `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- **Scope:** offline, hash-pinned raw Thumb analysis and regression only. No device interface, USB/HID, reset, write, erase, flash, or parity operation.

## Finding

Round 281 established the method-table word at `0x22354` but did not trace a consumer. This follow-up verifies two indirect callsites through that slot in bounded candidate code and connects one conditional call path to selector 14. These are static code/dataflow facts; no attach, queue, thread, call, MMIO operation, or USB transaction is shown to execute.

### Queue item to selector

Manifest entry `usb_mcux_thread_main` is `[0xd298,0xd430)` (408 bytes). It loads `r5=0x20001620` from literal `0xd438` and `r4=0x200049b8` from `0xd43c`. At `0xd2a0–0xd2ac`, it sets `r2=r3=0xffffffff`, passes `r0=r5` and `r1=sp+12`, then calls `k_msgq_get` at `0x13e74`. The next instruction, `0xd2b0`, reads a byte from `[sp+20]`; no instruction tests the helper's return value between the call and this load.

In `k_msgq_get` `[0x13e74,0x13f24)`, the nonempty-queue path loads the copy length from `[queue+8]` into `r2`, the current read pointer from `[queue+24]` into `r1`, and calls `copy_bytes` at `0x1de88` with the caller's output pointer still in `r0`. The pinned copy routine copies bytes from `r1` to `r0` for the length in `r2`. The startup-data template at `[0x2525c,0x25280)` maps to queue RAM `0x20001620` under the previously bounded reset-copy mapping `[0x23c3c,0x2553c)` → `[0x20000000,0x20001900)`, if that copy path executes. Its nine words are:

| Queue-template offset | Value | Bounded interpretation |
|---|---:|---|
| `+0x00`, `+0x04` | `0x20001620`, `0x20001620` | Initial self-linked words; no further semantic claim needed here |
| `+0x08` | `12` | Length supplied by `k_msgq_get` to `copy_bytes` |
| `+0x0c` | `10` | Candidate queue-template field |
| `+0x10`, `+0x14` | `0x20011178`, `0x200111f0` | Buffer bounds used by the candidate queue helper |
| `+0x18`, `+0x1c` | `0x20011178`, `0x20011178` | Initial read/write pointer-shaped fields |
| `+0x20` | `0` | Initial count-shaped field checked by the helper |

The 12-byte copy length and ten-item field span 120 bytes, exactly `[0x20011178,0x200111f0)`. When the queue helper takes its nonempty path and copies an item to `sp+12`, the worker's `[sp+20]` load is item byte 8. The candidate producer below writes byte 8 as `0x10` on one gated path, but queue insertion success and runtime contents are not established. On the empty/error path, the worker still reads the stack byte without checking `r0`; its value is therefore not established by the queue template.

### Candidate tag-`0x10` producer and queue insertion

The local manifest calls the 922-byte extent `[0x1b956,0x1bcf0)` `USB_DeviceLpc3511IpIsrFunction`; that repository label does not establish identity with an NXP source interrupt-token function. In the surrounding disassembly `[0x1b988,0x1b9c0)`, branches at `0x1b988`, `0x1b994`, and `0x1b9a2` gate whether execution reaches the record construction `[0x1b9a0,0x1b9c0)`. On the path reaching `0x1b9a6`, the code sets `r3=0`, stores two zero words at `[sp+28,sp+36)`, sets `r3=16`, and stores the halfword at `[sp+36,sp+38)`. It passes `sp+28` in `r1` to `USB_DeviceNotificationTrigger` at `0x1b9bc`. Thus the stores in this bounded path establish the first ten bytes as `00 00 00 00 00 00 00 00 10 00`; they do not establish the two bytes at offsets 10–11, although the queue helper's declared item copy length is 12.

`USB_DeviceNotificationTrigger` at `[0xd984,0xd994)` replaces `r0` with the queue address loaded from literal `[0xd994,0xd998)` (`0x20001620`), sets `r2=r3=0`, preserves the incoming `r1` item pointer, and calls `z_impl_k_msgq_put` at `0x13dc4`. After the call it sets `r0=0` and returns without propagating the queue-put status. The address matches the worker queue literal at `0xd438` and the RAM address of the startup queue template if the bounded reset copy executes.

The bounded `z_impl_k_msgq_put` span `[0x13dc4,0x13e70)` saves the incoming item pointer, takes the candidate item size from `[queue+8]`, copies the item through `copy_bytes` from the caller buffer to the queue write pointer at `[queue+28]`, and increments the count on its available-space path. If its count/capacity check branches to `0x13e4e`, the wrapper's zero timeout words make the helper take its immediate error path (`ORRS r1,r2,r3` then `BEQ` to `0x13e6a`); the wrapper still returns zero. Therefore this code shows a candidate producer call and possible record-copy path, not successful enqueue. The producer, queue helper, IRQ routing/firing, worker scheduling, and tag dispatch remain candidate-static only.

The worker computes `r3 = byte - 16`, rejects indices above 5 to `0xd394`, then executes `TBB [pc,r3]` at `0xd2bc`. Its six table bytes at `[0xd2c0,0xd2c6)` are `03 60 65 6a 6a 5b`; TBB PC base is `0xd2c0`. For byte/tag `0x10`, index 0 selects `0xd2c6`. The selected arm sets `r6=0`, loads the table pointer from `[r4+12]`, copies `r6` to `r2`, sets `r1=14`, loads slot offset `+20`, loads `r0=[r4+8]`, then calls through `r3` at `0xd2d6`. Thus, conditional on the queued byte being `0x10` and the global fields holding the values installed by attach, the call setup is `r0=state pointer`, `r1=14`, `r2=0`, target slot `0x22354`.

### Table installation and a second consumer

In `usb_dc_attach` `[0xd444,0xd494)`, literal `0xd494` supplies global base `0x200049b8`; literal `0xd49c` supplies table base `0x22340`. On the branch where the attached flag at global `+0xb8` is zero, the routine stores the table pointer at global `+0x0c`, calls initializer `0x10aa0` with mode `r0=6`, global pointer `r1=0x200049b8`, and output pointer `r2=global+8`. The initializer's mode-6 path derives state base `0x20007a34+0x16c = 0x20007ba0`, stores controller base `0x40094000` at state `+0x160`, stores speed byte 1 at state `+0x16b`, writes the state pointer through the supplied output pointer, and returns status 0.

If initialization succeeds, `usb_dc_attach` preserves that status in `r5`, enables IRQ 47, sets the attached flag, then loads table slot `+20`, loads `r0=[global+8]`, and calls it at `0xd488` with `r1=r5=0` and `r2=r5=0`. This is a second verified consumer of slot `0x22354` in these bounded paths, but it is not the selector-14 call. The `0xd2d6` worker call supplies selector 14 only under the queued-tag branch above. This is not claimed as a complete whole-image census of every possible indirect consumer.

The table `[0x22340,0x22358)` contains six words; slot `0x22354` is `0x0001b591`, a Thumb-tagged pointer to `0x1b590`. Round 281's pinned selector table maps selector 14 to `0x1b902`, whose bounded body calls `SetDefaultState` at `0x1b0da` from `0x1b922`. Accordingly, the new static path connects the worker's selector-14 call setup to that case body, without establishing execution or the effective controller register state.

## Pinned evidence

All hashes below were recomputed from the stated half-open ranges in the pinned image and are asserted by `tests/test_usbhsd_control_method_consumer_round282.py`.

| Span | Length | SHA-256 | Use |
|---|---:|---|---|
| `[0xd298,0xd430)` | 408 | `b084be658b7574603ec2ecfc092b6c3cc2698691bb2e330112d88380e38c0464` | `usb_mcux_thread_main` manifest extent |
| `[0xd2b0,0xd2c0)` | 16 | `e57de3da3feb69f1e7ed74048a60f4fb9553f0d65649be4a9d5e871e82e311f7` | Worker selector load and TBB |
| `[0xd2c0,0xd2c6)` | 6 | `56159fad2dcb0d8d23b819cec1bf9a33f3f7283123d959a125993c25645ddad8` | TBB branch bytes |
| `[0xd2c6,0xd2d8)` | 18 | `fab3c798621c8756137cc5ce3ae3dc99c4dd1f31406ec4dc8d4293076e630555` | Slot load and selector-14 call setup |
| `[0xd438,0xd440)` | 8 | `46eafdeabb6dc69ae39f3a896be387d54cbe79657653db97ae54aff546751135` | Worker queue/global literals |
| `[0x13e74,0x13f24)` | 176 | `4b178773c2d48793038f528b89da4ba0330a1bd448c2bda25bb043cb111cc3e7` | `k_msgq_get` bounded body |
| `[0x1de88,0x1dea2)` | 26 | `0d5c4b465e140f90dbb75f744244d741b359fc0816fd7970d6c7c850c7dd38ae` | `copy_bytes` bounded body |
| `[0xd444,0xd494)` | 80 | `f2ad9b134803bc221e0490bc065f14911285b974f273152156f8189a7953f9cb` | `usb_dc_attach` bounded body |
| `[0xd494,0xd4a0)` | 12 | `2ece3615ad592142b7d8d66b12a2a41666626e2ec4fefd565e8526ae750d6634` | Attach literals: global/table pointers |
| `[0x10aa0,0x10b32)` | 146 | `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599` | Mode-4/mode-6 initializer body |
| `[0x10b34,0x10b48)` | 20 | `ab5947564e2ca55b83eafca8f8c069375ead7c402a516e2017f1715b1396c529` | Initializer literals |
| `[0x2525c,0x25280)` | 36 | `852a6184949e777ec3b43cb32ae3dd1b2e5130de837100e26d715b988ccd7d5b` | Queue-template fields |
| `[0x1b956,0x1bcf0)` | 922 | `4afdf90b6e90e99b7244e0f3f2b798939fffd5f948f5de77d766b50129ffc246` | Locally named ISR candidate manifest extent; identity not attributed |
| `[0x1b988,0x1b9c0)` | 56 | `7fc61661a6976ec032d086c18230e175f954ce53e136e36198268d0b9ee92fbe` | Producer gate and tag-record construction |
| `[0x1b9a0,0x1b9c0)` | 32 | `efc4184d7c4dc669d1f6ce557e6fe8f7b0c23ad5dbaef00d03c88bf721fc9968` | Candidate tag-`0x10` record construction/call |
| `[0xd984,0xd994)` | 16 | `f1595f3e015c908b5a532922dd451130a1316577bd8626354792fd048db6fbaa` | Queue notification wrapper |
| `[0xd994,0xd998)` | 4 | `5a5cebaef4180cc87fb51f516cd05b0d9fde3658c5332cb3e6c3faf1b8066c12` | Queue-address literal |
| `[0x13dc4,0x13e70)` | 172 | `fad36c0582b16fdf681eb7681c268fec144d63cf9f96ee1f68204f044879d38b` | Candidate queue-put helper |
| `[0x22340,0x22358)` | 24 | `7dd1df94f6ef28127fc1c398c73fb3094248929a9fa81d534152470a85b65cdf` | Method table including slot `0x22354` |

## Limits and next offline action

The verified result is a **conditional candidate-static dispatch path** plus one candidate-static tag-`0x10` producer/queue-put path. It does not establish successful enqueue, interrupt routing/firing, thread scheduling/execution, attach execution, live context identity, controller acceptance, USB delivery, host receipt, or enumeration. The producer's 12-byte queue copy includes two bytes after its explicitly written tag halfword whose values are not established by this bounded path. The local manifest label `USB_DeviceLpc3511IpIsrFunction` does not prove identity with an NXP source interrupt-token implementation. The queue's startup-template bytes may be copied only if the candidate startup path runs; subsequent queue writes and effective `DATABUFSTART` writers are not covered. Other computed/indirect consumers, physical scan mapping, ADC0 FIFO0 routing, and protected-tail recovery remain unresolved. Keep Rust USB transport unwired. No device action is authorized by this analysis; separate approval remains required before device write or flash.

The bounded Round 281 capture's statement that the control-slot consumer had not been traced describes that round's evidence and is superseded by this Round 282 follow-up. It remains correct that table membership alone does not establish invocation.

Regression: `tests/test_usbhsd_control_method_consumer_round282.py` (five image/span-pinned candidate-static tests).
