# Candidate literal-base follow-up — Round 216 (2026-12-11)

## Question and scope

Round 215 left literal-base arithmetic and helper-mediated writers open. A bounded whole-image forced-Thumb screen found a candidate path at `0xd1c8`–`0xd1ec` that passes base `0x40004000` to helper `0x10384`. This follow-up checks that call and the helper body only; it is not a complete MMIO-writer census and does not establish runtime reachability.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` (verified by the regression test).

## Raw instruction evidence

Whole-image forced-Thumb scan, pinned in the regression test, found exactly two direct transfers to `0x10384`: `BL` at `0xd1ac` and tail `B.W` at `0xd1ec`. They are both in the bounded candidate path around `0xd140`. The ordinary call at `0xd1ac` has `r0=0x40004000`, `r1=r4`, `r2=r6`, `r3=0`; the tail-call path at `0xd1ec` also sets `r0=0x40004000`, with index/value operands prepared from the separate table-derived record pointer. These are direct static-transfer decodings only; they do not cover computed or indirect dispatch.

The bounded helper body `[0x10384,0x103c6)` compares `r0` to `0x40004000` and performs base-relative accesses at offsets 0, 8, 12, 20, 24, 28, and 32 on the relevant control-flow paths; the matching loads/stores and their instruction bytes are pinned by `tests/test_dma_syscon_indexed_table_round216.py`. It also writes through a separately loaded table pointer. This specific helper path therefore does not access `r0+0x770` (`INPUTMUX+0x748`) when called with the observed SYSCON base.

## Limits and next work

This rules out only the inspected helper body/call path as an `INPUTMUX+0x748` writer. Other callers, computed bases, aliasing, other helpers, indirect paths, alternate instruction boundaries and runtime setup remain unreviewed. Effective ADC0 FIFO0 request-enable routing remains unresolved. No behavior was copied into Rust.

Focused characterization: `python3 -m unittest tests.test_dma_syscon_indexed_table_round216 -v` — **4 tests passed**, including a full forced-Thumb transfer scan that finds exactly `BL 0xd1ac` and tail `B.W 0xd1ec` to this helper. Full `python3 -m unittest discover -s tests`: **324 passed, 0 failed**. `git diff --check` and `git diff --cached --check` passed. No Rust/build inputs changed; prior Round 215 Rust verification remains the latest checkpoint. No device/HID operation, reset, write, erase, flash or parity test occurred. Mixed staged/unstaged/untracked work was preserved; no staging, commit or push.
