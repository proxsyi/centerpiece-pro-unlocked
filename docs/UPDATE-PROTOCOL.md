# Centerpiece Pro MCU — Updater Client Behavior and Generic Bootloader Hypothesis

> **What this document is.** Describes update behavior observed in the captured client and a generic
> bootloader hypothesis for the **public CDN firmware candidate**, version `0.6.2-362dfdd`, SHA-256
> `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` — the exact image whose public
> CDN download (`https://firmware.freethinkerportal.com/cp-pro-zmk/cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin`,
> `evidence/README.md`) hash-matched every static-analysis report cited below (**live CDN hash match
> confirmed 2026-11-27**). As elsewhere in this project, that match raises confidence this is the
> genuine public image but is **not** a vendor-signed manifest and **not** proof of what is installed
> on any individual physical unit. The user reports this candidate is on their keyboard, but no
> unit-specific raw readback or authenticated attestation confirms the exact build.
>
> This document is built from **static inspection of the captured XPanel web client's update route**
> (not of the MCU firmware's bootloader implementation itself — that side was never entered or
> queried) plus **generic, publicly documented NXP MCU-bootloader protocol semantics**. It is
> **not vendor-published documentation for this specific device**. Firmware and updater code were not
> executed; no recovery, erase, flash write, or update was performed. A single separately authorized
> normal-mode GET attempt occurred in prior research and is documented at
> `research/cpro-live-get-20261127.md`; its candidate response remains unverified. The firmware image
> was fetched from the public CDN for hash comparison, not via device access. Treat every statement
> here as "the client *would* do this" or "NXP *documents* this", never as "this device does this."

## Candidate image-format correlation

NXP AN13183 Rev. 0 Table 1 gives the LPC55(S)1x/LPC551x image layout. The candidate matches its type-0 fields at file offsets `0x20` (`imageLength = 0`), `0x24` (`imageType = 0`, normal unsecure-boot image), `0x28` (`offsetToSpecificHeader = 0`), and `0x34` (`imageExecutionAddress = 0`); vector-table words occupy the corresponding `0x2c` and `0x38` fields.[11] The note says a non-secure image without CRC follows the normal boot path. The candidate bytes and exact hash are preserved in `research/source-captures/nxp-an13183-lpc55s1x-image-header-2026-11-28.txt`.

The captured route writes the downloaded image at address `0x0`; AN13183's LPC55(S)1x example also writes a binary at `0x0`. This is a client/source and documented-example alignment, not proof of the physical flash mapping or ROM acceptance. The client filters bootloader candidates `0x361d:0x0201` and `0x1fc9:0x0021`, while AN13183's LPC55(S)1x example uses `0x1fc9:0x0022`; no live enumeration binds either ID to this keyboard. Preserve this mismatch as uncertainty rather than inferring an exact LPC55 subfamily.[11]

AN13183 distinguishes CRC image types `0x0002`/`0x0005` from type `0x0000`; under that documented layout, the candidate declares the non-CRC, normal-unsecure image type. This narrows the candidate's image-format interpretation but does not reveal the target's secure-boot configuration, authentication policy, or treatment of a custom image. The captured keyboard client's parameter-count and outer HID-envelope discrepancies against generic NXP remain unresolved; its region-erase helper does use tag `0x02`, but matching image headers do not validate command framing or establish write acceptance. See `research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt`.[8][11]

## 1. Entering update mode (client-observed sequence only)

1. Normal-mode selection matches VID `0x361d` PID `0x0200`, usage page `0xff00`, usage `1`. The keyboard
   update route imports helper `y` as `Hr`; route handler `De()` calls it when it lacks an already-
   recognized bootloader object. That helper's `W()` calls `navigator.hid.requestDevice` with only
   VID/PID filters `0x361d:0x0201` and `0x1fc9:0x0021`, takes the first returned device, opens it, and
   returns it to the updater. It does not check usage/collection, unit identity, or match the product
   name before the route's `Bt()` erase/write path. This closes the static source trace, not the
   physical device identity or enumeration.

**Wrong-target selection risk.** NXP's IDE guide lists `0x1fc9:0x0021` for MCU-Link in ISP mode. A
separate NXP Community user reports an ISP-mode MCU-Link enumerated as HID with that same VID/PID;
this is a user observation, not an official descriptor for the exact device variant, but it makes a
WebHID match plausible. Another user reports erasing MCU-Link's CMSIS-DAP firmware after addressing
that ID with `flash-erase-all`. That is an anecdote on a different setup, not the keyboard route's
demonstrated outcome: this route uses region-erase tag `0x02`, not erase-all tag `0x01`. Together,
the sources establish a credible wrong-target hazard, not proof of what this route would erase. The
NXP PID also varies in LPC55 examples (`0x0021` versus `0x0022`), so it does not identify an exact
part. See [the pinned filter/source trace and scoped external
evidence](../research/source-captures/keyboard-bootloader-device-filter-2026-11-28.txt). No live
enumeration or operation occurred.

2. The update button, if the device is not already recognized as bootloader, enqueues the normal-mode
   keyboard command `CMD_BOOTLOADER` (enum value **6**, empty payload) over the `0xf0` protocol
   described in `docs/PROTOCOL.md`, then after a 500 ms timer starts the download/device-chooser path
   — "the button does not await that initial asynchronous function before scheduling the timer... This
   command is an active transition, not a passive check" (`evidence/firmware-updater-static-analysis.md`).
   **Candidate-side cross-check:** `docs/BOOTLOADER-ENTRY-TRACE.md` now maps `0x40020084` to NXP PMC
   `AOREG1`. The candidate sets bits 16–19 to `0xA` and requests reset, closely matching NXP's
   documented LPC55 auto-ISP workaround.[8][9][10] This is strong candidate-side evidence, not proof of
   the physical unit's exact MCU or post-reset enumeration. No command was sent to the keyboard.
3. `De()` fetches the configured MCU image URL and reads the full response as an ArrayBuffer, checking
   HTTP `ok` only — "the traced route shows no candidate signature, hash, hardware-revision or
   authenticated-manifest check." It reuses a recognized bootloader object or prompts a bootloader
   chooser.

## 2. HID framing (`BlHostTransportHid`, client-side construction)

A 4-byte header `[report ID, reserved 0, payload length low, payload length high]` is built
internally. In the WebHID branch, the report ID is passed separately to `HIDDevice.sendReport()`;
the data argument contains the remaining three header bytes followed by the complete payload.
**Commands use report ID 1; data uses report ID 2.** The wrapper performs one send call and shows no
chunking or payload trimming; a command payload of 36/52 bytes becomes a WebHID data argument of
39/55 bytes, in addition to the report ID. Responses are expected as report ID **3** (command) or
**4** (data). The parser checks the reserved byte and declared payload length; command-response
parsing checks that `parameter_count * 4` equals the remaining payload length. A read waits up to 5
seconds and buffers at most one packet (`evidence/firmware-updater-static-analysis.md` §"HID framing
and parser limitations").

**Send-promise caveat (source behavior plus WebHID API contract).** `writeReport` resolves its own
Promise as soon as the value returned from the transport call is truthy, without awaiting or chaining
it. The WebHID standard says `HIDDevice.sendReport()` returns a Promise, so the captured WebHID
branch does not propagate a later rejection through this wrapper and may advance before the send
Promise settles. This is not evidence that a report was delivered or accepted; see the [WebHID
`sendReport()` standard](https://hid.spec.whatwg.org/#dom-hiddevice-sendreport).

**Chunk-loop consequence (source behavior only).** `sendData(t)` at `[21203, 21388)` calls `sendReport(2, t)` for the first three calls, then inserts a 1 ms timer on the fourth call before calling the same wrapper. `writeUntilAllBytesSent(t, maxPacketSize)` at `[22829, 23355)` loops over chunks no larger than `maxPacketSize`, `await`s `transport.sendData(chunk)`, increments its local `txCount`, and emits progress; after the loop it emits `{done: true}` and only then calls `read()` for the final response. Because the awaited wrapper resolves on the truthy inner Promise rather than its settlement, these counters/events are not evidence that each WebHID report completed. The 1 ms pause is not a send-completion barrier. `writeMemory` at `[26611, 27623)` does validate an initial GenericResponse status before streaming and a final GenericResponse status after `read()`, but those are captured client expectations, not verified device acknowledgments. The client marks local progress done before that final response arrives.

**Response-inbox caveat.** The captured one-slot transport at `read()`/`onData()` (`[17070, 17717)`) has no request/sequence correlation and does not expire a cached packet. A response arriving after a 5-second read timeout can be returned to the next `read()`; later response-type/shape/status checks may reject some mismatches but cannot distinguish a stale response of the same expected class. A second event while the cached slot is occupied throws rather than entering a queue. This is a client-source risk, not proof of a stale packet on the physical keyboard. Consequently, a timeout or disconnect must be treated as ambiguous in any future design—not as evidence the endpoint is drained or safe to retry.

**Unresolved serialization ambiguity** (carried forward verbatim because it was never resolved):
`sendCommand(tag, params)` sets the encoded parameter count to the **byte length** of the parameter
array and allocates `4 + 4*count` bytes, while response parsing treats the count as a count of
**32-bit words**. The same bundle's local `M.pack("bbbb", ...)` at source offsets `[10374, 10802)`
returns `new Uint8Array(values)` after requiring four values, so the observed caller byte lengths
`0, 4, 8, 12` are placed in the fourth header byte as `0x00, 0x04, 0x08, 0x0c`; no conversion to
word count occurs in that helper. The local ReadMemory call supplies a 12-byte parameter array,
whereas NXP's own documented 3-word ReadMemory example uses parameter count `3`. This confirms the
captured source's host-side construction, **not** what the keyboard accepts. "This source-level
discrepancy is unresolved and its actual acceptance unknown... Do not use or silently repair this
captured implementation as a live acquisition tool" (`research/cpro-mcu-recovery-readback-feasibility-20261127.md`).
The WebHID input handler also uses the whole `DataView.buffer`, ignoring its own offset/length window.

**Conditional comparison against NXP UM11424.** UM11424 Rev. 1.6 (26 May 2025), for LPC55S0x/LPC550x, defines a 32-byte command packet with a 4-byte header and up to seven 32-bit parameters; its command examples use counts 1, 2, or 3 for the calls below. The physical keyboard's MCU/protocol is not identified, so this is a conditional comparator, not a device specification.

| Captured client operation | Client parameter bytes | Header count byte | Client command-payload allocation | UM11424 example count |
|---|---:|---:|---:|---:|
| FlashEraseAll (`0x01`) | 4 | 4 | 20 | 1 |
| FlashEraseRegion (`0x02`) | 12 | 12 | 52 | 3 |
| ReadMemory (`0x03`) | 12 | 12 | 52 | 3 |
| WriteMemory (`0x04`) | 12 | 12 | 52 | 3 |
| GetProperty (`0x07`) | 8 | 8 | 36 | 2 |

If the target follows that UM11424 packet schema, the count fields diverge from its examples; the 8- and 12-count rows also exceed its seven-parameter/32-byte command-packet limit. This does **not** prove those requests are rejected by the keyboard: the exact MCU is unknown, the capture may target another implementation, and no physical transaction was validated. The local source-level byte construction is now established; protocol compatibility and device acceptance remain unresolved. See [NXP UM11424 Rev. 1.6](https://www.nxp.com/docs/en/user-manual/UM11424.pdf), §§8.5.6, 8.6.2, 8.6.4–8.6.7.

**Keyboard-route HID follow-up (2026-11-28).** A recheck of the exact `nodes/36.CKG0EQKT.js.reference` route confirms its `flashEraseRegion` helper uses command tag `0x02`, so the captured keyboard route's region-erase method does not select NXP's erase-all tag. The remaining discrepancy is the serialized shape: WebHID receives a three-byte post-report-ID prefix `[reserved=0, lengthLE16]`, while NXP's generic HID reference uses a two-byte length immediately after the report ID. For 8-/12-byte parameter arrays, the captured route builds 36-/52-byte command packets and 39-/55-byte WebHID data arguments, exceeding the generic NXP 32-byte command/34-byte body limits (35 bytes total including report ID). This is a conditional compatibility blocker, not proof of rejection or flash effects; a custom bootloader/report descriptor could differ. See `research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt` for pinned hashes, source offsets, citations, and limitations.

## 3. Command tags observed in the client / documented generically by NXP

| Tag | Name | Source |
|---:|---|---|
| 3 (`0x03`) | ReadMemory — `addr (u32 LE), byteCount (u32 LE), memoryID (u32 LE)` | Captured client method; hardware support and read range unknown. |
| 7 (`0x07`) | GetProperty | Captured client method; property availability/status on this unit unknown. |
| 11 (`0x0b`) | Reset | client |
| `0xa3` | (observed response tag associated with ReadMemory) | client |
| `0xa7` | (observed response tag associated with GetProperty) | client |

These tag numbers "match generic NXP concepts, not authenticated provenance or proof of the hardware
implementation" (`research/cpro-mcu-recovery-readback-feasibility-20261127.md`). NXP's generic
`GetProperty` property IDs, documented for the broader bootloader family and **not confirmed for this
device**: bootloader version `0x01`, flash start `0x03`, flash size `0x04`, sector size `0x05`,
available-commands bitmask `0x07`, max packet size `0x0b`, reserved regions `0x0c`, flash-security-enabled
`0x11`; `0x10` is the Kinetis system-device-ID register ("not a universally valid part number"); `0x12`
returns potentially sensitive unique IDs. A command-availability bitmask bit is `tag - 1` (ReadMemory
is bit 2 / `0x4`) — "this advertises a command, not authorization or proof every range is readable."

## 4. The observed update (write) sequence — client source only, not executed

`Bt()` creates the HID transport, requests `MaxPacketSize` (property 11) and `FlashSectorSize`
(property 5), rounds the image length up to the reported sector size with `0xff` padding, then calls
**erase-region at address 0** for that rounded length and **write-memory at address 0** in chunks no
larger than the reported max packet size (`evidence/firmware-updater-static-analysis.md` §4). The zero
address and file offsets alone do not establish the physical memory mapping or preserved areas. The
wrapper also exposes erase-all and read-memory methods, unused by the traced update sequence; their
existence does not establish device availability or safe backup coverage.

### Candidate image start and reset path (static cross-check only)

The hash-pinned candidate begins with bytes `58 e8 00 20 8d be 00 00`. Interpreted as little-endian
words under the raw-image-at-zero Thumb model, word 0 is `0x2000e858` and word 1 is `0x0000be8d`;
clearing the Thumb bit gives reset-handler address `0x0000be8c`. The bounded disassembly shows entry
at `0xbe8c` calling `0x180a0`, then calling `FUN_0000c040` at `0xbeb2`; `FUN_0000c040` in turn calls
`FUN_00013a3c`, `FUN_000149d8`, and `FUN_0000be74`. The bytes and instruction excerpts, image digest,
and disassembler version are preserved in
`research/source-captures/candidate-vector-reset-startup-thumb-2026-11-28.txt`.

The client trace described above starts erase-region and write-memory operations at address zero,
while this candidate's vector-shaped words are at file offset zero. That is a static consistency check
between one captured client path and this candidate under the stated address model—not proof that the
physical unit maps flash at zero, that the user-provided installation assertion was independently
verified, or that a ROM bootloader accepts this artifact. This cross-check does not establish the
presence or absence of additional image-validation rules in the bootloader.

### Response checks actually present (captured client source only)

| Method | Parsed response tag / payload length | Status check | Additional validation absent |
|---|---|---|---|
| GetProperty `[23936, 24396)` | `0xa7` / 8 bytes | No; status is returned | No request/property correlation is validated |
| FlashEraseAll `[24396, 24868)` | `0xa0` / 8 bytes | No | Embedded `commandTag` is parsed but not checked |
| FlashEraseRegion `[24868, 25367)` | `0xa0` / 8 bytes | No | Embedded `commandTag` is parsed but not checked |
| ReadMemory `[25367, 26398)` | Initial `0xa3` / 8 bytes, then final `0xa0` / 8 bytes | Yes for both | Initial `dataByteCount` and final `commandTag` are not compared |
| WriteMemory `[26611, 27623)` | Initial and final `0xa0` / 8 bytes | Yes for both | Initial `dataByteCount` and final `commandTag` are not compared |
| Reset `[27623, 28094)` | `0xa0` / 8 bytes | Yes | Embedded `commandTag` is parsed but not checked |

The transport inbox does not bind a reply to a request. The method-level tag/length/status checks can reject some stale or malformed responses, but same-class replies remain ambiguous; several methods parse an embedded `commandTag` or byte count without comparing it to the requested operation. In particular, the updater consumes GetProperty values and the FlashEraseRegion result without checking their returned status fields, so its source path can continue after those methods return a non-success status. These are findings about host-side checks, not proof of device acceptance, erase, or write.

The write-progress event marks `done` **before** waiting for the final response, and schedules `reset()` two seconds later; because the outer promise awaits `writeMemory` independently, "final response and reset timer can race." **No post-update MCU version verification or readback is visible in this traced path.**

## 5. Version comparison is not integrity verification

The displayed MCU version comparator parses three numeric components and treats an installed version
as acceptable if it is numerically ≥ target, **ignoring any suffix** (the candidate's full version
string is `0.6.2-362dfdd`); the literal string `Beta build` is also accepted unconditionally by this
comparator. "A version response alone cannot establish integrity, signature validity, compatibility,
calibration preservation, or rollback safety" (`evidence/firmware-updater-static-analysis.md` §"Version
and integrity distinctions"). The candidate's local SHA-256 is "useful for reproducibility and
accidental-change detection. It is not an authenticated manifest or a device-specific complete
backup." Client enums mention security state, reserved regions, verification, CRC, and reliable-update
properties, "their names do not show this device implements them or that the update path checks
them."

## 6. Recovery-mode readback — feasibility assessment and exact safety caveats

The following is carried over, **as a conditional hypothesis, not a demonstrated capability**, from
`research/cpro-mcu-recovery-readback-feasibility-20261127.md` ("Decision" section):

> "An NXP MCU-bootloader-compatible HID read is a **credible, concrete hypothesis — not a demonstrated
> capability of this unit**. The local update client contains a read-memory implementation, and NXP
> documents the analogous operation, but the exact part, actual bootloader and security state, safe
> recovery transition, flash geometry, live protocol, and side effects remain unverified. **Do not run
> a read or enter recovery based only on this report.** A protected or nonresponsive target is a
> stop, not an invitation to unsecure or erase."

Specific unresolved facts that gate any future attempt:

- **Exact MCU part, board revision, and whether the bootloader is ROM or flash-resident/custom are
  unknown.** Generic NXP protocols span multiple families/customer implementations; neither
  `1fc9:0021`, embedded LPC strings, nor the updater's class names establish an exact chip.
- **Flash security state is unknown.** NXP documents that flash security (generic FTFx rule) can
  restrict commands so that `ReadMemory` returns a security violation; "never attempt
  security-disable, backdoor keys, erase-all-unsecure, provisioning, configuration writes, or other
  protection changes" — `erase-all-unsecure` is explicitly destructive, not a read workaround.
- **A documented ReadMemory is not proof of no side effects.** "Reading peripheral registers can
  itself have side effects, so restrict any future plan to a manufacturer-identified ordinary flash
  region, not arbitrary address-space scanning... Connection and USB enumeration can trigger host or
  device initialization; changing boot mode, power cycling and reset execute boot code." No stage —
  entry, enumeration, property query, read, or exit/reset — is guaranteed non-writing.
- **The 153,296-byte update candidate is not a lower bound on flash size, installed image size, or
  recoverable content**; address zero used by the update route and file offsets are not evidence of
  physical mapping. OTP/fuses, IFR, hardware secrets, external memories, SRAM, inaccessible secure
  regions, and settings data may be outside any read's coverage.
- **No live evidence or unit dump exists.** "No working dump, safe device transaction, report-5 read
  protocol, or installed firmware image has been established"
  (`research/cpro-event-producer-offline-20261127/README.md`, echoed in the recovery-readback report).
- An independent third-party teardown (nun.tax) "asserts MCU flash can be dumped after entering
  recovery but gives no concrete dump command, address coverage, output or independent verification" —
  a lead, not a verified procedure (`evidence/firmware-recovery-boundary.md`,
  `research/cpro-public-readback-followup-20261127.md`).

### The conservative seven-gate procedure (documented, not authorized, not executed)

The source report proposes this as a **future, separately-authorized** procedure and explicitly states
it is **not** authorization to perform any of it now:

1. **Documentation gate** — obtain exact board/chip revision, recovery entry/exit mechanism, the
   part-specific memory/security map, protected/reserved regions, and manufacturer-backed evidence for
   the effects of entry, enumeration, reads, and restart. Stop if any material safety fact is unknown.
2. **Host/tool gate** — independently pin the exact host implementation; prove with fake transports
   that it emits only allowlisted, correctly framed `GetProperty`/`ReadMemory` messages, respects
   response lengths/terminal status, binds to one identified interface, and never auto-resets, retries,
   reconnects, or writes configuration.
3. **Separate recovery authorization** — explicit, informed, risk-specific user consent for the
   power/mode-change and availability risk, with a known safe exit plan that does not presume reset or
   unplugging is safe.
4. **Identify only** — after an approved transition, inspect descriptors/topology and match the one
   physical unit; stop on multiple matches, unexpected identity, or unsolicited traffic.
5. **Property gate** — only with target/protocol established and separately approved, request the
   minimal read-only identity/command/security/geometry/reserved-region properties; stop on
   secure/protected/unknown state, unexpected ID, malformed/late reply, timeout, or disconnect — no
   retry or auto-reset.
6. **Bounded read gate** — only after confirming an ordinary flash range, exact count, and transport
   implementation, with separate approval, perform the smallest justified read-only acquisition within
   `[S, S+L)`; stop on any mismatch, protection denial, fault, or uncertain state. Never expand scope by
   guessing or probing for secrets.
7. **Verification/exit gate** — a second bounded acquisition (separately approved) must be byte-identical
   to the first before any confidence is placed in it; exit only through the previously documented,
   separately approved method. "Any exit/reset/reconnect can itself cause changes and cannot
   retroactively prove preservation."

None of these gates has been passed. No recovery transition, bootloader property query, firmware readback,
update, reset, erase, or write was performed. The separately documented normal-mode GET attempt is not
recovery/update validation. This document does not authorize any device operation.

## 7. Hard blockers restated from the updater analysis

Before any own update or recovery mechanism could be considered safe to build, the following must be
independently established and are **currently all open** (`evidence/firmware-updater-static-analysis.md`
§"Hard blockers"): (1) exact MCU part, board revision, and memory map; (2) an authenticated, complete,
unit-relevant known-good backup with independently protected copies and preserved
calibration/provisioning/IDs/settings; (3) actual readout/boot/debug/flash-protection state and the
consequences of every permitted operation; (4) trustworthy artifact provenance, signature/secure-boot
policy, and anti-rollback requirements; (5) model/revision compatibility and a validated bootloader
protocol with defined atomicity/failure semantics; (6) a documented and independently validated
recovery/restore path for interrupted writes and power loss, including primary-bootloader damage.

## Sources

[8] https://www.nxp.com.cn/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual (2025-05-26)
[9] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[10] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
[11] https://www.nxp.com/docs/en/application-note/AN13183.pdf — NXP AN13183 Rev. 0, *Use blhost to Update LPC55(S)1x Firmware through HighSpeed USB Port* (2021-03-15); captured PDF SHA-256 `ffb65a7652454991861eef299102f2712c63f53441e3802b1611b9cea69cd2d9`
