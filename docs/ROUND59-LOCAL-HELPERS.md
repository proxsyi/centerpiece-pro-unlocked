# Round 59: record-storage operation helpers

**Date:** 2026-12-06  
**Scope:** Offline static analysis of the pinned firmware image. No device interaction, firmware build, flash, reset, commit, or push.

## Result

Seven record/storage helpers received local behavior names. Each exact manifest range was disassembled in Thumb mode from the raw firmware. The four short field-write routines were independently inspected instruction by instruction; the dispatch and restore routines were cross-checked against their operation cases and callers in source. Coverage after this round is **574/918 (62.53%)**; **344** current catalog entries remain unnamed.

## Names and evidence

- `0x00004b10` — `format_key_and_write_72_byte_record_slice` (42 bytes): formats a key, computes a record address using stride `0xfb` plus offset `0x20`, and writes `0x48` bytes through the storage dispatcher. Raw Thumb: `0x4b10–0x4b39`.
- `0x00004b44` — `write_two_72_byte_record_fields` (78 bytes): copies 72 bytes from the first record field and 72 bytes from the next field into a 144-byte staging buffer, then writes the buffer. Raw Thumb: `0x4b44–0x4b91`.
- `0x00004b9c` — `write_record_variable_length_field` (50 bytes): formats a key, gets the field length, adds one, and writes that many bytes from the record. Raw Thumb: `0x4b9c–0x4bcd`.
- `0x00004f8c` — `write_record_metadata_bytes` (64 bytes): formats a key, copies record bytes at offsets `0xf8–0xfa`, and writes three bytes. Raw Thumb: `0x4f8c–0x4fcb`.
- `0x0000508c` — `dispatch_record_storage_operation` (152 bytes): switches on operation values 0–8 to record writes, indexed actions, or settings save; brackets operations with the observed lock helpers when applicable. Its source switch dispatches cases 1–8 to the corresponding named/local helpers.
- `0x000051d4` — `load_record_fields_into_runtime_state` (100 bytes): bounds-checks the selected record index, copies 72 paired bytes into 16-byte-spaced runtime entries, copies another 72-byte field, updates metadata, and calls initialization helpers.
- `0x00005254` — `initialize_settings_and_restore_record_state` (240 bytes): validates and initializes settings, copies four records, calls `settings_load`, conditionally handles pending storage state, then loads the selected record through `0x51d4`.

## Verification and limits

Progress at this round boundary was **574/918 (62.53%)**. Full source/manifest reconciliation, tests, treemap generation, and whitespace checks are recorded in the final round-validation note. The denominator of 918 may be incomplete; unresolved raw shared-tail boundaries remain documented in prior round evidence. Hardware metrics remain 15/38 normal-mode commands confirmed live, 259,584/262,144 flash bytes backed up and hash-verified, and 0/10 write-class operations tested.
