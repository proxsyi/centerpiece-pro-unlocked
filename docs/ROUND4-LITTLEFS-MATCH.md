# Round 4: littlefs global-state helper match

## Applied match

| Firmware address | Name | Evidence confidence |
|---|---|---|
| `0x0001bd3a` | `lfs_gstate_xor` | High structural match; source-name attribution, not runtime observation |

The pinned firmware image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` has SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Its Ghidra-derived
pseudocode identifies `FUN_0001bd3a` as a 28-byte function that walks three consecutive 32-bit
words and XORs each destination word with the corresponding source word. The local littlefs
reference (`lfs.c`, SHA-256
`a36d6a095785ddea9571d541d68d3e4ef01d5b255a99d17d3f07fb6ea60ea132`) defines
`lfs_gstate_xor` as exactly three fieldwise XORs: `tag`, `pair[0]`, and `pair[1]` (lines 407–411).
The matching `lfs_gstate_t` definition is exactly those three 32-bit fields (`lfs.h` lines
430–433; SHA-256 `b1befd7288d08815accc8f9af744c55686c0b9e3ac0061c32ceee38a1b3eb96d`).

Call-site context independently supports the identification: the function is used on three-word
state objects before calls to `lfs_dir_getgstate`, and the caller then tests the state fields. This
is more specific than an arbitrary three-word XOR. Function identity remains a static-analysis
conclusion from the decompiled function and local reference source; no runtime behavior is claimed.

## Not applied from Round 4

`0x0001d3e4` remains `FUN_0001d3e4`. Additional static work confirms a two-argument
priority-update helper whose ready-thread path reorders the ready list, refreshes the scheduler
cache, and returns a reschedule-needed boolean. Official Zephyr v2.7.0 and v3.2.0 sources contain
a close `z_set_prio` implementation, but the firmware has an early equal-priority return absent
from both. Because that branch changes queue behavior and the exact firmware revision is unknown,
the upstream identity is still not established and the name remains unapplied. See
[`ROUND6-ZEPHYR-PRIORITY-CANDIDATE.md`](ROUND6-ZEPHYR-PRIORITY-CANDIDATE.md) for the
instruction-level comparison and pinned evidence.

The other timeout/scheduler leads from Round 4 remain unrenamed. In particular, `0x0001d5d4` does
not visibly unlink a wait-queue entry, so it is not `unpend_thread_no_timeout` based on the current
decompilation. Round 4's littlefs scan was partial and does not establish that all littlefs helpers
have been identified.
