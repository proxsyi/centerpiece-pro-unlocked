# Round 170 — Named a duplicate pair of peripheral-reset device-init stubs; corrected a wrong-arity call

## Finding

`FUN_000191e2` and `FUN_00019228` (both `[addr,addr+16)`, 16 bytes) are byte-identical apart from each function's own `bl` branch displacement: `push {r3,lr}; ldr r3,[r0,#4]; ldr r0,[r3,#4]; ldr r1,[r3,#16]; bl 0x102ec; movs r0,#0; pop {r3,pc}`. Both call the already-cataloged `FUN_000102ec` (a peripheral-reset helper: sets a bit in the SYSCON `PRESETCTRL`-style register and calls `RESET_PeripheralReset`) with only two arguments, then unconditionally return 0 (success).

The existing decompiled bodies for both had passed **four** arguments to `FUN_000102ec` (`param_3`, `iVar1`, `param_4` tacked on past the real two), even though the raw code never sets `r2`/`r3`/stack arguments before the `bl` — a decompiler ABI-mismatch error (likely because `FUN_000102ec`'s own 2-parameter signature wasn't propagated to the call site). Corrected both call sites to the two-argument call the raw bytes actually make.

## Table registration lead

Each function's own address appears exactly once as a Thumb function pointer in a data table: `0x191e2` at table slot `0x1dff8`, `0x19228` at the adjacent slot `0x1e000`. Scanning nearby slots in the same table turned up the already-cataloged `mcux_flexcomm_init` at slot `0x1e018` — a known NXP MCUX SDK driver-init callback — strongly suggesting this is a Zephyr-style device driver table and that `0x191e2`/`0x19228` are init callbacks for other peripheral driver instances that simply reset their peripheral and report success. No direct `BL` caller exists for either address, so this is a registration lead, not a proven call path; dispatch through the table is not claimed as verified.

Renamed to `reset_peripheral_from_device_config_then_return_success` (`0x191e2`) and `reset_peripheral_from_device_config_then_return_success_at_0x19228` (`0x19228`), following the existing address-suffix convention for verified-identical duplicate implementations (Round 161's `pass_through_r0_at_0x17ba8`).

## Validation and limits

- Round 170 focused regression tests: 4/4; full suite: 125/125.
- Generated progress: 742/981 (75.64%).
- Strict non-placeholder count: 740/981.
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- Adjacent-extent sweep unchanged (rename plus call-arity fix, no extent change): 541 gaps, 27 overlaps, 32,864 gap bytes.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, or deployment. Table-based runtime dispatch is a documented lead, not a proven call path.
