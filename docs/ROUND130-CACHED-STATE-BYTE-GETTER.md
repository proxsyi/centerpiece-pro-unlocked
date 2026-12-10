# Round 130 — Cached state-byte getter

## Scope

Static/offline analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` only (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No device interaction or firmware execution.

## Entry and boundary

Added the previously uncataloged Thumb entry at `0x69e8` as `read_byte_from_0x20009978`. Its code extent is exactly six bytes, `[0x69e8,0x69ee)`:

- `0x69e8`: `ldr r3, [pc, #4]`, resolving to the literal word at `0x69f0`.
- `0x69ea`: `ldrb r0, [r3]`.
- `0x69ec`: `bx lr`.

The literal at `0x69f0` is the little-endian word `0x20009978`. Thus the function returns the zero-extended byte read from that address in `r0`; it reads no argument registers. The NOP at `0x69ee` and the literal `[0x69f0,0x69f4)` are outside the six-byte function. The next cataloged function starts at `0x69f4`.

The preceding cataloged entry at `0x69b4` returns at `0x69d8`; `0x69da` is alignment padding, and the pool `[0x69dc,0x69e8)` contains words `0x00020518`, `0x20009978`, and `0x20003b08`. The getter starts immediately after this pool. This supports a separate entry rather than extending the `0x69b4` body through its intervening data.

## Caller evidence

A full raw-image Thumb disassembly found a direct `BL 0x69e8` at `0x5c34`. The instruction is in the switch-handler region associated with the `TBB` at `0x5bda`. At `0x5c38`, control branches to the shared path at `0x5bce`, where `strh r0, [r5]` consumes the getter's returned byte as a halfword. The containing caller code is outside the current function catalog; this note does not assign its entry boundary or claim runtime dispatch beyond the observed direct call instruction.

## Progress and limits

After adding this verified entry, the generated catalog reports 694/975 named (71.18%), 281 unnamed; 732 names are required for 75% at the provisional denominator, leaving 38. The adjacent-extent comparison reports 544 uncovered intervals and 29 overlaps. The census remains provisional; source/manifest agreement does not establish raw-image completeness. No hardware operations, firmware build, flash, reset, commit, or push were performed.
