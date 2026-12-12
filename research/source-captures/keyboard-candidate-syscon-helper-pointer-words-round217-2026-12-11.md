# Round 217: exact helper-entry word screen (2026-12-11)

## Scope

Continue the bounded offline audit of candidate helper `0x10384`, used by the
Round 216 paths at `0xd1ac` and `0xd1ec`. This is a byte-exact occurrence scan
for two potential absolute 32-bit words: the even helper address `0x00010384`
and the Thumb-tagged entry `0x00010385`.

## Pinned input and method

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Search method: locate each little-endian four-byte sequence across the full
  candidate byte array, including unaligned offsets.
- Regression test: `tests/test_dma_syscon_helper_pointer_words_round217.py`

## Observation

The exact little-endian words `84 03 01 00` (`0x00010384`) and `85 03 01 00`
(`0x00010385`) each occur zero times in the pinned candidate. Round 216's
forced-Thumb listing separately decoded exactly two direct transfers to
`0x10384`: `BL` at `0xd1ac` and tail `B.W` at `0xd1ec`.

## Limits

This only screens literal storage of those exact 32-bit words. It does not
exclude relative offsets, split/combined constants, arithmetic construction,
register-indirect dispatch, a pointer computed at runtime, alternate helper
entries, other helper functions, or misclassified instruction boundaries. It
does not prove candidate code reachability, execution, effective MMIO
addresses, or ADC/DMA routing. No board wiring or physical behavior is inferred.

## Verification and safety

- `python3 -m unittest tests.test_dma_syscon_helper_pointer_words_round217 -v`:
  **1 passed**.
- Candidate bytes were read only. No HID/device access, reset, write, erase,
  flash, or parity operation occurred.
- The mixed staged/unstaged/untracked worktree was preserved; no staging,
  commit, or push.
