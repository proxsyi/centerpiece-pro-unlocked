# Candidate DMA API-table dispatch argument trace — Round 258 (2026-12-12)

## Scope and evidence boundary

This is a bounded ABI/dataflow cross-check between candidate dispatcher `0x1858`, DMA API-table entries at `0x223ec`, transfer candidate `0x0da4c`, and configure candidate `0x0dae4`. It is not proof that any of these calls executes on hardware, that `0x1858` receives DMA object `0x1e218`, or that a candidate API call is valid.

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`; raw address base 0, Thumb decoding.

## Pinned extents and table words

| Entry | Manifest extent | Size | Raw-span SHA-256 |
|---|---:|---:|---|
| Dispatcher `0x1858` | `[0x1858,0x18e8)` | 144 | `715fd5820b7c1c587603233edde0eacb562d31d048fbf68b10d304386983c1b1` |
| Transfer candidate `0x0da4c` | `[0x0da4c,0x0dada)` | 142 | `2ed24782bb82f3137b7ccdea6819962b6f0e138f4e5f099386abc5af0810bc97` |
| Configure candidate `0x0dae4` | `[0x0dae4,0x0de9c)` | 952 | `a5adc78033bb183e8bdaeb0a08f8806cead9a204df586f026ce618fadea16f90` |

The DMA object word at `0x1e220` points to API table `0x223ec`. Table word `0x223ec` is Thumb entry `0xdae5` (code at `0xdae4`); word `0x223f0` is Thumb entry `0xda4d` (code at `0xda4c`). These are table-membership observations only.

## Bounded dispatcher argument setup

At `0x1858`, the dispatcher saves incoming `r0` in `r5`, incoming `r1` at `[sp,#12]`, incoming `r2` in `r7`, and incoming `r3` in `r6` after its prologue. On the first indirect operation:

- `0x1866` loads the table pointer from `[r0,#8]`;
- `0x1868` puts local address `sp+16` in `r2`;
- `0x186a` loads table slot `+4` into `r3`;
- `0x186c` calls through `r3` with `BLX`.

No store to outgoing `[sp]` occurs before this first call. Candidate function `0xda4c` reads its fifth stack argument at `[sp,#72]` after its own 32-byte register save and 40-byte local allocation. Therefore the first call's fifth-argument value is not established by the bounded dispatcher setup. The callee also receives `r3` holding the indirect target value because the dispatcher uses `r3` for the slot-`+4` target; the original incoming `r3` is saved but not restored before this call. Candidate `0xda4c` copies entry `r3` to `r5` and entry `r2` to `r6`. This register overlap is recorded as raw setup, not interpreted as a valid DMA transfer configuration.

On the later slot-0 operation, `0x18ce` loads table word 0 into `r4`; `0x18d0` reloads `r2` and `r1` from `[sp,#8]`; `0x18d4` calls through `r4`. The value reloaded into `r2` is the earlier arithmetic result stored at `0x189a`, not a value whose provenance is shown as a configuration-object pointer in this bounded function. The `0xdae4` entry copies `r2` to `r5` and dereferences that base at offsets `+6` and `+0x10` (`0xdafe`/`0xdb00`). This establishes a pointer-consuming callee contract and an unresolved caller-value contract; it does not prove the computed value is invalid or that the path is reached.

## Callers and conclusion

Round 213's whole-image forced-Thumb scan still finds exactly two direct `BL 0x1858` decodings, at `0x19274` and `0x192b4`, inside the two cataloged PWM methods. Their immediate `r0` values are array-derived. Rounds 234/235 bound one manager example to PWM child `0x1e5d8` and table `0x22518`, not DMA table `0x223ec`. These findings do not exclude other computed or indirect routes.

The present evidence proves table entries and candidate argument setup, but not a valid path from object `0x1e218` through dispatcher `0x1858` to configure entry `0x0dae4`. Keep DMA API invocation unresolved; do not infer a Rust DMA configuration or hardware route from table membership. Continue the separate ADC0 FIFO0 request-enable writer audit and the bounded object/caller provenance audit.

## Verification record (2026-12-12)

- Focused `python3 -m unittest tests.test_dma_api_dispatch_abi_round258 -v`: **2 passed**.
- Final serial `python3 -m unittest discover -s tests`: **413 tests run, 0 failed**.
- `cargo test --offline -p kb-core`: **121 passed, 0 failed** (95 unit, 26 integration); `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. Artifact is ARM EABI5 / `armv8-m.main`, entry `0x7c1`; `.text=7868`, `.data=4`, `.bss=8`. This is a build/static-artifact check, not complete flashable firmware or device parity.
- No Rust inputs changed. This round characterizes candidate-static instructions only.
- No USB/HID access, reset, write, erase, flash, or parity operation occurred. Separate approval remains required before device write or flash.
