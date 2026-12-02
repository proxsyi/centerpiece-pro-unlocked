# Reproducible Ghidra range inventory

These scripts support bounded, offline inspection of the Centerpiece Pro keyboard MCU image or the local-only readable flash backup. They do not communicate with the keyboard.

## Assumptions

- Ghidra 12.1.4 was used for the recorded inventories; `ARM:LE:32:Cortex` and image base `0x00000000` were selected.
- `SetThumbContext.java` sets `TMode=1` over the whole imported memory range. This is an analysis assumption, not proof that every byte is Thumb code.
- `InventoryRange.java` reports defined functions, instructions, data items, strings and references to strings in a caller-selected inclusive address range. A zero-function/zero-instruction result does not prove the range contains no executable code.
- The raw flash backup is user-specific and intentionally excluded from this repository. Use a locally acquired, authorized copy and keep it outside Git.

## Example

From the repository root, set `GHIDRA_INSTALL_DIR` to the Ghidra installation and `INPUT` to the local image. Create a fresh project path outside this repository; omit `-noanalysis` when importing a new file.

```sh
export GHIDRA_INSTALL_DIR=/path/to/ghidra_12.1.4_PUBLIC
"$GHIDRA_INSTALL_DIR/support/analyzeHeadless" /path/to/ghidra-project CproAnalysis \
  -import "$INPUT" -loader BinaryLoader -loader-baseAddr 0x0 \
  -processor ARM:LE:32:Cortex \
  -scriptPath "$PWD/tools/ghidra" \
  -preScript SetThumbContext.java \
  -postScript InventoryRange.java 0x256d0 0x3f5ff /path/to/range-inventory.txt
```

For a previously imported project/program, use `-process <program-name> -noanalysis` in place of the import options. Always choose an output path outside the repository unless it is a reviewed evidence report. Record the input hash, exact range, Ghidra version, language, load base, context assumptions, and whether automatic analysis ran.

## Local verification

On 2026-12-02, both checked-in scripts were run with Ghidra 12.1.4 against the local-only 259,584-byte flash backup, imported at base `0x00000000` as `ARM:LE:32:Cortex`; automatic analysis ran after `SetThumbContext.java` set `TMode=1`. `InventoryRange.java` reported 0 functions, 0 instruction units, 1,135 defined data items, and 1,005 strings for `0x256d0..0x3f5ff`. This is a bounded inventory result, not proof the range contains no executable code. The backup and generated analysis files remain outside the public repository. `tools/verify_flash_evidence.py` separately checks the local backup's hashes, record marker/CRC, documented string offsets, and retained live-response byte match.
