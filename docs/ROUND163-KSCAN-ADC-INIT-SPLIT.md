# Round 163 — Split the inflated `kscan_adc_init` extent at `0xeb14`

## The bug

The manifest and source modeled `kscan_adc_init` at `0xeb14` with a claimed size of 624 bytes. Raw disassembly of `[0xeb14,0xeb34)` shows only a 32-byte guard: it loads a status byte from `*(0x20007808+8)`, returns the incoming parameter unchanged if already set, otherwise sets the byte, calls two small helpers (`FUN_000031e0(0x48)`, `FUN_000032a8()`), and **tail-calls `0x6154` via `b.w`** — it never returns to its own epilogue. A 4-byte literal pool word (`0x20007808`) sits at `0xeb34`, and the next independently cataloged entry, `FUN_0000eb38`, begins immediately after at `0xeb38`.

The decompiler had evidently followed that tail branch and folded the called body (SCTIMER channel configuration at `0x6154`) into one pseudo-function starting at `0xeb14`, producing the 624-byte extent. That inflated size overlapped five already-cataloged downstream entries (`FUN_0000eb38`, `process_pending_slot_transition_and_sleep` (`0xeb58`), `is_pending_slot_transition_armed` (`0xeb88`, named in Round 193), `elapsed`, `sys_clock_isr`) and clipped a sixth (`sys_clock_set_timeout`), contributing to the project's known adjacent-extent overlap count.

## Correction

- `0xeb14` (`[0xeb14,0xeb38)`, 36 bytes, code+literal pool): corrected to the guard-only body, kept the name `kscan_adc_init` since this is the address all four cataloged direct callers (`dispatch_command11_cal`, `dispatch_command9`, `FUN_00006d88`×2) and one uncataloged lead (`0x15bc0`) actually call.
- `0x6154` (`[0x6154,0x63cc)`, 632 bytes, code+literal pool): newly cataloged as `configure_sctimer_channels_for_kscan_adc`, carrying the SCTIMER/ADC channel-setup body (verified calls to `CLOCK_GetFreq` at `0xf884`, `SCTIMER_GetDefaultConfig` at `0x1ac36`, `SCTIMER_Init` at `0x10408`, and `SCTIMER_CreateAndScheduleEvent` at `0x104c4`, called twice — all four targets are already-named, independently verified manifest entries). Raw disassembly confirmed no direct `BL` targets this address; it is reached only via the guard's tail branch.
- The guard's body now ends with `return configure_sctimer_channels_for_kscan_adc();`, preserving the original decompiled logic exactly, just split at the true raw boundary.

No caller source needed to change: all existing `kscan_adc_init();` call statements remain valid since the public entry point's address and name are unchanged.

## Validation and limits

- Round 163 focused regression tests: 5/5; full suite: 98/98.
- Generated progress: 734/981 (74.82%); two more names reach the provisional 75% threshold (now 736 of 981, since this round added one manifest row). Strict non-placeholder count: 720/981, excluding 14 `thunk_FUN_########` labels.
- Reconciled all 981 manifest rows with 981 source headers across 21 files: zero duplicates, missing/extra records, or name/size mismatches.
- The adjacent-extent sweep improved as a direct result of this fix: overlaps dropped from 28 to 27, and gap bytes dropped from 33,502 to 32,870 (gap count unchanged at 542, since the correction eliminated an overlap rather than opening a new gap). The sweep remains otherwise provisional.
- Treemap generated for 21 modules; `git diff --check` clean. Firmware SHA-256 remains `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up and hash-verified; 0/10 write-class operations tested.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon message. The raw function census and denominator remain provisional; the `0x15bc0` caller lead and the pre-existing `[0x60dc,0x6154)` gap remain open.
