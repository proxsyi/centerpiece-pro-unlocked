# Round 60: formatter, polling, and timer-event helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Four helpers received local behavior names after checking raw Thumb bodies at their exact manifest boundaries and their source call sites. Coverage after this round is **578/918 (62.96%)**; **340** current catalog entries remain unnamed.

## Names and evidence

- `0x00015144` — `format_output_from_format_string` (1,096 bytes): parses a format string, consumes variadic arguments and emits formatted characters through a callback. Its raw body contains format-specifier parsing and indirect callback calls; source call sites include output-buffer wrappers at `0x14f24`, `0x14f94`, and `0x14fec`. Exact disassembly range: `0x15144–0x1558b`.
- `0x000155d0` — `scan_input_from_format_string` (1,004 bytes): parses a scan-format string, reads input through helper calls, and stores converted values through supplied destinations. The raw body calls the input helpers at `0x1dde8`, `0x1de2c`, and `0x1de42`; the context wrapper at `0x1503c` is the observed caller. Exact range: `[0x155d0,0x159bc)`. The boundary includes reachable branches at `0x159b8` and `0x159ba`; the next cataloged entry begins at `0x159bc`.
- `0x00015bde` — `poll_until_helper_clears_or_101_ticks` (52 bytes): samples the 64-bit timer helper at `0x15bce`, returns `1` when helper `0xeb88` returns zero, otherwise sleeps for 10 ticks and polls again until elapsed time reaches 101 ticks, then returns `0`. Raw callers: `0x3a86` and `0x3d14`.
- `0x00015f56` — `schedule_two_events_and_link_masks` (170 bytes): derives a timing scale, schedules two events through `0x104c4`, returns failure if either scheduling call fails, and on success stores the first event ID and links both IDs into indexed masks/state words. Raw caller: `0x620a`.

The labels are local mechanical descriptions; no vendor/library identity is asserted for the floating-point or timer code.

## Verification and limits

`python3 tools/progress.py` reported **578/918 (62.96%)**. Full source/manifest reconciliation, tests, treemap generation, and whitespace checks are recorded in the final round-validation note. The denominator of 918 may be incomplete; unresolved raw shared-tail boundaries remain documented in prior round evidence. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
