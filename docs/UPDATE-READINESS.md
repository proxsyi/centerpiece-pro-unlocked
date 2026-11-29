# Cpro MCU update-sender readiness assessment

**Decision: not ready for an active sender or any physical update.** This document defines an offline-only engineering boundary and staged plan for a possible future sender. It does not authorize device enumeration, opening, reads, mode changes, recovery entry, command transmission, reset, erase, write, or installation. No transport implementation should be added under this assessment. The captured client remains unverified wire behavior. Candidate analysis finds an LPC55-like auto-ISP path consistent with NXP errata and a type-0 image header matching NXP's LPC55(S)1x/LPC551x layout.[2][3][4] These are candidate-side correlations only; the exact MCU, ROM, and security configuration on the physical unit remain unknown.

## Evidence links and confidence

All repository links below are local source documents; the linked reports preserve the underlying evidence and caveats. The sibling Cpro research tree is linked by relative path and is evidence, not a dependency to import or execute.

- [Repository provenance and analysis limits](../README.md): candidate image `0.6.2-362dfdd`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The hash matched bytes fetched from the public CDN on **2026-11-27**, which supports public-release byte identity; it is not a signed manifest, authenticated provenance, installed-unit attestation, or complete backup.
- [Normal-mode protocol](PROTOCOL.md), [storage analysis](STORAGE.md), and [known unknowns](KNOWN-UNKNOWNS.md): static firmware analysis under an assumed zero-linked Cortex-M Thumb model, not vendor specifications or runtime observations. Ghidra decompilation, incomplete indirect-call closure, and unclassified image bytes constrain confidence.
- [Captured updater static analysis](../../../Clients/Versyi/Cpro/evidence/firmware-updater-static-analysis.md): exact client artifact hashes, traced update path, parser/queue caveats, and synthetic acceptance matrix. This identifies client-side constructions only.
- [Recovery/readback feasibility](../../../Clients/Versyi/Cpro/research/cpro-mcu-recovery-readback-feasibility-20261127.md): chip/protection/memory/recovery unknowns and separate gates. It explicitly does not demonstrate readback capability or authorize recovery.
- [This repository's update-protocol analysis](UPDATE-PROTOCOL.md): collates the client framing, observed tags, sequence, and generic NXP distinctions.

Evidence labels in this assessment: **static client observation** = behavior traced in the captured source; **static firmware inference** = behavior inferred from candidate image code; **generic documentation** = protocol behavior described for a broader NXP family; **unknown** = not established for the unit or live protocol. No claim below is live-device evidence.

## Recovered vendor-client behavior (not a procedure)

### Mode transition and selection

The route filters normal mode as VID/PID `0x361d:0x0200`, usage page `0xff00`, usage `1`. It recognizes bootloader candidates `0x361d:0x0201` or `0x1fc9:0x0021`; those filters do not identify a unique physical unit or prove the hardware's bootloader identity. If the route does not already recognize bootloader mode, its update button enqueues normal-mode `CMD_BOOTLOADER` (enum value 6, empty payload), then independently schedules the download/chooser path after 500 ms without awaiting that async enqueue. This is an active mode transition with a race, not passive discovery. The pinned candidate's handler for value 6 matches NXP's documented LPC55 auto-ISP workaround; this remains candidate-side evidence, not proof of a physical transition.[2][3]

**Normal-mode interface cross-check (candidate-side only).** The candidate contains a 152-byte HID report-descriptor sequence at `[0x23701,0x23799)`; `FUN_00007e7c` passes its pointer and length `0x98` to `FUN_0000d044` under registry name `HID_0`. A static follow-up traces the descriptor record into list `0x2000760c`; the candidate event-1 callback at `0x4ad0` reads up to 64 bytes via `FUN_0000d7e0` and signals `FUN_000141e8` on success. A further trace shows that `0x4ad0` passes a one-byte nested-record selector to `0xd7e0`, which maps selector bytes `0..5` to even-numbered rows `0,2,4,6,8,10` in a 12-entry endpoint-record table and copies from the selected row's source pointer/length. This narrows the internal endpoint-record path but does not identify the selector's exact runtime meaning, live row, USB endpoint address, copied report layout, or HID report ID. It is not evidence that the selector itself is a report ID. A separate candidate task-frame/PSP restore trace shows that, if the task-setup path at `0x14ef0` is invoked and its task is selected, worker entry `0x18f8` receives `r0=0x20005208`; the setup invocation remains unresolved (no direct immediate `BL`/`BLX` target found; candidate word `0x14ef1` at `0x1e150` has no identified consumer). Physical scheduling and execution are unobserved. The candidate descriptor declares vendor usage page `0xff00`, usage `1`, with report IDs 3/5 output and 4/6 input, each 63 data bytes. This agrees with the captured route's normal-mode selector and prior read-only OS enumeration, but does not prove the candidate is installed or that these bytes are the runtime descriptor: static configuration/HID length fields are zero. It says nothing about the bootloader interface. See `research/source-captures/keyboard-candidate-normal-mode-hid-descriptor-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-registration-to-receive-callback-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-worker-dispatch-report3-2026-11-28.txt`, `research/source-captures/arm-cortexm-pendsv-excerpts-2026-11-28.txt`, and `research/source-captures/keyboard-candidate-hid-selector-to-endpoint-record-2026-11-28.txt`.

**RPC parser length underflow (candidate only).** For marker `0x10`, the candidate handler accepts a length byte equal to `2` but computes 32-bit count = length byte minus 3 (`0xffffffff`) and passes source `B+3`. Startup initializes ring capacity `+0x1c` to 30 bytes. The current append publishes its producer cursor at `+0x08` only after its loop, and the reader consumes only through that committed cursor; under valid ring invariants and a single non-reentrant producer, reader progress alone cannot make one invocation copy more than 30 bytes. This corrects the earlier inference that reader interleaving alone could cause a source over-read. However, the candidate async completion path at `0xb364` looks up a context through RAM list head
`0x2000755c` using `0x17c7c`, subtracts `0x264` from the returned node pointer, and passes that base to
`0xb2f4`; the callback reads its dynamic ring pointer at context `+0x24c`. A nearby list-link sequence at
`0xb2ac` writes node fields at `+0x264`/`+0x268` and updates the global head. A separate pointer-word
scan found Thumb-pointer-shaped `0xb2ad` at `0x1e030`, paired with a data pointer at `0x1e034` to
`0x1e260`; the latter record points onward to `0x22254`. It also found `0xb105`/`0xb0cd` at
`0x22258`/`0x22268`, targeting the functions that read dynamic `+0x250` fields. At `0xb2d6`, candidate
code loads `0xb169` from literal `0xb2f0` and passes it to `0x1d584`. However, the Ghidra reference census
found no direct code references to those table slots or handler entries, so a table schema, consumer, and
execution are not established. A follow-up raw-instruction trace shows that, if the `0xb2ac` block runs,
it initializes a callback record at `context+8` with trampoline `0x17d02` and another at
`context+0x18` with callback `0xb168`; the block stores the owner pointer at `context+0x264` and links the list node at
`+0x268`. `0xb2f4` conditionally submits the `context+8` item to queue-control object `0x200048c0` via
`0x1d542`/`0x14134`. A later trace found a separate candidate enqueue for `context+0x18`: if `0xb0cc` is
entered and its state/flag checks pass, it writes using `[context+0x250]` and calls
`0x14264(0x200048c0,context+0x18,0,0)`. The zero-delay path in `0x14264` inserts that item into the
queue-control object's `+0xd8/+0xdc` list via `0x14134`. On the accepted insertion path, its empty- and nonempty-tail branches both converge on a call to `0x1d456` with that object. The wrapper passes the object's `+0xe0` wait-list head to `0x1d7ea`; if a waiter exists, the helper removes the first waiter, clears its wait fields, calls `0x1d878` on waiter `+0x18`, and passes it to `0x14488` for conditional scheduler-list insertion. This is a candidate-static waiter-notification path, not callback execution; the identity of any waiter that could drain `+0xd8/+0xdc` remains unresolved. If the `0xb0cc` context is the same instance initialized by `0xb2ac`, its `context+0x18` item points to `0xb168`; that callback reads `[item+0x238]` (parent `context+0x250`) and `[item+0x24c]` (parent `context+0x264`). This is a matching candidate-static layout, but shared runtime context identity is unproven. This does
not establish that `0xb0cc` is reached or that `0x200048c0` is drained; the known `0x18f8` worker uses
separate task object `0x20005208`. `0xb104` is a distinct one-byte producer path that passes delay `0x0a`
to `0x14264`, taking its deferred/timer branch. The service task for `0x200048c0`, callback registration,
runtime ring initialization/value, aliasing, and physical reachability remain unresolved. See
`research/source-captures/keyboard-candidate-ring-context-plus18-enqueue-2026-11-29.txt`,
`research/source-captures/keyboard-candidate-queue-waiter-wakeup-2026-11-29.txt`,
`research/scripts/TraceCandidateQueueTaskObject.java`, and
`research/scripts/TraceCandidateQueueWakeup.java`. The underflow remains
candidate-static; no physical over-read or vulnerability is established. The receive-buffer mapping and
device reachability are also unresolved. No malformed-report probe is recommended; see
`research/source-captures/keyboard-candidate-rpc-ring-length-underflow-2026-11-28.txt`.

**Queue/task binding update (candidate only).** The candidate task table at `[0x1e620,0x1e680)` has two rows (`0x20004f50`/entry `0xe2a0` and `0x200047e8`/entry `0x98dc`); direct setup paths also create objects `0x200039c0`/entry `0x42b0` and `0x20004e78`/entry `0xd298`. The known `0x18f8` worker remains bound by its visible setup to argument `0x20005208`. Queue target `0x200048c0` equals `0x200047e8+0xd8`, but that address relation alone does not establish identity or service. The table initializer has no direct code xref in this Ghidra project, and no consumer of `0x200048c0` was identified. See `research/source-captures/keyboard-candidate-task-bindings-queue-service-2026-11-28.txt`.

**Target-binding blocker:** the keyboard route's imported bootloader helper is now traced to a
`navigator.hid.requestDevice` call containing only the two VID/PID pairs above. It takes the first
returned device, opens it, and passes it to the erase/write updater without checking usage/collections,
product-name identity, or the physical unit. NXP's IDE guide assigns `0x1fc9:0x0021` to MCU-Link in
ISP mode; a separate NXP Community user reports an ISP-mode MCU-Link enumerating as HID with that
same VID/PID. This is a user observation, not an official descriptor for the exact variant, but it
makes a WebHID match plausible. Another user reports erasing MCU-Link's CMSIS-DAP firmware after
addressing that ID with `flash-erase-all`; that is a different setup, not this route's demonstrated
effect. This route uses region-erase tag `0x02`, not erase-all tag `0x01`. The collision remains a
credible wrong-target hazard. See
`../research/source-captures/keyboard-bootloader-device-filter-2026-11-28.txt`. No live enumeration or
device operation occurred.

The route fetches the configured image and checks HTTP success, but the traced path shows no image signature, authenticated manifest, hash, board revision, or compatibility validation. This is limited to the captured route; it does not prove no other vendor component performs such checks.

### Bootloader HID framing and tags

Static client construction uses a four-byte internal header `[report ID, reserved=0, payload length LE16]`. The report ID is passed separately to WebHID; the remaining three header bytes precede the payload. Outgoing command reports use ID `1`, outgoing data ID `2`; expected command/data responses use IDs `3`/`4`. The parser checks reserved byte and declared payload length; the command response parser checks `parameter_count * 4 == remaining payload length`. It waits up to five seconds and buffers at most one packet. These are source expectations, not captured exchanges.

| Tag | Static client interpretation | Confidence / limitation |
|---:|---|---|
| `0x03` | ReadMemory; address, byte count, memory ID represented as three little-endian 32-bit values | Client method and generic NXP analogue; hardware support and read range unknown. |
| `0x07` | GetProperty | Client method and generic NXP analogue; property availability/status on this unit unknown. |
| `0x0b` | Reset | Client method; effect and safety on this unit unknown. |
| `0xa3` | Response tag associated with ReadMemory | Client parser expectation, not wire validation. |
| `0xa7` | Response tag associated with GetProperty | Client parser expectation, not wire validation. |

NXP generic property IDs described in the recovery report include bootloader version `0x01`, flash start `0x03`, flash size `0x04`, sector size `0x05`, available-command mask `0x07`, max packet `0x0b`, reserved regions `0x0c`, security-enabled `0x11`; `0x10` is a Kinetis system-device-ID register, not a universal part identifier, and `0x12` may disclose a unique ID. None is confirmed supported or safe to query on this unit. An available-command bit is not authorization or proof a particular range is readable.

### Serialization and async/parser defects to preserve, not silently fix

- `sendCommand(tag, params)` sets the encoded count to `params.length` (bytes), allocates `4 + 4 * count` bytes, and copies parameters at offset 4. The response parser treats count as 32-bit words. Property callers construct 8-byte parameter arrays; address/length/memory-ID uses 12 bytes, although generic NXP's ReadMemory example uses three words. The mismatch is unresolved; acceptance on hardware is unknown. Never silently reinterpret it as a valid wire format.
- The WebHID input handler parses the whole `DataView.buffer`, ignoring `byteOffset` and `byteLength`; a view into a larger buffer may parse unrelated bytes. Generic command-response tags are parsed but not clearly correlated to the pending request. The normal-mode keyboard queue separately resolves on marker byte `0xf1` without matching command ID or sequence, despite a local sequence number; late/unrelated qualifying input can therefore misresolve a later promise in the client model. These are correlation weaknesses, not observed device failures.
- `writeReport` resolves on a truthy `sendReport` return without awaiting its promise within its own promise executor. Promise rejection/order behavior needs synthetic coverage; source inspection does not prove a particular failure occurred.
- The update button schedules the 500 ms flow without awaiting `CMD_BOOTLOADER` completion. Write progress marks `done` when sending data, before final response validation, and schedules reset in two seconds. `Bt()` awaits `writeMemory` separately, so delayed reset/close and final response can race. The delayed async callback's rejection is not explicitly connected to the outer promise rejection. The displayed completion follows outer resolution, not authenticated post-reboot identity or readback.

### Erase/write/reset sequence and status semantics

In the captured route, `Bt()` requests max packet size (property 11) and sector size (property 5), rounds image length up to that sector size, pads with `0xff`, calls erase-region at address zero for the rounded length, then writes at address zero in chunks no larger than the reported packet size. These client-selected zero addresses and candidate-image offsets establish no physical memory map, bootloader layout, or preservation boundary. The client wrapper also contains erase-all and read-memory methods; their existence proves neither availability nor safe backup coverage.

The write path checks generic response tag/length and success status before data streaming and after the final response. In contrast, the erase-region caller serializes/receives its result but does not assert success status or compare the returned tag; GetProperty similarly returns status/value without asserting success. The progress event's early `done` and scheduled reset can race final response; no post-update version/readback verification is visible in the traced sequence. This describes source control flow only, not what firmware accepts, how it erases/programs, or whether a physical device would be damaged.

## Image provenance and unresolved device risks

The repository image is a public release candidate byte-matched to the CDN on 2026-11-27. The user explicitly confirms this candidate is currently installed; that is a user-reported identity, not unit-specific readback or authenticated attestation. It is not an authenticated, unit-specific backup, and does not establish signature/secure-boot policy, trusted update keys, rollback protection, or candidate compatibility. Numeric version comparison that ignores suffixes, a reported version string, or a local hash cannot establish image integrity or independently verify installation.

Hard unknowns include: exact MCU part and silicon revision; board revision and unit identity; applicable ROM version/date code and configuration (although candidate code strongly matches the LPC55 auto-ISP workaround); actual bootloader identity and wire behavior; physical memory map and load base; flash capacity, sector geometry and reserved/protected areas; readout/debug/flash security state; authentication/signature and anti-rollback rules; exact command acceptance; candidate-to-board compatibility; calibration, provisioning, IDs and settings coverage; erase/program atomicity and power-loss behavior; and safe recovery if application or primary bootloader is damaged.[1][2][3] Firmware analysis also identifies static settings/flash paths whose final driver dispatch leaves the image, plus a possible mount-failure fallback; successful execution, exact medium and reachability are unresolved. No write is demonstrably atomic, durable, or recoverable.

Candidate-side LPC55 controller/auto-ISP matches make the NXP family hypothesis strong, but readback feasibility remains unproven.[1][2][3] A read method in captured source or generic NXP documentation does not establish exact chip identity, installed-image acquisition, complete coverage, harmless entry/exit, or a safe backup. A protected/nonresponsive target is a stop, never a reason to unlock, mass erase, probe arbitrary memory, or downgrade.

## Offline-only staged development plan

All work through these stages remains synthetic. Use fake interfaces, synthetic bytes, deterministic clocks and local fixtures; no physical HID/USB, vendor executable, network fetch, updater source execution, or real-device command. Do not build a usable transport adapter or wire command sender. Tests must fail if real device/network APIs are reachable.

1. **Evidence and threat-model baseline.** Keep this assessment and source links current; pin evidence hashes and document source-vs-inference. Build a risk/claim ledger with unknowns explicit. No behavior implementation.
2. **Pure data-model and parser fixtures.** Define non-transport value types and a pure parser/validator for bounded synthetic image metadata only if its format is independently known. Test empty/truncated/oversized/malformed data, integer overflow, alignment, offsets and bounds. Do not invent a vendor image header or promote the candidate binary to authenticated firmware.
3. **Pure framing model (no sender).** In an isolated test module, represent the captured header/tag assumptions as inert byte fixtures and characterize the byte-count/word-count discrepancy without selecting a corrected encoding. Test exact `DataView` windows, offsets, lengths, malformed headers, wrong IDs/tags, and mismatched response counts. Keep fixture constructors incapable of accessing a device or emitting bytes.
4. **Deterministic async/correlation model.** With fake clocks, deferred promises and synthetic packets, test send promise rejection versus input arrival in both orders, late/duplicate/out-of-order/wrong-tag responses, timeout, close/disconnect, final acknowledgment versus reset timer, cancellation and reentrancy. Require stale/ambiguous responses to leave state unknown; prohibit automatic retries for any future non-idempotent operation. Model the captured races; do not reproduce an active updater.
5. **Pure update state machine and fault injection.** Model identity, provenance, policy, geometry, transfer, final status, restart and verification as explicit states, with no transport side effects. Inject failure at each transition, including erase rejection, partial data, missing terminal status, disconnect and simulated power loss. Never equate progress with success; distinguish transfer-complete, verified artifact/device identity, and operational health.
6. **Safety-policy and audit tests.** Fail closed on unknown chip/board, untrusted/unsigned artifact, mismatch, unknown protection/security, missing complete backup, unknown geometry, reserved ranges, missing recovery plan, stale identity, or any failed gate. Synthetic audit records must redact unit identifiers and distinguish evidence provenance, fixture hash, and modeled outcome. Assert that test runs make zero network/device calls.
7. **Offline release review.** Review parser bounds, state transitions, error handling and test isolation; verify no active transport or command emitter is present in shipped code. Reassess readiness only as evidence gates close. Completion of mocks or protocol fixtures does not establish wire compatibility, hardware safety, or readiness to write.

## Hard gates before any future physical write

All gates are conjunctive across the lifecycle, but their timing differs: **gates 1–8 are pre-write gates** and must all be passed before any physical write could be considered. **Gate 9 is a post-write acceptance gate**; it can only be evaluated after an operation and is required to report success, not to begin the operation. No gate is passed by this document, static analysis, a matching VID/PID, a successful mock, or the candidate's CDN hash. Any changed scope requires a new risk review and separate explicit authorization; this task expressly prohibits device contact and writes.

1. **Exact target and compatibility:** independently identify the specific unit, MCU/silicon, board revision, bootloader, physical map, geometry, protected/reserved regions, and demonstrate candidate compatibility from authoritative unit-specific evidence.
2. **Artifact trust and policy:** establish authenticated artifact provenance, signature/secure-boot trust anchor and validation rules, anti-rollback policy, and approved version transition. A hash alone is insufficient.
3. **Known-good recovery baseline:** obtain a complete authenticated unit-specific backup with documented address coverage, integrity-checked independent protected copies, and confirmed preservation of calibration, provisioning, identifiers, settings and boot/recovery regions. Resolve whether all relevant storage is included.
4. **Protection and operation effects:** determine actual readout/boot/debug/flash protection state and consequences of entry, enumeration, each command, failure, reset and exit from authoritative documentation. Stop on protected/unknown state; no bypass, unsecure, mass erase or probing.
5. **Protocol and implementation validation:** settle framing/count serialization against authoritative protocol and independently reviewed implementation; demonstrate strict report bounds, transaction correlation, exact target binding, status validation, timeout/disconnect handling and no stale-response success. Every test remains synthetic until separately approved physical validation.

**Specific current protocol blocker:** The captured keyboard route uses region-erase tag `0x02`, but its command serializer counts parameter bytes and allocates `4 + 4*n`; its WebHID body also inserts a reserved zero before the length field. Against NXP's generic reference[1] this yields 36/52-byte command packets and 39/55-byte WebHID bodies, exceeding the documented 32-byte command / 34-byte body limits. This does not prove the physical target follows that schema or rejects the packet. Do not derive an active sender from the captured updater until the exact bootloader, report descriptor, and accepted framing are established. See `research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt`.

6. **Write/atomicity/failure model:** establish erase/write regions, chunk rules, persistence, atomicity, power-loss behavior, and non-destructive failure semantics for this exact bootloader/board. Make reset sequencing await verified terminal status; define uncertain/partial outcomes without unsafe retries.
7. **Independent restore/recovery path:** document and validate a unit-specific recovery and restore path, including interrupted writes and primary-bootloader damage, with tools and safeguards available before any write. A version query or read method is not recovery validation.
8. **Explicit later authorization and bounded runbook:** only after gates 1–7 close, obtain fresh, informed approval specifically for the exact physical write, image hash, target, scope, risks, and planned recovery. Require a human-confirmed target and per-stage stop conditions. This readiness document grants no such approval.
9. **Post-write evidence:** require independently correlated terminal status, reboot/identity confirmation, and trusted integrity/readback verification against the authorized artifact and preserved baseline. Report failures or uncertainty as unknown; never report success from progress, promise resolution, or version text alone.

**Current status:** all physical-write gates are open; no active sender is implemented or authorized. No hardware, USB/HID/device communication, updater execution, recovery-mode action, firmware execution, bootloader command, reset, erase, or write was performed. Network access was limited to retrieving official NXP documentation for static comparison; no device was contacted and no vendor updater was run. Synthetic development may proceed only within the boundaries above.

## Sources

[1] https://www.nxp.com/docs/en/user-manual/UM11424.pdf — NXP UM11424 Rev. 1.6, LPC55S0x/LPC550x User Manual
[2] https://www.nxp.com/docs/en/errata/ES_LPC55S6X.pdf — NXP ES_LPC55S6X Rev. 2.9 errata sheet
[3] https://www.nxp.com/docs/en/nxp/errata/LPC55S2x_LPC552x_ES.pdf — NXP LPC55S2x/LPC552x Rev. 2.6 errata sheet
[4] https://www.nxp.com/docs/en/application-note/AN13183.pdf — NXP AN13183 Rev. 0, LPC55(S)1x image format/update note
