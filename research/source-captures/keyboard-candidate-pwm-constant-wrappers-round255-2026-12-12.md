# Round 255 — candidate PWM constant-percent wrappers

**Evidence class:** offline candidate-static reconstruction of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Image addresses are Thumb code offsets from load base 0. The table words below establish static references, not method invocation, runtime reachability, or hardware behavior. No USB/HID access, reset, write, erase, flash, or parity operation occurred.

## Table references and entry boundaries

- Candidate object `0x1e608` contains name pointer `0x23b49` → NUL-terminated `pwmleds`; its word at `+8` (`0x1e610`) is `0x224ac`, the method-table address.
- The first table words are `0x000192c5` at `0x224ac` and `0x000192cb` at `0x224b0`. Clearing the Thumb tag gives entries `0x192c4` and `0x192ca`. The following table words are `0x19239`, zero, and `0x1927d` at `0x224b4`–`0x224bc`.
- Existing method `set_pwm_duty_cycle_percent` occupies `[0x1927c,0x192c4)` (72 bytes), ending with its branch to the common return epilogue. The two table-referenced wrappers exactly fill `[0x192c4,0x192d0)` as adjacent six-byte spans. The next independently cataloged entry, `storage_dispatch_to_all_devices`, begins at `0x192d0` (34 bytes); its first instruction is `push {r4,r5,r6,lr}`. No bytes between these entries are assigned to padding or a literal pool.

## Raw wrapper behavior

| Entry | Half-open span | Bytes | Span SHA-256 | Raw behavior |
|---|---|---|---|---|
| `0x192c4` | `[0x192c4,0x192ca)` | `64 22 ff f7 d9 bf` | `a884d761f9d7e105f20432c77d8a73b6ef81f731ce587634bc1592dd19ef23d0` | `movs r2,#100; b.w 0x1927c` |
| `0x192ca` | `[0x192ca,0x192d0)` | `00 22 ff f7 d6 bf` | `cdda5f901a3b292af521cd59abeb08dff4ef2e13c83dfb636903e7f549568d79` | `movs r2,#0; b.w 0x1927c` |

Each wrapper leaves `r0`/`r1` and `sp` unchanged, replaces `r2` with its fixed percentage, and tail-branches to the existing method. In `0x1927c`, `r0` supplies the manager, `r1` the child index, and `r2` the percentage; the function overwrites incoming `r3` before using it and does not read incoming stack arguments on the bounded span. It returns a status in `r0`, including `-22` on the checked error paths. The tail branch therefore preserves the target method's return value.

The matching source/manifest entries are marked `raw-reconstructed` (not Ghidra `ok`) and model the wrappers as `return set_pwm_duty_cycle_percent(param_1, param_2, 100)` and the corresponding fixed-zero call. This is a source-level ABI abstraction of the observed register behavior.

## Relationship to the `0x1858` dispatcher and limits

The shared target method contains a direct `BL 0x1858` at `0x192b4`, after selecting a child record and preparing the PWM call arguments. Earlier bounded analyses show the known manager path selects child object `0x1e5d8`/table `0x22518`, not DMA object `0x1e218`/table `0x223ec`. Round 255 adds two static method-table entries into the same target method but does **not** establish that either wrapper was invoked, which object/index was supplied to one, or a new input to `0x1858`. The actual caller of DMA API slot `0x223ec[0]` remains unresolved; other computed or indirect paths are not excluded.

Regression: `tests/test_pwm_duty_cycle_constant_wrappers_round255.py` pins the full image hash, manager name/table pointer, pointer-table words, both half-open spans and span hashes, decoded Thumb `B.W` targets, adjacent cataloged boundaries, source/manifest names/status/sizes, local ordering, and return-propagating source models. Focused Round 255 tests passed 4/4; together with Round 234/235 regressions, 6/6 passed. Full-suite count and regenerated progress metrics are recorded in `keyboard-firmware/BUILD-LOG.md` after the final serial run.

Rust sources, target configuration, and link inputs were unchanged, so Rust gates were not rerun. Candidate-static evidence is not proof of installation, invocation, or device parity; separate approval remains required before any device write or flash.