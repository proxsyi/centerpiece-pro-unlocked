# Finalmouse Centerpiece Pro — Keyboard MCU Firmware (Reverse-Engineered Source)

**This is decompiler output, not original Finalmouse source code.** Every
`.c` file under `src/` is machine-generated C-like pseudocode produced by
Ghidra 12.1.4's decompiler from a disassembled binary firmware image. It
has not been validated against, and is not a substitute for, any vendor
source. Names, types, control flow and even some constants may be wrong,
guessed, or Ghidra defaults (`FUN_xxxxxxxx`).

## Firmware identity and provenance

| Field | Value |
|---|---|
| Product | Finalmouse Centerpiece Pro keyboard MCU |
| Release channel | `cp-pro-zmk` |
| Version string | `0.6.2-362dfdd` |
| File | `cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin` |
| Size | 153,296 bytes |
| SHA-256 | `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` |
| Source URL | `https://firmware.freethinkerportal.com/cp-pro-zmk/cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin` |

The copy under `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` in this repository
was verified byte-identical (SHA-256 match) to the file served live at the
URL above as of **2026-11-27**, confirming it as the current official
release for that channel at that date. That live-CDN confirmation
authenticates the *file bytes retrieved*, not that this image is installed
on any particular physical device, nor the vendor's original toolchain
output, source, or build provenance beyond what the CDN serves.

The user explicitly confirms this candidate is currently on their keyboard. This is a user-reported
installed-image identity, not independently verified readback. Historical XPanel UI evidence reported
MCU firmware `v0.6.2`, but did not establish the `-362dfdd` suffix; no unit-specific raw firmware
readback or authenticated attestation confirms the exact build.

This repository's analysis builds on, and should be read alongside, the
extensive prior static-analysis research already on record in the sibling
`Cpro` project, specifically (not duplicated verbatim here):

- `research/firmware-command9-static-20261127/` — request dispatch, command
  9 handler, response/queue path, address-model rationale (zero-linked
  Thumb).
- `research/cpro-dispatch-map-20261127/` — full 38-case command dispatch
  table inventory.
- `research/cpro-rpc-consumer-20261127/` — marker-0x10 ring consumer and the
  17-entry RPC method registry (keymap/core/behaviors field groups).
- `research/cpro-registry2-20261127/` — registry ID 2 storage
  partition/region and its record format.
- `research/cpro-endpoint-storage-followup-20261127/` — shared endpoint
  event dispatcher and receive-copy helper.
- `research/cpro-event-producer-offline-20261127/` — event producer,
  driver-operation table entries, and endpoint callback/report-5 evidence.

All of those reports are explicit that the firmware image is an
**unauthenticated update-image candidate** with respect to what is
installed on any given device, and that no hardware, device, network,
firmware-execution, flash, reset, or recovery action was ever performed in
producing them. This repository continues that same posture.

## What was actually done here

1. A scratch copy of an existing Ghidra project (Cortex-M Thumb, zero-linked,
   raw binary mapped at address 0) was used — never the original read-only
   reference project.
2. A **full headless Ghidra auto-analysis** (`analyzeHeadless -process`,
   not `-noanalysis`) was run against that scratch copy to (re-)run the
   standard ARM/Thumb analyzer pipeline (disassembly, function-start search,
   stack analysis, constant/data reference analysis, address-table
   creation, switch analysis, etc.).
3. Every function Ghidra's function manager reported after that analysis
   (**908 functions**) was run through the Ghidra decompiler
   (`DecompInterface`, 60s timeout per function) to produce C-like
   pseudocode. **All 908 decompiled successfully** (`decompile_status=ok`);
   none failed or timed out. Several (listed in the Ghidra decompiler log)
   triggered non-fatal `pcode error ... Unable to resolve constructor`
   warnings on sub-instructions inside otherwise-successful decompilations —
   these are literal-pool/constant-pool misinterpretation artifacts, not
   decompile failures.
4. Output was organized into `src/*.c`, one file per logical module where a
   semantic name/region is already established by the prior research
   reports listed above, and by raw address-proximity (8 KB windows,
   `module_<start>_<end>.c`) everywhere else.
5. The exact firmware binary was copied into `firmware/` and its SHA-256
   re-verified after copy.
6. This git repository was initialized locally and committed. **No remote
   was created and nothing was pushed anywhere.**

No USB/HID device was opened or accessed during the decompilation/build work recorded in this repository.
Prior research in the sibling project includes one separately authorized normal-mode GET attempt; its
candidate response is explicitly unverified and does not establish the installed image or validate
protocol behavior (see `docs/KNOWN-UNKNOWNS.md`). No firmware update, flash, reset, or recovery action
was performed. The firmware binary was never executed — only statically analyzed and decompiled.

## Repository layout

```
README.md              this file
MANIFEST.csv           address,name,size_bytes,decompile_status for every function
firmware/               exact firmware binary + its SHA-256 (below)
src/
  usb_hid_dispatch.c     command9 bounded dispatcher region (see caveat below)
  endpoint_dispatch.c    shared endpoint-event dispatcher, receive-copy helper
  rpc_registry.c         marker-0x10 ring consumer + 17-entry RPC method registry
  storage.c              registry-ID-2 storage record read/write/verify/erase
  queue_scheduler.c       RTOS-like queue copy/scheduler helpers, event producer
  response_builder.c     response construction / queue routing (0x15c5c, 0x4324)
  module_<start>_<end>.c  everything else, grouped by 8 KB address window only
```

## Synthetic offline update-state model

[`offline-model/`](offline-model/) is a dependency-free, pure-Rust **synthetic-only** update-state model plus captured-client framing, command-allocation shape, candidate checksum-core, and bounded LPC55 image-header field decoders. The state model distinguishes eight pre-write gates from a separate post-write acceptance gate; it requires fresh synthetic authorization bound to target/artifact labels before its simulated phase and matching terminal evidence to model success. The response parser uses an exact caller-provided slice rather than reproducing the source's backing-buffer `DataView` bug. The command-shape helper reports allocation/copy lengths only; it emits no bytes. The checksum helper updates a raw CRC state only, and the image-header decoder extracts six AN13183 Table 1 fields without validating image authenticity, compatibility, or acceptability. None of these modules has transport, device, network, filesystem, process, or physical-write access. These fixtures are not wire validation; see [the framing and allocation report](docs/CLIENT-FRAMING-CHARACTERIZATION.md), [the checksum analysis](docs/CHECKSUM.md), [the update readiness assessment](docs/UPDATE-READINESS.md), [the static ZMK Studio keymap correlation](docs/STUDIO-KEYMAP-CORRELATION.md), [the candidate keymap persistence trace](docs/KEYMAP-PERSISTENCE.md), [the `getKeymap` serializer trace](docs/GET-KEYMAP-SERIALIZER.md), and [the NXP family lead](docs/MCU-FAMILY-IDENTIFICATION-LEAD.md).

Every function in every file is delimited by a comment block giving its
address, Ghidra-assigned (or inferred) name, size in bytes, thunk flag, and
decompile status, immediately followed by the decompiled C.

## Known limitations (read before trusting anything below)

- **Literal-pool / constant-pool misdecoding.** Ghidra's decompiler flagged
  `pcode error ... Unable to resolve constructor` at several addresses
  during this run (e.g. around `0x9f30`, `0xa05c`, `0xeaa8`, `0x13014`,
  `0x17ad8`, `0x18a04`, `0x1df80`, among others — see
  `scratch logs/decompile.log` referenced in the build process). This means
  some bytes the decompiler walked through are ambiguous between
  instruction encoding and embedded literal/constant data; resulting
  pseudocode near those addresses may contain fabricated-looking
  instructions or garbled operands that do not reflect real control flow.
- **Incomplete call-graph closure.** Indirect calls through function
  pointers/callback tables (several are documented and unresolved in the
  cited research — e.g. the `blx r6` indirect callback at `0xd8ea`, the
  per-record callback at `[record+0x10]` in the endpoint event path, and the
  driver-operation table referenced near `0x22340`) are **not** followed by
  this decompilation. Functions reached only through such indirection may be
  present in this repository but their callers, or callees they themselves
  call indirectly, will not show up as cross-references here.
- **Thumb-mode, zero-linked addressing is an assumption, not confirmed
  physical mapping.** All addresses in this repository assume the raw image
  is Cortex-M Thumb code mapped starting at address 0. This is supported by
  vector analysis (stack pointer and reset vector values decode sensibly
  under this model) in the prior research, but it is not independently
  confirmed against real flash/memory-map documentation from the vendor.
- **Dispatcher-recognition gap (closed for disassembly/decompilation by a
  follow-up pass, 2026-11-27).** The original generic full auto-analysis
  run above did **not** recognize the "large dispatcher" region (roughly
  `0x4370`–`0x4a9e`, the 38-case command dispatch table documented in
  `research/cpro-dispatch-map-20261127/`) as a set of discrete Ghidra
  functions — only one small trampoline (`FUN_00004afc`) was found there.
  A follow-up pass manually seeded the scratch project: it re-derived the
  38 TBH jump-table case targets directly from the pinned image bytes
  (matching `research/cpro-dispatch-map-20261127/` exactly), added them as
  computed-jump references on the `tbh` instruction at `0x4380`,
  disassembled every case body, and created proper `Function` objects at
  `0x4370` (`dispatch_command9`), `0x4a6c`
  (`usb_normal_mode_receive_validate`), and two related addresses
  (`FUN_00015c5c` in `response_builder.c`, `settings_backend_field_0x8_getter`
  at `0x1671a` in `module_00016000_00017fff.c`). Those four functions now
  decompile to real, instruction-backed C in the files above (912 total
  functions, up from 908). This is a disassembly/decompilation result
  only — it does not close the semantic/callee-reachability gaps already
  recorded in `docs/KNOWN-UNKNOWNS.md`, most of the 38 cases still bottom
  out in opaque callee functions, and the dispatcher's own decompile
  carries Ghidra's "type propagation algorithm not settling" warning. See
  `src/usb_hid_dispatch.c`'s module header for the full account, including
  a secondary issue found and fixed during seeding (naively creating the
  dispatcher function let it swallow the unrelated `0x15c5c` response
  builder via a tail-branch edge, which in turn made the decompiler
  misreport an unrelated block as unreachable; carving `0x15c5c` out first
  fixed both).
- **Function boundaries/names are Ghidra's inference**, not original
  symbols. `FUN_xxxxxxxx` is Ghidra's default naming for anything without a
  recovered symbol; this firmware ships with no debug symbols found by this
  analysis.
- **No dynamic/runtime verification of any kind was performed.** Nothing in
  this repository was executed, emulated, single-stepped, or exercised
  against real hardware. All conclusions here are static-analysis
  inferences from Ghidra's decompiler only.

## Reproduction

This repository's content was generated by:

```
export GHIDRA_INSTALL_DIR="/path/to/ghidra_12.1.4_PUBLIC"
"$GHIDRA_INSTALL_DIR/support/analyzeHeadless" <scratch-project-dir> cpro \
  -process "cp-pro-mcu-0.6.2-362dfdd.bin" \
  -analysisTimeoutPerFile 3600
"$GHIDRA_INSTALL_DIR/support/analyzeHeadless" <scratch-project-dir> cpro \
  -process "cp-pro-mcu-0.6.2-362dfdd.bin" -noanalysis \
  -scriptPath <scripts-dir> -postScript DumpDecompiled.java <out-dir>
```

(`DumpDecompiled.java` iterates every function in the program, calls
`DecompInterface.decompileFunction` with a 60-second timeout, and writes
one `.c` file per function plus a manifest. Ghidra 12.1.4 on this install
runs scripts in Java, not Jython; a `.py` postScript attempt failed with
"Ghidra was not started with PyGhidra" and was replaced accordingly.)

The scratch Ghidra project's on-disk path contained a dot-prefixed
directory component (`.hermes/...`), which `analyzeHeadless` rejects
(`Path element starting with '.' is not permitted`); a plain symlink
without dot-prefixed components was created pointing at the scratch project
and used as the `analyzeHeadless` project-location argument instead. No
project files were modified through this symlink beyond the auto-analysis
itself (which is expected to annotate the scratch project — that is the
point of running analysis).

## Hash verification log

Firmware SHA-256 was computed and checked three times during this work:
before analysis (against the reference scratch copy), before copying into
this repository, and again immediately after copying into
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`. All three matched
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
