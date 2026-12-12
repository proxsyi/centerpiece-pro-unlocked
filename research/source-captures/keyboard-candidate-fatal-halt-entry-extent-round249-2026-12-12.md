# Round 249 — candidate fatal-halt entry extent and ABI reconciliation

**Evidence class:** offline candidate-static raw-image reconstruction. The span is a working candidate bound, not proof of complete symbol ownership, installed-image identity, runtime execution, or hardware behavior.

## Pinned image and candidate span

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The candidate raw entry at `0x13974` occupies the proposed 48-byte interval `[0x13974,0x139a4)`, SHA-256 `768d404d7208d21c65c8c66d15a43f70264ead67cc1465b54db5a0e70def5489`. Its exact bytes are:

```text
38 b5 4f f0 20 03 ef f3 11 85 83 f3 12 88 bf f3 6f 8f
06 4b 9c 68 09 f0 5d fc 85 f3 11 88 bf f3 6f 8f 20 46
bd e8 38 40 f8 f7 a0 ba 10 7d 00 20
```

The next cataloged entry begins at `0x139a4` with bytes `17 4b 70 b5`. The corrected manifest row is `handle_fatal_error_halt_and_abort_thread`, size 48, status `raw-reconstructed`; the source body exposes the two incoming ABI words without claiming they are consumed.

## Bounded raw behavior

Forced-Thumb disassembly of `[0x13974,0x139a0)` gives the following relevant instructions:

| Address | Instruction | Bounded observation |
| --- | --- | --- |
| `0x13974` | `push {r3,r4,r5,lr}` | Saves working registers and return state. |
| `0x13976` | `mov.w r3,#32` | Prepares BASEPRI value `0x20`. |
| `0x1397a` | `mrs r5,BASEPRI` | Saves the incoming BASEPRI value. |
| `0x1397e` | `msr BASEPRI_MAX,r3` | Raises the mask using BASEPRI_MAX semantics. |
| `0x13982` | `isb sy` | Synchronization barrier. |
| `0x13986` | `ldr r3,[pc,#24]` | Resolves to literal at `0x139a0`. |
| `0x139a0` | little-endian word `0x20007d10` | Base address used for the following field load. |
| `0x13988` | `ldr r4,[r3,#8]` | Loads candidate current-thread value from `0x20007d18`. |
| `0x1398a` | `bl 0x1d248` | Calls `invoke_arch_system_halt_noreturn`. |
| `0x1398e` | `msr BASEPRI,r5` | Raw continuation bytes restore saved BASEPRI. |
| `0x13992` | `isb sy` | Raw continuation barrier. |
| `0x13996` | `mov r0,r4` | Prepares the loaded thread value for the tail target. |
| `0x13998` | `ldmia.w sp!,{r3,r4,r5,lr}` | Restores saved registers. |
| `0x1399c` | `b.w 0xbee0` | Raw tail transfer to the candidate thread-abort helper. |

The wrapper at `0x1d248` is six bytes (`08 b5 ff f7 f4 ff`): it saves registers and calls the already reconstructed halt path. That target masks BASEPRI and loops. Thus the instructions after `0x1398a` are present in the image and modeled for completeness, but they are not established as executed on the pinned nonreturning path. The source marks the continuation unreachable after `invoke_arch_system_halt_noreturn()`.

The word at `0xbf04` is also `0x20007d10`; candidate helper `0xbee0` loads through that base at offset 8 and compares the result with incoming `r0`. This corroborates the local pointer relationship, not runtime SRAM contents or execution.

## Transfer and wrapper reconciliation

A whole-image forced-Thumb disassembly reproduces these transfer sites:

- `B.W 0x13974` at `0x18008` and `0x18010`.
- `BL 0x18008` at `0xbdae`; `B.W 0x18008` at `0x18020`.
- `BL 0x1800c` at `0xbff6`.
- `BL 0x1d248` at `0x1398a`.
- `B.W 0xbee0` at `0x1399c`; a separate `BL 0xbee0` decoding appears at `0x9f1a`.

These are decoded candidate transfer sites, not proof that every containing range is reachable or a complete direct/indirect caller census.

The raw helper at `[0x1800c,0x18014)` performs `mov r1,r0; ldr r0,[r0,#0]; b.w 0x13974`. Its source model now returns the target's `r0` flow. The four-byte thunk at `0x18008` forwards two ABI words unchanged. The wrapper at `[0x1801c,0x18024)` sets `r1=0`, `r0=1`, then branches to `0x18008`; source and manifest names/statuses match the raw transfers.

At SVC entry `0xbfdc`, the raw caller selects MSP or PSP and calls `0x1800c`; the epilogue at `0xbff4`–`0xbffa` is `push {r0,lr}; bl 0x1800c; pop {r0,pc}`. Accordingly, the source returns the saved incoming stack pointer (`iVar1`), not the helper's returned value.

## Source return-model caveat

The `int` return types on the fatal-entry and forwarding-wrapper source models,
and `return z_impl_k_thread_abort(current_thread)`, are reconstruction
abstractions that preserve the raw `r0`/tail-transfer flow if the preceding
halt call were to return. They are not recovered C signatures and do not prove
that the abort helper returns. The pinned halt path loops forever, so execution
of the following restoration and tail-transfer bytes is not established.

## Superseded extent and dispatcher-call note

Rounds 246–248 recorded a 238-byte manifest span `[0x13974,0x13a62)`. Round 249 supersedes that measurement with the 48-byte candidate interval above. The dispatcher-call decodings at `0x13a12`/`0x13a1c` lie outside `[0x13974,0x139a4)` and after the raw tail branch at `0x1399c`; they are not attributed to `0x13974`. Candidate entry `0x13a08` retains its separate Round 246/247 evidence and has not been added to source/manifest here.

The proposed `[0x13974,0x139a4)` boundary follows the bounded raw span and next cataloged entry. It remains a candidate extent and does not prove that no shared tail, alternate entry, or other ownership boundary exists.

## Regression and verification

Image-pinned test: `tests/test_fatal_halt_entry_extent_round249.py`. Related updated tests: `tests/test_halt_wrapper_round141.py`, `tests/test_lpadc_range_dispatcher_thread_entry_round246.py`, and `tests/test_manifest_named_definition_sync.py`.

- Focused Round 249 and related regressions: **15 passed**.
- Final serial Python suite: **386 passed, 0 failed**.
- `tools/progress.py`: **1,033/1,033** named definitions; **15/38** historically live-confirmed commands; **259,584/262,144** readable flash bytes; **0/10** write-class operations. `tools/treemap.py`: **21 modules**.
- No Rust inputs changed; Round 238 remains the latest `kb-core`/clippy/Cortex-M33 ELF gate.
- No USB/HID access, reset, device write, erase, flash, or parity operation occurred. Separate approval remains required before any device write or flash.
