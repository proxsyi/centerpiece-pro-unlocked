# Round 220 — LPADC record startup-range reconciliation

**Evidence class:** candidate-static raw-image and interval analysis. No live SRAM capture, complete writer census, or hardware parity is claimed.

## Image and startup paths

All offsets refer to `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The pinned reset vector reaches startup at `0xc040`; the existing Round 206 characterization pins startup calls to zero-region routine `0x13a3c` and initialized-data copy routine `0x149d8`. The code in `[0x13a3c,0x13a4c)` is:

| Address | Bytes | Candidate instruction |
|---|---|---|
| `0x13a3c` | `b5 08` | `push {r3, lr}` |
| `0x13a3e` | `48 03` | `ldr r0, [pc, #12]` → pool `0x13a4c` |
| `0x13a40` | `4a 03` | `ldr r2, [pc, #12]` → pool `0x13a50` |
| `0x13a42` | `21 00` | `movs r1, #0` |
| `0x13a44` | `1a 12` | `subs r2, r2, r0` |
| `0x13a46` | `f0 09 fc 02` | `bl 0x1d24e` |
| `0x13a4a` | `bd 08` | `pop {r3, pc}` |

The pool words are little-endian `0x20001a00` at `0x13a4c` and `0x20009c94` at `0x13a50`. Thunk `0x1d24e` tail-branches to byte-fill helper `0x1ded6`. Thus, conditionally on startup reaching this path, its candidate zero-fill destination is `[0x20001a00, 0x20009c94)`; this is distinct from the initialized-data copy path.

The copy path loads destination interval `[0x20000000,0x20001900)` and image source `0x23c3c`. Four consecutive 36-byte candidate LPADC records occupy `[0x20000990,0x20000a20)`, so they fall within the data-copy interval and entirely below the zero-fill interval's start. The zero-fill interval therefore does **not** initialize or clear these records. It must not be confused with the separate PINTSEL table at `0x20009c1a`, which is inside `[0x20001a00,0x20009c94)`.

Round 206 pins the four copied 36-byte templates and their `+4` words `0, 2, 3, 0`. These are candidate reset-copy template values only, not guaranteed live values: later computed/indirect writers, runtime reachability, and physical ADC-channel mapping remain unresolved.

## Regression and limits

`tests/test_lpadc_record_initial_values_round206.py` now also pins the zero-fill routine's PC-relative literal loads, helper transfer, exact zero/copy intervals, and disjointness of each LPADC record from the zero-fill interval. The existing `tests/test_pintsel_inputmux_round199.py` separately characterizes the selector-64 PINTSEL startup-zero case.

Verification: focused Round 206 module **4/4**; full Python suite **333/333**. Rust/build inputs unchanged; no Rust gates were rerun. No hardware/device access, reset, write, erase, flash, or parity operation. No staging, commit, or push.
