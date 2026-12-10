# Round 65: matched-record binding selection

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Named `0x000173ee` as `select_binding_from_matched_record`. Coverage advances to **594/918 (64.71%)**, with **324** current catalog entries still unnamed.

## Evidence

The exact 38-byte Thumb range (`0x173ee–0x17413`) calls `advance_if_first_word_matches` at `0x81a4`. That helper compares the input's first word with a constant and returns null on mismatch or a pointer advanced by eight bytes on match. The caller returns `-134` for null. Otherwise, it loads record fields at offsets `0`, `+4`, `+8`, `+16`, and `+20`, forwards them along with the original third input to `select_and_apply_key_binding` at `0x9564`, and returns that helper's status.

The source search found no direct source caller for this wrapper, so the name is bounded to its raw observable match-and-forward behavior; no broader protocol meaning is asserted.

Combined validation is recorded in `docs/ROUNDS58-65-VALIDATION.md`.
