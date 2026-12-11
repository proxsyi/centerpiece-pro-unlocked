# Candidate PINTSEL table startup-zero cross-check

Date: 2026-12-11

## Scope and evidence status

Offline, candidate-static analysis only. Artifact: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The candidate matches the readable flash prefix, but that does not establish that its reset path executed or that this behavior was observed live. No device connection, reset, write, erase, programming, or flash occurred.

This note follows the table range audit in `keyboard-firmware/BUILD-LOG.md` and `docs/KNOWN-UNKNOWNS.md`. It tests whether the selector-64 byte immediately beyond the table's 64-byte `0xff` fill is covered by candidate reset-time initialization.

## Raw reset/startup path

The little-endian word at image offset `0x4` is `0x0000be8d`, a Thumb reset vector to `0xbe8c`. The bounded disassembly at `0xbe8c` contains a direct `BL` at `0xbeb2` to `0xc040`. At `0xc040`, two consecutive direct calls are observed:

- `0xc082` calls `zero_ram_region` at `0x13a3c`.
- `0xc086` calls `z_data_copy` at `0x149d8`.

The `0x13a3c` raw body loads its start and end bounds from literal-pool words at `0x13a4c` and `0x13a50`, sets fill value zero, computes `end - start`, and calls the four-byte thunk at `0x1d24e`. That thunk branches to the byte-fill helper at `0x1ded6`. The literal words decode little-endian as:

| Pool address | Value | Use |
|---|---:|---|
| `0x13a4c` | `0x20001a00` | zero-fill start |
| `0x13a50` | `0x20009c94` | exclusive zero-fill end |
| `0xd108` | `0x20009c1a` | PINTSEL mapping table base |

Therefore the candidate reset-startup routine clears `[0x20001a00, 0x20009c94)`. Both the mapping-table base `0x20009c1a` and selector-64 address `0x20009c5a` are inside that interval. This supports a bounded static conclusion: if this candidate reset path executes, the byte just beyond the later observed 64-byte `0xff` fill is initially set to zero by startup. It is not correct to describe that byte as untouched by initialization on this candidate startup path.

For contrast, the first copy in `z_data_copy` loads destination bounds from `0x149f4` and `0x149f8`, and source from `0x149fc`; those words are `0x20000000`, `0x20001900`, and `0x00023c3c`, respectively. Its destination interval `[0x20000000, 0x20001900)` does not include the PINTSEL table. The zero-fill routine, not this data-copy interval, is the startup operation that covers the table and selector-64 byte.

## Updated interpretation and remaining unknowns

The prior candidate path audit showed that call `0xd100` fills `[0x20009c1a, 0x20009c5a)` with `0xff`, while three indexed paths accept selector 64 and read `0x20009c5a`; one of those paths tests the byte against `0xff` before use. The reset-startup evidence now explains how that address can have a defined initial value despite lying beyond this particular fill: zero-fill covers it first, conditional on execution of the candidate reset path.

This does not establish whether selector 64 is intentional, whether a later writer changes the byte, whether any indexed path executes, or whether these candidate instructions run on the physical unit. It does not prove a firmware defect or physical pin mapping. The fill-call boundary, complete writer/alias census, existing-map slot invariant, runtime behavior, and device parity remain unresolved.

## Verification

Address-anchored assertions are in `tests/test_pintsel_inputmux_round199.py` and pin the reset vector/call chain, startup calls, zero-fill literals and helper thunk, table address, selector-64 interval inclusion, and data-copy literal/range. Tests are characterization of candidate bytes, not target behavior. The exact focused/full-suite results and host/target build status are recorded in `keyboard-firmware/BUILD-LOG.md`.
