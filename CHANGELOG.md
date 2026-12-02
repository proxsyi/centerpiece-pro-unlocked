# Changelog

All notable milestones for this research project are documented here, in
[Keep a Changelog](https://keepachangelog.com/en/1.0.0/) style. This project
doesn't ship a versioned artifact in the traditional sense — "versions" mark
major evidentiary milestones in the reverse-engineering effort.

## [Unreleased]

### Fixed
- **`MANIFEST.csv` was out of sync with `src/` for 14 long-standing entries**, found by a full
  cross-check (not spot-checking) of every address: compiler-runtime float helpers
  (`__aeabi_dsub`/`dadd`/`ui2d`/`i2d`/`f2d`/`dmul`/`ddiv`, `__cmpdf2`, `__aeabi_cdrcmple`), three
  NXP clock functions (`CLOCK_GetFro1MFreq`, `CLOCK_GetFroHfFreq`,
  `CLOCK_EnableUsbhs0DeviceClock` — already named in `src/` from an earlier session, confirmed by
  their own inline "exact byte match" comments), and two CMSIS-Core ARM intrinsics
  (`arm_irq_enable`, `arm_core_mpu_enable`) were all correctly named in `src/` but still listed as
  `FUN_*` in the manifest. Does not change the named-function count (that's computed from `src/`
  directly, not the manifest) — pure bookkeeping correctness. `tools/progress.py`'s authoritative
  count was **191/914 (20.9%)** before this independently confirmed littlefs match; updated progress
  metrics now include it.

### Added
- **One additional high-confidence littlefs helper match**: `FUN_0001bd3a` → `lfs_gstate_xor`,
  supported by the exact three-word XOR loop, the matching `lfs_gstate_t` layout, and its
  global-state call context (`docs/ROUND4-LITTLEFS-MATCH.md`). The Round 4 `z_thread_prio_set`
  proposal remains tier B and was not applied; timeout leads remain unresolved.
- **Round 3 of automated signature matching: the LPC DMA driver (16 functions) and 10 more Zephyr
  kernel functions**, all spot-checked against the firmware's decompiled C before applying
  (`docs/ROUND3-DMA-ZEPHYR-MATCH.md`). DMA presence confirmed by literal base-address/clock-table/
  IRQ-table matches independent of any scorer; CRC/WWDT/MRT0/RTC/TRNG/CASPER/POWERQUAD confirmed
  **absent** from this firmware (zero literal references to their peripheral bases anywhere in
  the image) rather than merely unmatched. Resolves all 5 of round 2's deliberately-deferred weak
  Zephyr candidates (one, `update_cache`, corrects round 2's own lead name —
  `z_sched_lock_reschedule` was the wrong guess) plus 5 more surfaced by reading what they call.
  Two confirmed as an **older Zephyr** than this project's reference checkout (`z_impl_k_mutex_lock`
  predates the `held_mutexes` rework), corroborating `docs/ZEPHYR-RTOS-MATCH.md`'s version-drift
  finding. Also fixed a `MANIFEST.csv` sync bug found in passing: `CLOCK_SetClkDiv` and
  `USART_Enable9bitMode` were already named in `src/` from an earlier session but never mirrored
  into the manifest.
- **Second pass of the manual re-verification sweep: 8 more littlefs matches hand-confirmed**
  (`docs/MANUAL-CANDIDATE-VERIFICATION.md`), including two exact-match thin wrappers
  (`lfs_dir_fetch`→`lfs_dir_fetchmatch`, `lfs_dir_get`→`lfs_dir_getslice`): `lfs_deinit`,
  `lfs_free`, `lfs_ctz_traverse`, `lfs_dir_fetch`, `lfs_dir_get`, `lfs_gstate_hasmovehere`,
  `lfs_fs_pred`, `lfs_tag_dsize` (lower confidence, partial trace only).
- **Manual re-verification sweep: 6 more high-confidence matches hand-confirmed from the round-1
  candidate list** (`docs/MANUAL-CANDIDATE-VERIFICATION.md`), including one correction of the
  automated tool's own top-1 pick (`0x1a85a` is `LPADC_GetConvResultBlocking`, not plain
  `LPADC_GetConvResult` — the candidate's polling loop is the blocking variant's control flow,
  missed by a token-similarity-only score): `RESET_SetPeripheralReset`,
  `LPADC_GetConvResultBlocking`, `lfs_pair_isnull`, `CLOCK_GetPLL0InClockRate`,
  `CLOCK_SetPLL0Freq`, `lfs_fs_size_`, `lfs_pair_cmp`.
- Named `cancel_async_locked` (`0x1d564`) — confirmed against Zephyr's `kernel/work.c`: its
  return-value logic (`busy = flags & 0xf; if busy, set CANCELING bit, return busy | 2`) is an
  exact bit-for-bit match for `cancel_async_locked`'s `work_busy_get_locked` +
  `flag_set(K_WORK_CANCELING_BIT)` sequence. Called 5× by dispatcher case 1 (`CMD_ADC_STOP`,
  documented above).
- **Decompiled dispatcher cases 1 (`CMD_ADC_STOP`), 2 (`CMD_DISTMAPCOMP`), and 12 (unnamed) for the
  first time** (bounded Ghidra headless runs against the existing project — no new import, no
  device access). Case 12 is confirmed trivially side-effect-free (`return *DAT;` — a single
  pointer dereference, no writes/calls/branches). Cases 1 and 2 are not side-effect-free but are
  now evidenced rather than opaque: both call into the same Zephyr-work-queue-shaped address
  cluster as the confirmed `k_work_init_delayable`/`add_to_waitq_locked` matches (cancel-shaped for
  case 1, submit-shaped for case 2), and case 2's error return `0xffffffea` is Zephyr's `-EINVAL`
  (-22), not an arbitrary magic number. `docs/HARDWARE-SOFTWARE-MAP.md` §3 and
  `docs/KNOWN-UNKNOWNS.md` §4 updated; 3 new unnamed functions added to `src/`
  (`FUN_00003184`, `FUN_00003670`, `FUN_00003c28`) and `MANIFEST.csv`.
- **The firmware's RTOS kernel is confirmed Zephyr, correcting an earlier "FreeRTOS-shaped"
  conclusion.** A second automated signature-matching round got Zephyr's kernel and Cortex-M33
  arch code to compile standalone (hand-written Kconfig/devicetree stubs, no SDK, no network) and
  found instruction-level matches for the context-switch (`z_arm_pendsv`), SVC (`z_arm_svc`),
  interrupt-init (`z_arm_interrupt_init`), and message-queue-put (`z_impl_k_msgq_put`) handlers —
  the exact functions earlier research had flagged unresolved or mis-attributed to FreeRTOS. 16
  functions renamed (5 hand-verified against raw disassembly, 11 more cross-corroborated by
  direct call relationships to the verified set): `z_arm_pendsv`, `z_arm_svc`,
  `z_arm_interrupt_init`, `z_impl_k_msgq_put`, `add_to_waitq_locked`, `arch_new_thread`,
  `k_mem_slab_alloc`, `z_impl_k_thread_create`, `z_impl_k_sem_take`, `submit_to_queue_locked`,
  `k_work_queue_start`, `z_impl_k_poll`, `k_work_init_delayable`, `clear_event_registrations`,
  `register_events`, `signal_poll_event`. Full evidence: `docs/ZEPHYR-RTOS-MATCH.md`;
  `docs/FREERTOS-QUEUE-MATCH.md` marked superseded (kept for an honest record of the mistake and
  how it was found — the discriminating evidence was in its own data the whole time: Zephyr's
  `-ENOMSG`/-35 full-queue return code vs. FreeRTOS's `errQUEUE_FULL`/0). Progress: **149/911
  (16.36%)**.
- Named `lfs_storage_mount_or_format` (`0x0ccc90`) and resolved a long-open question: the
  mount-failure `lfs_format` fallback flagged in `docs/KNOWN-UNKNOWNS.md` §7 since 2026-11-27 is a
  deliberate, flag-gated mount-or-format bootstrap pattern one call level above `lfs_mount` (which
  itself never auto-formats, verified directly against its decompiled body) — not a bare
  destructive fallback. Progress: **133/911 (14.6%)**.
- **Resolved a long-standing open question offline, with no device access:** the flash backup's
  previously-unexplained 106,288-byte tail is a legacy firmware generation's leftover `.rodata`
  string table (build `0.5.3-5c94586`), confirmed via literal `zmk_*` internal symbol names and
  Zephyr subsystem log idioms to have been built on real ZMK + Zephyr. Also reveals, for the first
  time: a separate MCU↔SOM serial "commander" protocol (likely driving the per-key LCD displays),
  named ZMK behaviors for the LCD skin/legend/overlay/plugin feature set, a backlight-brightness
  auto-discovery algorithm keyed to four power-supply states, and a separate calibration flash
  partition. Full evidence in `docs/LEGACY-BUILD-BACKUP-TAIL.md` and
  `research/legacy-build-backup-tail-strings-20261202.json` (1,487 extracted strings with offsets).
- Named `lfs_storage_mount_or_format` (`0x0ccc90`) and resolved a long-open question: the
  mount-failure `lfs_format` fallback flagged in `docs/KNOWN-UNKNOWNS.md` §7 since 2026-11-27 is a
  deliberate, flag-gated mount-or-format bootstrap pattern one call level above `lfs_mount` (which
  itself never auto-formats, verified directly against its decompiled body) — not a bare
  destructive fallback. Progress: **133/911 (14.6%)**.
- **Deep dive on the same legacy-build strings: the MCU↔SOM protocol is SLIP-framed serial with a
  near-complete command vocabulary, and the keymap/profile store has a literal file path and a
  compaction strategy.** `docs/SOM-COMMANDER-PROTOCOL.md`: SLIP framing + CRC16 + cmd_id/keepalive
  over UART (or USB), a Modbus-server fallback mode when no calibration is loaded, every
  MCU→SOM `tx *` command for the skin/legend/overlay/plugin LCD feature set (with valid index
  ranges 1–5 for skins/overlays), a full-keymap push to the SOM on layer updates, the literal
  `/storage/settings.dat` persistence path with a line/free-block-triggered compaction-to-`.cmp`
  strategy, a previously-undocumented physical-layout-switching feature, and VBUS-threshold detail
  behind the already-confirmed four power-supply states.
- Decompiled the previously-uninspected `0x3184`/`0x3670`/`0x3c0c`/`0x3c28`/`0x3c88` dispatcher-call
  addresses with a fresh bounded Ghidra headless run (consistent with existing results already in
  `src/`) specifically to risk-assess the three remaining untested normal-mode commands before
  considering any new live probe. Confirmed `0x3c88` is `CMD_CAL`'s (case 11) handler — renamed to
  `dispatch_command11_cal` — and that it is a genuine multi-stage, stateful calibration state
  machine (arm → KSCAN pause → two-step magic-value capture confirmation → commit), **not** a safe
  read; its KSCAN start/stop helper at `0xeb14` is renamed to `kscan_adc_init`, matching both its
  ADC/SCT/clock setup logic and the identically-named debug string in the legacy-build evidence
  above. `docs/HARDWARE-SOFTWARE-MAP.md`'s command table updated accordingly. No new live command
  was sent as a result of this finding — it confirms the caution was warranted.
- **Major: an automated binary signature-matching pipeline (sandboxed, no device/repo access,
  independently spot-verified before merging) found 62 new confirmed function matches and one
  correction to an earlier hand-derived match.** The tool self-calibrated against this project's
  18 existing hand-verified matches (17/18 correct top-1, 0 wrong-symbol `HIGH` results, 0 false
  positives on a negative-control set of the project's own named functions) before being trusted on
  new ground. Its one disagreement with an earlier manual finding was correct: `0x1c6e0`,
  previously named `lfs_bd_crc`, is actually `lfs_dir_commitprog` — corrected, with the earlier
  mistake disclosed rather than silently fixed. Five of the 62 new matches (spanning the full
  confidence range) were independently hand-re-derived before accepting the batch; all five held
  up. New coverage: 33 more littlefs functions (essentially the rest of the littlefs core), plus
  NXP's LPADC (ADC) and FlexComm drivers, more of the clock tree, more SCTimer/PWM, and more USART.
  Full methodology, precision/recall numbers, and every match's evidence excerpt in
  `docs/AUTOMATED-SIGNATURE-MATCH.md` and `research/automated-signature-match-20261202/`.
  Firmware-functions-named progress moves from 70/900 (7.78%) to **132/911 (14.49%)** (see the
  `### Fixed` entry below for why the denominator also changed) — past the 10% milestone for the
  first time.

- Byte-level verification of the readable flash backup's ID-2 marker/CRC,
  filesystem/profile-related records, and an exact 20-byte correspondence
  between the retained `CMD_GET_KEYCAL` response suffix and the first stored
  20-byte element.
- A local-only `tools/verify_flash_evidence.py` check for reproducible hashes,
  record CRC, documented string offsets, and the live GET_KEYCAL/flash byte match.
- Reproducible, parameterized Ghidra scripts for Thumb-context setup and
  bounded range inventory; exercised with Ghidra 12.1.4 on the 259,584-byte
  readable-flash backup (range counts and caveats in `tools/ghidra/README.md`).
- Named 16 additional functions in `src/` with real identifiers in place of
  `FUN_xxxxxxxx`, chosen only where an existing static-analysis report already
  established the function's role: the settings-registry ID-2 read/erase-clear
  path and lookup-by-ID walk, the three device read/write/erase callback
  wrappers, the device-pointer validity check, the raw reflected CRC-32 core,
  the keymap dirty-binding flush walk, the storage key/value write dispatch
  and its two backend-registration helpers, the VFS mount-path resolver,
  VFS open/close dispatch, and the key/value record open/iterate helper.
  Firmware-functions-named progress moves from 34/868 (3.92%) to 50/868
  (5.76%); see `docs/STORAGE.md` §§1–2 and `docs/KEYMAP-PERSISTENCE.md` for
  the evidence each name is based on.
- Confirmed, via a real open-source library match (not inference), that nine
  candidate functions are the littlefs block-device/metadata-commit layer:
  byte-exact 16-entry CRC-32 table and algorithm, the exact `LFS_TYPE_CRC`
  (`0x500`) tag constant, and structural/parameter matches against
  `lfs_bd_read`, `lfs_bd_prog`, `lfs_bd_flush`, `lfs_bd_cmp`,
  `lfs_cache_zero`, `lfs_bd_crc`, `lfs_crc`, `lfs_dir_fetchmatch`, and
  `lfs_dir_commitcrc` in upstream littlefs (`lfs.c`/`lfs_util.c`). Full
  evidence and reproduction steps in `docs/LITTLEFS-MATCH.md`.

### Fixed
- `tools/progress_lib.py`'s function-definition counter only matched
  single-line signatures, silently excluding any Ghidra-wrapped multi-line
  parameter list from `total_functions` **and** from `named`/`unnamed_fun_`
  entirely (neither bucket, just invisible). This affected every historical
  snapshot, not just functions touched this session: replaying the fixed
  counter against the prior commit (`5f67c58`, previously reported as
  50/868) gives **51/900** — one previously-named function had a wrapped
  signature and was never actually counted. The fix joins continuation
  lines (already-indented, already excluded as separate candidates) onto
  the signature's start line before matching. `history.json`/`history.md`/
  `history.svg` were regenerated against every past commit with the fixed
  counter so the trend line is consistent end-to-end; the corrected
  baseline is 51/900 (5.67%), not 50/868.
  Combined with the littlefs matches above, current progress is
  **59/900 (6.56%)** functions named.
- `tools/progress_lib.py` also silently dropped any function whose decompiled signature has its
  return type alone on the line immediately before `name(params)` (Ghidra does this for long
  return types) — such a function was invisible to the counter entirely, not merely
  miscategorized, removing it from both the numerator and the denominator. Found while
  investigating why applying 62 new library-matched names only moved the named-function count by
  60; two of those new names (`SCTIMER_SetupPwm`, `SCTIMER_CreateAndScheduleEvent`) hit this bug.
  Fixed by merging a bare-type line with the following `name(params)` line before matching.
  Replaying the fix against every past commit surfaces 9 more previously-invisible functions
  project-wide (none renamed by this fix — it only corrects the denominator), moving the baseline
  from `900` to `911` total functions at every historical commit;
  `history.json`/`history.md`/`history.svg` regenerated accordingly.
- Confirmed, via the open-source NXP `mcux-sdk` (`devices/LPC55S69/drivers/fsl_clock.c`),
  seven more candidate functions as the SYSCON/ANACTRL clock-frequency driver:
  `CLOCK_GetExtClkFreq`, `CLOCK_GetOsc32KFreq`, `CLOCK_GetCoreSysClkFreq`,
  `CLOCK_GetFlexCommInputClock`, `CLOCK_GetHsLspiClkFreq`,
  `CLOCK_GetCTimerClkFreq`, and `CLOCK_GetFreq` — matched by exact register
  offset/bitmask, exact literal constants (e.g. `0x8000` = `CLK_RTC_32K_CLK`),
  and exact clock-selector case-table shape (including which case numbers
  upstream omits). Full evidence in `docs/NXP-CLOCK-MATCH.md`.
  Firmware-functions-named progress moves to 66/900 (7.33%).
- Identified the task/queue layer's generic queue-send primitive (`0x13dc4`)
  as FreeRTOS-shaped (ring-buffer struct offsets, `BASEPRI` critical section,
  `xQueueGenericSend`-style return codes) rather than Zephyr-shaped, via
  comparison with FreeRTOS-Kernel's `queue.c`. Not renamed: the exact
  FreeRTOS version/fork is unconfirmed for one branch, so this is recorded
  as evidence in `docs/FREERTOS-QUEUE-MATCH.md` without inflating the
  named-function count on an unconfirmed symbol identity.
- Confirmed, via the open-source NXP `mcux-sdk` (`drivers/sctimer/fsl_sctimer.c`),
  two more candidate functions as the SCTimer/PWM driver: `SCTIMER_GetDefaultConfig`
  (exact 9-field struct-init match) and `SCTIMER_UpdatePwmDutycycle` (exact
  duty-cycle math including the distinctive "period + 2" 100%-edge-case
  constant). Full evidence in `docs/NXP-SCTIMER-MATCH.md`.
  Firmware-functions-named progress moves to 68/900 (7.56%).

### Changed
- Updated the storage map, hardware/software map, and Notion project records
  to distinguish byte-level evidence from unresolved request/index semantics
  and runtime behavior.

## [0.4.0] — 2026-12-01

### Added
- `ROADMAP.md`: the public six-phase plan (clone the software, know the
  hardware, build the website, change settings like XPanel can, ship a
  first community update, open source release), with an honest status per
  phase and links to evidence.
- `PROGRESS.md` / `progress.json` / `tools/progress.py`: mechanically
  generated progress metrics (functions reconstructed, commands verified
  live, flash backed up, write-class operations tested) regenerated
  directly from the repo's own files, not hand-typed.
- `HARDWARE.md`: a dedicated quick-reference hardware spec sheet.
- Restructured `README.md` with status badges, a goals summary, and links
  to all of the above.
- **Repository made public.**

## [0.3.0] — 2026-12-01

### Added
- Live, explicitly authorized, read-only USB/HID enumeration and protocol
  probing of the physical device (previously static-analysis-only).
- Confirmed exact installed firmware identity via a full hash-verified flash
  backup: the device's own flash contents hash-match the candidate CDN image
  exactly for the first 153,296 bytes.
- Confirmed the MCU silicon vendor directly from the device's own bootloader
  USB string ("NXP SEMICONDUCTOR INC."), independently corroborating the
  register-address-based LPC55-family hypothesis.
- Confirmed `FlashSecurityState` is NXP's "unsecure" magic value, and mapped
  the exact readable-flash boundary (`[0, 0x3f600)`) via a small, deliberate,
  non-destructive probe.
- Live-confirmed several previously-static-only protocol details: the
  `0xF1` response marker, the report-ID 3/4/5/6 vendor channel layout, and
  the `0x200094b7` RAM buffer address appearing in real device traffic.
- `docs/` hardware/software reference map consolidating all of the above.
- `LICENSE` (MIT) and `NOTICE.md` clarifying its scope (does not cover the
  vendor firmware binary or decompiled pseudocode derived from it).

### Changed
- `docs/UPDATE-READINESS.md`, `docs/KNOWN-UNKNOWNS.md`, `docs/PROTOCOL.md`,
  `docs/BOOTLOADER-ENTRY-TRACE.md`, and `docs/REVIEW.md` updated throughout
  to distinguish live-confirmed facts from static hypotheses.

### Security
- No write, erase, or firmware-update command has been sent to the device at
  any point in this project. Every live operation is logged in
  `research/source-captures/` with its exact bytes and the device's exact
  response.

## [0.2.0] — 2026-11-29 to 2026-11-30

### Added
- Extensive candidate-static tracing of the kscan ADC matrix-scan pipeline,
  key-event queue/ring architecture, HID descriptor registration, and
  task/callback setup — all static-only, no device contact.
- `offline-model/` synthetic Rust update-state model (gated, fail-closed,
  zero device/network/filesystem access) with image-header decoding.

## [0.1.0] — 2026-11-27 to 2026-11-28

### Added
- Initial decompiled source reconstruction (`src/`) of the candidate
  firmware image via Ghidra 12.1.4 full auto-analysis and decompilation.
- Candidate firmware identity established via live CDN hash match.
- Initial protocol reverse-engineering: normal-mode HID command dispatcher
  (38 cases), captured XPanel client command enum and framing, NXP LPC55
  bootloader/auto-ISP hypothesis built from register-address correlation.
- Independent documentation audit (`docs/REVIEW.md`) correcting several
  overclaims from the initial pass.
