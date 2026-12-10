# Round 36 — Configuration Entry Lookup

## Result

Renamed `FUN_0001931e` to `find_config_entry_by_tag` as a local behavioral label. It is not an attribution to a vendor or upstream library.

## Raw function evidence

The firmware entry is at `0x0001931e`, reported size 38 bytes, in zero-linked Thumb mode. Its bytes are:

```text
30b5036813600579046804ebc504a34202d36ff0010030bd5c798c4201d00833f0e70020f7e7
```

The raw instructions load a base pointer from `[r0]`, read the entry count as a byte at `[r0 + 4]`, and compute the end as `base + count * 8`. For each 8-byte record, the function compares the byte at record offset `+5` with `r1`. It writes each candidate record pointer through `r2`, returns zero on a match, and returns `-2` on exhaustion; on exhaustion the output pointer is the one-past-end address.

## Caller and ABI evidence

A whole-`src/` search found two callers:

- `mcux_sctimer_pwm_init` at `0x000193c6` passes the config-list pointer in `r0`, selector `0` in `r1`, and a stack output pointer in `r2`.
- `mcux_flexcomm_init` at `0x00019916` passes its config-list pointer in `r0`, selector `0` in `r1`, and a stack output pointer in `r2`.

The raw call-site disassembly confirms the same three-register ABI at both calls. Ghidra's first caller pseudocode includes two additional stale-register expressions after the third argument; they are preserved unchanged rather than treated as actual arguments. Both callers use the returned status and, on success, consume the output record pointer. The matching record's first word and byte `+4` are then passed to a separate setup helper.

## Limits

The tag field's higher-level enum semantics are not established. The name describes the verified byte-`+5` lookup and config context only; it does not assert an upstream symbol or prove the surrounding driver version. Static/offline analysis only; no build or device action.
