# Round 161 — `r0` pass-through leaf at `0x17ba8`

## Reconstructed behavior

The exact extent is `[0x17ba8,0x17baa)`. Raw bytes `70 47` decode to `BX LR`; the leaf performs no access and returns incoming `r0` unchanged. The next independently cataloged function, `storage_device_read`, starts at `0x17baa`; its initial instructions compare `r1` and save `{r4,r5}`, supporting the two-byte boundary.

The source and manifest name the entry `pass_through_r0_at_0x17ba8`, modeled as `uint pass_through_r0_at_0x17ba8(uint incoming_r0) { return incoming_r0; }`.

## Caller and return-flow evidence

A full-image direct-`BL` scan found nine calls: `0x36b8`, `0x39de`, `0x3af0`, `0x3b14`, `0x3b7e`, `0x3b9e`, `0x3bfe`, `0x4ffe`, and `0x18620`.

Three calls lie in existing cataloged functions: `settings_registry_id2_read_verify` (`0x39de`), `settings_registry_id2_clear_on_erase_fail` (`0x3bfe`), and `littlefs_unmount` (`0x18620`). Raw setup loads the caller's object pointer in `r0` at each site. The return is not used: the settings-verification path branches based on the earlier storage-read status in saved `r4`; the erase path sets `r0=0` before returning; and the unmount path uses no return from the call before storing zero to the field at `+0xec`.

Six call sites are in two previously uncataloged but locally bounded callers. The entry `[0x368c,0x36d4)` saves a two-word stack record, uses `r0` for the object address, then tests earlier status from `r4`; the pass-through value is ignored. The storage routine `[0x3a60,0x3bc8)` preserves `r8` and other callee-saved registers, reserves `0x564` stack bytes, and has four calls to the leaf. Each live `r0` is an object pointer and is either superseded by a later `r0` load or not read as the return; other return/error decisions use separately saved `r4` and outputs from other calls. Its local extent ends in a branch at `0x3bc2`, with the next routine's prologue at `0x3bcc`; no source/manifest entry is added for this enclosing function. The remaining site at `0x4ffe` is within `[0x4fd4,0x5008)`: it loads a pointer into `r0`, calls the leaf, then immediately sets `r0=0` before epilogue. The full function boundary is not independently cataloged here.

These observations establish raw direct-call and register-flow facts only. They do not establish runtime reachability or a higher-level role for the leaf.

## Validation and limits

- Round 161 focused regression tests: 5/5; full suite: 89/89.
- Generated progress: 731/980 (74.59%), 249 unnamed; four additional names reach the provisional 735 threshold. Strict non-placeholder count: 717/980, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 980 manifest rows with 980 headers across 21 files (31 read pages): zero unreadable files, duplicate addresses, missing/extra records, name/size mismatches, or per-file source-order errors; manifest address order is correct. Adjacent-extent sweep remains provisional: 544 gaps, 28 overlaps, 33,542 gap bytes.
- Treemap generated for 21 modules; `git diff --check` expected clean at verification. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The raw function census and denominator remain provisional.
