# Cpro firmware-tail inventory — 2026-12-02

## Scope and provenance

- Firmware analyzed: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` (153,296 bytes), verified locally on 2026-12-02.
- Ghidra: 12.1.4; raw binary imported at base address `0x00000000` as `ARM:LE:32:Cortex`, compiler `default`.
- A pre-analysis Ghidra script set `TMode=1` across the imported memory. This is an analysis assumption, not confirmation that every byte is Thumb code.
- Ghidra automatic analysis completed successfully (reported 13 seconds). A headless inventory examined `0x1e000..0x25690`, the region previously expected to contain additional useful code.
- The isolated Ghidra project, scripts, and generated inventory are in `/Users/cashm/.hermes/cache/scratch/cpro-re-analysis/`; they are temporary and are not part of the repository.

## Results

- Program memory spans `0x00000000..0x000256cf` (153,296 bytes), matching the candidate image length.
- In `0x1e000..0x25690`, Ghidra defined **0 function entry points**, **116 instruction units (232 bytes)**, and **576 defined data items**, including **188 strings**.
- The few decoded instruction islands occur among string/data regions. For example, the instruction at `0x1e044` decodes as a branch to `0x1d8c8`, while other apparent instructions occur inside text-bearing areas. Without corroborating control flow or an independently established code/data map, these must not be treated as evidence of executable tail functions.
- Several strings in the tail have references back into already recognized functions below `0x1e000`. The region therefore contains firmware data consumed by earlier code, not a clean additional executable module boundary.
- Useful strings include command names/descriptions (`start`, `resume`, `pause`, `force_stop`; HID keyboard `kscan_adc`), calibration/error messages, ADC/voltage diagnostics, devicetree node labels, and build identity `0.6.2-362dfdd`. They reinforce feature hypotheses but do not prove command acceptance or runtime behavior on their own.
- The existing source-matching report says its generated decompilation ends at `0x1dfff`; this pass does **not** extend the count of named or reconstructed functions. Progress remains governed by `tools/progress.py` (34/868 functions named at this checkout), not by raw instruction counts.

## Interpretation and limits

The high-value “tail” is predominantly string/configuration data with scattered code-shaped bytes, not a set of readily discoverable additional functions. Global Thumb context plus a successful auto-analysis did not yield a complete semantic code/data classification. Do not report 116 instructions as 232 bytes of understood implementation, and do not infer those strings' callers where Ghidra has no function boundary. Next productive steps are to follow data references from established lower-address code, inspect linker/section-layout clues in the full physical flash backup, and validate specific hypothesized command paths against instruction-level control flow. No live device commands or writes were performed for this analysis.
