# Round 21 — lfs_dir_commit siblings, lfs_fs_forceconsistency, SCTIMER PWM

**Progress after this round: 366 / 916 named (39.96%).** Prior checkpoint: 363/916 (39.63%).

## Applied: 1 littlefs function (module_00012000_00013fff.c)

- `0x00012544` → `lfs_fs_forceconsistency` — confirmed against `lfs.c` v2.5.0:
  body inlines `lfs_fs_demove` (gated on `lfs_gstate_hasmove` bitfield,
  `lfs_dir_fetch`+`lfs_dir_commit` with a single `DELETE` attr) followed by
  the same `lfs_fs_deorphan`-shaped tail already seen in Round 20's
  `lfs_dir_commit` (0x1cc02). **ABI cross-check**: called with zero visible
  args at all 5 call sites (`lfs_mkdir`, `lfs_remove`, `lfs_rename`,
  `lfs_file_opencfg_` region) — consistent with the implicit `lfs` register
  argument, no contradiction.

## Applied: 2 Zephyr MCUX SCTIMER PWM driver functions (module_00018000_00019fff.c)

Confirmed against `drivers/pwm/pwm_mcux_sctimer.c` (**v3.2.0 specifically** —
a prior pass's rejection was based on diffing only against v2.7.0):

- `0x000193c6` → `mcux_sctimer_pwm_init` — `SCTIMER_GetDefaultConfig`/
  `SCTIMER_Init`, 10-channel init loop, decisive version signal: inlined
  `pinctrl_apply_state`-shaped call before `SCTIMER_GetDefaultConfig`, which
  only exists in v3.2.0's `CONFIG_PINCTRL` path.
- `0x00019438` → `mcux_sctimer_pwm_set_cycles` — duty-cycle math, polarity
  bit toggling, `SCTIMER_UpdatePwmDutycycle`/`SCTIMER_SetupPwm` dispatch.
  Decisive version signal: single-condition `-ENOTSUP` guard
  (`if (period_cycles==0) return -ENOTSUP;`) matches v3.2.0 exactly; v2.7.0's
  guard has a second condition (`pulse_cycles>period_cycles`) absent here.
  No call sites found anywhere in `src/` (referenced only via the PWM driver
  API vtable) — confidence rests on body-logic match only, not caller ABI;
  noted as the one exception to this round's ABI-cross-check rule.

## Declined / reverted this round (process note)

- `0x0001c2a0` (candidate `lfs_bd_erase`) — re-examined by a subagent audit:
  all real call sites pass `lfs->cfg` as the first argument, not `lfs`
  itself, contradicting `lfs_bd_erase(lfs_t*, lfs_block_t)`'s signature.
  Correctly left unnamed.
- The 14-function nanopb/protobuf-shaped decode chain in `rpc_registry.c`
  (0x1a02e–0x1a6bc) was re-confirmed to have no match in any of the three
  pinned trees (nanopb/zcbor are not vendored source in the pinned Zephyr
  checkouts, only west-module fetch stubs) — left unnamed.

## Verification

```
python3 tools/progress.py   # 366 / 916 (39.96%)
python3 -m unittest discover -s tests -v   # 1 passed
git diff --check   # clean
```

MANIFEST.csv/source reconciliation: 916/916 entries match exactly, 0 missing,
0 extra, 0 name mismatches.

No device interaction, firmware build, flash, or network access performed
against the target firmware.
