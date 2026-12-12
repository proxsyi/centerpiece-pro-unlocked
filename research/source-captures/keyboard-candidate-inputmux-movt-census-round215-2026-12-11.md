# Candidate MOVT census for INPUTMUX writer audit — Round 215 (2026-12-11)

## Scope and evidence boundary

This is a narrow candidate-static screen for one way to synthesize an absolute MMIO address: a Thumb `MOVW`/`MOVT` pair. It does not establish a complete writer census, caller reachability, runtime execution, or effective ADC request routing. Forced-Thumb whole-image disassembly can decode data as instructions; even a zero-hit result only describes that listing.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Procedure and observation

The scan used GNU `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0` over the complete image and counted decoded instruction mnemonics. The pinned listing contains 58,333 parsed instruction lines, including 158 `movw` decodings and zero `movt` decodings. The regression test repeats this scan and pins the image hash and counts.

Since a `MOVW`/`MOVT` construction of a 32-bit address requires a `MOVT` halfword, this listing contains no decoded absolute-address construction of that specific form. The earlier exact-literal scan likewise found no exact words `0x40006740`, `0x40006744`, or `0x40006748`.

## Limits and next work

This does **not** exclude computed address formation using literal-loaded bases plus arithmetic, other instruction sequences, aliasing, indirect calls, or instruction-boundary errors in forced-Thumb decoding. It also does not prove that any candidate function executes. Effective `INPUTMUX+0x748`/bit-21 writes and the ADC0 FIFO0 request route remain unresolved. Do not translate this negative scan into Rust hardware behavior.

Added `tests/test_dma_mmio_movt_scan_round215.py`; focused characterization passed 1/1. No production source, manifest, Rust input, or candidate firmware bytes changed. No device/HID operation, reset, write, erase, flash, or parity test occurred. Existing mixed staged/unstaged/untracked work was preserved; no staging, commit, or push.
