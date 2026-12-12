# Candidate DMA dynamic-context record guard and slot bound — Round 212 (2026-12-11)

## Scope and evidence boundary

This is a bounded, offline characterization of the candidate `dma_mcux_lpc_configure` entry and a candidate object/context record. It traces conditional register flow and immutable image bytes only. It does not prove the function is called, that the object is passed at runtime, that the record is used, or that any DMA/INPUTMUX route executes on hardware.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Candidate object and its pointed-to record

The object words at `0x1e218` include `+4 = 0x000223d8` and `+8 = 0x000223ec`. At `0x223d8`, the candidate-static words are:

| Offset | Word / byte | Candidate-static observation |
|---|---:|---|
| `+0` | `0x40082000` | DMA0 base value |
| `+4` | `0x00000000` | First dynamic mux configuration field is zero in the image |
| `+8` | `0x00000000` | Second dynamic mux configuration field is zero in the image |
| `+12` | `0x00000017` | The byte at `+13`, used as the slot-count bound, is zero |

The API table at `0x223ec` begins with Thumb-tagged words `0x0000dae5` (`0xdae4` after clearing bit 0), `0x0000da4d`, `0x00018d8f`, and `0x00018d0f`. This establishes candidate pointer/table contents, not ownership or dispatch. The exact object-to-record/table relations and values are pinned by `tests/test_dma_dynamic_context_record_round212.py`.

## Conditional configure-path dataflow

Within the manifest extent `[0xdae4,0xde9c)`, the branch at `0xdc02` conditionally reaches `0xdc7a`. On that path the code checks the context words at `r3+4` and `r3+8`; a zero at either guard branches to cleanup at `0xdc9a`, sets `r0` to `0xfffffffa` (`-6`) at `0xdca4`, and skips both packed-writer calls at `0xdd52` and `0xdd64`.

Consequently, **if** this entry were invoked with `param1 = 0x1e218` and `r3` resolved to its candidate context pointer `0x223d8`, its zero `+4` field would select the error path before either dynamic mux write. The data/table pointers alone do not establish that call or argument mapping.

On the conditional path that passes those nonzero guards, raw code sets `r1 = 0` at `0xdbec`; the path from there to the `0xdc02` branch does not write `r1`. If that branch is taken, `0xdc82` copies `r1` to slot counter `sl`, so the initial slot is zero. The scan loads the byte count from context `+13`, compares `sl` against it, and enters the scan loop only while `sl < count`. The continuation increments `sl` by one and returns to that count check. The first packed-writer call receives `sl` in `r1` at `0xdd4c`, so on a path reaching `0xdd52`, the slot index is within the checked range `[0,count-1]`; its actual value depends on the dynamic match/empty-slot path and record values. A zero count prevents entry to the scan loop.

The second packed-writer call's index still derives from the runtime field at `param3+2`, and its encoded operand combines a context field with `sl`. Effective destination registers and runtime field contents remain unresolved. The shared helper's 20-bit payload mask continues to establish only that these calls through it cannot set payload bit 21; it does not complete the ADC0 FIFO0 request-enable audit.

## Caller/reachability limits

The pinned forced-Thumb whole-image scan produced no direct `BL` decoding to `0xdae4`. The image contains the Thumb-tagged table entry above, so indirect dispatch remains possible; absence of a direct `BL` does not rule it out. Previously recognized direct callers of generic dispatcher `0x1858` use a different object/table, not `0x1e218`. No complete indirect-call or runtime path to this configure entry has been established.

## Verification record (2026-12-11)

- Focused `python3 -m unittest tests.test_dma_dynamic_context_record_round212 -v`: **4 passed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**; `python3 tools/treemap.py`: **21 modules**. These are bookkeeping metrics only.
- Full `python3 -m unittest discover -s tests`: **312 passed, 0 failed**.
- No Rust source/build input changed; Rust checks were not rerun this round. Previous Rust verification remains the Round 211 checkpoint, not a new Round 212 result.
- No device access, report, reset, write, erase, flash, or parity test occurred. No staging, commit, or push occurred.
