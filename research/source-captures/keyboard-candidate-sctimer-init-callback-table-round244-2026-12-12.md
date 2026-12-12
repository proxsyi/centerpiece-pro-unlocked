# Round 244 — candidate KSCAN path to SCTIMER callback-table clear

**Date:** 2026-12-12\
**Scope:** offline candidate-static analysis only\
**Candidate image:** `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
**Length:** 153,296 bytes\
**SHA-256:** `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Question and method

Follow the candidate's bounded KSCAN/ADC initialization entry to the `SCTIMER_Init` body that Round 236 found zero-fills the indexed callback table. Re-disassembled bounded extents and the whole pinned image with `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0`; mapped decoded transfer sites against `MANIFEST.csv`; checked the exact little-endian literals in the image. Forced-Thumb decodings and pointer-shaped data are treated as static leads, not runtime execution or proof of every call route.

## Bounded static path

- `kscan_adc_init` is catalogued at `[0xeb14,0xeb38)` (36 bytes). It loads `0x20007808` from the literal at `0xeb34`, reads a byte at object offset `+8` (`0x20007810`), and returns immediately if that byte is nonzero. On the zero branch it stores halfword `1` at `+8`, calls `0x31e0` then `0x32a8`, restores its saved registers, and tail-branches at `0xeb30` to `0x6154`.
- The whole-image forced-Thumb transfer scan found four direct `BL 0xeb14` sites in manifest-owned extents: `0x3cca` in `dispatch_command11_cal`, `0x43fc` in `dispatch_command9`, and `0x6e8c`/`0x6ec6` in `main`. It also found `BL 0xeb14` at `0x15bc0`, but that address is in a manifest gap and remains an unowned decoding, not a confirmed caller.
- These four owned callsites have local guards: `0x3cca` follows `0xeb88` and is skipped when its result is nonzero; `0x43fc` follows `0x3c0c` and is skipped when its result is zero; the first `main` call at `0x6e8c` follows a nonzero result from `0x3c40`; the second at `0x6ec6` is reached after a nonzero `0x3c40` result and a zero `0xeb88` result. These are branch conditions in the candidate code, not evidence those caller paths execute.
- Whole-image forced-Thumb direct-transfer decoding found one transfer to `0x6154`: the `B.W` tail transfer at `0xeb30`. `configure_sctimer_channels_for_kscan_adc` at `[0x6154,0x63cc)` loads candidate base literal `0x40085000` from `0x63a8` (exact-part SDK constant `SCT0_BASE_NS`). It creates a stack configuration through `0x1ac36` and calls `SCTIMER_Init` at `0x6192` with `r0` holding that base and `r1=sp+44`.
- The complete forced-Thumb direct-transfer inventory found two direct `BL 0x10408` instructions: `0x6192` above and `0x193fc` in `mcux_sctimer_pwm_init` `[0x193c6,0x19438)`. In the latter, an earlier status result must be zero (`CBNZ` at `0x193e8` skips the remainder); the function prepares a stack config and calls `SCTIMER_Init` with `r0=[r5]`, `r1=sp+4`. No direct `BL`/`B.N`/`B.W` to `0x193c6` appears in the whole-image forced-Thumb listing. The exact Thumb-tagged word `0x193c7` occurs at `0x1e168`; its data-object role and consumer are not established, so it is not invocation evidence.

## Link to the indexed BLX table

In `SCTIMER_Init` at `0x10408`, both the zero and nonzero branches of the local config-byte test converge at `0x10478`; the bounded body then stores zero to four candidate global words and calls byte-fill helper `0x1ded6` with fill byte zero and length 64 at the table base `0x200079f4` (literal at `0x104b4`). This is a 16-word, four-byte-stride table. Round 236 pinned the separate candidate `BLX r3` indexed read at `0x103f0` to this same base and index range. Together, the bounded static paths show that an executed `kscan_adc_init` → `0x6154` → `SCTIMER_Init` path would clear that callback table. They do not prove the initialization path executes, identify later nonzero writers, establish a callback value at `0x103f0`, or prove that the indexed dispatch runs.

## Verification and limits

Regression: `tests/test_sctimer_init_candidate_paths_round244.py` pins the image hash, transfer counts/sites, manifest ownership, guard instructions, call arguments, table literal, and the `0x193c7` pointer-word occurrence. Focused execution passed **1/1**.

This is candidate-static control/data-flow evidence only. It does not establish startup ordering, runtime state at `0x20007810`, execution/reachability, complete computed or indirect caller/target coverage, physical sensor/channel mapping, ADC0 DMA routing, USB behavior, or parity. No device/HID access, reset, write, erase, flash, or parity operation occurred.
