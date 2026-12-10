# Round 35 — Storage Dispatch Loop

## Result

Renamed `FUN_000192d0` to `storage_dispatch_to_all_devices` as a **local behavioral label**. This is not an attribution to LittleFS, Zephyr, or another upstream API. The previous automated-signature lead for `lfs_pair_cmp` is inconsistent with the verified body and is rejected.

## Evidence

- The function is 34 bytes at `0x000192d0`. Its raw bytes are `70b50d460024466833689c4201d3002070bd726823012946d058f0f721fe0134f2e7`. Raw Thumb disassembly confirms a two-argument ABI: `r0` is a registry-like object and `r1` is forwarded unchanged.
- It loads the registry pointer from `[r0 + 4]`, reads the number of entries at `[registry]`, and iterates over that count. Each record is addressed at `records + index * 16`; the first word is passed with the unchanged `r1` to `FUN_00009f30`.
- The callee result is ignored. The loop increments the index and returns zero after all entries (including the empty-list case).
- Neighboring `FUN_000192f2` traverses the same count and 16-byte record stride, passing each first-word pointer to the already-named `storage_device_pointer_valid`. This corroborates that the entries are storage-device records.
- The image contains a little-endian Thumb function pointer `0x000192d1` at file offset `0x242c8`; the two following words are `0x0001e278` and `0x0001e290`. This is consistent with a callback table, but the owning object and dispatch path are not established. No direct source-level caller was found, and the two-argument use through that table remains unverified.

## Limits

The helper at `0x00009f30` has application-specific state-transition behavior, but its selector semantics are not fully established. Therefore this name says only that the function dispatches the same helper to each storage-device entry; it does not assert which transition is requested, that each transition succeeds, or that the routine is called at runtime. The LittleFS `lfs_pair_cmp` lead is a false positive: the candidate performs a registry iteration and invokes `FUN_00009f30`, rather than comparing LittleFS pairs.

Static/offline analysis only. No build, device interaction, flash, reset, commit, or push.
