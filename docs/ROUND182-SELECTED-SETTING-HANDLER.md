# Round 182 — selected-setting handler

## Result

Catalogued `0x7630` as `handle_selected_setting_exact_name_match`, with a 60-byte extent `[0x7630, 0x766c)`. The handler compares the supplied settings name against the literal `"selected"`, rejects a parsed slash suffix, requires mode `1` (otherwise returns `-22`), invokes the supplied callback with `(param_4, 0x20001218, 1)`, and, only for a positive callback result, passes the byte at `0x20001218` to `0x760c` and returns that result.

## Evidence and limits

Raw Thumb disassembly confirms the boundaries, literal use, callback arguments, and conditional call. The Thumb-tagged word at image offset `0x1e6b0` references this entry; this is pointer-reference evidence only, not proof of registration or runtime dispatch. No device interaction or firmware execution occurred.

The source model passes the address of its local suffix-output pointer to `settings_name_steq`; this matches the raw stack address passed in `r2`. A test-first regression test caught an initial incorrect null-pointer argument model and now guards the corrected ABI.

## Follow-up — Round 186

The handoff target at `0x760c` is now catalogued as `initialize_global_state_if_argument_is_zero` (32 bytes). Raw caller setup confirms the byte at `0x20001218` is passed and the returned status is propagated. A second raw call at `0x7cd2` remains in an uncatalogued caller interval; see `docs/ROUND186-ZERO-SELECTOR-INITIALIZER.md` for the boundary and limits.

Round 187 traced the initialized pointer path through `0x758c` and its bounded index-sequence helper at `0x168ca`. The separate `0x7cd2` caller remains unresolved.

Round 189 resolved the `0x7cd2` caller as an internal call inside the newly bounded `0x7ca0` entry, `build_selected_setting_status_record_and_emit_telemetry`.

## Verification

- Focused Round 182 tests: 5/5 passed.
- Full suite: 184/184 passed.
- Official coverage: 781/1003 (77.87%).
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- `git diff --check`: clean.
- Hardware metrics unchanged; static/offline analysis only. No build, flash/reset, commit, push, or deployment.

The function census remains provisional; source/manifest reconciliation alone does not establish that all raw function extents have been found.
