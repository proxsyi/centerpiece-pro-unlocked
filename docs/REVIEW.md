# Independent documentation audit — findings and disposition

Scope: `PROTOCOL.md`, `STORAGE.md`, `UPDATE-PROTOCOL.md`, and `KNOWN-UNKNOWNS.md`, compared with the source research reports under `/Users/cashm/Documents/Projects/Clients/Versyi/Cpro/research`. This review did not access a device.

## Findings and fixes applied

1. **Overbroad device-interaction denials — fixed.** The original `KNOWN-UNKNOWNS.md` and `UPDATE-PROTOCOL.md` statements that no device interaction had ever occurred conflicted with `research/cpro-live-get-20261127.md`, which records one separately authorized `sendReport` GET attempt and a candidate input marked `unverified: true`. The docs now disclose that bounded event, distinguish it from recovery/update/readback, and state that no update, reset, recovery, erase, flash, or firmware execution occurred. The CDN fetch for hash comparison is described separately from device access.

2. **Candidate image could be mistaken for confirmed installed firmware — fixed.** The four doc headers now call it the public CDN firmware candidate, hash-matched to a CDN response on 2026-11-27, not a statement that it is still the latest. They explicitly distinguish the user's assertion that it is installed from the absence of unit-specific raw readback or authenticated attestation. `KNOWN-UNKNOWNS.md` no longer treats “current public release” as a present-tense fact.

3. **Candidate response prefix mislabelled as HID report-ID-4 reply — fixed, then live-confirmed 2026-12-01.** `PROTOCOL.md` had called `[04, payload_length+2, f1, command, payload...]` a statically reconstructed candidate response prefix, not independently established as a host-visible HID report ID. A live, authorized `CMD_PING`/`CMD_VERSION` exchange on the user's unit (Rita/Windows; `research/source-captures/keyboard-live-cmd-ping-version-probe-2026-12-01.txt`) returned exactly this shape on report ID 4 with marker `0xF1`, and `CMD_VERSION`'s payload was the device's self-reported version `0.6.2-362dfdd`, matching the candidate image's own build tag. This specific prefix/marker/report-ID reconstruction is now device-confirmed, not merely reconstructed; padding beyond the declared payload and the broader dispatcher/queue machinery remain unverified.

4. **“Official” update-protocol title overclaimed evidence — fixed.** `UPDATE-PROTOCOL.md` is now titled “Updater Client Behavior and Generic Bootloader Hypothesis,” making clear it is not vendor-published device documentation or a bootloader implementation confirmed on hardware.

5. **Dispatcher response-path reachability overstated — fixed.** `PROTOCOL.md` now says the bounded listing has syntactic paths/callsites to `0x15c5c`; feasible runtime reachability and delivery are not established. It does not claim every case can dynamically reach or deliver a response.

## Evidence limitations retained

The existing caveats remain: the GET result does not establish causality or a trusted baseline; client queue correlation is not proof of real-device behavior; conditional initialization, call paths, mount, persistence, and out-of-image driver operations remain conditional; and no update-safety or recovery gate is passed. Source references include `research/cpro-live-get-20261127.md`, `research/cpro-settings-validation-independent-20261127.md`, `research/firmware-command9-static-20261127/README.md`, `research/cpro-pointer-provenance-20261127/README.md`, `research/cpro-dispatch-map-20261127/README.md`, `research/cpro-mcu-recovery-readback-feasibility-20261127.md`, and `evidence/firmware-updater-static-analysis.md`.

This repo's source and docs remain local and offline. No additional device commands or firmware updates were sent in this documentation pass; the one prior GET attempt is described above.