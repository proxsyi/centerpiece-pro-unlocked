# Centerpiece Pro MCU — Known Unknowns and Open Gaps

> **What this document is.** A candid inventory of what is **not** established about the **public CDN
> firmware candidate** for the Centerpiece Pro MCU, firmware `0.6.2-362dfdd`, SHA-256
> `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. That hash was reproduced from a
> **live download of the public CDN URL** referenced by XPanel 2.8.3
> (`https://firmware.freethinkerportal.com/cp-pro-zmk/cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin`,
> `evidence/README.md`) and matches every static-analysis report in the project (**live CDN hash
> match confirmed 2026-11-27**), establishing byte identity with that CDN response on that date, not
> that it remains the latest release or is installed on the user's keyboard. The user reports it is
> installed; no unit-specific raw readback or authenticated attestation confirms the exact build.
> This project consists primarily of **static analysis** (Ghidra 12.1.4, read-only) of that candidate
> image. One separately authorized normal-mode GET attempt occurred and is documented in item 9; its
> candidate response is unverified. The candidate image was fetched from the public CDN for hash
> comparison, not by device access. No firmware execution, update, reset, recovery, or flash operation
> occurred. Every item keeps its source's original hedging language.

## 1. Installed-firmware identity (partially resolved by the CDN match)

- **Before 2026-11-27:** the candidate's SHA-256 was only "a local fingerprint, not an authenticated
  vendor checksum" (`evidence/README.md`); no vendor-signed manifest, installed-build attestation, or
  independent verification that this exact image is what runs on any individual keyboard was found
  (`research/cpro-public-readback-followup-20261127.md` — "No newly located source documents an
  operational, safe, complete backup... nor was a manufacturer backup service confirmed").
- **As of the 2026-11-27 CDN fetch:** the same bytes/hash were reproduced directly from the public
  distribution endpoint, which substantially increases confidence these bytes were served there on that
  date. This closes the byte-identity question for that specific CDN response, not whether the image
  is the latest release now.
- **What remains open:** a CDN hash match is not a cryptographic signature, does not independently prove this build is flashed on the physical unit, and does not establish firmware-vendor authentication semantics (security state, signing policy, anti-rollback). The user reports the candidate is currently installed; that assertion has not been independently read back. Candidate-side flash-controller, auto-ISP, and LPC55(S)1x/LPC551x image-header correlations strongly support NXP LPC55-family compatibility, but do not identify the exact MCU part, ROM, or board revision (`docs/NXP-LPC55-CONTROLLER-CORRELATION.md`). Keep the user's installation assertion, public release byte identity, candidate-family inference, and unit-specific identity as separate evidence claims.

## 2. Addressing-model assumption

The entire analysis assumes **zero-linked Cortex-M Thumb addressing** (file offset 0 = address 0).
This is "strong evidence... not conclusive evidence of physical flash mapping or startup remapping" —
based on the reset vector pointing into zero-mapped code when linked this way
(`research/firmware-command9-static-20261127/README.md` §"Address model"). No independent confirmation
of the true physical load address exists.

## 3. Unresolved callees and indirect calls (normal-mode / RPC path)

> **Disassembly/decompilation update (2026-11-27).** A follow-up pass manually
> seeded the scratch Ghidra project (the original generic full auto-analysis
> had not recognized `0x4370`-`0x4a9e` as a function at all, and left
> `0x1671a` as orphan instructions with no function boundary). This resolved
> the **disassembly/decompilation gap only** for the dispatcher region and for
> `0x1671a` — it does NOT establish semantic closure, reachability, or
> correctness of the behavior described. Concretely:
> - `0xd8a4` was **already** a Ghidra-recognized, successfully decompiled
>   function before this pass (`FUN_0000d8a4`, in `src/endpoint_dispatch.c`);
>   this pass changed nothing about it. Its `blx r6` indirect-callback target
>   remains exactly as unresolved as described below.
> - `0x13e74` and `0x18832` (next bullet below) were likewise **already**
>   Ghidra-recognized, successfully decompiled functions before this pass
>   (in `src/queue_scheduler.c` and `src/endpoint_dispatch.c` respectively).
>   Nothing about their callers/reachability changed.
> - `0x1671a` was genuinely new this pass: it is now a Ghidra `Function`
>   (`settings_backend_field_0x8_getter`, in
>   `src/module_00016000_00017fff.c`) that decompiles cleanly to a trivial
>   one-line getter (`return *(param_1 + 8);`). Its callers/registration
>   ("must be resolved separately") remain exactly as unresolved as before —
>   only the disassembly/decompilation half of this item is now closed.
> - **Resolved checksum core:** function `0x12fdc` updates a raw reflected CRC-32 state using a 16-entry nibble table for polynomial `0xedb88320`; it returns the raw accumulator in `r0` and performs no final XOR. The literal word at `0x13010` is `0x00022678` (a pointer), and the actual table begins at image offset/address `0x22678`. The registry-ID-2 reader initializes the state to zero, processes record bytes `0..0x553`, then compares the result against the 4-byte value at offset `0x554`. This corrects the earlier table-location attribution and resolves the candidate code's checksum algorithm, not the identity or meaning of any physical record.
> - This narrows the gap but does not establish that this routine checks the firmware image; no physical settings record was read back and no unit-specific CRC was verified. See [CHECKSUM.md](CHECKSUM.md) for the byte-level derivation.
>
> See `src/usb_hid_dispatch.c`, `src/response_builder.c`, and
> `src/module_00016000_00017fff.c` module headers for the seeding mechanics,
> and `MANIFEST.csv`/`README.md` for the updated function count (912, up
> from 908).

- **`0xd8a4`'s indirect callback `blx r6` at `0xd8ea`** — reached after *every* `0xf0`/`0x10`
  dispatch. Its target depends on runtime RAM pointers (`[0x200049b8+0xc]`, `+8`); a *conditional*
  initializer chain resolves it to `0x1b378 → 0x1b336 → 0x1b240 → 0x1b15c → 0x1afc0`, which can
  perform an MMIO-like register write, but "reachability and whether its initialization persists
  unchanged through this particular request are not proved"
  (`research/firmware-command9-static-20261127/FOLLOWUP.md`).
- **`0x13e74`** (queue pop helper) and its full event producer / scheduler closure
  (`research/cpro-event-producer-offline-20261127/README.md`).
- **The service/consumer for task-like queue-control address `0x200048c0` remains unidentified.** The
  candidate task table contains a row with object base `0x200047e8` and entry `0x98dc`; numerically,
  `0x200048c0 == 0x200047e8+0xd8`, but this does not establish object identity or service. The known
  `0x18f8` worker is visibly set up with argument `0x20005208`, not `0x200048c0`. Table invocation,
  alternate indirect setup paths, and consumer execution remain unresolved. See
  `research/source-captures/keyboard-candidate-task-bindings-queue-service-2026-11-28.txt`.
- **`0x141e8`**, called from the producer-side `0x4ad0` path on a zero return from `0xd7e0`; effects
  not closed (`research/cpro-endpoint-storage-followup-20261127/README.md`).
- **`0x18832`**, an alternate caller of the receive helper `0xd7e0` that can reach `0xd8a4`; "not an
  independently established host read path... Its callers and registration remain unknown." No direct
  call to it was found in the original listing and no exact pointer word was found by a whole-file
  scan, "[but] neither search rules out indirect, computed, dynamically populated, or unlisted
  callers" (`research/cpro-endpoint-storage-followup-20261127/README.md`).
- **The block-I/O driver's last hop** — the selector at `0x1080c` is now resolved from exact candidate
  instructions: it reads `[0x130010f6]` and returns true only for value `3`. On that branch, erase/program
  wrappers load the interface pointer at `0x13001100` and call offsets `+0x08`/`+0x0c`; these slots
  match the NXP AN12949 Figure 2 `flash_erase`/`flash_program` layout. Otherwise, they call the direct
  out-of-image pointers `0x1300413b`/`0x1300419d`. The ROM data and fallback code remain outside the
  candidate, so the actual selector value, target implementation, MCU/ROM identity, runtime base
  `0x20007798+0x54`, address translation, and medium remain unknown. This closes the candidate-static
  branch/slot mapping only; it does not prove a physical flash operation or safety. See
  `research/source-captures/candidate-rom-flash-api-version-dispatch-2026-11-28.txt` and
  `research/source-captures/nxp-an12949-lpc5500-rom-api-layout-2026-11-28.txt`.
- **`0x1671a`** (settings backend `+8` callback, "must be resolved separately") and the full
  open/close/lookup/mount-table call graph in `research/firmware-command10-static-20261127/BACKEND-FOLLOWUP.md`.
- **The candidate's checksum use outside registry ID 2 remains unresolved** — the core at `0x12fdc` is now characterized, but this does not prove it validates the firmware image or a physical unit's settings. No unit-specific record has been read back; the record payload's meaning remains unknown. See [CHECKSUM.md](CHECKSUM.md).

## 4. Dispatcher coverage gaps (0xf0, 38 cases)

> **Disassembly/decompilation update (2026-11-27).** The dispatcher at
> `0x4370` and its receive/validate wrapper at `0x4a6c` are now real,
> Ghidra-decompiled functions (`dispatch_command9` and
> `usb_normal_mode_receive_validate` in `src/usb_hid_dispatch.c`) instead of
> only being described in prose in the report below. This is useful for
> cross-checking the report's claims against actual pseudocode, but it is
> **not** a semantic/callee-closure upgrade: the 38 case bodies still mostly
> end in opaque calls (`FUN_xxxxxxxx`/`func_0xxxxxxxxx` with no further
> tracing performed this pass), and the dispatcher's own decompile keeps
> Ghidra's "type propagation algorithm not settling" warning (section 11).
> One genuinely new, narrow finding from the raw decompile: case 6's full
> body (the `isCurrentModePrivileged`/`setBasePriority`/`disableIRQinterrupts`
> sequence followed by a hang-and-poll loop calling `FUN_0000576c`) now
> decompiles cleanly end-to-end in one function, confirming the report's
> "IRQ/register changes; loop" characterization directly from instructions
> rather than from the separate prior manual trace. The shared
> response-envelope builder reached by every non-`return` case (`LAB_000043d2`)
> is also now separately decompiled (`FUN_00015c5c` in
> `src/response_builder.c`): it is a small fixed-header HID report builder
> (report ID 4, marker `0xf1`, length+2, echoed command byte, optional
> payload copy), not previously established as its own function. Nothing
> below this note changes as a result; re-read it as still accurate.

Of the 38 jump-table cases in `docs/PROTOCOL.md` §3, only cases **0, 7, 9, 10, 12, and 18** have been
traced beyond the first direct call; the remaining ~32 cases are characterized only as "opaque calls"
or "opaque response" in `research/cpro-dispatch-map-20261127/README.md`. That report's explicit
conclusion: **"Export status: unresolved. The table targets are verified, not all semantic/callee
closures. Do not conclude that no firmware export/read mechanism exists."** Case 5's direct
system-control write and case 6's interrupt/register-manipulation loop are flagged as making further
speculative probing actively dangerous, not merely unexplored.

## 5. RPC-layer gaps (0x10)

- The captured client defines `core.lock` (field 3), but the **17-entry registry has no matching
  group-3/method-3 row** — "a table fact, not proof the server lacks every alternative implementation"
  (`research/cpro-rpc-consumer-20261127/README.md`).
- **Registry initialization order and runtime mutation are not proven.** "Before this initializer the
  copied bounds are zero; we have not established actual initializer invocation/order or excluded
  later mutation" (`research/cpro-rpc-consumer-20261127/README.md`).
- The `0xab/0xac/0xad` escape-framing state machine (`0x1743c`) and the decode chain
  (`0x1a6bc→0x1a4ac→0x1a19c→0x1a0c6→0x1a0a8`) are "static paths with conditions and possible
  failures, not proof the worker runs or every decode invokes it."
- `0x9084`, examined separately as a possible generic export inside the keymap RPC response path,
  "reads four bytes at runtime `0x20009bff`... [and other code] builds/encodes structured keymap
  fields, with unresolved lower calls. They do not provide a new independent endpoint or a storage
  dump" (`research/cpro-endpoint-storage-followup-20261127/README.md`).

## 6. Event-producer gaps

- **Producer caller reachability is unproven.** `0x1b37c` has direct callers `0x1b522` and `0x1b590`
  in the existing listing, but "caller reachability and external event provenance are not established"
  (`research/cpro-event-producer-offline-20261127/README.md`).
- **The driver-operation table at `0x22340` (and its `+0xc`/`+0x10`/`+0x14` entries) is itself
  conditional** on an initializer (`0xd444..0xd45e`) that may or may not run and persist unchanged;
  "the producer is therefore also a conditional driver operation-table entry... not proof that the
  relevant runtime indirect dispatch occurs."
- **The per-record callback `[record+0x10]`, populated somewhere in the general event path
  (`0xd394..0xd426`), has an unresolved installer and value.** "Do not conflate the `0x22340`
  driver-operation table with the separate per-record callback." A candidate table word at image
  `0x208a4` (`0x4ad1`, Thumb target `0x4ad0`) exists, but "how or whether this table is selected and
  invoked remains unknown."
- **Descriptor-level output report 5 / input report 6 remain unmapped.** The candidate binary contains a 152-byte report-descriptor sequence at `[0x23701,0x23799)` that declares vendor usage page `0xff00` / usage `1`, output IDs 3/5 and input IDs 4/6, each with 63 data bytes. `FUN_00007e7c` passes its pointer/length to `FUN_0000d044` under the candidate registry name `HID_0`. An offline static trace narrows this event-1 success path: callback `0x4ad0` derives a runtime selector and copies up to 64 bytes into `0x200094b7`, records length at `0x20005ea4`, then submits item `0x20000a2c` through `FUN_000141e8` to queue object `0x20005208`. Queue insertion in `FUN_00014134` is conditional on item and task state; only its accepted path links the item. The candidate task-frame builder and PSP context-restore path statically trace task base `0x20005208` into the saved first argument; if the setup path is invoked and this task is selected, trampoline `0x9ef0` moves it into `r0` before calling worker entry `0x18f8`. Setup invocation is still unestablished: no direct immediate `BL`/`BLX` target to `0x14ef0` was found, and the candidate word `0x14ef1` at `0x1e150` has no identified consumer. A separate fresh Ghidra 12.1.4 raw-binary analysis (595 automatically discovered functions, without the earlier manual seeds) recorded zero xrefs into `[0x1e100,0x1e180)` and zero incoming refs to `0x14ef0` or `0x1e150`; the only incoming ref to `0x14ef1` is the data pointer at `0x1e150`. This is a bounded negative xref result, not proof of unreachability: computed/indirect consumers and code missed by the fresh analysis remain possible. A manifest-seeded follow-up on an isolated project copy attempted all 912 `MANIFEST.csv` entries: 911 resolved as exact functions, `0x0be8c` remained unmapped, and Ghidra reported 924 functions after seeding. It still found zero references into the table, zero incoming refs to `0x14ef0` or `0x1e150`, and only the table's own data ref to `0x14ef1`; a whole-image byte scan also found no direct hit in the pointer, Thumb LDR-literal, ADR, or PC-relative ADDW/SUBW forms documented in the capture. The 16-row region remains semantically unidentified; do not infer an initializer/callback table or task setup invocation from its pair-like values. See `research/source-captures/keyboard-task-setup-pointer-xref-audit-2026-11-28.txt`, `research/source-captures/keyboard-task-setup-pointer-table-seeded-xref-2026-11-28.txt`, and scripts `research/scripts/TraceCandidateDataXrefs.java`, `research/scripts/SeedManifestTraceSetupTable.java`, and `research/scripts/scan_candidate_task_setup_table_refs.py`. This does not prove task selection, worker execution, or installed-image identity. The worker uses matching `+0xd8/+0xdc` queue fields and calls `[item+4]` when nonempty. Startup-copy bytes initialize that field to `0x4a6d` (Thumb entry `0x4a6c`), where the handler requires a 64-byte buffer beginning with `0x03`, byte 1 in `2..62`, then routes marker `0x10` to the RPC consumer or `0xf0` to dispatcher `0x4370`. This is a conditional candidate static path, not proof that the task initializer ran, the item was accepted, the buffer remained unchanged until dispatch, or the code ran on the device. The selector is not a HID report ID in the shown helper: `FUN_0000d7e0` maps selector bytes `0..5` to endpoint-table rows `0,2,4,6,8,10` and copies from the chosen row's source pointer/length. The exact selector meaning, live row, copied byte layout, endpoint-to-descriptor association, and mapping to report IDs 3–6 remain unresolved; `0x03` is only a buffer-prefix requirement. See `research/source-captures/keyboard-candidate-hid-selector-to-endpoint-record-2026-11-28.txt`. Static configuration/HID length fields remain zero, so the final host-visible descriptor contract is still unresolved. Reports 5/6 remain unmapped by HID report ID and have no safe probe established. Separate candidate RPC-parser caveat: for marker `0x10`, the handler accepts `length byte == 2` under its unsigned range check but computes 32-bit count `length byte-3` (`0xffffffff`) and passes source `B+3` to a ring writer. The candidate startup copy initializes the ring object's `+0x1c` space bound to 30 bytes, and the ring helper uses that bound; with it unchanged, the parser may append up to 30 bytes from `B+3`, which fits within the 61 bytes remaining in a 64-byte report. This does not establish a source over-read under the initialized configuration. The captured client layout would provide `length byte=M+3` (minimum 3) only if the endpoint callback copies the full report ID and data as assumed; selector/layout mapping, runtime bound modification, downstream effect, and physical reachability remain unknown. This is a candidate-static length anomaly, not demonstrated physical behavior; no malformed-report probe is recommended. Evidence: `research/source-captures/keyboard-candidate-rpc-ring-length-underflow-2026-11-28.txt`, `research/source-captures/keyboard-candidate-normal-mode-hid-descriptor-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-registration-to-receive-callback-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-worker-dispatch-report3-2026-11-28.txt`, and `research/source-captures/keyboard-report5-6-static-route-boundary-2026-11-28.txt`.

## 7. Storage/filesystem durability gaps

- No write path (settings-registry ID-2 record, `/storage/settings.dat`, or the per-profile
  `profiles/%d/actuation` store) has a demonstrated successful hardware program/erase, atomicity
  guarantee, or power-loss-safe behavior — all are "static call paths, not proof of execution"
  (`research/cpro-registry2-20261127/README.md`, `research/firmware-storage-static-20261127/README.md`).
- The mount-failure fallback (`0x128e8` → `0x12820`, a "potentially destructive format-like fallback")
  has unproven reachability but is explicitly flagged as a reason not to assume mount/settings
  operations are safe (`research/firmware-block-io-static-20261127/README.md`).
- Whether the ID-2 registry mechanism and the `profiles/%d/actuation` file-backed mechanism are the
  same underlying store, two independent stores, or in any way kept consistent with each other has not
  been established.
- Dispatcher case-7's conditional base (`0x040044a0`) and case-12's registry-derived base
  (`[0x20005e88]`) are both "fit within" ranges established by the same `0x39b8` registry-copy
  routine, but "no consistency, freshness, or successful execution is established" between them
  (`research/cpro-pointer-provenance-20261127/README.md`).

## 8. Update/bootloader protocol gaps

- Exact MCU part, board revision, and whether the bootloader is ROM-resident or custom/flash-resident
  are unknown (`research/cpro-mcu-recovery-readback-feasibility-20261127.md`).
- **The captured updater's target selection is not unit-bound.** Its imported helper requests only VID/PID `0x361d:0x0201` or `0x1fc9:0x0021`, takes the first returned HID object, opens it, and passes it to the erase/write flow without a usage/collection or physical-unit check. NXP documents `0x1fc9:0x0021` for MCU-Link in ISP mode; a separate NXP Community user reports an ISP-mode MCU-Link enumerating as HID with that pair. This is a user observation, not an official descriptor for the exact variant, but it makes WebHID matching plausible. Another user reports that `flash-erase-all` to this ID erased MCU-Link CMSIS-DAP firmware on an LPCXpresso55S36/J1 setup. That different setup does not prove this keyboard route's effect; the route uses region-erase tag `0x02`, not erase-all tag `0x01`. The shared PID is a credible wrong-target risk and must not be treated as keyboard identity. See `research/source-captures/keyboard-bootloader-device-filter-2026-11-28.txt`.
- **Captured keyboard-route protocol compatibility remains unresolved.** The exact `nodes/36.CKG0EQKT.js.reference` route maps region erase to tag `0x02` (not erase-all), but `sendCommand` writes parameter-byte length into the count field and allocates `4 + 4*count`; its WebHID body also has an extra reserved zero before the two-byte length. For 8-/12-byte parameter arrays this yields counts 8/12, 36-/52-byte command packets, and 39-/55-byte WebHID data arguments. Against NXP's generic reference, these exceed the 32-byte command packet and 34-byte post-ID report body (35 bytes including ID); this is a conditional comparison, not proof of target rejection, acceptance, erase, or write. The physical bootloader, report descriptor, and wire behavior remain unknown. See `research/source-captures/keyboard-xpanel-hid-vs-nxp-reference-2026-11-28.txt` and `docs/UPDATE-PROTOCOL.md` §2.
- Flash security/readout-protection state for this specific unit is unknown; a protected target is
  explicitly "a stop, not an invitation to unsecure or erase."
- No post-update MCU version/readback verification was observed in the traced client update sequence.
- An independent third-party claim that MCU flash can be dumped in recovery mode exists but "gives no
  concrete dump command, address coverage, output or independent verification"
  (`evidence/firmware-recovery-boundary.md`).

## 9. Live observation caveats (the one prior device interaction, explicitly bounded)

A single, separately user-authorized one-shot GET was sent during earlier research
(`research/cpro-live-get-20261127.md`): output report 3, payload `04 f0 09 00 28` + padding; one
candidate input report 4 beginning `[43,241,9,0,20,...]` appeared in the response window, marked
**`unverified: true`** — "nothing binds it causally to that send... it could have been stale or
unsolicited... Do not turn this candidate into a trusted baseline"
(`research/cpro-settings-validation-independent-20261127.md`). This is the **only** live-device data
point in the entire project and it is explicitly not trustworthy evidence of device behavior.

## 10. Physical settings validation status

`research/cpro-physical-settings-validation-gates.md` records the standing decision: **"BLOCKED for
physical GET and SET."** None of gates A (identity/prohibition boundary), B (side-effect/recovery
assurance), C (observational evidence), D (correlation/freshness), or E (controlled settings check)
have been closed. No GET or SET command from `docs/PROTOCOL.md` is authorized for use against a real
device by this research.

## 11. General analysis caveats that apply to every document in `docs/`

- Ghidra's decompiler issued a warning that **type propagation did not settle** in the main `0x4370`
  dispatcher; conclusions rely on raw instructions/jump-table bytes, "not only its pseudocode"
  (`research/firmware-command9-static-20261127/README.md`). This remains true for the dispatcher as
  manually seeded and decompiled into `src/usb_hid_dispatch.c` on 2026-11-27 (same warning string
  reproduced in that file's header) — seeding it into a real `Function` did not make this warning go
  away, and it should not be read as a stronger guarantee than the original research gave it.
- The coverage ledger found that of 153,296 total image bytes, only ~72,560 are both inside a listed
  function body and have a listed instruction; **74,059 bytes (48%) are unclassified** by the original
  listing, and "there is no reliable numerator or denominator here for percentage of actual firmware
  code understood or executed" (`research/cpro-mcu-coverage-ledger-20261127/README.md`). A concrete
  instruction/data conflict was found at image `0xbe96`/`0xbeb8` (a literal word misdecoded as an
  instruction by the original listing), and a similar misdecoding was independently confirmed at
  `0xd498`/`0xd49c` in later seeded exports.
- All hashes in this project "establish local byte identity... not independently decoded instruction
  semantics, exhaustive xrefs, reachability, runtime values, device safety, or wire behavior" — this
  sentence or its equivalent recurs in nearly every source report and applies to every claim
  summarized in `docs/PROTOCOL.md`, `docs/STORAGE.md`, and `docs/UPDATE-PROTOCOL.md`.
