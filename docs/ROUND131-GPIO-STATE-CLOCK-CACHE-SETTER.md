# Round 131 — GPIO state setter and conditional clock-cache refresh

## Scope and provenance

- Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Raw analysis: binary mapped at `0x00000000`, Thumb mode; static/offline only.
- Catalog entry: `0x69b4`, 38 bytes, raw code extent `[0x69b4,0x69da)`.

## Raw behavior and boundary

The entry saves `r4`/`lr`, copies its sole live input from `r0` to `r4`, and loads the literal at `0x69dc`, which resolves little-endian to `0x00020518`. It calls the already-cataloged GPIO setter at `0x161d4` with the descriptor address in `r0` and the input in `r1`. The value held in `r4` is then stored as a byte through the literal at `0x69e0`, resolving to `0x20009978`.

If the input is zero, `CBZ r4` branches to the common return at `0x69d8`. For nonzero input, the entry calls `0x1d8ac`, a tail branch to `sys_clock_tick_get` at `0x14c58`; places `10` in `r2` and `0` in `r3`; calls the existing 64-bit arithmetic helper at `0x0a6c` with the tick value in `r0:r1` and divisor in `r2:r3`; then stores the returned `r0:r1` pair through the literal at `0x69e4`, resolving to `0x20003b08`. The adjacent getter at `0x69f4` reads that same cached pair.

The return at `0x69d8` is `pop {r4, pc}`. A NOP at `0x69da` is outside the function. The literal pool is `[0x69dc,0x69e8)`, with words `0x00020518`, `0x20009978`, and `0x20003b08`. The next independently cataloged entry begins at `0x69e8`; its six-byte getter extent ends at `0x69ee`, excluding its NOP and literal.

## Callers and ABI

A full-image Thumb disassembly found six direct `BL` sites and one direct tail branch to this entry. The callee reads only `r0` as its semantic argument; extra residual values in `r1`–`r3` do not form additional inputs. All callers discard or overwrite the incidental `r0` result:

| Site | Raw input setup / evidence | Return handling |
|---|---|---|
| `0x473a` | `r0 = 0` | `r0` is replaced before the sleep call. |
| `0x475a` | Selector `0x13` reaches `0x472c` from the halfword-table word at `0x43aa` (`0x01d4`; `TBH` PC base `0x4384`). The prologue saved incoming `r2` in `r5`; `0x472c` tests `r2 == 1`, and this path leaves `r5` unchanged, so `r0 = r5 = 1`. | `r0` is replaced with `20000` before the next call. |
| `0x57ca` | `r0 = 0` | `r0` is replaced with `1000`. Caller boundary is not newly claimed. |
| `0x6a2a` | `r0 = 0` | The following call setup replaces `r0` and `r1`. |
| `0x15eee` | `r0` is normalized to `0`/`1` from incoming `r1`. | Branches to code that sets `r0 = 0` before returning. |
| `0x1624a` | `r0 = 0` | `r0` is replaced with `1`. |
| `0x1627a` | Tail branch after the one-byte getter at `0x70a8` leaves its boolean result in `r0`. | The tail result returns to call site `0x6de2`; the next callee at `0x39b8` sets `r0 = 2` before using it. |

The source call sites now use one argument. At `0x16242`, the cached-byte temporary is modeled as `undefined1`, consistent with the getter's declared return and raw `CBNZ r0`; the spurious extraout-register arguments were removed. The function remains `void` in C because its incidental raw `r0` is not consumed by any enumerated caller.

## Change and remaining uncertainty

Renamed the existing source definition and manifest row to `set_gpio_dt_spec_0x20518_cache_state_and_refresh_clock_cache_on_nonzero`, and reconciled every source reference to the one-register ABI. This name identifies the descriptor by address only; the physical pin identity and runtime dispatch are not asserted. The extent census remains provisional: the latest sweep has 544 gaps and 29 overlaps. No device interaction, hardware write, firmware build, flash, reset, commit, or push was performed.
