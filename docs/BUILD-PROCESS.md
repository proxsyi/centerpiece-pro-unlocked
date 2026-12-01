# Decompiled source: build process, reproduction, and limitations

This document is the detailed companion to the top-level `README.md`. It covers how
`src/*.c` was generated and the specific, itemized limitations of that output. For
the project's current state of knowledge about the hardware and protocol, see
[`docs/HARDWARE-SOFTWARE-MAP.md`](HARDWARE-SOFTWARE-MAP.md) instead — this file is
about methodology, not findings.

## What was actually done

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
   reports, and by raw address-proximity (8 KB windows,
   `module_<start>_<end>.c`) everywhere else.
5. The exact firmware binary was copied into `firmware/` and its SHA-256
   re-verified after copy.
6. A follow-up pass (2026-11-27) manually seeded the 38-case command
   dispatcher (`0x4370`–`0x4a9e`) that the generic auto-analysis missed,
   re-derived its jump-table targets directly from pinned image bytes, and
   produced four additional real, instruction-backed functions
   (912 total). See `src/usb_hid_dispatch.c`'s module header for the full
   account, including a tail-branch edge issue found and fixed during
   seeding.

No USB/HID device was opened or accessed during this decompilation/build work.
The firmware binary was never executed — only statically analyzed and decompiled.
(Live device interaction happened later, in a separate session; see
`docs/HARDWARE-SOFTWARE-MAP.md` and `research/source-captures/`.)

## Repository layout

```
README.md               plain-language overview (start here)
docs/HARDWARE-SOFTWARE-MAP.md   consolidated findings (read this next)
docs/BUILD-PROCESS.md   this file
MANIFEST.csv            address,name,size_bytes,decompile_status for every function
firmware/               exact firmware binary + its SHA-256
src/
  usb_hid_dispatch.c      command9 bounded dispatcher region (see caveat below)
  endpoint_dispatch.c     shared endpoint-event dispatcher, receive-copy helper
  rpc_registry.c          marker-0x10 ring consumer + 17-entry RPC method registry
  storage.c               registry-ID-2 storage record read/write/verify/erase
  queue_scheduler.c       RTOS-like queue copy/scheduler helpers, event producer
  response_builder.c      response construction / queue routing (0x15c5c, 0x4324)
  module_<start>_<end>.c  everything else, grouped by 8 KB address window only
```

## Known limitations (read before trusting anything in `src/`)

- **Literal-pool / constant-pool misdecoding.** Ghidra's decompiler flagged
  `pcode error ... Unable to resolve constructor` at several addresses
  (e.g. around `0x9f30`, `0xa05c`, `0xeaa8`, `0x13014`, `0x17ad8`,
  `0x18a04`, `0x1df80`, among others). This means some bytes the decompiler
  walked through are ambiguous between instruction encoding and embedded
  literal/constant data; resulting pseudocode near those addresses may
  contain fabricated-looking instructions or garbled operands that do not
  reflect real control flow.
- **Incomplete call-graph closure.** Indirect calls through function
  pointers/callback tables (e.g. the `blx r6` indirect callback at `0xd8ea`,
  the per-record callback at `[record+0x10]` in the endpoint event path,
  and the driver-operation table referenced near `0x22340`) are **not**
  followed by this decompilation. Functions reached only through such
  indirection may be present in this repository but their callers, or
  callees they themselves call indirectly, will not show up as
  cross-references here.
- **Thumb-mode, zero-linked addressing is an assumption, not confirmed
  physical mapping.** All addresses assume the raw image is Cortex-M Thumb
  code mapped starting at address 0. This is supported by vector analysis
  (stack pointer and reset vector values decode sensibly under this model),
  and now also by the live confirmation that the first flash bytes match
  the documented reset-vector words exactly (see
  `docs/HARDWARE-SOFTWARE-MAP.md` §5) — but it is not independently
  confirmed against vendor flash/memory-map documentation.
- **Function boundaries/names are Ghidra's inference**, not original
  symbols. `FUN_xxxxxxxx` is Ghidra's default naming for anything without a
  recovered symbol; this firmware ships with no debug symbols found by this
  analysis. (The live flash backup did later reveal readable debug *strings*
  elsewhere in flash — see `docs/KNOWN-UNKNOWNS.md` §12 — but these were not
  fed back into this decompilation pass.)
- **No dynamic/runtime verification of this decompiled code was ever
  performed.** Nothing in `src/` was executed, emulated, single-stepped, or
  exercised against real hardware. All of `src/` is static-analysis
  inference from Ghidra's decompiler only — this is true even though, as of
  2026-12-01, the *binary this code was decompiled from* has since been
  confirmed (by hash) to be the one actually running on the physical
  device. Hash-confirming the binary does not retroactively validate the
  decompiler's interpretation of it.

## Reproduction

This repository's `src/` content was generated by:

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

Firmware SHA-256 was computed and checked three times during the initial
decompilation work: before analysis (against the reference scratch copy),
before copying into this repository, and again immediately after copying
into `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`. All three matched
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. This
same hash was later independently re-derived from a live flash backup of
the physical device on 2026-12-01 (see
`research/source-captures/keyboard-live-flash-backup-2026-12-01.txt`),
confirming it is not just a reproducible local artifact but a match to the
actual installed firmware.
