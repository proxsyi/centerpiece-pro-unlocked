# Captured XPanel MCU Framing: Static Characterization

**Recorded:** 2026-11-27 (EST)  
**Scope:** offline inspection of one quarantined XPanel route; no source execution, device contact, or update activity.

## Evidence pin

- Source: `Cpro-xpanel-source-reference-QUARANTINE/capture/_app/immutable/nodes/36.CKG0EQKT.js.reference`
- Size: 41,438 bytes
- SHA-256: `97d97c1839265478bbfe308a9c5817ea3d39b5768550451338f02b7023c08770`
- The byte ranges below are half-open offsets in that exact source file. These observations characterize the captured client implementation, **not** an authenticated vendor release, verified device exchange, or wire specification.

## Input-report adaptation

At source bytes `[20017, 20191)`, the browser `inputreport` handler prepends the event's `reportId` and copies bytes from the backing `ArrayBuffer`. It uses `data.buffer.byteLength` and constructs a view over the whole buffer; it does not preserve `DataView.byteOffset` or `DataView.byteLength`. Thus, for a view into a larger buffer, the copied bytes can include data outside the visible view. This is a source-level parser-boundary defect, not evidence that a particular physical report exercised it.

## Outer response parser

At `[20375, 20716)`, the captured HID transport parser:

1. Rejects an input shorter than four bytes.
2. Requires envelope byte 1 to be zero.
3. Reads the declared payload length little-endian from bytes 2–3.
4. Rejects when fewer than the declared number of payload bytes follow.
5. Slices exactly the declared payload after the four-byte envelope. Additional trailing bytes are ignored.
6. Sends report ID 3 to the generic command-response parser, returns report ID 4 as raw data, and rejects other report IDs.

This describes the parser's internal buffer shape as `[reportId, reserved, payloadLengthLE16, payload…]`; the source constructs this buffer from browser event fields. It does not establish that a physical USB/HID transfer has this exact byte layout.

## Generic command-response payload

The base parser at `[17717, 18186)` interprets report-3 payloads as:

`[tag, byte1, flags, parameterWordCount, parameterBytes…]`

It requires at least four bytes, checks that `flags` is zero, and requires the remaining byte count to equal exactly `4 × parameterWordCount`. It reads but does **not** validate `byte1`. It returns the tag and bytes after the four-byte response header. Later command-specific handlers may assert the response tag and exact parameter length; for example, the observed GetProperty/Generic response handlers require eight parameter bytes and read two little-endian 32-bit values.

Report ID 4 is not interpreted as this command-response structure by the outer parser. A separate `readUntilAllBytesReceived` path requires report ID 4 at `[22450, 22790)`.

## One-slot response inbox (captured client behavior)

At `[17070, 17491)`, `read()` rejects a second concurrent reader, consumes and clears `lastReceivedPacket` if present, or installs one waiter with a 5-second timeout. The timeout deletes that waiter before rejecting. At `[17491, 17717)`, `onData()` rejects an incoming event if the one cached slot is already occupied; otherwise it resolves the current waiter with `parse(event)` or caches the parsed Promise when no waiter exists.

Consequently, an event arriving after a read timeout can be cached and returned immediately to the next `read()`; the cache has no expiry. A further unsolicited event while that slot is occupied raises `ERROR_RECEIVE_TWO_MESSAGES` rather than being queued. The inbox itself has no transaction ID, request tag, timestamp, or sequence correlation. The base parser at `[17717, 18186)` reads and discards inner byte 1, and command-specific response-tag/length/status checks occur only after the inbox returns a packet. Those checks may reject some mismatches, but a stale response with the same expected type and shape can remain ambiguous. This is a source-level stale-response risk, **not** evidence that the physical keyboard generated or accepted any particular response.

## Outbound allocation (captured source only)

At `[10374, 10802)`, the bundle's local `M.pack` implementation handles `"bbbb"` by requiring four values and returning `new Uint8Array(values)`; it does not expand the final count value to a word count. For the observed caller lengths 0, 4, 8, and 12, the fourth header byte is therefore respectively `0x00`, `0x04`, `0x08`, or `0x0c`. Its `"<H"` and `"<I"` cases use little-endian `DataView.setUint16` and `setUint32`. This resolves how the captured helper constructs those field bytes, but does not establish the keyboard's accepted command format.

At `[21045, 21203)`, `sendCommand(tag, params)` sets `n = params.length`, passes `n` as the fourth value to `M.pack("bbbb", ...)`, allocates `new Uint8Array(4 + 4*n)`, then copies `new Uint8Array(params.buffer)` at offset four before calling `sendReport(1, ...)`. This is a static account of the captured function, not a recommendation or proven command format. The count value supplied to `M.pack` is `params.length` (a byte length for the observed `Uint8Array` callers); this report does not infer the packer's behavior outside the observed values.

The captured GetProperty caller builds an 8-byte parameter array, producing a 36-byte command-payload allocation (`4 + 4*8`) and copying the 8-byte backing buffer, leaving 24 zero-initialized bytes after the copy. ReadMemory, WriteMemory, and FlashEraseRegion callers build 12-byte arrays, producing 52-byte allocations and copying 12 bytes, leaving 36 zero-initialized bytes. `FlashEraseAll` passes a 4-byte array; Reset passes a 0-byte array. For a view into a larger backing buffer, the source copies the entire buffer: the copy fits only when backing-buffer length is no greater than `4*params.length`; otherwise `Uint8Array.set` would fail before `sendReport`. The Rust fixture's checked-overflow result is only a host-side arithmetic guard; it does not characterize JavaScript allocation limits or unobserved numeric edge cases.

`offline-model/src/command_shape.rs` mirrors only these lengths and the copy-fit condition. It emits no bytes and chooses no corrected encoding. All reported examples come from static source inspection; no physical request or response validates them.

## Output transport wrapper (captured source only)

At `[20853, 21045)`, `sendReport(reportId, payload)` builds a four-byte envelope with the report ID, reserved byte zero, and little-endian 16-bit payload length. At `[19273, 19645)`, `writeReport` uses one whole-buffer call per available transport path: the WebHID branch passes the report ID separately and sends a data array containing the remaining three envelope bytes plus the entire payload; the `.write` branch concatenates all four envelope bytes plus payload. There is no chunking, payload trimming, or padding in this wrapper. If both `.write` and `.sendReport` exist on a supplied object, the two independent branches both run; the selected browser `HIDDevice` path is expected to use `sendReport`, but no runtime object was inspected here. For command payload sizes 36 and 52 bytes, the WebHID `data` argument is respectively 39 and 55 bytes, in addition to report ID 1.

The wrapper stores the return value in `s` and immediately resolves its own Promise if `s` is truthy; it does not `await` or chain that value. The WebHID standard defines `HIDDevice.sendReport()` as returning a Promise that resolves when the report has been sent. Therefore, on that API path, the captured wrapper does not propagate a later rejection through its own returned Promise and may advance its caller before the send Promise settles. This is a static source/API inference, not a runtime observation or proof of bytes delivered; a later response timeout or other error path may still surface failure. See the [WebHID `sendReport()` standard](https://hid.spec.whatwg.org/#dom-hiddevice-sendreport).

## Conditional comparison with the generic NXP HID reference (2026-11-28)

A route-specific recheck of `nodes/36.CKG0EQKT.js.reference` (SHA-256 `97d97c1839265478bbfe308a9c5817ea3d39b5768550451338f02b7023c08770`) confirms the keyboard updater binds command tags `1/2/3/4` as erase-all / erase-region / read / write; its region-erase helper passes tag `2`. The wrapper's `flashEraseAll` text is only a debug label. The same captured route has a protocol-shape discrepancy: the command serializer uses parameter-byte length as the count and allocates `4 + 4*n`, while the WebHID body has a three-byte post-report-ID prefix `[reserved=0, lengthLE16]`. NXP's generic HID report uses the report ID followed by a two-byte length, with a 32-byte command packet/seven-word maximum and a 34-byte report body (35 including the report ID). Thus 8- and 12-byte parameter arrays produce 36/52-byte command packets and 39/55-byte WebHID bodies, exceeding the generic reference limits. Report IDs align, but this alone does not establish target compatibility. The target may use a custom descriptor/bootloader; no physical exchange or device behavior is established. See [the preserved NXP comparison and source capture](../research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt) for exact source offsets, hashes, citations, and limitations.

## Offline Rust fixture boundary

`offline-model/src/framing.rs` characterizes the response parser rules using caller-provided byte slices and returns borrowed slices. The caller must pass the exact view window. That boundary is deliberately safer and narrower than the captured browser adapter, which copies the full backing buffer. The fixture emits no bytes, builds no command, and has no transport, device, network, filesystem, or process API.

This characterization does not show that the captured client can communicate with the keyboard, nor does it validate framing or command semantics on the physical device.

## Evidence limits

No physical report was used to validate this layout. The characterization does not establish response causality, accepted framing, USB padding, timing, successful bootloader commands, installed firmware identity, or safety. The public MCU image is still a candidate artifact rather than a unit-specific readback. These results do not close any physical-write readiness gate and do not authorize an update.
