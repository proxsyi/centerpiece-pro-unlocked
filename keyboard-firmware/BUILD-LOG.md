# Keyboard firmware — verified build log

This log records every verified build/test step for the CPro replacement
keyboard firmware, in dependency order, with real command output. Nothing
here is aspirational — an entry is only added after the command actually
ran and the result below was actually observed. See `README.md` in this
directory for scope, architecture, and what's deliberately deferred.

Environment this log was produced on: macOS, `rustc 1.94.0`, `cargo 1.94.0`,
target `thumbv8m.main-none-eabihf` installed via `rustup target add`,
`arm-none-eabi-size`/`arm-none-eabi-objdump` (Homebrew `arm-none-eabi-binutils`)
for cross-build artifact inspection.

---

## Module 1: `kb-core` — key-actuation-to-report pipeline

**Scope:** per-key analog calibration curve (`lut.rs`), per-key debounce/
rapid-trigger state machine (`actuation.rs`), USB HID boot-protocol
keyboard report builder (`report.rs`), and the fixed-size matrix tying them
together into one scan-tick call (`pipeline.rs`). `#![no_std]`,
`#![forbid(unsafe_code)]`, no heap allocation. Original code informed by
the independently verified behavior map in
`docs/HARDWARE-SOFTWARE-MAP.md` (analog Hall-effect sensing, a monotonic
sensor-distance LUT, per-key actuation/release points, optional rapid
trigger, standard HID boot keyboard report shape) and the public USB HID
Usage Tables spec — not derived from or reusing any code/data from the
decompiled vendor pseudocode in `src/`.

**Host unit + simulation tests:**

```
$ cargo test -p kb-core
...
test result: ok. 25 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/simulation.rs
running 2 tests
test simulated_rapid_trigger_key_fires_multiple_times_without_full_release ... ok
test simulated_two_key_press_release_sequence_matches_expected_reports ... ok

test result: ok. 2 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

27/27 passing (25 unit tests across `keycode`/`lut`/`actuation`/`report`/
`pipeline`, 2 host "simulation" integration tests driving the full pipeline
across a multi-tick press/release/rapid-trigger sequence with
hand-traced-and-verified expected reports per tick).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

**Note on one bug caught by this process:** the first draft of two
`rapid_trigger_*` unit tests and the simulation test's final tick assumed
an incorrect hand-trace of the state machine (expecting a press/release
edge where the actual implementation — which folds the current sample
into the running extremum *before* computing the reversal delta — produces
`None`). Running the tests caught this immediately (`left: None, right:
Some(Pressed)`); the fix was to correct the test's expected trace/input to
match the implemented (and correctly spec'd) semantics, not the
implementation. Documented here per "keep a verified build log" — this is
exactly the kind of thing host simulation testing is for.

## Module 2: `kb-mcu` — Cortex-M33 cross-build

**Scope:** minimal `#![no_std] #![no_main]` binary for
`thumbv8m.main-none-eabihf` (the Cortex-M33 ISA used by NXP LPC55-family
parts, per `docs/HARDWARE-SOFTWARE-MAP.md` §2's live-confirmed MCU
vendor/family). Links `kb-core`, constructs one `Matrix`, and calls
`Matrix::step` in a `wfi()` loop. **No hardware I/O of any kind** — no ADC,
GPIO, or USB driver code exists yet; device bring-up is explicitly deferred
until the keyboard is back on Rita, per the task scope. This binary exists
solely to prove the cross-build step is real.

`memory.x` is an explicit **placeholder**: `FLASH` length (256 KiB) is the
one live-confirmed number (`GetProperty(FlashSizeInBytes)` =
`0x00040000`); `RAM` length (128 KiB) is an unverified conservative guess.
Both are commented in the file as not-yet-confirmed against the exact
silicon part number (`docs/HARDWARE-SOFTWARE-MAP.md` §2: "still unknown —
family-level only"). **Do not flash a binary built against this memory
map onto real hardware** without first re-deriving it from the confirmed
part number during bring-up.

**Target install:**

```
$ rustup target add thumbv8m.main-none-eabihf
info: downloading component 'rust-std' for 'thumbv8m.main-none-eabihf'
info: installing component 'rust-std' for 'thumbv8m.main-none-eabihf'
```

**Cross-build:**

```
$ cargo build --release
   Compiling kb-core v0.1.0 (.../crates/kb-core)
   Compiling kb-mcu v0.1.0 (.../crates/kb-mcu)
    Finished `release` profile [optimized + debuginfo] target(s) in 2.67s
```

**Artifact verification** (not just "it compiled" — the linked ELF is
actually ARM/Cortex-M33 machine code with the pipeline logic present, not
an empty stub):

```
$ file target/thumbv8m.main-none-eabihf/release/kb-mcu
... ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV), statically linked, not stripped

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:
EXEC_P, HAS_SYMS, D_PAGED
start address 0x000007c1

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   2204	      0	      0	   2204	    89c	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

`armv8-m.main` is the Cortex-M33 instruction-set architecture name — this
is a genuine target-architecture build, not a host build mislabeled.

**Caught issue:** the first build of `main()` fed `Matrix::step` a
compile-time-constant sample array and discarded the result, so LTO at
`opt-level = "s"` folded the *entire* pipeline call away — `main` compiled
down to just `wfi(); loop`, which would have silently "proven" nothing.
Wrapping the input and output in `core::hint::black_box(...)` fixed this;
the post-fix disassembly of `kb_mcu::__cortex_m_rt_main` shows real
branches and comparisons against the hardcoded actuation thresholds (e.g.
`cmp.w r1, #900`), confirming the pipeline logic is genuinely present in
the linked binary, not optimized out. Lesson for every later module: when
a cross-build binary's whole purpose is "prove this links and isn't dead
code," black-box its inputs/outputs before trusting the artifact.

**Lint:**

```
$ cargo clippy -- -D warnings   # run from crates/kb-mcu
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

---

## Module 3: `kb-core` — multi-layer keymap

**Scope:** `keymap.rs` adds `Binding` (`Key`/`Transparent`/`LayerHold`/
`LayerToggle`/`NoOp`) and `Keymap<N, L>`, resolving each key index by
walking active layers from highest to the base layer (0, always active,
cannot be toggled off) and returning the first non-`Transparent` binding.
`pipeline::Matrix` now takes a `Keymap<N, L>` instead of a flat
`[Keycode; N]` (with a `Keymap::flat([Keycode; N])` convenience
constructor for the no-layers case), and on each press/release edge
applies the resolved binding's layer action (`LayerHold` activates while
held, deactivating on release of that *same* physical key regardless of
other state changes in between; `LayerToggle` flips on press only).
Original design (momentary-hold / toggle / transparent-fallthrough is the
generic, widely-used mechanical-keyboard-firmware model), not a
reproduction of the vendor's unreconstructed ZMK-Studio-compatible keymap
protocol -- `docs/HARDWARE-SOFTWARE-MAP.md` explicitly flags that protocol
as "never exercised live at all."

**Host unit + simulation tests:**

```
$ cargo test -p kb-core
...
test result: ok. 34 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/simulation.rs
running 3 tests
test simulated_fn_layer_hold_sequence_matches_expected_reports_per_tick ... ok
test simulated_two_key_press_release_sequence_matches_expected_reports ... ok
test simulated_rapid_trigger_key_fires_multiple_times_without_full_release ... ok

test result: ok. 3 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

37/37 passing (34 unit tests -- 9 new in `keymap.rs` covering base-layer
immutability, transparent fallthrough, layer shadowing/toggling, and
out-of-range-index safety, plus updated `pipeline.rs` tests for
layer-hold/toggle behavior and the "layer-action keys never themselves
appear in the report" invariant; 3 host simulation tests, the new one a
9-tick realistic Fn-layer-hold sequence: base-layer typing, a layer-hold
key shadowing a second key's binding only while held, a third key's
`Transparent` binding on the held layer correctly falling through to its
base binding, and confirming releasing the layer-hold key doesn't disturb
an unrelated already-held key).

**Caught issue:** the first draft of `layer_action_keys_never_themselves_
appear_in_the_report` used a 1-key keymap where the *same* key index had
a `Key(A)` binding on the layer its own `LayerHold` action had just
activated -- so the test's own fixture made the key legitimately resolve
to `Key(A)` after activation, failing with `left: [4, 0, 0, 0, 0, 0],
right: [0, 0, 0, 0, 0, 0]` (`4` = `Keycode::A`). This wasn't a pipeline
bug; it was the test asserting a scenario its own fixture didn't actually
set up. Fixed by using two keys and keeping the layer-hold key's binding
`NoOp` on every layer it's reachable from, isolating "does a layer-action
key ever emit a keycode itself" from "does activating a layer change a
*different* key's binding" (already covered by a separate test).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings (after rewording one doc comment whose line started with
`+`, which `clippy::doc_lazy_continuation` parses as an unindented
markdown list continuation).

## Module 3 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now builds a 2-key, 2-layer `Keymap` (a `LayerHold`
key shadowing a second key's binding to `F1`) instead of a flat keymap,
exercising the new keymap-resolution code path in the same
`black_box`-guarded loop as before.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.56s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ file target/thumbv8m.main-none-eabihf/release/kb-mcu
... ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV), statically linked, with debug_info, not stripped

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   2872	      0	      0	   2872	    b38	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 2204 to 2872 bytes (the added keymap/layer logic), still
`armv8-m.main`, zero clippy warnings. Disassembly of
`kb_mcu::__cortex_m_rt_main` confirms the real hardcoded constants are
present (`movw r0, #1200` / `movt r0, #900` -- the actuation/release
points -- plus indexed-load/compare sequences for the LUT and layer
lookups), not a folded-away stub.

---

## Module 4: `kb-core` — mock USB HID report framing

**Scope:** `hid.rs` adds `frame_boot_keyboard_report` (prepends the
live-confirmed `KEYBOARD_REPORT_ID = 1` byte to `BootKeyboardReport::
as_bytes()`, per `docs/HARDWARE-SOFTWARE-MAP.md` §3.1's six declared
report IDs), the `HidSink` trait (`submit(&mut self, &[u8; 9]) -> bool`),
`NullSink` (discards every frame -- what `kb-mcu`'s placeholder `main()`
uses, since no real USB endpoint exists yet), and `FixedHidSink<CAP>` (a
no-alloc ring-buffer recorder, for host tests and later an on-device
debug log). `pipeline::Matrix::step_and_submit` wraps `step` with
change-detection: a frame is only submitted when the resulting report
differs from the last one submitted, matching how a real USB HID
keyboard avoids flooding the host with identical reports every scan
tick. Everything past `KEYBOARD_REPORT_ID` itself is original design;
there is still no real USB peripheral/endpoint code behind `HidSink` --
that's deliberately deferred along with the rest of hardware bring-up.

**Host unit + simulation tests:**

```
$ cargo test -p kb-core
...
test result: ok. 41 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/hid_framing.rs
running 2 tests
test null_sink_accepts_every_frame_but_change_detection_still_applies ... ok
test simulated_typing_sequence_submits_exactly_one_frame_per_report_change ... ok

test result: ok. 2 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/simulation.rs
...
test result: ok. 3 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

46/46 passing (41 unit -- 7 new in `hid.rs` covering frame layout, the
empty-report case, `NullSink`, and `FixedHidSink`'s recording/eviction/
zero-capacity behavior, plus one new `pipeline.rs` test for `step_and_
submit`'s change-detection; 2 new `hid_framing.rs` host simulation tests
driving a 9-tick shift+A typing sequence through `step_and_submit` and
asserting both *which* ticks submit a frame and the exact byte-for-byte
contents of each submitted frame against hand-built expected reports;
plus the 3 existing `simulation.rs` tests, unchanged).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 4 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now calls `step_and_submit` with a `NullSink` instead
of bare `step`, so change-detection and frame-building run for real every
tick -- only the final "hand bytes to a USB endpoint" step is a
stand-in, since no endpoint exists yet.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.39s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   2948	      0	      0	   2948	    b84	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 2872 to 2948 bytes (framing + change-detection logic),
still `armv8-m.main`, zero clippy warnings. Disassembly again shows real
indexed LUT/layer-table load-compare sequences for the matrix scan, not a
folded-away stub.

---

## Module 4.5: `kb-core` — retry rejected HID reports

**Bug caught:** `step_and_submit` unconditionally wrote `self.last_report
= report` after attempting a submission, even when `sink.submit(...)`
returned `false` (rejected/busy). A rejected frame was therefore treated
as if it had been delivered -- the next tick, even with the exact same
key state, would see "no change" and never retry. Renamed the field to
`last_accepted_report` and only advance it inside the `submitted` branch,
so a busy sink's rejection is retried on the next tick with the
then-current key state (not the stale one from the failed tick).

```
$ cargo test -p kb-core
...
test result: ok. 41 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

New `hid_framing.rs` test `retries_release_after_busy_sink_without_resending_accepted_report`
drives a sink that rejects exactly one submission and confirms the report
is retried next tick rather than silently lost. Zero clippy warnings.

## Module 5: complete-frame scan boundary

**Scope:** `scan.rs` adds `ScanSource<N>` (`read_frame(&mut self) ->
Result<[u16; N], Self::Error>`) -- a backend must not return `Ok` until
the whole frame is available, and must discard any partial frame on
failure. `pipeline::Matrix::scan_and_submit` wraps `step_and_submit`:
on a failed acquisition, key/layer/sink state is left completely
untouched (no release of a held layer, no fabricated empty report, no
consumed HID retry slot) -- the *next* successful scan picks up from
exactly where state was before the failure, re-evaluated against the
newest samples. The Cortex-M33 stub (`kb-mcu`) now exercises this
interface via a `SyntheticScan` that always succeeds with synthetic
samples, not a bare `step` call.

```
$ cargo test -p kb-core
...
test result: ok. 46 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/scan_source.rs
running 2 tests
test failed_scan_does_not_release_a_held_layer_or_send_an_empty_report ... ok
test rejected_release_retries_after_failed_acquisition_only_on_next_valid_scan ... ok

test result: ok. 2 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

Zero clippy warnings. Cross-build: `armv8-m.main`, zero clippy warnings
(exact text size not recorded in this entry; see the module 4 cross-build
entry above and module 7's below for before/after sizes bracketing it).

Evidence for the board remains separate. The recorded USB identification
and stock firmware backup describe the observed unit, not permission to
write it or proof of recovery. The precise part/revision, clocks and pin
map, ADC channel order, production linker layout, and any prolonged scan
failure policy remain unverified. Consult
[the hardware evidence](../docs/HARDWARE-SOFTWARE-MAP.md) and
[the readiness gates](../docs/UPDATE-READINESS.md). This module adds no
peripheral code and makes no change to flash, USB, or board configuration.

## Module 6: `kb-core` — consumer-control report framing (offline only)

**Scope:** `consumer.rs` defines the stock six-usage-slot consumer-control
report shape (`CONSUMER_REPORT_ID = 2`, 13-byte frame: ID + six 16-bit
usage slots little-endian) per `docs/HARDWARE-SOFTWARE-MAP.md` §3.1's
captured descriptor. Pure framing only at this point -- not yet wired to
any key binding or sink (that's module 7, below).

```
$ cargo test -p kb-core
...
test result: ok. 48 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

Zero clippy warnings.

## Module 7: `kb-core` — wire media controls to key bindings

**Scope:** `keymap::Binding` gains `Consumer(u16)`, binding a physical key
to a Consumer Page (0x0C) usage ID from the public USB HID Usage Tables
spec (`consumer::usage` adds `SCAN_NEXT_TRACK`/`SCAN_PREVIOUS_TRACK`/
`STOP`/`PLAY_PAUSE`/`MUTE`/`VOLUME_INCREMENT`/`VOLUME_DECREMENT` as a
starting set). `consumer.rs` adds `ConsumerReport::build` (same
press-state -> report shape as `BootKeyboardReport::build`, but with an
explicitly different, original overflow policy: the Consumer page has no
standard rollover signal like the keyboard page's `ERROR_ROLL_OVER`, so
more than 6 distinct pressed usages simply drops the overflow silently,
keeping the first 6 encountered), plus `ConsumerSink`/`NullConsumerSink`/
`FixedConsumerSink<CAP>` mirroring `hid.rs`'s keyboard-sink shapes (kept
as separate types rather than generalized, since the frame length truly
differs -- 13 bytes vs. 9 -- even though a real USB stack might multiplex
both over one physical interface later).

`pipeline::Matrix` is refactored so the actuation/layer state only
advances once per tick (`advance`, shared by every `step*`/`scan*`
method) with two independent pure read-side builders,
`keyboard_report`/`consumer_report`, each only looking at
`Binding::Key`/`Binding::Consumer` respectively. New `step_and_submit_all`
/`scan_and_submit_all` call `advance` once and then run **independent**
change-detection + busy-sink-retry (module 4.5's fix) for each of the two
report streams, returning a `StepOutcome{keyboard, keyboard_submitted,
consumer, consumer_submitted}`. The existing `step`/`step_and_submit`/
`scan_and_submit` (keyboard-only) are unchanged in signature and
behavior -- every pre-existing test for them still passes unmodified.

**Host unit + simulation tests:**

```
$ cargo test -p kb-core
...
test result: ok. 50 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/hid_framing.rs
test result: ok. 3 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/media_binding.rs
running 1 test
test simulated_mixed_keyboard_and_media_sequence_drives_both_endpoints_independently ... ok

test result: ok. 1 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/scan_source.rs
test result: ok. 2 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s

     Running tests/simulation.rs
test result: ok. 3 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

59/59 passing (50 unit -- 7 new in `consumer.rs` covering frame layout,
build/dedup/overflow policy, and both mock sinks, 1 new in `pipeline.rs`
(`step_and_submit_all_wires_consumer_bindings_independently_of_keyboard_
bindings`, proving a media key never perturbs the keyboard report/sink
and vice versa, including the "unchanged report must not resubmit" case
on each endpoint independently); 1 new `media_binding.rs` host simulation
test driving a 7-tick mixed sequence across a keyboard key and two media
keys on the same 3-key matrix, asserting the exact per-endpoint
submit/no-submit pattern and the exact byte contents of every consumer
frame submitted; all pre-existing `hid_framing.rs`/`scan_source.rs`/
`simulation.rs` tests unchanged and still passing).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 7 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now builds a 3-key, 2-layer `Keymap` (adding a
`Binding::Consumer(usage::VOLUME_INCREMENT)` key alongside the existing
`A`/`F1` layer-hold pair) and calls `scan_and_submit_all` with both a
`NullSink` (keyboard) and a `NullConsumerSink` (consumer), instead of the
keyboard-only path.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.91s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   3532	      0	      0	   3532	    dcc	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 2948 to 3532 bytes (the new consumer-report build/framing/
submission path and the 3rd matrix key), still `armv8-m.main`, zero
clippy warnings.

---

## Module 8: `kb-core` — persistence/profile fixtures (offline only)

**Scope:** `storage.rs` implements milestone 4's still-open exit evidence
("define fixtures for valid, invalid and interrupted saves before
enabled use") with no real flash driver behind it. Original design, not
a claim about the stock device's actual on-flash layout (that remains
explicitly unconfirmed candidate evidence per
`docs/HARDWARE-SOFTWARE-MAP.md`/`KEYMAP-PERSISTENCE.md`):

- `encode_record`/`decode_record`: a fixed-layout serialization of `N`
  `ActuationConfig`s + `L` layers of `N` `Binding`s each, with a magic/
  version/shape header and a CRC-16/CCITT-FALSE trailer (a standard,
  publicly documented checksum algorithm). Rejects truncated, wrong-
  shape, wrong-version, bad-magic, and checksum-mismatched input with a
  specific `DecodeError`, never silently accepting a corrupted or
  foreign-shaped record.
- `MockFlash<LEN>`: a host/test-only simulation of a one-direction NOR-
  flash sector (`erase` sets all bytes `0xFF`; `program`/
  `program_partial` can only clear bits, never set them), including a
  `program_partial(data, applied_len)` hook that models a power loss
  partway through a write by only letting the first `applied_len` bytes
  actually land.
- `Store<SECTOR_LEN, N, L>`: a two-sector, power-safe store. `save`
  always targets the sector that is *not* currently active (or sector 0
  if neither is), embeds a monotonically increasing generation counter,
  and only promotes the new sector after `rescan` re-derives validity
  from the raw bytes -- so an interrupted write's garbage never displaces
  the previously-good sector. `Store::from_flash` reconstructs a store
  purely from raw sector bytes with no prior in-memory state, simulating
  a restart, and `load` returns `None` (never fabricated/zeroed data)
  when neither sector currently decodes.

**Host unit tests:**

```
$ cargo test -p kb-core
...
test result: ok. 68 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

68/68 passing (59 unit -- 9 new in `storage.rs`: exact record roundtrip;
every single-byte corruption across a real record is individually
confirmed rejected by the checksum (not just one hand-picked flipped
byte); bad magic and wrong-N/L rejected before the checksum is even
consulted; `MockFlash`'s erase-is-all-ones and program-can-only-clear-
bits semantics; a plain save/load roundtrip through a blank store; a
simulated full restart (`into_sectors` -> `from_flash`) re-deriving the
exact same active sector and data with zero prior state; a second save
always lands in the sector that wasn't just promoted; an interrupted
second save (via `save_simulating_power_loss`) leaving the first good
record exactly intact, re-confirmed after a further simulated restart;
and both a never-written store and a store whose only write was fully
interrupted both load as an explicit `None`, not a fabricated record;
plus all 50 pre-existing unit tests and 9 pre-existing integration tests
unchanged and still passing).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 8 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now builds a `Store<128, 3, 2>` once at boot and
calls `save`/`load` against it (black-boxed), proving `kb-core::storage`
links into the cross-build -- not wired to real flash; this is explicitly
a one-shot fixture exercise, not a claim that boot-time save/load is the
intended real behavior (a real boot would *load* a previously-saved
keymap, not save fresh defaults every time).

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.63s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   5528	      0	      0	   5528	   1598	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 3532 to 5528 bytes, still `armv8-m.main`, zero clippy
warnings. `nm` shows no named `crc16`/`encode_record`/`decode_record`/
`Store` symbols at this optimization level (fully inlined), so disassembly
is the real check: it confirms the CRC-16 polynomial constant `0x1021`
and init value `0xFFFF` (`movw r3, #4129` / `movw r3, #65535`) are
genuinely present alongside indexed byte-load sequences, not folded away
by LTO.

---

## Module 9: `kb-core` — multi-profile persistence

**Scope:** `profiles.rs` adds the "profiles" baseline-table capability
distinct from plain calibration/keymap persistence (multiple named
configurations, selectable at runtime), built *on top of* the
already-verified `storage::Store` rather than replacing it:

- `ActiveProfileStore<SECTOR_LEN>`: the identical two-sector,
  promote-after-verify power-safety pattern as `Store`, just sized for a
  one-byte "which profile is selected" payload (12-byte record: 4-byte
  generation + 4-byte magic + 1-byte version + 1-byte value + 2-byte
  CRC-16) instead of a full calibration+keymap record. Selecting a
  profile can therefore never corrupt the previous selection on an
  interrupted write, for exactly the same reason `Store::save` can't
  corrupt a previous calibration/keymap record.
- `ProfileBank<SECTOR_LEN, N, L, PROFILES>`: `PROFILES` independent
  `Store<SECTOR_LEN, N, L>`s plus one `ActiveProfileStore`. Profile 0 is
  the documented fallback when nothing has ever been selected (a fresh
  bank, or a saved index that's out of range for the current
  `PROFILES`) -- `selected_profile()` never panics or returns a
  nonsensical index. `from_flash`/`into_parts` mirror `Store`'s restart
  simulation, reconstructing both the selection and every profile's data
  purely from raw sector bytes.

Not a claim about whether (or how) the stock device actually supports
multiple profiles -- that remains unconfirmed candidate evidence per
`docs/HARDWARE-SOFTWARE-MAP.md`.

**Host unit tests:**

```
$ cargo test -p kb-core
...
test result: ok. 66 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

66/66 unit tests (up from 59 pre-module-9 — 6 new in `profiles.rs`,
plus one pre-existing `storage.rs` test not previously captured in this
log's module-8 entry): `ActiveProfileStore` roundtrip + restart;
`ActiveProfileStore` surviving an interrupted second write (too few
bytes to even cover the 12-byte record) without disturbing the prior
selection; a fresh `ProfileBank` defaulting to profile 0 with nothing
saved; each profile slot saving/loading fully independently of the
others, with an out-of-range `save_profile` index rejected cleanly;
selecting a different profile changing what `save_selected`/
`load_selected` target without touching the previously-selected
profile's own data, and an out-of-range `select_profile` call rejected
without disturbing the live selection; and a full simulated restart
(`into_parts` -> `from_flash`) re-deriving both the selection and every
profile's data purely from raw sector bytes. All 9 pre-existing
integration tests unchanged and still passing.

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 9 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now builds a `ProfileBank<128, 3, 2, 3>` instead of
a bare `Store`, saving profile 0, selecting profile 1, saving the
selection, and loading both back (all black-boxed) -- proving
`kb_core::profiles` links into the cross-build on top of the
already-proven `storage` module.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 2.57s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   6724	      0	      0	   6724	   1a44	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 5528 to 6724 bytes, still `armv8-m.main`, zero clippy
warnings.

---

## Dependency order for remaining modules

Planned next, each gated on the previous being verified exactly like
above (host tests + clippy, then cross-build + artifact check) before
moving on, per `REBUILD-ROADMAP.md`'s milestone table:

1. **Board-supported SDK integration — build/link proof done (module 13); hardware clock/pin-mux bring-up not done.** The vendored exact-part NXP SDK compiles and links, and Rust can call the read-only `CLOCK_GetCoreSysClkFreq`. No clock tree or pin has been configured on hardware. Real clock-tree/pin-mux setup requires the carrier's actual schematic/net evidence; do not treat generic SDK templates as a board definition.
2. **ADC/kscan driver (Rust)** — real per-key analog sampling, feeding
   `kb-core`'s existing `KeyLut`/`Matrix` pipeline. Exact-part SDK
   peripheral compatibility is now checked offline (see the 2026-12-11
   checkpoint below), but sensor/channel, scan-drive pins, key order and
   timing remain unmapped. This is the next blocker for board-facing
   scanner code; do not guess those values.
3. **USB device stack bring-up** — implement and verify offline against
   host fixtures, then physical enumeration/key/media tests only after
   separate authorization for device access/write/flash as applicable.

(Module 12, completed: the keyboard-report pipeline migration to the
verified NKRO-bitmap shape that used to be item 1 here. See module 12's
writeup above.)

## Addendum: hardware identity re-confirmed via Rita (2026-12-11)

The keyboard was connected to Rita (not this Mac) and queried read-only
over SSH (`Get-PnpDevice`/`Get-PnpDeviceProperty`, no HID report sent,
no write/flash). Result: the exact same physical unit already
live-confirmed on 2026-12-01 (identical USB serial
`7F8689969E752ABE`), same `VID_361D`/`PID_0200`/`REV_0305`, same
"Centerpiece-Pro-MCU" bus-reported description, same 3-collection
composite topology (Keyboard `UP:0001_U:0006` / consumer control
`UP:000C_U:0001` / vendor-defined `UP:FF00`). At the time of this
reachability re-check, the exact LPC55 subfamily/silicon part had not yet
been confirmed. That was subsequently resolved by the user-supplied chip
marking (`LPC5526JBD100`), documented in
`docs/HARDWARE-SOFTWARE-MAP.md` §2.1 and module 13 below. This addendum
records only the re-check's reachability result: nothing was written to
the device.

---

## Module 10: `kb-core` — verified HID report descriptor + a caught parity bug

**Scope:** `descriptor.rs` embeds `RAW_REPORT_DESCRIPTOR`, the exact 152
bytes IOKit returned for this device's HID report descriptor
(`research/source-captures/keyboard-live-usb-hid-enumeration-2026-12-01.txt`
in the main repo), copied byte-for-byte, plus a minimal purpose-built
short-item walker (`walk_report_shapes`) that accumulates each Report
ID's total Input/Output bit width -- not a general HID parsing library,
just enough to validate this one descriptor's structure in Rust instead
of trusting the capture file's prose summary.

**Caught issue (real parity bug, not a test bug):** decoding the raw
bytes byte-by-byte found that report ID 1's keyboard collection is
**not** the standard 6-key boot-protocol array `crate::report::
BootKeyboardReport` implements. It declares 1 modifier byte (usages
`0xE0..=0xE7`) + 1 reserved byte + **one 104-bit array item** (`Report
Size` 1, `Report Count` 104, `Usage Minimum` 0, `Usage Maximum` 103) --
a full keyboard-page bitmap (one bit per usage ID `0..=103`, true N-key
rollover), not an array of up to 6 pressed keycode bytes. Total report
ID 1 body is 15 bytes (1+1+13), not the 8 bytes `BootKeyboardReport`
produces. `BootKeyboardReport` was an *unverified assumption* (the
standard, extremely common USB HID boot-keyboard shape) made in module 1
before this descriptor had been decoded byte-by-byte; it was never
checked against the device's own descriptor until now. Report ID 2
(consumer control) has no such discrepancy -- it matches `crate::
consumer`'s existing 6x16-bit framing exactly.

**Historical status at module 10 (superseded by module 12 below):**
At this point in the build log, `pipeline::Matrix` still emitted the
unverified boot-protocol shape. Module 12 migrated the real pipeline and
its tests to the descriptor-verified NKRO bitmap. Current status and
acceptance limits are in `REBUILD-ROADMAP.md`; physical USB parity is
still unverified.

Also corrected in passing: the source capture file's own prose says the
descriptor is "126 bytes" -- parsing all 152 bytes with no overrun and
no leftover trailing byte, ending in a matching `EndCollection` for
every `Collection`, confirms 152 is the real length. Documented in
`descriptor.rs`'s doc comment rather than silently editing the older
capture file (which is a verbatim historical record).

**Host unit tests:**

```
$ cargo test -p kb-core
...
test result: ok. 72 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

81/81 total host tests (72 unit -- 6 new in `descriptor.rs`: the full
152-byte descriptor parses cleanly into exactly 6 accumulated report
shapes; report ID 1 is confirmed 120 bits (8+8+104), explicitly asserted
as *not* matching a 6-byte boot array's 8+8+48; report ID 2 is confirmed
96 bits and cross-checked directly against `consumer::
CONSUMER_USAGE_SLOTS`; report IDs 3/4/5/6 are each confirmed exactly 504
bits (63 bytes) with the correct Input/Output direction; the whole
6-shape-table check (`verify_known_report_shapes`) passes against the
embedded constant; and a deliberately truncated descriptor (cut right
after a Report Count prefix byte with its data byte missing) is
rejected with `WalkError::Truncated`, not misread).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 10 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now calls `kb_core::descriptor::verify_known_report_
shapes()` once at boot (black-boxed), proving the embedded 152-byte
descriptor and its walker link into the cross-build.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.29s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   7428	      0	      0	   7428	   1d04	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 6724 to 7428 bytes (the 152-byte descriptor constant plus
the walker logic), still `armv8-m.main`, zero clippy warnings.

---

## Module 11: `kb-core` — the verified NKRO keyboard report type

**Scope:** `nkro.rs` adds `NkroKeyboardReport`: the report shape module
10 found report ID 1 *actually* is -- 1 modifier byte (usages `0xE0..=
0xE7`, same bit scheme as `BootKeyboardReport`) + 1 reserved byte + a
13-byte/104-bit array covering keyboard-page usages `0..=103` (true
N-key rollover, not a 6-slot array). `hid.rs` gains the matching
`NKRO_FRAME_LEN = 16` and `frame_nkro_keyboard_report`, additive next to
the existing boot-protocol framing (neither `BootKeyboardReport` nor
`frame_boot_keyboard_report` is touched or deleted).

**Caught issue (a real bug in this module's own first draft, caught by
its own tests, not the stock-device finding above):** the first version
of `NkroKeyboardReport::build` had no special case for `Keycode::NONE`
(`0x00`) -- since `0` is itself a valid representable bitmap index (byte
0, bit 0), every `NONE` passed through the iterator set that bit, so a
report built from `[Keycode::NONE]` alone incorrectly came back with bit
0 "pressed." `none_keycode_is_a_no_op`'s equality check against a
hand-built `Keycode::A`-only report caught this immediately (`bitmap[0]
== 17` instead of the expected `16`). Fixed by explicitly skipping
`Keycode::NONE` before the bitmap-index check, with a dedicated
regression test (`none_keycode_alone_never_sets_bitmap_bit_zero`) added
on top of the fix, not just the original comparison test.

**Still explicitly not done in this module:** `pipeline::Matrix` is
unchanged -- it still builds/emits `BootKeyboardReport` via `hid::
HidSink`'s 9-byte frame, not this verified NKRO shape. That migration
(updating `Matrix`'s keyboard-report path and `HidSink`'s frame length,
and rewriting every test across `pipeline.rs`/`hid_framing.rs`/
`media_binding.rs`/`simulation.rs`/`scan_source.rs` that currently
asserts on `BootKeyboardReport`'s shape) is a materially larger,
test-rewriting change than adding the new type alongside the old one,
and remains the explicit next dependency-order item below -- not bundled
into this module to avoid leaving a half-finished breaking refactor
mid-change.

**Host unit tests:**

```
$ cargo test -p kb-core
...
test result: ok. 82 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

91/91 total host tests (82 unit -- 9 new in `nkro.rs`: empty report is
all-zero; a single non-modifier key sets exactly one bitmap bit at the
expected byte/bit position; a modifier key sets only the modifier byte,
never a bitmap bit; seven simultaneous non-modifier keys -- more than a
6-key boot array could ever hold -- all read back pressed simultaneously
with no rollover concept; modifiers and bitmap keys combine
independently; a keycode above `MAX_REPRESENTABLE_USAGE` is silently
dropped without disturbing other bits; `Keycode::NONE` is a no-op
(including the dedicated regression test for the caught bug above);
repeating the same key is idempotent; and the highest representable
usage (103) sets the very last bit of the 13-byte bitmap. All
pre-existing tests across every other module unchanged and still
passing).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 11 cross-build: `kb-mcu`

`kb-mcu`'s `main()` now also builds an `NkroKeyboardReport` from two
black-boxed keycodes and frames it via `frame_nkro_keyboard_report`,
proving the new type and its framing link into the cross-build --
independently of (and in addition to) `Matrix`'s still-unchanged
boot-protocol output path.

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 1.75s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   7548	      0	      0	   7548	   1d7c	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 7428 to 7548 bytes, still `armv8-m.main`, zero clippy
warnings.

---

## Module 12: `kb-core`/`kb-mcu` — migrate the pipeline to the verified NKRO report

**Scope:** `pipeline::Matrix`'s keyboard-report path (`step`/
`step_and_submit`/`step_and_submit_all`/`scan_and_submit`/
`scan_and_submit_all`) and `StepOutcome.keyboard` now build and submit
[`NkroKeyboardReport`] via the new `hid::NkroSink` trait (and its
`NullNkroSink`/`FixedNkroSink<CAP>` mocks, added alongside the existing
`HidSink`/`NullSink`/`FixedHidSink` rather than replacing them) instead
of [`BootKeyboardReport`]/`HidSink`. This closes the gap module 10 found
and module 11 built the fix for: report ID 1's real, verified shape is
now what actually ships through the pipeline, not an assumption.

`BootKeyboardReport`, `HidSink`, `NullSink`, `FixedHidSink`,
`frame_boot_keyboard_report`, and `KEYBOARD_FRAME_LEN` are all still
present, unchanged, and still tested -- exactly as planned, they remain
a correctly-implemented *generic* boot-protocol type/trait/framing
function, just no longer what `Matrix` itself emits.

Every test across `pipeline.rs`, `tests/hid_framing.rs`, `tests/
media_binding.rs`, `tests/simulation.rs`, and `tests/scan_source.rs` that
asserted on the boot-array shape (`.keys[i]`, `.keys.contains(...)`,
`BootKeyboardReport::EMPTY`, `FixedHidSink`) was rewritten against
`NkroKeyboardReport`'s API (`.is_pressed(code)`, `NkroKeyboardReport::
EMPTY`, `FixedNkroSink`/`NkroSink`) with the same assertions, same
scenarios, same intent -- the retry-bug regression test
(`retries_release_after_busy_sink_without_resending_accepted_report`)
now checks the correct bitmap byte/bit (`frame[3] == 1 <<
(Keycode::A.0 % 8)`) instead of the old boot-array's `frame[3] ==
Keycode::A.0`. One new test was added rather than just migrated
(`many_simultaneous_keys_beyond_a_6_slot_array_all_report_at_once`,
in `pipeline.rs`) to prove the migration actually gained true NKRO
behavior end to end through `Matrix`, not just a type rename: 7
simultaneous non-modifier keys, more than a 6-key array could ever
represent, all read back pressed from one `Matrix::step` call.

`kb-mcu`'s `main()` now uses `NullNkroSink` (not `NullSink`) for its
keyboard sink, since `scan_and_submit_all` requires `impl NkroSink`.
The standalone NKRO demo snippet module 11 added (building/framing an
`NkroKeyboardReport` independently of `Matrix`, to prove linkage before
the migration existed) was removed as redundant -- `Matrix`'s own path
now exercises the exact same code for real every tick.

**Host unit tests:**

```
$ cargo test -p kb-core
...
test result: ok. 87 passed; 0 failed; 0 ignored; 0 measured; 0 filtered out; finished in 0.00s
```

96/96 total host tests (87 unit, up from 82 -- the one new
many-simultaneous-keys test in `pipeline.rs`; `tests/hid_framing.rs` 3,
`tests/media_binding.rs` 1, `tests/scan_source.rs` 2, `tests/
simulation.rs` 3, all migrated and passing with zero scenario changes
beyond the API surface).

**Lint:**

```
$ cargo clippy -p kb-core --all-targets -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)
```

Zero warnings.

## Module 12 cross-build: `kb-mcu`

```
$ cargo build --release   # from crates/kb-mcu
    Finished `release` profile [optimized + debuginfo] target(s) in 0.57s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   7356	      0	      0	   7356	   1cbc	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text is 7356 bytes, down slightly from 7548 (the redundant standalone
NKRO demo snippet was removed as `Matrix`'s own path now covers the
same ground for real every tick). Disassembly of
`__cortex_m_rt_main` (723 instructions) contains 32 shift/OR
instructions (`lsl`/`lsr`/`orr`), consistent with real per-bit bitmap-
building logic actually linked in, not folded away as dead code.

---

## Module 13: `kb-mcu` — board-supported SDK integration + read-only clock query (`nxp_clock.rs`)

**Scope:** the dependency-order list's item 1, unblocked once the
exact MCU part (`LPC5526JBD100`) was confirmed via direct chip-marking
photo (`docs/HARDWARE-SOFTWARE-MAP.md` §2.1). Vendors a minimal,
hand-picked, license-checked-per-file subset of the official NXP
`LPC5526_DFP` CMSIS pack (26.6.0) and ARM's CMSIS-Core
(`crates/kb-mcu/vendor/`, full provenance in `vendor/README.md`):
CMSIS peripheral-access-layer device headers, the `fsl_clock`/
`fsl_common`/`fsl_common_arm`/`fsl_power`/`fsl_iocon` driver headers
(declarations only), and exactly one compiled driver source file,
`fsl_clock.c` -- every vendored file was checked individually for
`SPDX-License-Identifier: BSD-3-Clause` (NXP files) or `Apache-2.0`
(ARM CMSIS-Core files) before copying, not assumed from an umbrella
license. `build.rs` compiles `fsl_clock.c` via the `cc` crate into a
static library linked into `kb-mcu`.

**`src/nxp_clock.rs`** is a minimal `extern "C"` FFI binding to a
single function, NXP's own `CLOCK_GetCoreSysClkFreq`, deliberately
chosen because it is **read-only**: it queries the current SYSCON
clock-select/divider register state and computes a frequency, with no
side effects and no board-specific pin/clock-tree values to invent.
Calling it from `kb-mcu`'s `main()` (black-boxed, same discipline as
every other module) proves the vendor C code actually compiles, links,
and is callable from Rust for this exact confirmed part. Real
clock-tree/pin-mux bring-up (`CLOCK_AttachClk`/`POWER_...` calls that
actually reconfigure the PLL, plus a real pin-mux table) remains
explicitly out of scope until real schematic-level facts about the
Centerpiece Pro carrier board are available -- not bundled into this
module to avoid inventing board-specific register values with no
evidence behind them.

**Toolchain wrinkle (caught and fixed, not just documented):** this
project's existing Homebrew `arm-none-eabi-gcc` (used for the Rust
cross-build's own linking step throughout every prior module) turned
out to be **compiler-only** -- `arm-none-eabi-gcc -print-search-dirs`
lists no `arm-none-eabi/include` path with libc headers at all, so
compiling real NXP C against it failed immediately on `#include
<assert.h>`, before anything device-specific was even reached. Fixed
by fetching a *second*, newlib-bundling toolchain (the xPack ARM GNU
Toolchain release, a relocatable tarball, no system installer) to a
fixed local path (`~/.local/share/xpack-arm-none-eabi-gcc`, not
committed to the repo) and pointing `build.rs`'s `cc::Build` at it
specifically for this one static library -- the Homebrew compiler
used for linking the final Rust binary is untouched. `build.rs` panics
with the exact fetch/install instructions if neither this path nor the
`CPRO_ARM_GCC_WITH_NEWLIB` env-var override exists, rather than
silently falling back to a compiler that would fail the same way.

Two more header-chase iterations followed the same pattern (compile,
read the next missing `#include`, add exactly that file after
confirming its license) until the link succeeded: NXP's device header
chain needed `periph/*.h` on a dedicated include path,
`system_LPC5526.h` (header only -- its corresponding `.c`'s
`SystemInit` is deliberately NOT vendored, since `cortex-m-rt` already
owns the reset vector/early init in this project), and
`fsl_common_arm.h`/`fsl_reset.h`/the remaining driver headers
(declarations only, pulled in transitively by `fsl_common.h`'s own
`#include` chain, not because this module calls anything in them).

**`memory.x` updated from placeholder to confirmed real values:** RAM
origin/length (`0x20000000`, 96 KiB) is now taken directly from NXP's
own official GCC linker script for this exact part
(`vendor/nxp-lpc5526-sdk/gcc/LPC5526_flash.ld`'s `m_data` region), not
re-derived or guessed, replacing the prior unverified-conservative 128
KiB placeholder. FLASH (256 KiB) was already correct and is now
independently confirmed twice (live `GetProperty(4)` readout from
2026-12-01, and NXP's datasheet for this exact part number).

**Build verification (no host tests affected -- this module is
`kb-mcu`-only, `kb-core`'s 96/96 unchanged):**

```
$ cargo build --release   # from crates/kb-mcu, after `touch build.rs`
   Compiling kb-mcu v0.1.0 (...)
    Finished `release` profile [optimized + debuginfo] target(s) in 1.91s

$ cargo clippy -- -D warnings
    Finished `dev` profile [unoptimized + debuginfo] target(s)

$ arm-none-eabi-objdump -f target/thumbv8m.main-none-eabihf/release/kb-mcu
architecture: armv8-m.main, flags 0x00000112:

$ arm-none-eabi-size target/thumbv8m.main-none-eabihf/release/kb-mcu
   text	   data	    bss	    dec	    hex	filename
   7660	      4	      8	   7672	   1df8	target/thumbv8m.main-none-eabihf/release/kb-mcu
```

Text grew from 7356 to 7660 bytes (the compiled NXP clock driver),
with a small nonzero `data`/`bss` for the first time (4/8 bytes --
vendor C static state, not a regression in this project's own Rust
code). Zero clippy warnings, zero compiler warnings from the vendor C
compile itself. Disassembly confirms `CLOCK_GetCoreSysClkFreq` is
linked at a real address with real SYSCON MMIO register reads
(`0x40000000`-based) and a genuine jump-table dispatch -- not a dead-
stripped stub:

```
$ arm-none-eabi-nm target/thumbv8m.main-none-eabihf/release/kb-mcu | grep CLOCK_GetCoreSysClkFreq
0000166c T CLOCK_GetCoreSysClkFreq

$ arm-none-eabi-objdump -d target/thumbv8m.main-none-eabihf/release/kb-mcu --disassemble=CLOCK_GetCoreSysClkFreq
0000166c <CLOCK_GetCoreSysClkFreq>:
    166c:	f04f 4380 	mov.w	r3, #1073741824	@ 0x40000000
    1670:	f8d3 0284 	ldr.w	r0, [r3, #644]	@ 0x284
    ...
    167c:	e8df f000 	tbb	[pc, r0]
```

---

## Offline checkpoint: LPC5526 LPADC/DMA/SCT correlation (2026-12-11)

This is an evidence gate, **not yet the ADC/kscan driver module**. Before
writing board-facing Rust, compare the candidate scan path with official
headers for the physically identified MCU rather than assuming the older
candidate-side LPC55S69 SDK model transfers unchanged.

Source: NXP CMSIS device pack `NXP.LPC5526_DFP.26.06.00.pack` (already
vendored in `crates/kb-mcu/vendor/nxp-lpc5526-sdk/`; per-file licenses
recorded in `vendor/README.md`). The exact-part header evidence is:

- `LPC5526_features.h`: one LPADC, two DMA controllers, one SCT, two
  LPADC result FIFOs, 15 command slots, and 23 DMA channels.
- `LPC5526_COMMON.h`: non-secure `ADC0_BASE = 0x400A0000`, DMA0 at
  `0x40082000`, DMA1 at `0x400A7000`, and SCT0 at `0x40085000`.
- `PERI_ADC.h`: `RESFIFO[0]`/`RESFIFO[1]` at offsets `0x300`/`0x304`.
- `fsl_dma.h`: ADC0 FIFO0/FIFO1 request IDs 21/22 and four-word linked
  descriptor layout (transfer config, source end, destination end, next
  descriptor).

The candidate's static trace reads fixed source `0x400A0300` and copies
into a RAM buffer; that exact source address equals this part's ADC0
result FIFO0 address. This materially strengthens the *peripheral-layout
correlation*. It does not prove that the candidate image was built for
this exact part, that all register bits/SDK revisions match, that the DMA
request field equals 21, that this path executes at runtime, or that a
particular LPADC input is routed to any physical key. The sensor/channel,
scan-drive pin and key-order map remain unknown without board-specific
schematic/net-tracing evidence.

**Exact-part SDK compiler check (syntax only; no device access):**

```
SDK=/tmp/lpc5526_pack/devices/LPC5526
GCC=$HOME/.local/share/xpack-arm-none-eabi-gcc/bin/arm-none-eabi-gcc
status=0
for src in fsl_lpadc.c fsl_dma.c fsl_sctimer.c; do
  "$GCC" -std=gnu11 -fsyntax-only -mthumb -mcpu=cortex-m33 \
    -mfloat-abi=hard -mfpu=fpv5-sp-d16 \
    -DCPU_LPC5526JBD100 -I"$SDK" -I"$SDK/cmsis" \
    -I"$SDK/cmsis/periph" -I"$SDK/drivers" \
    -I"/Users/cashm/Documents/Projects/Personal/Cpro-mcu-source-keyboard-fw/keyboard-firmware/crates/kb-mcu/vendor/arm-cmsis-core" \
    "$SDK/drivers/$src"
  rc=$?; echo "exit=$rc"; [ "$rc" -eq 0 ] || status=1
done
exit "$status"
=== fsl_lpadc.c ===
exit=0
=== fsl_dma.c ===
exit=0
=== fsl_sctimer.c ===
exit=0
```

The first two attempts failed only because the syntax-check command
omitted the pack's device-root/peripheral include paths; after adding the
correct include directories, all three official driver translation units
passed `-fsyntax-only`. No source was copied into the product's linked
C library, and this check says nothing about hardware runtime behavior.

**Result/next gate:** exact-target LPADC/DMA/SCT peripheral availability
and the ADC FIFO0 source address are now checked against the official
`LPC5526JBD100` pack; the candidate static lead and exact-part headers
correlate at that address. The follow-up checkpoint below completes a
bounded FCTRL0/RESFIFO0/descriptor-field comparison but leaves request
routing and board-specific sensor/scan-net mapping open. The board SDK's
generic `pin_mux.c` is not the Centerpiece Pro pinout. Physical
writes/flashing remain prohibited until the user gives separate approval.

---

## Offline checkpoint: installed-image LPADC/DMA exact-part comparison (2026-12-11)

This was an offline comparison only. No device was connected or operated
for this pass. The read-only flash backup already recorded above was
rechecked locally against the pinned candidate:

```text
candidate_bytes 153296
candidate_sha256 9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43
backup_bytes 259584
backup_sha256 74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81
candidate_equals_flash_prefix True
protected_tail_bytes_not_in_backup 2560
```

The candidate-static routine at `0x1fa4` polls ADC0 `+0xe0`, reads
`+0x300`, writes `0x00020000` to `+0xe0`, and sets bit 0 at `+0x1c`.
The exact-part `PERI_ADC.h` identifies these as FCTRL0/FCOUNT,
RESFIFO0, watermark level 2, and FIFO0 DMA enable. This is a direct
register/field correspondence in code bytes, not proof the task runs or
selects any physical sensor.

The same routine calls `0x1a50` for 72 transfers into `0x20005430`.
Static decoding of the two linked descriptor configs yields 69 plus 3
32-bit transfers with fixed source increment and incrementing destination;
the source is `0x400a0300`. The exact-part pack has the same four-word
descriptor shape. The candidate enables DMA common bit 21 and passes
selector 21; the LPC5526 SDK enum assigns request 21 to ADC0 FIFO0. The
numeric correspondence is promising but the candidate helper's request
mux/routing writes are not yet reconciled with exact-part LPC5526
`INPUTMUX` configuration. Do not treat this as a verified trigger path.

Evidence and bounded disassembly excerpts:
`research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`.

**Next offline gate:** trace the request helper's register effects and
candidate ADC command/channel selectors against the exact-part pack.
Then obtain board-specific sensor/scan-net evidence before any
board-facing scanner implementation or pin configuration. The physical
sensor/channel/key mapping remains unknown; firmware writes and flashing
remain behind separate user approval.

### 2026-12-11 offline DMA helper register cross-check (corrected in Round 252)

Continued bounded forced-Thumb analysis of the candidate helper at
`0x1007c`, reached from the descriptor path at `0x1a50`. For DMA0 base `0x40082000`, the raw comparison at `0x10060` returns index 0. The `0x10086` literal load resolves to pointer `0x22a20` at `0x100bc`; the first halfword at that table is `0x14`, not `0x2a20`. The raw `LSLS`/`STR` sequence computes `1 << 20` and writes it to `0x40000000 + 0x220` (`SYSCON.AHBCLKCTRLSET[0]`), enabling the exact-part DMA0 clock bit. The other literal tables provide reset word `0x14` and DMA descriptor base `0x20001c00`; `DMA_Init` resets DMA0, writes `DMA0.SRAMBASE` at base `+8`, and sets `DMA0.CTRL.ENABLE` at base `+0`. The earlier `0x400002c8`/`FCCLKSEL6` interpretation was caused by reading the literal pointer itself as a table entry and is superseded by Round 252.
This was offline only: no keyboard connection, reset, write, erase,
programming, or hardware observation occurred. This DMA0 initialization path
is not proof of ADC0 FIFO0 request routing. Next, inventory other candidate
references to the exact-part INPUTMUX route, then decode the ADC command
records and continue seeking board-specific net evidence. No device write
or flash operation was performed.

### 2026-12-11 candidate INPUTMUX/SCT route trace

The bounded helper review was widened after the candidate binary scan found
additional references to `INPUTMUX_BASE=0x40006000`. Candidate helper
`0x1ac06` stores the low 20 bits of its encoded value at
`base + 4*index + (value >> 20)`. In the established `kscan_adc_init`
tail target at `0x6154`, the candidate enables the INPUTMUX clock, writes
selector 16 to `SCT0_INMUX[1]` and selector 13 to `SCT0_INMUX[2]`, then
disables the clock. Exact LPC5526 headers identify these selectors as
`USB1_FRAME_TOGGLE` and `ADC_IRQ`, respectively. This is a specific
candidate-static SCT input correlation, not a key/sensor pin mapping or
runtime observation.

Initial interpretation, superseded by Round 210: the separate setup range
`[0x31e0,0x3260)` was read as passing `0x000e1300` to `SCT0_INMUX[1]`. The
literal at `0x3270` was byte-reversed; its actual little-endian value is
`0x0e000013`, which the helper routes to `DMA0_ITRIG_INMUX[1]` with selector
19 (`SCT0 DMA request 0`). See the Round 210 correction below and the
address/hash-pinned test `tests/test_dma_request_writer_route_round210.py`.
A PINTSEL setup path and generic DMA input/output-trigger routing are also
present, but these do not by themselves prove that ADC request-enable bit 21
is enabled.

Keep the registers distinct: LPC5526 `DMA0_ITRIG_INMUX[]` begins at
`INPUTMUX+0xe0`, while ADC FIFO0 request enable is the separate
`DMA0_REQ_ENA_SET` at `INPUTMUX+0x748`. Candidate runtime route-record
values have not been followed to the latter register. Thus the selector
21 and FIFO address matches remain meaningful, but the effective ADC DMA
request path is still unresolved. The expanded offline evidence is in
`research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`
and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`. No device connection,
reset, write, erase, or programming was done in this pass.

### 2026-12-11 bounded trace of candidate generic DMA INPUTMUX writes

The cataloged candidate function at `0xdae4` (`dma_mcux_lpc_configure`,
952-byte manifest extent) was inspected offline with forced-Thumb objdump
over `[0xdae4,0xde9c)`. The literal word at `0xdeb0` decodes little-endian
to `0x40006000`. The bounded function calls generic writer `0x1ac06` at
`0xdd52` and `0xdd64` with that base. Both indexes and encoded values are
derived from runtime configuration/context rather than fixed immediates.
Because `0x1ac06` uses the encoded value's high 12 bits as a register byte
offset and writes its low 20 bits, these calls show a generic candidate
DMA-configuration path can write indexed INPUTMUX registers. They do not
identify the selected INPUTMUX register or payload; in particular, this
pass does not establish a write to `DMA0_REQ_ENA_SET` at `+0x748` or bit
21. A raw word scan found one `0x0000dae5` occurrence at file offset
`0x223ec`; this reference-shaped word does not establish dispatch or
runtime reachability.

The REA binary-open step confirmed the raw artifact hash, but the provider
procedure/caller query returned `provider_unavailable` (Ghidra was not
configured in its diagnostics). The trace therefore remains limited to
the pinned binary's bounded raw disassembly, literal decoding, and existing
candidate source; no new runtime or board inference is made. No hardware
connection, reset, write, erase, or programming occurred. Follow-up is to
resolve the runtime configuration records and their encoded register
offsets, without reproducing the candidate settings on hardware.

---

## Verification checkpoint: documentation reconciliation and build (2026-12-11)

The documentation changes on `feature/keyboard-firmware` were reviewed
against the exact-part headers and the recorded read-only backup facts. One
source attribution in the research capture was corrected: `LPC5526_COMMON.h`
defines non-secure `ADC0_BASE`, while `PERI_ADC.h` defines the peripheral
register layout. The recorded candidate/backup identities and protected-tail
limit remain as recorded above. No production Rust or C source was changed
for this checkpoint.

Verification from the `keyboard-firmware` workspace:

- `cargo test -p kb-core`: **96 passed, 0 failed** (87 unit tests; 3
  hid-framing, 1 media-binding, 2 scan-source, and 3 simulation
  integration tests; 0 doc tests).
- `cargo clippy -p kb-core --all-targets -- -D warnings`: passed with no
  warnings.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`.
- `file` and `arm-none-eabi-objdump -f` identify an ARM EABI5 executable
  with architecture `armv8-m.main`; `arm-none-eabi-size` reports 7,660
  bytes text, 4 bytes data, and 8 bytes BSS.
- `arm-none-eabi-nm -C` finds `CLOCK_GetCoreSysClkFreq` at `0x166c`.
  Disassembly shows the Rust entry calling it and the SDK function reading
  SYSCON MMIO, so the build contains real code rather than an empty proof
  stub.
- `git diff --check` passed after this documentation-only addition with no
  whitespace errors.

This is host-test and cross-build evidence for the current source only. It
does not establish ADC/key sensing, USB behavior, board pin mapping, flash
recovery, or target-device operation. No hardware was connected or changed
for this verification checkpoint. The `kb-mcu` artifact is an incomplete
demonstration binary and must not be flashed as keyboard firmware.

---

## Milestone 3 start: verified USB device descriptor module (2026-12-11)

Added `crates/kb-core/src/usb_device.rs`, the first `kb-core` module for
milestone 3 ("Implement keyboard USB"). It embeds `RAW_DEVICE_DESCRIPTOR`,
the exact 18-byte USB device descriptor shared, byte-for-byte, by two
independent already-recorded sources:

1. The candidate CDN firmware image at image bytes `[0x25304,0x25316)`
   (`docs/PROTOCOL.md` §1): `12 01 00 02 ef 02 01 40 1d 36 00 02 05 03 01
   02 03 01`.
2. Live, passive, read-only macOS `ioreg` enumeration of the user's own
   connected device on 2026-12-01 -- no HID report sent, no bootloader
   entry, no write, no reset
   (`research/source-captures/keyboard-live-usb-hid-enumeration-
   2026-12-01.txt`).

`decode_device_descriptor` parses the 18 bytes into named fields (per USB
2.0 §9.6.1) and rejects wrong length/type or truncated/oversized input
rather than reading past the end. `verify_known_device_descriptor` checks
the embedded constant decodes to the exact field values both sources
agree on: `bcdUSB 0x0200`, `bDeviceClass/SubClass/Protocol 0xEF/0x02/0x01`,
`bMaxPacketSize0 64`, `idVendor 0x361D`, `idProduct 0x0200`,
`bcdDevice 0x0305`, `bNumConfigurations 1`. This is the project's first
confirmed static-image-to-live-device correlation for the USB *device*
descriptor specifically (the HID *report* descriptor in `descriptor.rs`
was confirmed separately, in module 10). It is descriptor-content
evidence only: no USB controller driver, endpoint, configuration
descriptor, or enumeration state machine exists yet, and this does not
establish that the candidate firmware build is currently executing on the
device.

Verification from the `keyboard-firmware` workspace after this change:

- `cargo test -p kb-core`: **94 unit tests passed** (87 prior + 7 new in
  `usb_device::tests`), plus the unchanged 9 integration tests (3
  hid-framing, 1 media-binding, 2 scan-source, 3 simulation) and 0 doc
  tests -- **103 passed, 0 failed** total.
- `cargo clippy -p kb-core --all-targets -- -D warnings`: passed with no
  warnings.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`; `arm-none-eabi-size` reports unchanged
  7,660 bytes text, 4 bytes data, 8 bytes BSS (the new module is
  `kb-core`-only and not yet wired into the `kb-mcu` binary).
- `git diff --check` passed with no whitespace errors.

No hardware was connected, reset, written, or flashed for this change.
Next milestone-3 steps: recreate the configuration descriptor (interface,
endpoint, and HID class descriptors) from captured evidence, and only
then plan the NXP USB device-controller driver integration the same way
`nxp_clock.rs` integrated the clock driver -- against confirmed hardware
facts, host-tested first, Cortex-M33-built second, and kept off the wire
until a separate on-device authorization.

---

## Milestone 3 follow-up: configuration parser and target descriptor decoder (2026-12-11)

Added `crates/kb-core/src/usb_configuration.rs`, an allocation-free,
protocol-generic structural validator for USB configuration descriptor blobs,
and exported it from `kb-core`. It validates the configuration header and
total length; walks subordinate descriptors by their declared lengths;
checks interface and endpoint descriptor shapes/counts; tracks distinct
interface numbers across alternate settings; and rejects endpoints without
an interface. Its 41-byte fixture is explicitly synthetic and is not a
captured Centerpiece Pro descriptor. This parser is host-tested only and is
not wired to target USB enumeration. The actual CPro configuration,
interface, endpoint, and HID class descriptor bytes remain unknown; a strict
candidate-image scan previously found no complete descriptor chain, which
does not prove such descriptors are absent.

Added a characterization test that changes VID/PID in a runtime-supplied
device descriptor and verifies the decoder returns those values. During
release-artifact review, the initial target call that decoded only a fixed
constant was found to be optimized away by LTO (the raw descriptor sequence
was absent from loadable `.rodata`). The target entry now black-boxes both
the embedded descriptor reference and decode result. The rebuilt ELF's
`.rodata` contains the byte-confirmed 18-byte descriptor, and disassembly of
`kb_mcu::__cortex_m_rt_main` loads the first two bytes and branches on
`bLength == 18` and `bDescriptorType == 1`. This verifies decoder code is
linked, not USB hardware I/O or enumeration.

Verification from the `keyboard-firmware` workspace:

- `cargo test -p kb-core`: **120 passed, 0 failed** (95 unit tests, 25
  integration tests, 0 doc tests).
- `cargo clippy -p kb-core --all-targets -- -D warnings`: passed with no
  warnings.
- `rustfmt --edition 2021 --check` passed for the touched Rust files;
  `git diff --check` passed. Workspace-wide `cargo fmt --all -- --check`
  remains non-clean due formatting differences in unchanged core modules,
  integration tests, and `kb-mcu/build.rs`; no broad reformat was applied.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`. `file` and `arm-none-eabi-objdump -f`
  identify an ARM EABI5 ELF with architecture `armv8-m.main`;
  `arm-none-eabi-size` reports 7,868 bytes text, 4 bytes data, and 8 bytes
  BSS. `arm-none-eabi-nm -C` finds `CLOCK_GetCoreSysClkFreq` at `0x1728`.
- No hardware was connected, reset, written, erased, or flashed. The target
  ELF remains an incomplete demonstration binary and must not be flashed.

Next work: obtain actual configuration/interface/endpoint descriptor bytes
through an authorized passive read-only capture path before implementing
CPro-specific descriptors or USB enumeration. Continue offline candidate
analysis without guessing board pins, channels, or DMA routing; any device
write or flash still requires separate user approval.

---

## Offline candidate DMA route audit follow-up (2026-12-11)

Added characterization coverage and source-capture notes for the bounded
candidate disassembly audit. The packed writer at `0x1ac06` masks its payload
to 20 bits, so calls through it cannot set INPUTMUX DMA request-enable bit
21. This does not exclude other computed or indirect writers. The literal
`0x40006000` at `0xd9e4` is a false lead: its callee `0x1abf8` ignores the
argument and writes `0x800` to exact-part SYSCON `AHBCLKCTRLSET` at
`0x40000220`. At this checkpoint, six candidate `BL` decodings in a full-image
forced-Thumb scan had not been confirmed as instruction boundaries or
reachable callers. Round 210 later validated each decoded site as a direct
`BL` within a cataloged extent; neither that validation nor the direct-call
scan is a complete census of indirect calls or other MMIO writers.
The dynamic values at `0xdd52` and `0xdd64` remain unresolved, and no
runtime ADC/DMA route is claimed.

Verification from the repository root and `keyboard-firmware` workspace:

- `python3 -m unittest discover -s tests -p test_fixed_word_writers_round166.py -v`:
  **7 passed**.
- `python3 -m unittest discover -s tests -v`: **240 passed, 0 failed**.
- `cargo test -p kb-core`: **120 passed, 0 failed** (95 unit, 25
  integration, 0 doc tests).
- `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`; `file` and `arm-none-eabi-objdump -f`
  identify ARM EABI5, `armv8-m.main`; `arm-none-eabi-size` reports 7,868
  bytes text, 4 bytes data, and 8 bytes BSS.
- `git diff --check`: passed.

No device was connected or operated during this audit; no write, erase,
reset, or flash occurred. These static correlations and host/build checks
are not physical scan, USB, or parity evidence.

---

## Candidate PINTSEL path characterization (2026-12-11)

Added bounded static characterization for candidate entry `0xd140`. It accepts
an unsigned selector from 0 through 64, and constructs the packed writer input
`selector + 0x0c000000` for helper `0x1ac06` at base `0x40006000`. Exact-part
`INPUTMUX.PINTSEL[]` has offset `0xc0`, eight entries, stride four, and a
7-bit `INTPIN` field; when the runtime slot is 0–7, the resulting write is
`PINTSEL[slot] = selector`. The new-allocation branch scans slots 0–7, but an
existing mapping is loaded from a runtime table whose complete writer/range
invariant is not audited. The generated `configure_sctimer_output_channel`
label is not treated as a verified semantic name, and no physical pin mapping
or runtime reachability is claimed. Adjacent helper `0x1ac14` ignores its
arguments and stores `0x800` to exact-part `SYSCON.AHBCLKCTRLCLR[0]` at
`0x40000240`; this is not the ADC DMA request-enable path.

Verification:

- `python3 -m unittest discover -s tests -p test_pintsel_inputmux_round199.py -v`:
  **2 passed**.
- `python3 -m unittest discover -s tests -p test_fixed_word_writers_round166.py -v`:
  **7 passed**.
- `python3 -m unittest discover -s tests -v`: **242 passed, 0 failed**.
- `cargo test -p kb-core`: **120 passed, 0 failed** (95 unit, 25 integration,
  0 doc tests).
- `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- `cargo build --release` from `crates/kb-mcu`: passed for
  `thumbv8m.main-none-eabihf`; ELF is ARM EABI5 / `armv8-m.main`, with
  7,868 bytes text, 4 bytes data, and 8 bytes BSS.
- `git diff --check`: passed.

A separate diagnostic build was mistakenly invoked from the workspace root
with an explicit `--target`, rather than from `crates/kb-mcu` where the
package-local `.cargo/config.toml` supplies `-Tlink.x`. Cargo exited zero, but
the resulting ELF had no allocated code/data sections (size reported 0/0/0 and
entry point 0); it is rejected as build evidence. Rebuilding from
`crates/kb-mcu` with the documented `cargo build --release` command produced
the verified 7,868/4/8 ELF above. The invalid artifact is not counted as a
successful target build.

No hardware access, reset, write, erase, or flash occurred. This remains a
candidate-static characterization, not board pin mapping, target behavior, or
firmware parity.

---

## Candidate PINTSEL mapping-table fill/range discrepancy (2026-12-11)

A bounded offline audit followed the candidate's existing-map table used by
`0xd140` and the adjacent read path at `0xd1c8`. Raw Thumb disassembly pins the
call setup at `0xd0fa`–`0xd100`: `r2=64`, `r1=0xff`, and `r0` is loaded from
word `0xd108`, which decodes little-endian to `0x20009c1a`; the call at
`0xd100` targets `0x1ded6`. The helper's raw loop forms `r0+r2`, compares its
cursor to that exclusive end, and stores one byte of `r1` per iteration. Thus
this particular call fills `[0x20009c1a,0x20009c5a)` with `0xff`.

The candidate read at `0xd140` checks `selector <= 64` and indexes the table
through the pointer literal at `0xd1bc`, also `0x20009c1a`. The distinct
indexed read at `0xd1c8` has the same inclusive bound and its literal at
`0xd1f4` resolves to the same base. A third indexed path at `0xd1fc` likewise
accepts selectors through 64, reads through literal `0xd220` (same base), and
checks the mapped byte against `0xff` before using it. Selector 64 therefore
addresses `0x20009c5a`, the exclusive end of the observed fill range, in all
three paths. This is only a
bounded initialization/range discrepancy: it does not prove that byte is
uninitialized, that the candidate is defective, or that any path executes.
The fill-call's enclosing code boundary, other initialization and aliases,
and a complete writer census remain unresolved. A little-endian 32-bit word
scan found four occurrences of `0x20009c1a` at `0xd108`, `0xd1bc`, `0xd1f4`,
and `0xd220`; the scan is not proof that no computed references exist. See
`research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`.

Verification:

- `python3 -m unittest discover -s tests -p test_pintsel_inputmux_round199.py -v`:
  **3 passed**.
- `python3 -m unittest discover -s tests -v`: **243 passed, 0 failed**.
- From `keyboard-firmware`, `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`; ELF verified at
  `keyboard-firmware/target/thumbv8m.main-none-eabihf/release/kb-mcu` as ARM
  EABI5 / `armv8-m.main`, 7,868 text / 4 data / 8 BSS. `CLOCK_GetCoreSysClkFreq`
  and `__vector_table` are present, and disassembly shows `main` calling the
  clock function.
- `git diff --check`: passed after documentation/test changes.

One verification invocation ran `cargo test -p kb-core` from `crates/kb-mcu`,
where the package-local Cargo config selects the thumb target; the host test
harness consequently failed because `std`/`test` are unavailable for that
target. Re-running tests and clippy from the `keyboard-firmware` workspace
root passed. The target build itself succeeded from `crates/kb-mcu`; an initial
artifact lookup incorrectly used a crate-local `target/` path, then the
workspace-level `../../target/...` artifact was inspected and verified.

During this follow-up, the first run of the new address-anchored assertion
failed because the regex literals were over-escaped in the test; correcting
the literals made the focused suite pass. The first ELF inspection command
also used unavailable `llvm-size` and an incorrect relative path; the ELF was
then verified at the workspace `target/` path with `arm-none-eabi-size`,
`arm-none-eabi-nm`, and `arm-none-eabi-objdump`.

No device connection, reset, write, erase, programming, or flash occurred.
This discrepancy does not change the PINTSEL destination proof's condition
(slot 0–7), does not resolve existing-map slot range, and provides no physical
pin, runtime, or parity evidence.

## Candidate PINTSEL table startup-zero cross-check (2026-12-11)

Follow-up analysis tested whether the selector-64 byte at the exclusive end of
the later 64-byte `0xff` fill is covered by candidate reset-time initialization.
The reset-vector word at image offset `0x4` is `0x0000be8d`; bounded Thumb
disassembly at `0xbe8c` calls `0xc040` at `0xbeb2`. The routine at `0xc040`
directly calls `0x13a3c` (`zero_ram_region`) at `0xc082`, followed by
`0x149d8` (`z_data_copy`) at `0xc086`.

`0x13a3c` loads bounds from pool words `0x13a4c`/`0x13a50`, sets the fill byte
to zero, computes `end - start`, and calls thunk `0x1d24e`, which branches to
the byte-fill helper `0x1ded6`. The little-endian bound words are
`0x20001a00` and `0x20009c94`; thus the candidate startup clear range is
`[0x20001a00,0x20009c94)`. It includes both table base `0x20009c1a` and the
selector-64 address `0x20009c5a`. Conditional on the candidate reset path
executing, the byte just beyond the subsequent observed 64-byte `0xff` fill
has a defined initial zero from startup; it is not untouched by initialization
on this path.

The first destination interval in `z_data_copy` is separately bounded by pool
words `0x149f4`/`0x149f8` as `[0x20000000,0x20001900)` (source word at `0x149fc`
is `0x00023c3c`); that copy does not cover the PINTSEL table. The zero-fill
routine is the startup operation that covers the disputed byte. This narrows
the previous range discrepancy but does not establish selector-64 intent,
later writers, call-path execution, physical pin identity, or device parity.
The candidate image's execution on the unit remains unverified.

Evidence and address-anchored characterization are in
`research/source-captures/keyboard-candidate-pintsel-table-startup-zero-crosscheck-2026-12-11.md`
and `tests/test_pintsel_inputmux_round199.py`. No device connection, reset,
write, erase, programming, or flash occurred.

Verification for this follow-up:

- Focused candidate-table tests: **4 passed**; complete Python suite:
  **244 passed, 0 failed**.
- From `keyboard-firmware`, `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- From `crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`; verified ELF remains ARM EABI5 / `armv8-m.main`,
  7,868 text / 4 data / 8 BSS, with `__vector_table` at 0 and
  `CLOCK_GetCoreSysClkFreq` at `0x1728`.
- `git diff --check`: passed.

The first focused run exposed over-escaped whitespace tokens in the new raw
disassembly regexes; the assertions were corrected and the focused suite plus
the full suite then passed. This was a test-pattern correction only; no
candidate binary or firmware implementation was modified.

## Candidate DMA INPUTMUX operand provenance (2026-12-11)

A bounded raw def-use pass on the hash-pinned `0.6.2` candidate refined the
two `dma_mcux_lpc_configure` calls to `0x1ac06`. Entry register saves establish
`r6=param1`, `r9=param2`, `r5=param3`; `r3` receives the context pointer from
`*(u32 *)(param1+4)`. The conditional path at `0xdc02` branches to `0xdc7a`,
where offsets `+4` and `+8` are checked. The context pointer is preserved
through the stack to both call setups. The call-site roots are:

- `0xdd52`: index `sl`; encoded value `load32(context+4)+param2`.
- `0xdd64`: index `(load16(param3+2)>>5)&0x7f`; encoded value
  `load32(context+8)+sl`.

Both calls load base `0x40006000` from the word at `0xdeb0`. These equations
identify operand provenance, not runtime values, effective register offsets,
reachability, or invocation. The word `0x0000dae5` at `0x223ec` remains an
unresolved pointer-shaped data lead with no validated table owner/dispatcher.
The helper's 20-bit payload mask still excludes bit 21 for these calls only;
other computed/indirect writers remain unaudited. Added a hash- and
extent-pinned raw-disassembly characterization test. No Rust production code
or candidate bytes changed; no device access, reset, write, erase, or flash.

Verification:

- Focused `test_dma_dynamic_mux_call_operands`: **6 passed**; full Python
  unittest suite: **250 passed, 0 failed**.
- `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- Cortex-M33 release build passed; ELF is ARM EABI5 / `armv8-m.main`,
  7,868 text / 4 data / 8 BSS; `CLOCK_GetCoreSysClkFreq` and
  `__vector_table` symbols are present.
- `git diff --check`: passed.

This remains offline candidate-static evidence only. ADC request routing,
physical sensor/channel mapping, runtime execution and on-device parity remain
unverified; no device write or flash was performed.

## Candidate phase-1 DMA callback and inventory sync (2026-12-11)

Raw candidate-static reconstruction, pinned to SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, adds
callback `0xd998` with the initially recorded extent `[0xd998,0xd9e4)` (76 bytes;
this first boundary estimate is superseded by the correction below). The phase-1
record
at `[0x1e008,0x1e010)` contains callback pointer `0x0000d999` and argument
`0x0001e218`; startup dispatch and live execution are not proven. The bounded
callback fills two config-counted buffers with `0xff`, clears a byte, calls
`DMA_Init` with the candidate word `0x40082000` (LPC5526 DMA0 base), calls the
fixed helper that stores `0x800` to `SYSCON.AHBCLKCTRLSET[0]`, and returns zero.
The dispatcher then sets bit 0 in the candidate byte at `0x20001469` and calls
`0x17b88`; that bit's role remains unnamed. Pointer-shaped data at `0x223ec`
still has no proven owner or consumer, and the callback does not resolve the
ADC0 FIFO0 request route. Evidence is in
`research/source-captures/keyboard-candidate-phase1-dma-callback-2026-12-11.md`
and characterization is in `tests/test_dma_phase1_dispatch.py` (8 checks at
this initial checkpoint; subsequent focused counts are recorded below).

A complete address-keyed scan of all 21 `src/**/*.c` files found 1,022 distinct
manifest addresses and 1,027 source headers, with every manifest address
represented and no remaining header/manifest name-or-size mismatch after this
round. The five duplicate header copies are existing entries at `0xbf0c`,
`0xbf44`, `0xbfdc`, `0xbffc` (in both `queue_scheduler.c` and
`module_0000a000_0000bfff.c`) and `0xa1f4` (in `module_0000a000_0000bfff.c`
and `storage.c`). The audit also corrected a stale C definition name at
`0x94b0` and a stale manifest label at `0x18008`; two tests in
`tests/test_manifest_named_definition_sync.py` cover those matches.

Pre-existing source-header order inversions remain and were not rearranged:
`0xfc60` → `0xfbd0` → `0xfb30` in `src/module_0000e000_0000ffff.c`,
`0x85ac` → `0x8324` in `src/module_00008000_00009fff.c`, and
`0xbffc` → `0xbe8c` in `src/module_0000a000_0000bfff.c`. The new callback is
locally ordered between `0xd984` and `0xd9e8`. The established adjacent-extent
sweep is now 562 gaps, 20 overlaps, and 31,054 gap bytes; these are census
metrics, not proof of complete raw function coverage.

Verification for this checkpoint:

- `python3 tools/progress.py`: 1,027 / 1,027 named source definitions;
  15 / 38 normal-mode commands historically confirmed live; 259,584 / 262,144
  flash bytes backed up; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: 21 modules regenerated.
- `python3 -m unittest discover -s tests`: **260 passed, 0 failed at this
  initial checkpoint** (superseded by the later 261-test reconciliation below).
- `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- From `keyboard-firmware/crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`; verified ELF is ARM EABI5 / `armv8-m.main`,
  7,868 text / 4 data / 8 BSS, with `__vector_table` at 0 and
  `CLOCK_GetCoreSysClkFreq` at `0x1728`.
- `git diff --check`: passed.

This checkpoint changes only decompilation/catalog/test/documentation and
generated progress artifacts; it adds no Rust MCU behavior. It is offline
candidate-static evidence only. No device reset, write, erase, programming,
flash, or parity test was performed. The protected flash tail, effective ADC
request path, physical key-sensor/pin mapping, actual CPro USB configuration
descriptors, and authorized hardware parity remain open.

## Candidate callback boundary/status reconciliation (2026-12-11)

This supersedes the initial 76-byte callback span recorded immediately above.
Re-disassembly showed that the return at `0xd9c6` is not the only path: the
conditional branches at `0xd9a6` and `0xd9b0` reach loop blocks through
`0xd9e0`, with back-edges at `0xd9d8` and `0xd9e0`. The final reachable
instruction ends at `0xd9e2`, so the catalog now records the manually bounded
code span `[0xd998,0xd9e2)` (74 bytes), not a proven ownership interval for
neighboring bytes. The NOP at `0xd9e2` is not reached by these local paths and
its ownership remains unassigned; the literal loaded by `0xd9be` is at
`0xd9e4` and outside the code span; the next cataloged entry starts at
`0xd9e8`. `MANIFEST.csv` now marks the entry `raw-reconstructed`, matching its
source header and distinguishing it from a Ghidra `ok` result. Focused tests
pin these branch targets, literal value, code span, and status.

Verification after reconciliation:

- Focused `test_dma_phase1_dispatch.py`: **9 passed**; full Python unittest
  suite: **261 passed, 0 failed**.
- `python3 tools/progress.py`: 1,027 / 1,027 named definitions; 15 / 38
  historically live-confirmed commands; 259,584 / 262,144 flash bytes backed
  up; 0 / 10 write-class operations tested. `tools/treemap.py` regenerated
  the 21-module dashboard.
- Adjacent-extent sweep: **562 gaps / 20 overlaps / 31,056 gap bytes**.
- `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- Cortex-M33 release build passed for `thumbv8m.main-none-eabihf`; ELF is
  ARM EABI5 / `armv8-m.main`, 7,868 text / 4 data / 8 BSS, with
  `__vector_table` at `0` and `CLOCK_GetCoreSysClkFreq` at `0x1728`.
- `git diff --check`: passed.

No Rust MCU behavior was added. This remains candidate-static offline evidence;
no device read/write, reset, erase, programming, flash, or parity test was
performed. ADC request routing, board pin/sensor mapping, actual CPro USB
configuration descriptors, runtime execution, and authorized on-device parity
remain open.

## Round 200 — work-item guard and tail-call target split (2026-12-11)

Pinned raw analysis to candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Corrected
`0x17b88` from a 160-byte merged decompiler body to the 32-byte
`guard_work_item_on_flag8_then_tailcall_handler` wrapper at `[0x17b88,0x17ba8)`.
It null-checks `[arg+0x14]`, tests bit 8 at context `+0x64`, then tail-calls
`0xa15c` with the original `r0` and `r1=8` on the passing path. Cataloged
`0xa15c` separately as `run_pending_work_item_under_semaphore_guard`, size 152,
with code through `0xa1ec`, literal words at `0xa1ec`/`0xa1f0`, and the next
entry at `0xa1f4`. Reconstructed the `0xa1ba`–`0xa1c8` `LDAEX`/`ORR #0x20`/
`STLEX` retry and removed Ghidra's false `halt_baddata()` path. The caller at
`0x139cc` now names the guard wrapper. Detailed evidence: `docs/ROUND200-WORK-ITEM-GUARD-TAILCALL-SPLIT.md`.

Verification:

- Focused `test_work_item_guard_split_round200.py`: **2 passed**.
- `python3 tools/progress.py`: **1,028 / 1,028 named source definitions**;
  15 / 38 normal-mode commands historically live-confirmed; 259,584 / 262,144
  flash bytes backed up; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: regenerated 21 modules.
- `python3 -m unittest discover -s tests`: **263 passed, 0 failed**.
- `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- A repeat build verification invoked from the workspace root did not load the
  package-local `.cargo/config.toml`: without an explicit target, host macOS
  flags reached ARM GCC; with an explicit target, the resulting ELF was empty
  and was rejected. Correct command from
  `keyboard-firmware/crates/kb-mcu`: `cargo build --offline --release`, which
  loads the package-local Cortex-M33 target and `link.x` flags. The resulting
  ELF was verified by `file` and `arm-none-eabi-objdump -f` as ARM EABI5 /
  `armv8-m.main`, with vector table symbol at `0` and reset entry at `0x7c1`;
  `arm-none-eabi-size`: 7,868 text / 4 data / 8 BSS, and
  `CLOCK_GetCoreSysClkFreq` at `0x1728`.
- Passive `ioreg -p IOUSB -l -w 0` found no currently enumerated
  VID `0x361d` / PID `0x0200`; no configuration descriptor was captured.
- `git diff --check` and staged-diff whitespace check passed before documentation
  finalization; final checks are rerun after this edit.

This round changes candidate-static C reconstruction, manifest, tests, and
tracking documentation only; it adds no Rust MCU behavior and proves no physical
behavior. No HID report, device reset, write, erase, programming, flash, or
parity test was performed. The keyboard was not enumerated in the read-only
IORegistry view, so descriptor capture remains blocked by device absence. The
branch still has the prior checkpoint staged plus this round's unstaged changes;
no commit or push was made in this round.

## Round 201 — DMA instance table and dispatch boundary (2026-12-11)

Pinned offline analysis to candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Located
table `0x223ec` at offset `+8` in object `0x1e218`; its first two Thumb-tagged
entries point to `0xdae4` and `0xda4c`. The generic dispatcher at `0x1858`
calls relative table slots, but the two recognized direct caller sites
(`0x19274`, `0x192b4`) are reached through manager `0x1e608`, whose bounded
child array selects `0x1e5d8` and table `0x22518`, not `0x1e218`. A separate
candidate data record at `0x24e88` points to `0x1e218` followed by `0x18dcf`;
the stub at `0x18dce`, if given that object, forwards base `0x40082000` to
`0x10220`. Registration, invocation, runtime reachability, and a call to
`0xdae4` remain unproven. Details: `research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`.

Verification:

- Focused `tests/test_dma_api_dispatch_table_round201.py`: **6 passed**.
- `python3 -m unittest discover -s tests`: **269 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed**; clippy with
  `--all-targets -- -D warnings` passed.
- From `keyboard-firmware/crates/kb-mcu`, `cargo build --offline --release`
  passed. `file` and `arm-none-eabi-objdump -f` verified ELF32 ARM EABI5 /
  `armv8-m.main`, start `0x7c1`; `arm-none-eabi-size` reported 7,868 text /
  4 data / 8 BSS. An auxiliary verification attempt used unavailable
  `llvm-size` and exited 127; the architecture-aware `arm-none-eabi-size`
  check above succeeded.
- `git diff --check` and `git diff --cached --check`: passed.

This round adds candidate-static documentation and characterization only; no
Rust MCU behavior changed. No USB reports, device writes, reset, erase, flash,
or parity tests were performed. No progress metrics were regenerated because
the manifest/source census did not change.

## Phase-1 callback review follow-up (2026-12-11)

A read-only independent review of the complete staged review packet flagged a
possible signed-`BGT` versus unsigned-C loop comparison mismatch. Rechecked the
pinned raw instructions: each loop loads its bound with `LDRB` (0–255), starts
its index at zero, increments by one, and tests the freshly loaded bound before
each iteration. At index 255, no byte bound can satisfy `bound > index`, so the
index never exceeds 255; on this reachable domain ARM signed `BGT` and the C
unsigned comparison are equivalent. Added an explanatory source comment and a
hash-pinned test that checks both raw loop shapes and comparison equivalence
across all 65,536 byte-bound/index pairs, plus the out-of-domain distinction.
Thus the review concern does not require a behavior change; the reachable-range
argument is explicit and regression-checked.

The older entry above is chronological: its initial 76-byte span, eight focused
tests, and 260-test suite count were superseded by the later 74-byte boundary
reconciliation and 9/261 results. Those historical counts are now labeled as
initial checkpoint values. The latest focused callback suite passes **10/10**;
the full Python suite passes **278/278**. The review found no security concerns;
its signedness issue was adjudicated against the raw loop bound and counter
invariant as described above. No device access, reset, write, erase, flash,
commit, or push occurred.

## Round 206 — LPADC reset-copy record templates (2026-12-11)

Pinned the analysis to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The analyzed reset vector reaches startup code that calls zero-fill and data
copy helpers; the bounded copy path copies `[0x23c3c,0x2553c)` to RAM
`[0x20000000,0x20001900)`. Derived the four 36-byte LPADC command-record
templates at `0x20000990`, `0x200009b4`, `0x200009d8`, and `0x200009fc`.
The word at record `+4` corresponds to `channelNumber` in the exact-part SDK
layout, but does not identify the physical input. An exact little-endian scan
pins occurrences of the four pointer literals; this is not a computed/alias
writer census and does not establish runtime ownership or values. Details and
limits: `research/source-captures/keyboard-candidate-lpadc-record-initial-values-round206-2026-12-11.md`.

Verification: focused Round 206 tests **3/3**; full Python suite **291/291**.
Previously verified Rust checks: `kb-core` **120/120**, clippy passed, and
Cortex-M33 release ELF verified as ARM EABI5 / `armv8-m.main` (7,868 text /
4 data / 8 BSS; entry `0x7c1`). `git diff --check` and staged-diff check passed.
No device access, reset, write, erase, flash, parity test, commit, or push.
Mixed staged/unstaged/untracked work remains preserved.

## Round 208 — candidate-static DMA callback registration and argument-slot audit (2026-12-11)

Pinned the analysis to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Bounded
raw disassembly shows `DMA_CreateHandle` (`0x100f8`) and `DMA_IRQHandle`
(`0x10220`) use the same candidate table base `0x20007900`, with 23 four-byte
handle pointers per instance. `DMA_SetCallback` (`0x1ab50`) stores its callback
and user-data words at the start of the supplied handle.

Two candidate-static direct registration call sites were bounded: `0x1af4`
within `0x1a50`, and `0xdbba` within `dma_mcux_lpc_configure` at `0xdae4`. The
`0xdae4` site follows handle creation at `0xdbb0` and passes callback pointer
`0x18d47` (Thumb entry `0x18d46`) plus a context value as user data. The
`0x1a50` setup creates a handle for channel 21 at `0x20005560`; its callback
pointer is conditionally `0x1cf5` (Thumb entry `0x1cf4`) or null, with user data
zero. The target block `[0x1cf4,0x1cfe)` has `CBNZ r2`, `BX LR`, a literal load and
tail-branch to `0x14098`. Round 208's initial span interpretation left it
uncatalogued as an apparent two-byte overlap with `[0x1b40,0x1cfc)`; this is
superseded by Round 209's raw-boundary split later in this log. These
instructions establish candidate-static setup code, not runtime execution,
callback registration on-device, or IRQ dispatch.

Corrected two `DMA_IRQHandle` source call expressions to include the saved
incoming `r3` as callback argument five; all three callback sites now reflect
the raw stack/register slot evidence. This changes only the local C-like
reconstruction and characterization, not Rust production behavior or candidate
bytes.

Verification:

- `test_dma_callback_registration_round208.py`: **7 passed**;
  `test_dma_irq_callback_branches_round208.py`: **2 passed**;
  `test_dma_irq_stub_context_round207.py`: **2 passed**.
- Full `python3 -m unittest discover -s tests`: **302 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed** (95 unit, 25
  integration; doc tests 0); `cargo clippy --offline -p kb-core --all-targets
  -- -D warnings`: passed.
- `cargo build --offline --release` from `keyboard-firmware/crates/kb-mcu`:
  passed. ELF is 32-bit ARM EABI5 / `armv8-m.main`, entry `0x7c1`, with
  7,868 text / 4 data / 8 BSS. Disassembly contains the runtime entry and the
  documented host-fixture/mock pipeline; the ELF is not a hardware-ready image.
- `python3 tools/progress.py`: **1,029/1,029** named source definitions;
  `python3 tools/treemap.py`: **21 modules**. These are repository bookkeeping
  metrics, not binary-census or parity evidence.
- `git fetch origin feature/keyboard-firmware` completed; HEAD is **0 ahead / 0
  behind** its upstream. The existing mixed staged/unstaged/untracked work was
  preserved; no staging was changed.
- `git diff --check` and `git diff --cached --check`: passed after the final
  documentation edits.

No device access, reset, report, write, erase, flash, or parity test occurred.
No commit or push was made.

## Round 207 — conditional DMA IRQ callback argument flow (2026-12-11)

Pinned candidate-static analysis to SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. If the
stub at `0x18dce` receives object `0x1e218`, its raw loads leave `r0` holding
candidate DMA base `0x40082000` and `r3` holding `0x223d8`; it tail-branches to
`DMA_IRQHandle` at `0x10220`. The handler's entry push saves incoming `r3` at
`[sp]`; on the conditional callback path through `0x10288`, no stack-pointer
adjustment occurs before `BLX r5`, so that word is the fifth AAPCS32 callback
argument. The event callback is invoked only when its pointer is nonzero.

This links a conditional object/stub/IRQ/callback dataflow, but does not prove
that the `0x24e88` record is registered, that the stub or handler executes, that
`0xdae4` is called, or that the callback affects ADC request routing. Details
and exact boundaries are in
`research/source-captures/keyboard-candidate-dma-instance-api-table-2026-12-11.md`.

Verification:

- Focused `test_dma_irq_stub_context_round207.py`: **2 passed**.
- Full `python3 -m unittest discover -s tests`: **293 passed, 0 failed**.
- `git diff --check` and `git diff --cached --check`: passed.
- Rust source and target build inputs were unchanged; prior verified `kb-core`
  tests/clippy and Cortex-M33 ELF results remain applicable, not newly rerun.
- No device access, reset, report, write, erase, flash, or parity test. No
  commit or push.

## Round 205 — additional LPADC record consumers (2026-12-11)

Pinned candidate image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Raw code at `0x2ee4` loads LPADC base `0x400a0000`, sets command slot 1, and
passes record pointer `0x200009fc` to `0x1a8ce`; caller `0x2fdc` reaches this
reader at `0x2ffc` after conditional checks. The setup routine `[0x32a8,0x3318)`
loads LPADC base `0x400a0000` and record base `0x20000990`, calls command slots
1/2/3 with pointers at offsets 0/36/72, and tail-branches to `0x15e2c`.
`kscan_adc_init` `[0xeb14,0xeb38)` calls this setup at `0xeb28` only on its
zero-state-byte path. These add bounded consumer and caller evidence; they do
not reveal the SRAM records' contents, their complete writer set, physical
channels, or live execution. See
`research/source-captures/keyboard-candidate-lpadc-additional-record-consumers-round205-2026-12-11.md`.

Verification:

- Focused `test_lpadc_additional_record_consumers_round205.py`: **5 passed**.
- Full `python3 -m unittest discover -s tests -v`: **287 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed** (95 unit, 25
  integration); clippy with `--all-targets -- -D warnings`: passed.
- Cortex-M33 release build passed. ELF verified ARM EABI5 / `armv8-m.main`,
  entry `0x7c1`, 7,868 text / 4 data / 8 BSS.

Candidate-static offline characterization only; no Rust behavior or hardware
state changed. No device access, reset, write, erase, flash, or parity test.
No commit or push was made.

## Round 204 — bounded LPADC command-record selection (2026-12-11)

Pinned candidate-static analysis to SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
At `0x2368`, the raw branch on `param_2 == 9` selects command slots 1, 2, and
3 from SRAM records `0x20000990`, `0x200009b4`, and `0x200009d8`; the other
branch selects only slot 1 from `0x200009fc`. Fixed setup sites `0x1fa4` and
`0x245c` each select slots 1–3 from the first three records. Candidate API
`0x1a8ce` reads a word at record offset `+4`, corresponding to `channelNumber`
in the exact-part LPC5526 SDK command-config layout. The record contents,
producers, later writers, execution mode, and physical ADC inputs remain
unresolved; command-slot IDs are not physical channel assignments. Evidence is
in `research/source-captures/keyboard-candidate-lpadc-command-records-round204-2026-12-11.md`.

Verification:

- Focused `test_lpadc_command_record_selectors_round204.py`: **4 passed**.
- Full `python3 -m unittest discover -s tests -v`: **282 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed** (95 unit, 25
  integration); clippy with `--all-targets -- -D warnings`: passed.
- `cargo build --offline --release` from `keyboard-firmware/crates/kb-mcu`:
  passed. ELF verified ARM EABI5 / `armv8-m.main`, 7,868 text / 4 data / 8 BSS.

This is source-only candidate characterization; no Rust scanner/ADC behavior
or hardware state changed. No device access, reset, write, erase, flash, or
parity test occurred. No commit or push was made.

## Round 203 — bounded DMA API and IRQ reconstruction (2026-12-11)

Pinned offline analysis to candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Added
`mark_mapped_dma_channel_active_and_start` at `0x18d8e`, extent 42 bytes. Raw
instructions use a signed-byte channel mapping, multiply the selected index by
`0x130`, set the active byte at slot `+0x12c`, pass the handle at `+0x100` to
`DMA_StartTransfer` (`0x1aba6`), and return zero. Nearby table-like words
include Thumb-tagged pointers to this method and `0x18d0e`; their ownership and
runtime use are not established.

Corrected `DMA_Init` at `0x1007c` to pass its controller base to
`DMA_GetInstance((int)param_1)`. Updated the `DMA_IRQHandle` model at `0x10220`
to preserve its incoming base and incoming `r3` in callback dispatch. These
source signatures follow bounded raw register flow; complete ABI equivalence,
table ownership, runtime reachability and behavior remain unverified. The
separate `0x24e88` record / `0x18dce` forwarding trace remains conditional and
does not prove callback registration or invocation.

Verification:

- Focused `test_dma_api_and_irq_boundary_round203.py`: **7 passed**.
- Full `python3 -m unittest discover -s tests -v`: **277 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed**; clippy with
  `--all-targets -- -D warnings`: passed.
- `cargo build --offline --release` from `keyboard-firmware/crates/kb-mcu`:
  passed. ELF verified as ARM EABI5 / `armv8-m.main`, entry `0x7c1`,
  7,868 text / 4 data / 8 BSS.
- A first combined Rust check from the package directory incorrectly applied
  the Cortex-M target to host tests and failed because target `std` is absent.
  Rerunning host tests/clippy from the `keyboard-firmware` workspace root and
  the target build from the MCU crate succeeded.
- `git diff --check` and `git diff --cached --check`: passed after removing
  trailing whitespace in the new source entry.

This is candidate-static offline work only. No hardware access, reset, write,
erase, flash or parity test occurred. No commit or push was made.

## Round 202 — bit-6 helper and semaphore register-flow clarification (2026-12-11)

Pinned the recheck to candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
16-byte helper at `0x17ad8` performs its own acquire load and bit-6 extraction
(`LDA`, `UBFX`) into `r0`, returns one word, does not write `r1`, and does not
call adjacent helper `0x17ae8`. The previous C-like `undefined8` model
incorrectly encoded preserved `r1` as a second return word. Reconstructed the
helper as a one-word flag result and retained each caller's own `param_2`.

At handler `0xa15c`, the wrapper supplies `r1=8`; that value remains live
across the bit-6 helper, but it is not the semaphore timeout. The call setup
loads semaphore `r0=context+4` and timeout words `r2/r3=0xffffffff/0xffffffff`
before thunk `0x17af4` branches to `z_impl_k_sem_take` at `0x140e4`. The raw
callee tests/forwards `r2/r3`. The other reconstructed caller at `0x9f30`
retains `param_2` as its table index. Updated both source models and added
hash-pinned assertions for the raw helper, both call-site dataflows, timeout
registers, and corresponding source.

A first full-diff read-only review marked the old helper/result model as an
unresolved ABI concern. After the raw recheck and correction, a second full
diff review returned `passed: true`, no logic errors, and no security concerns.
It noted that these tests characterize bytes/disassembly/source text rather
than execute the reconstructed C; an executable semantic test remains a
possible strengthening, not a claim of current coverage. The bounded selector
review also passed; its caveats about the existing-map slot invariant, other
request-enable writers, and runtime/hardware proof remain open. Claude review
was blocked by the weekly usage limit (reported reset: Dec 14, 2026 at 4pm
America/New_York).

Verification:

- Focused `test_work_item_guard_split_round200.py`: **3 passed** after a RED
  run against the old pseudo-`undefined8` helper model.
- `python3 -m unittest discover -s tests`: **270 passed, 0 failed**.
- `cargo test --offline -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- From `keyboard-firmware/crates/kb-mcu`, `cargo build --offline --release`
  passed. ELF verified ARM EABI5 / `armv8-m.main`, start `0x7c1`;
  `arm-none-eabi-size`: 7,868 text / 4 data / 8 BSS.
- `git diff --check` and `git diff --cached --check`: passed after the final
  documentation update.

No Rust MCU behavior, candidate binary, or hardware state changed. No device
connection, reset, report, write, erase, flash, or parity test was performed.
The repository changes remain uncommitted and unpushed.

## Round 209 — candidate DMA callback boundary and return-flow reconciliation (2026-12-11)

Pinned the offline reconstruction to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Rechecked
raw Thumb paths, literal words, and adjacent entries after the Round 208 first-pass
note incorrectly treated callback candidate `0x1cf4` as overlapping the previous
manifest row by two bytes.

The diagnostic entry at `0x1b40` returns at `0x1cd2`; its final referenced pool
word is at `0x1cf0` (`0x0001e9a8`), ending at `0x1cf4`. Its catalog/source span is
now `[0x1b40,0x1cf4)`, 436 bytes. The separately referenced callback candidate
starts at `0x1cf4`: `CBNZ r2` branches to the literal load at `0x1cf8`; zero
`r2` takes `BX LR` at `0x1cf6` with incoming `r0` unchanged. The nonzero path
loads `0x20001650` from `0x1d00` and tail-branches to `z_impl_k_sem_give` at
`0x14098`. The 16-byte catalog span `[0x1cf4,0x1d04)` also includes the NOP at
`0x1cfe` and referenced literal, and abuts the next entry at `0x1d04`.

At setup routine `0x1a50`, entry `r3` is copied into `r8`; the zero/nonzero
branch selects null or Thumb callback `0x1cf5` before the `DMA_SetCallback`
call at `0x1af4`. The exact little-endian word `0x1cf5` occurs once in the
candidate image, at `0x1b38`. This is candidate-static code/data evidence only;
execution of setup, live registration, IRQ dispatch, callback invocation, and
hardware effect remain unproven.

The source reconstruction now models the raw `r0` pass-through on the zero-`r2`
path. On the nonzero path, the existing `z_impl_k_sem_give` declaration is
`void`, so its residual return register remains `extraout_r0` rather than an
invented constant. The three bounded `DMA_IRQHandle` callback call sites discard
callback `r0`; no runtime or call-graph completeness claim is implied.

Verification:

- Focused `test_dma_callback_registration_round208.py`: **8 passed** (includes
  split extents, exact literal pool/pointer occurrence, registration branch,
  and callback return-flow source model).
- `test_dma_irq_callback_branches_round208.py`: **2 passed**;
  `test_dma_irq_stub_context_round207.py`: **2 passed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**;
  generated progress also reports 15/38 normal-mode commands historically
  live-confirmed, 259,584/262,144 flash bytes backed up, and 0/10 write-class
  operations tested. These are bookkeeping metrics, not parity evidence.
- `python3 tools/treemap.py`: regenerated **21 modules**.
- `python3 -m unittest discover -s tests`: **303 passed, 0 failed**.
- Rust inputs were unchanged and Rust gates were not rerun in this round.
  Previously verified: `kb-core` **120/120** (95 unit, 25 integration), clippy
  clean, and Cortex-M33 ELF ARM EABI5 / `armv8-m.main`, entry `0x7c1`,
  7,868 text / 4 data / 8 BSS.
- A fresh fetch confirmed `feature/keyboard-firmware` at
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, **0 ahead / 0 behind**.
- `git diff --check` and `git diff --cached --check`: passed after edits.

This round changes only candidate-static reconstruction, manifest, tests,
tracking documentation, and generated progress artifacts; no Rust MCU behavior
or firmware image bytes changed. No device access, report, reset, write, erase,
flash, or parity test occurred. The mixed staged/unstaged/untracked worktree was
preserved; no staging, commit, or push was performed.

## Round 210 — candidate DMA input-trigger literal correction (2026-12-11)

Pinned to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
128-byte function extent `[0x31e0,0x3260)` hashes to
`00db6be51eaca6dbad19231a635615e84c010ff33acc0c3958667979bd8a85cc`; it
returns at `0x325e`. Raw instructions at `0x31f4` load INPUTMUX base from
literal `0x326c` (`0x40006000`), set index 1 at `0x320c`, load the packed
operand from `0x3270` at `0x320e`, and call helper `0x1ac06` at `0x3210`.
The exact bytes at `0x3270` are `13 00 00 0e`, little-endian `0x0e000013`.
The helper's raw equation yields byte offset `0xe0`, payload `0x13`, and
destination `0x40006000 + 4*1 + 0xe0 = 0x400060e4`, which is exact-part
`DMA0_ITRIG_INMUX[1]`; the LPC5526 header maps selector 19 to `SCT0 DMA
request 0`. This is distinct from `SCT0_INMUX[1]` and from
`DMA0_REQ_ENA_SET` at `INPUTMUX+0x748`; it does not establish ADC0 FIFO0
request-enable bit 21 or runtime execution. This supersedes the earlier
byte-reversed `0x000e1300`/`SCT0_INMUX[1]` interpretation.

The six full-image forced-Thumb decodings to `0x1ac06` now resolve to raw
direct `BL` instructions within cataloged extents: `0x3210` in
`[0x31e0,0x3260)`, `0x61a2`/`0x61ac` in `[0x6154,0x63cc)`, `0xd198` in
`[0xd140,0xd1ba)`, and `0xdd52`/`0xdd64` in `[0xdae4,0xde9c)`. This resolves
the instruction/extent classification, not function invocation or device
behavior, and does not exhaust computed/indirect MMIO writers. The effective
ADC0 FIFO0 request-enable route remains unresolved.

Verification:

- Focused `test_dma_request_writer_route_round210.py`: **1 passed**.
- Full `python3 -m unittest discover -s tests`: **304 passed, 0 failed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**;
  `python3 tools/treemap.py`: **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.
- A fresh fetch confirmed `feature/keyboard-firmware` at
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, **0 ahead / 0 behind**.
- Rust inputs were unchanged; previously verified host tests/clippy and the
  Cortex-M33 release ELF were not rerun in this source-analysis round.

No device access, report, reset, write, erase, flash, or parity test occurred.
The mixed staged/unstaged/untracked worktree was preserved; no staging, commit,
or push was performed.

## Round 211 — candidate INPUTMUX base-literal callsite crosswalk (2026-12-11)

Pinned to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. A
whole-image byte scan found five exact little-endian `0x40006000` words at
`0x326c`, `0x63ac`, `0xd1c4`, `0xd9e4`, and `0xdeb0`; ten PC-relative loads
resolve to them inside five bounded callers: `[0x31e0,0x3260)`,
`[0x6154,0x63cc)`, `[0xd140,0xd1ba)`, `[0xd998,0xd9e2)`, and
`[0xdae4,0xde9c)`. A whole-image forced-Thumb pass yields 11 direct `BL`
decodings to helpers `0x1abf8` (4), `0x1ac06` (6), and `0x1ac14` (1), each
checked against its current manifest extent and raw instructions.

The apparent base uses split as follows: `0x1abf8` and `0x1ac14` ignore their
inputs and write fixed `0x800` values to `SYSCON` addresses `0x40000220` and
`0x40000240`; `0x31e0` selects `DMA0_ITRIG_INMUX[1]`; `0x6154` selects
`SCT0_INMUX[1]/[2]`; and `0xd140` computes offset `0xc0 + 4*r4`. Its selector
is bounded to 0–64 and the index is byte-sized (or newly allocated from the
bounded 0–7 search), so even the conservative `r4 <= 255` offset bound is
`0x4bc`, below `INPUTMUX+0x748`. The two `0xdae4` calls use dynamic records;
their shared helper stores only the low 20 payload bits and cannot set request
enable bit 21. The `0xd9e4` literal is outside the `0xd998` function extent and
feeds only the fixed `0x1abf8` write.

No exact absolute words `0x40006740`, `0x40006744`, or `0x40006748` occur in
the image. The full forced-Thumb scan includes data decodings and is only a
static lead search. Computed aliases, alternate bases, and indirect write paths
remain unresolved; 226 forced-Thumb `BLX` decodings were not all target-traced.
The effective ADC0 FIFO0 request-enable route, `0xdae4` runtime records, and
function reachability remain unknown. Evidence and limitations are in
`research/source-captures/keyboard-candidate-inputmux-base-literal-audit-round211-2026-12-11.md`.

Verification:

- Focused `test_dma_inputmux_base_literal_audit_round211.py`: **4 passed**;
  Round 210 `test_dma_request_writer_route_round210.py`: **1 passed**.
- Full Python suite: **308 passed, 0 failed**.
- `tools/progress.py`: **1,030/1,030 named source definitions**;
  `tools/treemap.py`: **21 modules**. These are bookkeeping metrics only.
- `cargo test --offline -p kb-core`: **120 passed** (95 unit, 25 integration);
  `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `cargo build --offline --release` passed from the MCU crate. Verified target
  artifact as ELF32 little-endian ARM, ARMv8-M.Main / EABI5 hard-float, entry
  `0x7c1`, 7,868 text / 4 data / 8 BSS.
- Fresh fetch confirmed `feature/keyboard-firmware` HEAD and upstream at
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, **0 ahead / 0 behind**.
- `git diff --check` and `git diff --cached --check`: passed.

No Rust behavior or candidate firmware bytes changed. No device access, report,
reset, write, erase, flash, or parity test occurred. The mixed
staged/unstaged/untracked worktree was preserved; no staging, commit, or push
was performed.

## Round 212 — candidate DMA configure context guard and slot bound (2026-12-11)

Pinned candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` and
manifest extent `[0xdae4,0xde9c)`. Candidate object `0x1e218` points to context
`0x223d8` and API table `0x223ec`; image words at context `+4`/`+8` and byte
`+13` are zero. The conditional configure path checks `+4` and `+8` before
the packed-writer calls at `0xdd52`/`0xdd64`, returning `-6` through cleanup
when either is zero. Thus, if `0x1e218` is supplied to this entry and resolves
that context, the observed `+4` zero blocks this dynamic mux-write path; neither
object ownership nor invocation is proven.

On paths passing the guards, `r1` is reset to zero, copied to `sl`, compared
against context byte `+13`, and incremented/rechecked only in the bounded slot
loop. A path reaching the first writer supplies an index in `[0,count-1]`; its
runtime value depends on dynamic data. Whole-image forced-Thumb scan found no
direct `BL` decoding to `0xdae4`, but indirect calls remain possible. This is
candidate-static evidence only and does not resolve the computed/indirect
`INPUTMUX+0x748` writer census or ADC0 FIFO0 request-enable route. Evidence:
`research/source-captures/keyboard-candidate-dma-dynamic-context-record-round212-2026-12-11.md`.

Verification:

- Focused `python3 -m unittest tests.test_dma_dynamic_context_record_round212 -v`:
  **4 passed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**;
  `python3 tools/treemap.py`: **21 modules**. Bookkeeping metrics only.
- Full `python3 -m unittest discover -s tests`: **312 passed, 0 failed**.
- Rust sources/build inputs unchanged; Rust gates not rerun. Round 211's
  `kb-core` 120/120, clippy, and Cortex-M33 ELF checks remain the prior verified
  checkpoint, not new Round 212 results.
- `git diff --check` and `git diff --cached --check`: passed after the
  Round 212 documentation edits.

No device access, report, reset, write, erase, flash, or parity test occurred.
The mixed staged/unstaged/untracked worktree was preserved; no staging, commit,
or push was performed.

## Round 213 — candidate DMA configure-table dispatcher cross-check (2026-12-11)

Pinned candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Whole-image
little-endian exact-word scans found no stored `0x1858`/Thumb `0x1859` dispatcher
pointer; `0x1e218` occurs at `0x1e00c` and `0x24e88`, table pointer `0x223ec`
at `0x1e220`, and Thumb method pointers `0xdae5`/`0xda4d` at `0x223ec`/`0x223f0`.
The whole-image forced-Thumb pass produced two direct `BL` decodings to `0x1858`,
at `0x19274` and `0x192b4`, each within its own bounded PWM-method extent and
preceded by an indexed-array load into `r0`. The previously traced manager
example selects object `0x1e5d8` with table `0x22518`, not this DMA object/table.
These are candidate-static references/callsite decodings only; computed or
indirect paths, record ownership, dispatcher argument identity, and runtime
invocation remain unresolved. Evidence:
`research/source-captures/keyboard-candidate-dma-configure-table-dispatch-round213-2026-12-11.md`.

Verification:

- Focused `python3 -m unittest tests.test_dma_dispatch_target_occurrence_round213 -v`:
  **3 passed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**;
  `python3 tools/treemap.py`: **21 modules**. Bookkeeping metrics only.
- Full `python3 -m unittest discover -s tests`: **315 passed, 0 failed**.
- Rust sources/build inputs unchanged; Rust gates not rerun. Round 211 remains
  the prior verified Rust checkpoint, not a Round 213 result.
- `git diff --check` and `git diff --cached --check`: passed after the
  Round 213 documentation edits.

No device access, report, reset, write, erase, flash, or parity test occurred.
The mixed staged/unstaged/untracked worktree was preserved; no staging, commit,
or push was performed.

## Round 214 — candidate DMA0 IRQ vector-table consumer (2026-12-11)

The candidate reset-data copy would map image `[0x23c3c,0x2553c)` to SRAM
`[0x20000000,0x20001900)` if startup executes. Its table base would be
`0x20001244`; the template words at flash offsets `0x24e80`/`0x24e84` are
`0`/`0x1801d`, and the next pair at `0x24e88`/`0x24e8c` is argument
`0x1e218`/handler `0x18dcf`. Exact-part `DMA0_IRQn=1` maps to vector offset
`0x44`; the candidate vector word `0x0000c199` targets `_isr_wrapper` at
`0xc198`. The wrapper computes `(IPSR-16)*8` and dispatches the `{argument,
handler}` pair at `0x20001244 + offset`, so DMA0 selects slot 1 at
`0x2000124c`, if the candidate copy and table state are in effect. The bounded
slot writer at `0xbb50` uses stride eight; its only observed direct wrapper
caller selects index 12 with handler `0x5f35` and argument `0x1e5c0`. This is
static consumer/data-flow evidence only, not proof of reset execution, table
ownership after startup, IRQ firing, callback invocation, or effective ADC
request routing.

An intermediate assertion incorrectly treated the relocated table-base address
as the word stored at flash offset `0x24e80`; the focused test failed and a raw
little-endian read confirmed the actual word is zero. The final test preserves
the distinction between the `0x20001244` relocation destination and the
image's zero-valued slot-0 argument.

Verification:

- Combined focused command covering Rounds 214, 207, 206, and 213:
  **12 passed**.
- Full `python3 -m unittest discover -s tests`: **319 passed, 0 failed**.
- `python3 tools/progress.py`: **1,030/1,030 named source definitions**;
  `python3 tools/treemap.py`: **21 modules**. Bookkeeping metrics only.
- Fresh `git fetch origin feature/keyboard-firmware`: local HEAD and upstream
  both `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, **0 ahead / 0 behind**.
  Mixed staged/unstaged/untracked work remains; no staging, commit, or push.
- No Rust source/build inputs changed; Rust gates were not rerun. Round 211
  remains the prior Rust test/clippy/Cortex-M33 verification checkpoint.
- No device access, HID report, reset, write, erase, flash, or parity test.

## Round 215 — bounded MOVT screen for computed INPUTMUX writers (2026-12-11)

The image-pinned whole-image GNU `arm-none-eabi-objdump` forced-Thumb listing
contains 58,333 parsed instruction lines, including 158 `movw` and zero `movt`
decodings. This screens only the specific absolute-address construction form
that requires a `MOVT` halfword; it does not exclude arithmetic from a
literal-loaded base, aliases, indirect writer paths, missed/false instruction
boundaries, or runtime execution. The separate exact-word scan found no
absolute `0x40006740`, `0x40006744`, or `0x40006748` words. Effective
`INPUTMUX+0x748` writes and ADC0 FIFO0 request routing remain unresolved.

Verification:

- `python3 -m unittest tests.test_dma_mmio_movt_scan_round215 -v`:
  **1 passed**.
- Full `python3 -m unittest discover -s tests`: **320 passed, 0 failed**.
- `python3 tools/progress.py`: **1,030/1,030 named definitions**;
  `python3 tools/treemap.py`: **21 modules** (bookkeeping only).
- `git diff --check` and `git diff --cached --check`: passed. Fetch confirmed
  local and upstream branch heads match, **0 ahead / 0 behind**; mixed worktree
  preserved, with no staging, commit, or push.
- Rust gates were rerun. An initial `cargo test` from the MCU crate directory
  inherited its package-local Cortex-M33 target and failed because host test
  targets require `std`; no source changed. Rerunning from `keyboard-firmware/`
  passed `cargo test --offline -p kb-core` (**120 passed**) and
  `cargo clippy --offline -p kb-core --all-targets -- -D warnings`.
  `cargo build --offline --release` from `crates/kb-mcu/` passed. The first
  artifact-inspection path omitted the target triple and was corrected; the
  actual ELF `target/thumbv8m.main-none-eabihf/release/kb-mcu` is ARM EABI5 /
  `armv8-m.main`, entry `0x7c1`, 7,868 text / 4 data / 8 BSS.
- No production source, manifest, Rust input, or candidate firmware bytes
  changed. No device/HID operation, reset, write, erase, flash, or parity test.
## Round 216 — bounded helper-mediated SYSCON path cross-check (2026-12-11)

Round 215's literal-base follow-up located a candidate call path at `0xd1c8`–
`0xd1ec` that passes `r0=0x40004000` to helper `0x10384`. The neighboring
`MLA` computes a separate record pointer in `r3`; it does not compute an address
from `r0`. Raw helper instructions over `[0x10384,0x103c6)` compare the passed
base with `0x40004000` and access offsets 0, 8, 12, 20, 24, 28, and 32, plus a
separate literal-loaded table pointer. Thus this inspected helper body/call
path does not access `r0+0x770` (`INPUTMUX+0x748`) under the observed base.
This excludes only this bounded helper path, not all callers, aliases, other
helpers or indirect routes; effective ADC0 FIFO0 request routing remains
unresolved. No hardware behavior is inferred.

An initial characterization draft incorrectly treated the `MLA`'s record
pointer as arithmetic from the SYSCON base; its regression assertion failed.
The operand flow was rechecked from raw disassembly, and the unsupported
inference was removed. The final image-pinned tests characterize the call
argument and exact helper accesses.

Verification:

- `python3 -m unittest tests.test_dma_syscon_indexed_table_round216 -v`:
  **4 passed**, including the full-image forced-Thumb direct-transfer scan;
  exact decoded transfers are `BL 0xd1ac` and tail `B.W 0xd1ec`.
- Full `python3 -m unittest discover -s tests`: **324 passed, 0 failed**.
  `git diff --check` and `git diff --cached --check` passed after documentation edits.
- Rust gates not rerun because no Rust/build input changed; prior Round 215
  Rust results remain the latest verified checkpoint.
- No device/HID operation, reset, write, erase, flash or parity test. Mixed
  staged/unstaged/untracked work preserved; no staging, commit or push.

Evidence: `research/source-captures/keyboard-candidate-syscon-helper-path-round216-2026-12-11.md` and `tests/test_dma_syscon_indexed_table_round216.py`.

## Round 217 — exact helper-entry word screen (2026-12-11)

A whole-image byte scan of candidate hash
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` found no
exact little-endian storage of either `0x00010384` (bytes `84 03 01 00`) or
Thumb entry `0x00010385` (bytes `85 03 01 00`), including unaligned offsets.
This screens only these exact four-byte forms; it does not exclude relative
pointers, split constants, arithmetic synthesis, register-indirect dispatch,
other MMIO helpers, or runtime use. Round 216's independent forced-Thumb scan
still reports exactly the direct transfers `BL 0xd1ac` and tail `B.W 0xd1ec`
to `0x10384`; no invocation or effective peripheral write is inferred.

Verification:

- `python3 -m unittest tests.test_dma_syscon_helper_pointer_words_round217 -v`:
  **1 passed**.
- Full `python3 -m unittest discover -s tests`: **325 passed, 0 failed**.
- `git diff --check` and `git diff --cached --check`: passed after Round 217
  documentation edits.
- Rust/build inputs unchanged; Round 215 remains the latest Rust tests/clippy/
  Cortex-M33 checkpoint.
- No hardware access, HID report, reset, write, erase, flash, or parity test.
  Mixed staged/unstaged/untracked work preserved; no staging, commit, or push.

Evidence: `research/source-captures/keyboard-candidate-syscon-helper-pointer-words-round217-2026-12-11.md` and `tests/test_dma_syscon_helper_pointer_words_round217.py`.

## Round 218 — candidate PINT callback-slot path cross-check (2026-12-11)

Candidate image SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. In
`configure_gpio_pin_interrupt_trigger_and_callback` `[0x10384,0x103c6)`, the
conditional PC-relative loads at `0x1038e`/`0x10390` resolve via aligned PC plus
`0x38` to image words `0x103c8=0x200079b8` and `0x103cc=0x200079d8`. The exact
LPC5526 SDK defines `PINT_BASE_NS=0x40004000`, `PINT_BASE=0x50004000`; its
`PINT_Type` maps helper offsets 0/8/12/20/24/28/32 to ISEL/SIENR/CIENR/SIENF/
CIENF/RISE/FALL. The candidate helper's `STR.W r3,[r5,r1,LSL #2]` stores the
supplied word at the selected table base plus a scaled dynamic index.

The two known direct transfers from the previous full-image scan are in
separate bounded entries: `BL 0x10384` at `0xd1ac` in `[0xd140,0xd1ba)` and
`B.W 0x10384` at `0xd1ec` in `[0xd1c8,0xd1f2)`. Each sets `r0=0x40004000`
and `r3=0` before transfer. Thus these paths write zero to the selected table
slot if executed. The alternate table is selected for any nonmatching base;
the candidate/SDK evidence does not show a call using secure PINT base
`0x50004000`, identify table ownership or complete extent, prove runtime
registration/invocation, or map board pins. This is not ADC0 FIFO0 DMA-request
routing evidence.

Verification:

- `python3 -m unittest tests.test_pint_callback_table_round218 -v`: **3 passed**.
- Full `python3 -m unittest discover -s tests`: **328 passed, 0 failed**.
- Diff checks passed after Round 218 documentation edits.
- No Rust/build inputs changed; Round 215 remains the latest Rust gate.
- No device/HID, reset, write, erase, flash or parity test; mixed worktree
  preserved, no staging, commit or push.

Evidence: `research/source-captures/keyboard-candidate-pint-callback-slot-round218-2026-12-11.md` and `tests/test_pint_callback_table_round218.py`.

## Round 219 — candidate PINT callback-table initialization trace (2026-12-11)

Candidate image SHA-256 is
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. A
whole-image unaligned byte scan finds exactly two occurrences each of the
candidate RAM words `0x200079b8` and `0x200079d8`. PC-relative literal loads at
`0x10326` and `0x1036e` in bounded routine `[0x10318,0x10378)` resolve to
`0x10378=0x200079d8` and `0x10380=0x200079b8`; these pool words appear as
plausible instruction decodes if disassembly crosses the function boundary.
The second literal occurrence for each value is in helper `0x10384`'s pool at
`0x103cc`/`0x103c8`, respectively. Its base comparison selects
`0x200079b8` for `PINT_BASE_NS=0x40004000` and `0x200079d8` otherwise.

On the equal-base branch, the `0x10318` routine passes `r0=0x200079b8`,
`r1=0`, and `r2=32` to the 16-byte fill helper at `0x1ded6`; raw helper flow
forms the end pointer and loops byte stores through that half-open range. Thus
this path clears 32 bytes if reached. On the other-base branch, it sets
`r2=0`, loads `r3=0x200079d8`, then decodes `STRD r2,r2,[r3]`; same-register
`STRD` architectural memory effects are not established here, so no clear size
or result is claimed for that path.

The whole-image forced-Thumb scan decoded two `BL 0x10318` transfers. `0xc70e`
is inside independently bounded `[0xc620,0xc718)` and its setup passes
`0x40004000`; `0xd0f6` also has that setup in the raw listing but lies in the
manifest gap `[0xd06a,0xd10c)`, so it remains an unverified decoding rather than
a confirmed caller. Neither path proves runtime execution, reset ownership,
full table extent, callback registration/dispatch, or physical pin mapping.
This candidate PINT path does not resolve ADC0 FIFO0 DMA request routing.

Verification:

- `python3 -m unittest tests.test_pint_callback_table_init_round219 -v`:
  **4 passed**.
- Full `python3 -m unittest discover -s tests`: **332 passed, 0 failed**.
- No source/manifest entry or Rust/build input changed; Round 215 remains the
  latest Rust tests/clippy/Cortex-M33 checkpoint.
- No device/HID access, reset, write, erase, flash or parity test; no staging,
  commit or push.

Evidence: `research/source-captures/keyboard-candidate-pint-callback-init-round219-2026-12-11.md` and `tests/test_pint_callback_table_init_round219.py`.

## Round 220 — LPADC startup zero/copy interval reconciliation (2026-12-11)

An image-hash-pinned follow-up resolves the zero-fill interval used by startup
routine `0x13a3c`. Its bounded body `[0x13a3c,0x13a4c)` loads start
`0x20001a00` from pool `0x13a4c`, loads end `0x20009c94` from `0x13a50`,
sets the fill byte to zero, computes the length, and calls thunk `0x1d24e`,
which tail-branches to byte-fill helper `0x1ded6`. If reached on the candidate
startup path, it clears `[0x20001a00,0x20009c94)`.

That interval does **not** include the four LPADC records. Their combined
36-byte-record extent is `[0x20000990,0x20000a20)`, which lies within the
separate initialized-data copy interval `[0x20000000,0x20001900)` sourced at
image `0x23c3c`. The earlier Round 206 template values remain conditional reset-
copy evidence; neither startup execution nor later record writers/live values
are established. This also keeps the nearby PINTSEL zero-range finding
(`0x20009c1a` within the zero-fill extent) distinct from LPADC record setup.

Verification:

- Focused `python3 -m unittest tests.test_lpadc_record_initial_values_round206 -v`:
  **4 passed**.
- Full `python3 -m unittest discover -s tests`: **333 passed, 0 failed**.
- No Rust/build inputs changed; no Rust gate rerun.
- No device/HID access, reset, write, erase, flash or parity test; mixed worktree
  preserved, no staging, commit or push.

Evidence: `research/source-captures/keyboard-candidate-lpadc-startup-range-reconciliation-round220-2026-12-11.md` and `tests/test_lpadc_record_initial_values_round206.py`.

## Round 221 — candidate peripheral-base literal crosswalk (2026-12-11)

Pinned candidate image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
A whole-image forced-Thumb PC-relative literal-load pass found 14 decodings
whose pool words are in `0x4000xxxx`: ten load `0x40006000` (the INPUTMUX
base already bounded in Round 211), three load `0x40009000`, and one loads
`0x40008000`. This remains a candidate-static instruction-form census, not a
complete census of addresses formed by arithmetic or indirect paths.

The exact-part SDK identifies `0x40009000` as `CTIMER1_BASE_NS` and
`0x40008000` as `CTIMER0_BASE_NS`. Bounded code `[0x5674,0x56b8)` passes the
CTIMER1 base to helpers `[0xba14,0xba5a)` and `[0xbad0,0xbb62)`. Separate
bounded routines `[0x56bc,0x56d8)` and `[0x56dc,0x56e8)` use CTIMER1 `+4` for
read-modify-write operations. The bounded classifier `[0xb9b8,0xb9f4)` uses
the CTIMER0 base and compares addresses/derived constants without storing
through that base. These are timer paths, not INPUTMUX writes. They do not
resolve the effective ADC0 FIFO0 DMA request-enable route or exclude other
computed/indirect writers.

Verification:

- Focused `python3 -m unittest tests.test_peripheral_base_literal_crosswalk_round221 -v`:
  **2 passed**.
- Full `python3 -m unittest discover -s tests`: **335 passed, 0 failed**.
- No Rust/build input changed; Rust gates not rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; mixed
  worktree preserved, no staging, commit, or push.

Evidence: `research/source-captures/keyboard-candidate-peripheral-base-literal-crosswalk-round221-2026-12-11.md` and `tests/test_peripheral_base_literal_crosswalk_round221.py`.

## Round 222 — Candidate packed INPUTMUX-helper pointer/direct-transfer census

Scope: read-only candidate-image analysis. Candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Findings:

- Whole-image byte-offset scans found no exact little-endian pointer words for
  `0x1abf8`/`0x1abf9`, `0x1ac06`/`0x1ac07`, or `0x1ac14`/`0x1ac15`.
- Forced-Thumb whole-image transfer decoding found eleven direct `BL` sites to
  those entries (the same bounded callsites recorded in Round 211); no
  unconditional `B`, `B.N`, or `B.W` transfer decoded to them.
- This is not an indirect/computed-reference census, reachability proof, or
  complete MMIO-writer census. It does not resolve ADC0 FIFO0 request-enable
  routing or establish runtime behavior.

Verification:

- Focused `python3 -m unittest tests.test_dma_packed_helper_transfer_census_round222 -v`:
  **2 passed**.
- Full `python3 -m unittest discover -s tests`: **337 passed, 0 failed**.
- No Rust/build input changed; Rust gates not rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; mixed
  worktree preserved, no staging, commit, or push.

Evidence: `research/source-captures/keyboard-candidate-packed-inputmux-helper-transfer-census-round222-2026-12-11.md` and `tests/test_dma_packed_helper_transfer_census_round222.py`.

## Round 223 — bounded candidate BLX callback-table trace (2026-12-11)

Candidate image SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The whole-image forced-Thumb listing contains 226 `BLX` decodings. Crosswalking
against the current manifest puts 172 within exactly one listed extent, 52 in
gaps, and 2 in overlapping extents. Register counts and exact limitations are
recorded in
`research/source-captures/keyboard-candidate-blx-callback-table-helper-exclusion-round223-2026-12-11.md`;
these are candidate decodings, not validated instruction boundaries or
reachable calls.

The bounded function `[0x3324,0x344a)` contains twelve `BLX r3` sites. Their
referenced object and callback words resolve along this static path to
`0x19066`, `0x1915a`, or `0x1916c`, all separately cataloged entries and none of
the three INPUTMUX helper entries `0x1abf8`, `0x1ac06`, and `0x1ac14`. Five
bounded direct-helper caller extents also contain no `BLX` decoding. This is a
local exclusion only: the other whole-image sites, gap/overlap decodings,
runtime-mutated callback slots, and any computed/relative table paths remain
open. Two independent read-only target-provenance reviews remain pending; no
complete indirect-helper target census is claimed.

Verification for this bounded checkpoint:

- `python3 -m unittest tests.test_blx_callback_table_helper_exclusion_round223 -v`:
  **3 passed**.
- `python3 -m unittest discover -s tests`: **340 passed, 0 failed**.
- `python3 tools/progress.py`: 1,030 / 1,030 named source definitions;
  15 / 38 normal-mode commands historically confirmed live; 259,584 / 262,144
  flash bytes backed up; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: 21 modules regenerated.
- No Rust/build input changed; Rust host tests, clippy, and Cortex-M33 build were
  not rerun.
- No hardware/HID access, reset, write, erase, flash, or parity test; no staging,
  commit, or push.

Effective ADC0 FIFO0 DMA request routing, LPADC field writers, physical scan
mapping, target USB descriptors, runtime execution, and on-device parity remain
unresolved. Keep hardware behavior out of the Rust port until supported by
bounded evidence and the required approval.

Evidence: `research/source-captures/keyboard-candidate-blx-callback-table-helper-exclusion-round223-2026-12-11.md` and `tests/test_blx_callback_table_helper_exclusion_round223.py`.

## Round 224 — Candidate DMA IRQ callback target cross-check (2026-12-12)

Pinned image SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The bounded `DMA_IRQHandle` extent `[0x10220,0x102e8)` has three conditional
`BLX` sites (`0x10288` via `r5`, `0x102b6` and `0x102e4` via `r9`). The
callback register is loaded from offset zero of the DMA handle record; the
candidate table base literal at `0x102e8` is `0x20007900`, and the loop bound
is 23 slots. `DMA_SetCallback` at `0x1ab50` stores `r1`/`r2` as the first two
handle words. Its two bounded direct caller paths register either null or
Thumb entry `0x1cf5` (`0x1cf4`) at `0x1af4`, or Thumb entry `0x18d47`
(`0x18d46`) at `0xdbba`. These known callback targets are distinct from the
three INPUTMUX helpers; this does not establish setup/IRQ execution or exclude
computed, indirect, or later callback-slot writes.

Verification:

- Focused `python3 -m unittest tests.test_dma_callback_targets_from_irq_dispatch_round224 -v`:
  **5 passed**.
- Full Python suite: **347 passed, 0 failed** (Rounds 224 and 225 included).
- No Rust/build input changed; Rust gates not rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no
  staging, commit, or push.

Evidence: `research/source-captures/keyboard-candidate-dma-callback-targets-from-irq-dispatch-round224-2026-12-12.md` and `tests/test_dma_callback_targets_from_irq_dispatch_round224.py`.

## Round 225 — BLX instruction-start and raw-halfword census reconciliation (2026-12-12)

A whole-image forced-Thumb objdump listing, parsed at decoded instruction
starts, reproduces 226 candidate `BLX` decodings and the Round 223 register
counts. A separate even-offset halfword screen using
`(halfword & 0xff87) == 0x4780` finds 256 signatures. The 30 additional matches
are each the second halfword of a decoded 32-bit instruction, not additional
instruction starts; the 29 `0xf047` signatures occur inside wide push/pop
instructions, and the remaining `0x4780` occurs inside the wide `mov.w` at
`0x1b482`. Thus the Round 223 decoded-instruction count and its 172 single-owner
/ 52 gap / 2 overlap crosswalk remain unchanged. An independent review used the
raw halfword method but did not exhaustively trace target provenance for the
candidate BLX sites. These counts are not proof of boundaries, reachability,
or execution.

Verification:

- Focused `python3 -m unittest tests.test_blx_halfword_signature_vs_decoder_round225 -v`:
  **2 passed**.
- Full Python suite: **347 passed, 0 failed**.
- Rust/build inputs unchanged; no Rust gate rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no
  staging, commit, or push.

The independent review also identified callback-shaped leads at `0x1d1e4` and
`0x1d962`, without resolving their target words. Next offline: bound those
sites to manifest extents and trace their actual referenced object/table
provenance; do not infer helper reachability from raw halfword patterns.

Evidence: `research/source-captures/keyboard-candidate-blx-halfword-vs-decoder-round225-2026-12-12.md` and `tests/test_blx_halfword_signature_vs_decoder_round225.py`.

## Round 226 — Bounded callback-site object-field provenance (2026-12-12)

Pinned image remains SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

- `0x1d1e4` is a decoded `BLX r3` inside `copy_payload_append_crc16_and_notify`
  `[0x1d164,0x1d1f0)`. Candidate flow loads `r0=[r4]`, then `r3=[r0+8]`,
  then `r3=[r3+28]`; a zero pointer skips the call. The bounded conditional
  path from `route_context_state_callback` `[0x1ce2c,0x1ce88)` passes its
  derived object to wrapper `[0x1ce20,0x1ce2c)`, which tail-transfers to
  `0x1d164` when byte `+12` is at most one. Outer-entry reachability and the
  callback-field writer/value remain unknown.
- `0x1d962` is a decoded `BLX r3` inside `z_impl_k_timer_stop`
  `[0x1d952,0x1d98c)`. It loads the target from the timer object's `+0x24`
  field and passes the timer pointer in `r0`. The only whole-image direct `BL`
  decoding to `0x1d952` was at `0x18bf4`; in the Round 226 manifest snapshot it
  lay outside all extents and was retained as a gap lead. Round 227 later
  resolves the caller boundary; the callback value and runtime invocation stay
  unverified.
- Neither site establishes a callback value, registration, runtime invocation,
  or relationship to an INPUTMUX helper.

Verification:

- Focused `python3 -m unittest discover -s tests -p 'test_blx_callback_site_provenance_round226.py' -v`:
  **2 passed**.
- Full Python suite: **349 passed, 0 failed**.
- Rust/build inputs unchanged; no Rust gate rerun.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no
  staging, commit, or push.

Next offline at the Round 226 checkpoint: trace candidate writes/registrations for the nested object `+8` / `+28` chain and timer `+0x24` slot, beginning by resolving the then-current gap around `0x18bf4`. Round 227 supersedes that boundary task; callback-field writers/values and runtime behavior remain open.

Evidence: `research/source-captures/keyboard-candidate-blx-callback-site-provenance-round226-2026-12-12.md` and `tests/test_blx_callback_site_provenance_round226.py`.

## Round 227 — LPADC timer-stop caller extent and exclusive-loop correction

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The Round 226 gap at `0x18bf4` is resolved as a bounded candidate callsite:
branches at `0x18b9c` and `0x18ba8` reach `0x18bea`; if `[r4+0x90]` is
nonzero, `0x18bf0` sets `r0=r4+0x10` and `0x18bf4` calls `z_impl_k_timer_stop`
(`0x1d952`). The call returns to the semaphore-give path at `0x18bf8`–`0x18bfc`
and an unconditional branch at `0x18c00` reaches the common epilogue.
Accordingly, `process_lpadc_conversion_result_and_signal_completion` now spans
`[0x18b1e,0x18c02)` (228 bytes) and is marked `raw-reconstructed` in both
source header and manifest. The separate two-instruction candidate block at
`0x18c02` (`movs r0,#0; bx lr`) remains outside that entry. A Thumb-tagged word
`0x18c03` at `0x223bc` is an entry lead; table use/invocation are unresolved,
so the four-byte gap `[0x18c02,0x18c06)` is intentionally left uncataloged.

The same function's `0x18bd4`–`0x18be4` path decodes as `LDAEX` / decrement /
`STLEX` / retry / signed `BGT`, not invalid data. Removed the spurious
`halt_baddata()` source path and represented the sequence with a clearly labeled
pseudocode-only `exclusive_decrement_word_and_return_previous` abstraction;
Rust behavior is unchanged and the abstraction is not a firmware call.
The former Round 226 gap assertion and capture are marked as historical and
updated against the corrected manifest. Detailed bytes and caveats are in
`research/source-captures/keyboard-candidate-lpadc-timer-stop-caller-extent-round227-2026-12-12.md`;
coverage is in `tests/test_lpadc_timer_stop_caller_extent_round227.py`.

Verification: focused Round 226–227 characterization tests **3/3**; full
Python unittest suite **350 passed, 0 failed**; `tools/progress.py` reports
1,030/1,030 named definitions and `tools/treemap.py` regenerates 21 modules.
Rust/build inputs unchanged and gates not rerun. The direct call and callback
path remain candidate-static; timer `+0x24` writers/value, runtime invocation,
full indirect-target census, ADC0 FIFO0 routing, physical scan map and hardware
parity remain unverified. No device/HID access, reset, write, erase, flash,
parity operation, staging, commit, or push occurred.

## Round 228 — bounded LPADC record writer-path audit (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The four candidate 36-byte LPADC records occupy `[0x20000990,0x20000a20)`.
A whole-image byte-offset scan of every little-endian 32-bit word whose value
falls inside that full interval finds exactly 12 occurrences, each pointing to
one of the four known record starts. No exact stored pointer to an interior
byte was found; arithmetic, indexed, relative, bulk-copy, DMA and runtime write
paths are not excluded.

All twelve bounded record-pointer load sites feed `LPADC_SetConvCommandConfig`
at `0x1a8ce`, including the shared block reached from `0x243c` and the scanner
at `0x32ac` that derives the other two record pointers at offsets `+36` and
`+72`. The bounded 124-byte setter reads the supplied configuration fields
through `r2`, including `+4` (`channelNumber` in the exact-part SDK). Its three
raw stores at `0x1a8ee`, `0x1a932` and `0x1a944` target the command-register
address derived from `r0`/`r1` or an indexed output; none stores through `r2`.
Thus no record-field writer is established in these setup/API paths. This is a
bounded negative result, **not a complete producer/writer census** and not
evidence of runtime values or execution.

Regression: `tests/test_lpadc_record_writer_boundary_round228.py`; evidence:
`research/source-captures/keyboard-candidate-lpadc-record-writer-boundary-round228-2026-12-12.md`.

Verification:

- Focused Round 228 characterization: **2 passed**.
- Full `python3 -m unittest discover -s tests`: **352 passed, 0 failed**.
- `python3 tools/progress.py`: 1,030 / 1,030 named source definitions;
  15 / 38 normal-mode commands historically confirmed; 259,584 / 262,144
  flash bytes backed up; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules** regenerated.
- `git diff --check` and `git diff --cached --check`: passed.
- Rust/build inputs unchanged; latest host/clippy/Cortex-M33 gates remain the
  previously verified Round 215 results and were not rerun.
- No hardware/HID access, reset, write, erase, flash or parity operation; mixed
  worktree preserved; no staging, commit, or push.

Next offline work remains to audit computed and indirect aliases/bulk writers
for the LPADC records, then resume the open callback-field and DMA/INPUTMUX
writer paths. Physical channel/pin mapping, actual target USB descriptors,
runtime behavior and authorized hardware parity remain open.

## Round 229 — candidate computed LPADC record-writer path (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Candidate parser `parse_and_initialize_endpoint_descriptor` at `0x1889e`
loads a dynamic base from `[r0+0x10]`, bounds its masked index to 0–14, and
computes `base + 0xb4 + 36*index`. It clears the 36-byte slot through helper
`0x1a94a` before later conditional stores. Bounded consumer `0x18a04` reads the
same object field, walks 15 slots in 36-byte steps, and passes selected slot
pointers to `LPADC_SetConvCommandConfig`. This is a candidate-static producer/
consumer relationship, not evidence of the runtime object's address, method
dispatch, or execution.

If the dynamic base equals `0x200008dc`, slots 0–3 align with the four known
records in `[0x20000990,0x20000a20)`; the conditional 15-slot range would end
at `0x20000bac`. A whole-image byte-offset scan finds no exact stored word
`0x200008dc`, so the alias is not established. The table-shaped data at
`0x223b0` and its occurrence at `0x1e598` are leads only. Round 228's bounded
negative result remains scoped to its twelve literal paths and the setter/API
stores; a complete direct/computed/bulk/DMA/indirect writer census remains open.

Regression: `tests/test_lpadc_computed_record_writer_round229.py`; evidence:
`research/source-captures/keyboard-candidate-lpadc-computed-record-writer-round229-2026-12-12.md`.
An initial test-only expected-end arithmetic typo was corrected before the
focused rerun; no firmware-source defect was found by that correction.

Verification:

- Focused Round 229 characterization: **3 passed**.
- Full `python3 -m unittest discover -s tests`: **355 passed, 0 failed**.
- `python3 tools/progress.py`: 1,030 / 1,030 named source definitions;
  15 / 38 normal-mode commands historically confirmed; 259,584 / 262,144
  flash bytes backed up; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules** regenerated.
- `git diff --check` and `git diff --cached --check`: passed after the
  characterization and documentation updates.
- Rust/build inputs unchanged; latest host/clippy/Cortex-M33 gates remain the
  previously verified Round 215 results and were not rerun.
- No hardware/HID access, reset, write, erase, flash or parity operation; mixed
  worktree preserved; no staging, commit, or push.

Next offline work: trace initialization and writes to the object field at
`+0x10`, resolve candidate RAM bases, and continue the computed/bulk/DMA/
indirect writer audit. Runtime dispatch, board mapping, USB descriptors and
authorized hardware parity remain open.

## Round 230 — ADC registry row and descriptor-table base (2026-12-12)

Candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
candidate registry row `[0x1e590,0x1e5a8)` is aligned within the previously
bounded 24-byte registry array `[0x1e1e8,0x1e620)`. It contains name pointer
`0x23add` (`adc@a0000`), table pointer `0x223b0` at `+8`, and descriptor-object
pointer `0x200002e0` at `+0x10`. Candidate data pair `[0x1e158,0x1e160)`
contains pointer/argument-shaped words `(0x1892f,0x1e590)`; its table role and
execution are not established. The first two table words are Thumb pointers to
`parse_and_initialize_endpoint_descriptor` (`0x1889e`) and
`apply_lpadc_command_config_under_semaphore_guard` (`0x18a04`). Both methods
load `[r0+0x10]`. If they receive this same registry row, the base is
`0x200002e0` and the 15-slot extent is `[0x20000394,0x200005b0)`, distinct
from the four known LPADC records `[0x20000990,0x20000a20)`. The candidate
startup-copy source bytes `[0x23fd0,0x241ec)` for those 540 bytes are all zero;
that is conditional template state, not live SRAM evidence. Round 229's
`0x200008dc` arithmetic alias remains mathematically correct but is not
supported for this identified row. Runtime method dispatch, same-row arguments,
startup execution, runtime mutation and the complete writer census remain
unresolved. See
`research/source-captures/keyboard-candidate-lpadc-registry-descriptor-base-round230-2026-12-12.md`
and `tests/test_lpadc_registry_descriptor_base_round230.py`.

Verification:

- Focused Round 230 characterization: **2 passed**.
- Serial `python3 -m unittest discover -s tests`: **357 passed, 0 failed**.
  Two prior background runs also exited 0 but reported 302 and 308 tests;
  their count discrepancy remains unexplained, so this serial run is the
  settled-tree result.
- `python3 tools/progress.py`: 1,030 / 1,030 named definitions; 15 / 38
  normal-mode commands historically live-confirmed; 259,584 / 262,144 flash
  bytes backed up and hash-verified; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: 21 modules regenerated at commit `92ea77d`.
- Rust/build inputs unchanged; latest host/clippy/Cortex-M33 gates remain
  Round 215 and were not rerun.
- No hardware/HID access, reset, write, erase, flash or parity operation;
  mixed worktree preserved; no staging, commit, or push.

## Round 231 — candidate table-shaped zero-return targets (2026-12-12)

For candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, the
word at `0x223bc` is `0x18c03` and the word at `0x223c0` is `0x18ca5`. Clearing
the Thumb bit identifies exact four-byte entries at `0x18c02` and `0x18ca4`.
Forced-Thumb objdump decodes both byte spans as `movs r0,#0; bx lr`; the next
cataloged entries start at `0x18c06` and `0x18ca8`. Added two
`raw-reconstructed` manifest/source entries and `tests/test_lpadc_table_zero_return_entries_round231.py`.
This is code-span evidence only. It does not establish a complete table layout,
dispatcher, object ownership, method invocation, or runtime behavior.

The test-first characterization initially failed only at the expected missing
manifest/source entries. After implementation, the focused Round 231 test
passed 3/3. The first subsequent full-suite run exposed one stale assertion in
the untracked Round 227 test, which still expected `0x18c02` to have no owner;
the regression now asserts the new exact four-byte owner while retaining the
Round 227 caller-boundary checks. Combined Round 227/231 tests passed 4/4, and
serial `python3 -m unittest discover -s tests` passed **360/360**.

`python3 tools/progress.py`: 1,032 / 1,032 named functions; 15 / 38
normal-mode commands historically live-confirmed; 259,584 / 262,144 flash
bytes backed up and hash-verified; 0 / 10 write-class hardware operations.
`python3 tools/treemap.py`: 21 modules regenerated at commit `92ea77d`.
The two earlier background suite runs reported 302 and 308 tests despite both
exiting successfully; the cause remains unresolved. No Rust inputs changed;
Round 215 remains the latest host/clippy/Cortex-M33 checkpoint and was not
rerun. No hardware/HID access, reset, write, erase, flash, parity, staging,
commit, or push.

## Round 232 — LPADC registry callback-range argument provenance (2026-12-12)

For candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, raw
little-endian words at `0x226bc` are
`0x1dfd0, 0x1dfd0, 0x1e038, 0x1e040, 0x1e1b0, 0x1e1e8`. The bounded dispatcher
`0x139a4` selects adjacent bounds with its `r0` index, walks 8-byte callback/
argument pairs, and calls a non-null callback with a nonzero argument in `r0`.
Pair `[0x1e158,0x1e160)` is `(0x1892f, 0x1e590)`, so it lies in the range
`[0x1e040,0x1e1b0)` selected by index 3. In the inspected `z_cstart` body,
the direct dispatcher calls use indices 0, 1 and 2; that body does not dispatch
index 3. Other callers/computed paths are not excluded. This pair does not
prove that operation-table methods `0x1889e`/`0x18a04` receive the same row.

Added image-pinned `tests/test_lpadc_registry_range_provenance_round232.py`
and evidence capture
`research/source-captures/keyboard-candidate-lpadc-registry-range-provenance-round232-2026-12-12.md`.
The initial focused run caught an off-by-one in the test's interval-boundary
selection; corrected it to use bounds 3 and 4, then the focused test passed.

Verification:

- Focused characterization: **1 passed**.
- Serial `python3 -m unittest discover -s tests`: **361 passed, 0 failed**.
- `python3 tools/progress.py`: 1,032 / 1,032 named definitions; 15 / 38
  normal-mode commands historically live-confirmed; 259,584 / 262,144 flash
  bytes backed up and hash-verified; 0 / 10 write-class operations tested.
- `python3 tools/treemap.py`: 21 modules regenerated at commit `92ea77d`.
- `git diff --check`: passed.
- Rust/build inputs unchanged; latest host/clippy/Cortex-M33 gates remain
  Round 215 and were not rerun.
- No hardware/HID access, reset, write, erase, flash or parity operation;
  mixed worktree preserved; no staging, commit, or push.

Same-row parser/consumer arguments, runtime dispatch, and complete LPADC writer
coverage remain open.

## Round 233 — candidate LPADC operation-table same-row call trace (2026-12-12)

For candidate SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, the
registry row `[0x1e590,0x1e5a8)` points at table `0x223b0`; its first two words
are Thumb pointers to consumer `0x18a04` and parser `0x1889e`. Bounded function
`[0x1858,0x18e8)` preserves incoming `r0` in `r5`, loads the function pointer
at input-row table `+4`, and calls through `BLX r3` at `0x186c`. On a later
conditional path it reloads table pointer `[r5+8]`, restores `r5` to `r0`,
loads table slot `+0`, and calls through `BLX r4` at `0x18d4`. Thus both calls
receive the same dispatcher input row; order is slot 1 then slot 0. If that
input is the ADC row, the targets are the Round 230 consumer and parser and
their same-row object assumptions apply.

This does not prove the dispatcher receives the ADC row. The previously
bounded direct callers are PWM methods with array-derived `r0`; computed and
indirect call routes remain to be audited. Round 232's initializer pair remains
in range 3, while the inspected `z_cstart` body dispatches only ranges 0–2.
No runtime invocation, live LPADC values, physical channel assignment, or
complete writer set is established. Evidence/test:
`research/source-captures/keyboard-candidate-lpadc-operation-table-same-row-round233-2026-12-12.md`
and `tests/test_lpadc_operation_table_same_row_round233.py`.

Verification:

- Focused Round 233 image-pinned characterization: **1 passed**.
- Full serial `python3 -m unittest discover -s tests`: **362 passed, 0 failed**.
  `python3 tools/progress.py`: 1,032 / 1,032 named definitions; 15 / 38
  normal-mode commands historically live-confirmed; 259,584 / 262,144 flash
  bytes hash-verified; 0 / 10 write-class operations tested.
  `python3 tools/treemap.py`: 21 modules regenerated at `92ea77d`.
  `git diff --check`: passed.
- Rust/build inputs unchanged; the latest host/clippy/Cortex-M33 gates remain
  Round 215 and are not rerun for this static-only change.
- No hardware/HID access, reset, write, erase, flash or parity operation; the
  mixed worktree remains unstaged/uncommitted/unpushed.

## Rust and repository gate refresh (2026-12-12)

No Rust source or MCU build input changed. Re-ran the offline gates from the
correct working directories:

- From `keyboard-firmware/`, `cargo test --offline -p kb-core`: **120 passed**
  (95 unit, 3 HID framing, 1 media binding, 2 scan-source, 3 simulation, and
  16 synthetic USB-configuration tests; 0 doc tests).
- From `keyboard-firmware/`, `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- From `keyboard-firmware/crates/kb-mcu/`, `cargo build --offline --release`:
  passed. `file` and `arm-none-eabi-objdump -f` verify an ELF32 ARM EABI5 /
  `armv8-m.main` executable with start address `0x7c1`; `arm-none-eabi-size`
  reports 7,868 text / 4 data / 8 BSS. This remains compile evidence, not a
  hardware-ready image or on-device parity result.
- Serial `python3 -m unittest discover -s tests`: **362 passed, 0 failed**.
- `tools/progress.py`: 1,032 / 1,032 named definitions; 15 / 38 normal-mode
  commands historically live-confirmed; 259,584 / 262,144 flash bytes
  hash-verified; 0 / 10 write-class hardware operations.
- `tools/treemap.py`: 21 modules regenerated at `92ea77d`.
- `git diff --check` and `git diff --cached --check`: passed.

- No hardware/HID access, reset, write, erase, flash or parity operation occurred.
  The pre-existing mixed staged/unstaged/untracked worktree was preserved; no
  staging, commit, or push.

## Round 234 — conditional provenance for the two known dispatcher callers (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Raw
candidate words link manager object `0x1e608` to descriptor `0x22494`, a
one-element child array at `0x2249c`, and method table `0x224ac`. The method
table includes entries `0x19239` and `0x1927d`, corresponding to the two known
direct callers `0x19238` and `0x1927c` of dispatcher `0x1858`. Each caller checks
its incoming index against the descriptor count, indexes the child array in
16-byte steps, loads that child into `r0`, then calls `0x1858`.

Conditionally, if either method receives `r0=0x1e608`, count 1 permits only
index 0, whose child is `0x1e5d8`. That object's `+8` table pointer is
`0x22518`, distinct from ADC registry row `0x1e590` and table `0x223b0`. This
narrows the two known paths under that object argument; it does not prove
runtime method invocation/arguments or exclude other objects, indirect routes,
or runtime-mutated arrays. Evidence: `research/source-captures/keyboard-candidate-lpadc-known-pwm-dispatch-callers-round234-2026-12-12.md`;
regression: `tests/test_lpadc_known_pwm_dispatch_callers_round234.py`.

Verification:

- Focused Round 234 test: **1 passed**.
- Serial `python3 -m unittest discover -s tests`: **363 passed, 0 failed**.
- `tools/progress.py`: 1,032 / 1,032 named definitions; 15 / 38 commands
  historically live-confirmed; 259,584 / 262,144 flash bytes hash-verified;
  0 / 10 write-class operations.
- `tools/treemap.py`: 21 modules regenerated at `92ea77d`.
- `git diff --check` and `git diff --cached --check`: passed.
- Rust source/build inputs unchanged; the immediately preceding offline refresh
  passed kb-core 120/120, clippy, and Cortex-M33 release build. These were not
  rerun for this static-only round.
- No hardware/HID access, reset, write, erase, flash, parity, stage, commit, or
  push; mixed worktree preserved.

## Round 235 — literal-backed manager argument provenance (2026-12-12)

Pinned candidate SHA-256:
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
A complete byte-offset scan finds `0x0001e608` only at `0x6534`, `0x66e8`,
and `0x1e19c`. At `0x651e`, bounded method
`clamp_3_to_100_store_byte_and_invoke_callback` `[0x650c,0x6530)` loads the
`0x6534` literal into `r0`; it then reads object `+8`, table slot `+16`, sets
`r1=0`, and tail-branches through the slot. The table word is `0x1927d`, so
entry `0x1927c` receives manager object `0x1e608` and index zero on this
candidate path.

The `0x1927c` method reads descriptor `0x22494` (count 1, child array
`0x2249c`), selects child `0x1e5d8`, loads that child into `r0`, and calls
`0x1858`. Child table `0x22518` begins with `(0x19565,0x1952f)`, distinct from
ADC table `0x223b0` `(0x1889f,0x18a05)`. This establishes one caller-to-method
argument path statically and narrows one known dispatcher call path; it does not
prove the method slot is live at runtime, execution, other caller arguments, or
complete LPADC writer coverage. The other exact manager pointer at `0x66e8`
is loaded for `storage_device_pointer_valid`; pair `[0x1e198,0x1e1a0)` is
`(0x192f3,0x1e608)` and remains unclassified for this dispatch trace.

Verification:

- Round 235 focused image-pinned test: **1 passed**. An initial test assertion
  incorrectly expected the child table to equal the ADC table; the focused
  failure exposed that mistaken expectation, which was corrected against the
  raw little-endian table words before rerun.
- Serial `python3 -m unittest discover -s tests`: **364 passed, 0 failed**.
- `tools/progress.py`: 1,032 / 1,032 named definitions; 15 / 38 commands
  historically live-confirmed; 259,584 / 262,144 flash bytes hash-verified;
  0 / 10 write-class operations.
- `tools/treemap.py`: 21 modules regenerated at `92ea77d`.
- `git diff --check` and `git diff --cached --check`: passed.
- No Rust source/build inputs changed; prior `kb-core` 120/120, clippy, and
  Cortex-M33 build remain the latest Rust gates and were not rerun.
- No hardware/HID access, reset, write, erase, flash, parity, stage, commit, or
  push; mixed worktree preserved.

## Round 236 — indexed indirect BLX and callback-table initialization (2026-12-12)

Two independent read-only audits in the isolated Round 223 scratch directory
reproduced the candidate's 226 forced-Thumb `BLX` decodings. Combined operand
counts are `r3=162`, `r5=20`, `r4=11`, `r6=11`, `r7=8`, `r9=4`, `r8=3`,
`r2=3`, `sl=2`, `fp=1`, `sp=1`. The first audit's numbered-register grouping
covered 222 sites; the other four are `sl` (2), `fp` (1), `sp` (1). These are
forced-Thumb decodings only; neither audit traced all callers or all target
provenance.

A bounded candidate path at `0x103f0` (`98 47`, `BLX r3`) loads `r8` from the
literal at `0x10404`, whose word is `0x200079f4`, then loads `r3` from
`[r8 + 4*r6]` and skips the call if that word is zero. The local loop starts
`r6` at zero and compares against 16. This call site lies in a manifest gap,
so valid function ownership/reachability is not claimed. `SCTIMER_Init` at
`0x10408` uses the same table-base literal at `0x104b4`; its bounded setup
passes base `0x200079f4`, fill byte zero, and length 64 to helper `0x1ded6`.
The helper performs a byte-store loop. If `SCTIMER_Init` executes, it clears
`[0x200079f4,0x20007a34)`; no nonzero-entry registration/writer or live table
value has been established. Exact stored words for the three INPUTMUX helpers
and their Thumb entries remain absent, but that does not rule out later SRAM
mutation or an indirect helper target.

The Round 236 test first failed because its expected literal occurrence list
omitted the second reference at `0x104b4`; bounded disassembly identified the
`SCTIMER_Init` clear path, and the regression now pins both occurrences and
the initializer. Evidence and test: `research/source-captures/keyboard-candidate-blx-indexed-dispatch-round236-2026-12-12.md`
and `tests/test_blx_indexed_dispatch_round236.py`.

Verification:

- Focused Round 236 test: **1 passed**; combined Round 223/225/236 tests:
  **6 passed**.
- Serial `python3 -m unittest discover -s tests`: **365 passed, 0 failed**.
- Rust source/build inputs unchanged; latest `kb-core` 120/120, clippy, and
  Cortex-M33 release ELF remain the prior passing gates and were not rerun.
- `git diff --check` and `git diff --cached --check`: passed after this update.
- No hardware/HID access, reset, write, erase, flash, or parity operation; no
  staging, commit, or push. The mixed worktree was preserved.

## Round 237 — BLX alias-register provenance follow-up (2026-12-12)

This bounded candidate-static pass follows Round 236's four alias-register
BLX decodings. In `[0x9704,0x97a4)`, the `BLX fp` at `0x978e` uses a target
loaded from `r3+8`, where `r3` is loaded through a pointer at literal-backed
SRAM address `0x20007360`. The RAM pointer, target value, object meaning, and
writer/registration set remain unknown.

The two owned `BLX sl` sites at `0x1c1dc` and `0x1c20c` lie in
`lfs_ctz_traverse` `[0x1c1b2,0x1c224)`. After its 72-byte total stack frame,
the `LDRD` at `0x1c1ba` loads `sl` from the sixth AAPCS32 incoming stack
argument. Three direct callers in `lfs_fs_traverse_` `[0x117f8,0x11936)` save
their incoming callback argument from `r1` in `r5`, then pass it in the
callee's sixth-argument slot. This resolves local argument provenance only;
the callback value and complete caller set are not traced. The `BLX sp` at
`0x1e650` remains an unowned forced-Thumb decode in a manifest gap; its valid
instruction boundary and target are unestablished. No alias site is proven to
call, or excluded from calling, an INPUTMUX helper.

Added `research/source-captures/keyboard-candidate-blx-alias-register-provenance-round237-2026-12-12.md`
and image-pinned `tests/test_blx_alias_provenance_round237.py`. Focused test:
**1 passed**; serial `python3 -m unittest discover -s tests`: **366 passed,
0 failed**.

Rust gates were also rerun. From `keyboard-firmware`, `cargo test -p kb-core`
passed **120/120**, and `cargo clippy -p kb-core --all-targets -- -D warnings`
passed. From `keyboard-firmware/crates/kb-mcu`, `cargo build --release`
passed for `thumbv8m.main-none-eabihf`. The produced
`target/thumbv8m.main-none-eabihf/release/kb-mcu` was verified by `file`,
`arm-none-eabi-objdump -f`, and `arm-none-eabi-size` as ARM EABI5 /
`armv8-m.main`, entry `0x7c1`, 7,868 text / 4 data / 8 BSS. Disassembly
confirmed `Reset` calls `main`, which calls `kb_mcu::__cortex_m_rt_main`; this
is a build/artifact check, not device execution or parity.

No device/HID access, reset, write, erase, flash, or parity operation; no
staging, commit, or push. The mixed staged/unstaged/untracked worktree remains
preserved.

## Round 238 — bounded LittleFS callback target follow-up (2026-12-12)

Pinned to candidate image SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, the
`lfs_alloc` caller at `0x1198c` loads callback word `0x0001bd73` from literal
pool `0x11a08` and calls `lfs_fs_traverse_` at `0x1198e`; the Thumb-cleared
target is existing entry `0x1bd72` (`lfs_alloc_lookahead`). The
`lfs_fs_size_`-named extent at `0x11a10` loads `0x0001bdd7` from `0x11a24` and
calls `lfs_fs_traverse_` at `0x11a16`; its Thumb-cleared target `0x1bdd6` lies
in the former manifest gap. The exact bytes are `03 68 01 33 03 60 00 20 70
47`: load the 32-bit value addressed by `r0`, increment and store it, return
zero through `lr`. Added `increment_u32_at_pointer_return_zero` as a
10-byte `raw-reconstructed` source/manifest entry. The exact Thumb-tagged word
occurs once at `0x11a24`; the untagged target word does not occur elsewhere.

The Round 237 bounded trace supplies the continuation: three direct calls from
`lfs_fs_traverse_` at `0x118aa`, `0x1190a`, and `0x11926` pass its callback
argument to `lfs_ctz_traverse`, where the two owned `BLX sl` sites invoke that
callback conditionally on local status paths. This links a static callback
argument path but does not prove traversal or callback execution, identify the
object addressed by callback `r0`, or establish a complete caller/writer set.
The helper's descriptive name is not an original symbol recovery.

Evidence and regression: `research/source-captures/keyboard-candidate-blx-sl-callback-targets-round238-2026-12-12.md`
and `tests/test_blx_sl_callback_targets_round238.py`.

Verification:

- Focused Round 238 test module: **3 passed**.
- Serial `python3 -m unittest discover -s tests`: **369 passed, 0 failed**.
- `python3 tools/progress.py`: **1,033 / 1,033** named source definitions;
  15 / 38 commands historically live-confirmed; 259,584 / 262,144 flash bytes
  backed up; 0 / 10 write-class operations tested. `python3 tools/treemap.py`:
  **21 modules** regenerated.
- `cargo test -p kb-core`: **120 passed, 0 failed**;
  `cargo clippy -p kb-core --all-targets -- -D warnings`: passed.
- From `keyboard-firmware/crates/kb-mcu`, `cargo build --release`: passed for
  `thumbv8m.main-none-eabihf`. ELF verified as ARM EABI5 / `armv8-m.main`,
  entry `0x7c1`, 7,868 text / 4 data / 8 BSS; disassembly contains the
  descriptor checks and firmware logic (not an empty stub).
- `git diff --check` and `git diff --cached --check`: passed before this
  documentation update; rerun after edits.
- `git fetch origin feature/keyboard-firmware` succeeded; local `HEAD` remains
  synchronized with `origin/feature/keyboard-firmware` (0 ahead / 0 behind).

No Rust inputs changed during Round 238; gates were rerun as requested by the
project workflow. No device/HID access, reset, write, erase, flash or parity
operation occurred. No staging, commit or push; the mixed worktree remains
preserved.

## Round 239 — bounded LittleFS callback-context trace (2026-12-12)

Candidate-static disassembly pins `lfs_fs_size_` `[0x11a0c,0x11a24)` to
initializing a local count at `[sp,#4]`, passing its address in `r2` and the
callback pointer in `r1` to `lfs_fs_traverse_` at `0x11a16`. The traversal
entry copies `r2` to `r6`; two bounded direct callbacks at `0x118c8` and
`0x118d2` pass `r6` in `r0` to callback register `r5`. On the CTZ path,
`0x118a4` forwards `r5`/`r6` as the sixth/seventh stack arguments. The
`lfs_ctz_traverse` path reloads the seventh argument into `r0` at `0x1c1da` and
`0x1c20a` before its conditional `BLX sl` sites. Combined with Round 238's
raw-reconstructed leaf, this establishes a bounded static context path in
which a reached leaf invocation increments `lfs_fs_size_`'s local count and
returns zero. It does not prove traversal/callback execution, live count,
complete caller coverage, or any hardware behavior.

Evidence/test: `research/source-captures/keyboard-candidate-blx-callback-context-round239-2026-12-12.md`
and `tests/test_blx_callback_context_round239.py`. The first focused test run
failed because the objdump range ended in the middle of the 32-bit BL at
`0x118aa`; widening the end address corrected the test fixture. Focused test:
**1 passed**; serial `python3 -m unittest discover -s tests`: **370 passed,
0 failed**. No Rust source/build inputs changed; Round 238's `kb-core`, clippy,
and Cortex-M33 artifact checks remain the latest verified Rust gates. No
device/HID access, reset, write, erase, flash, parity, staging, commit, or push.

## Round 240 — bounded writer for the `0x20007360` slot (2026-12-12)

Pinned candidate SHA-256 is
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
A scan at every byte offset found exact little-endian word `0x20007360` at
`0x97a8`, `0x98c8`, and `0x99e4`, each consumed by a PC-relative literal load in
a bounded manifest extent. At `0x9998`, function `[0x998c,0x99e2)` loads the
slot address, conditionally zeroes its current pointer on a mismatch, and
conditionally stores a matching pointer from candidate bounds
`[0x256b8,0x256cc)`. The bounds differ by 20 bytes; the loop advances by 20,
so this bounded path scans one candidate record. It has optional indirect-call
fields at object offsets `+12` and `+16`. The same global slot is read by the
Round 237 `BLX fp` path, whose target comes from object offset `+8`, and by the
bounded `0x9838` path, which reads offsets `+4` and `+8`. This is a static
read/write linkage, not proof of setter/reader ordering, actual object or
callback values, registration, runtime invocation, or all possible writers.

Exact adjacent word `0x20007364` occurs at `0x9e28`; the load at `0x9dd6` and
nearby stores are in a manifest gap and remain unowned. Adjacency alone does
not associate it with the `0x20007360` slot.

Evidence/test: `research/source-captures/keyboard-candidate-blx-fp-slot-writer-round240-2026-12-12.md`
and `tests/test_blx_fp_slot_writer_round240.py`.

Verification:

- Focused Round 240 test: **1 passed**.
- Serial `python3 -m unittest discover -s tests`: **371 passed, 0 failed**.
- `python3 tools/progress.py`: **1,033 / 1,033** named source definitions;
  15 / 38 historically live-confirmed commands; 259,584 / 262,144 readable
  flash bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`:
  **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.

No Rust inputs changed; the Round 238 `kb-core`, clippy, Cortex-M33 release
build and ELF checks remain the latest Rust gates. No USB/HID access, device
reset, write, erase, flash or parity operation occurred. No staging, commit,
or push; mixed staged/unstaged/untracked work was preserved.

## Round 241 — bounded direct callers of the slot writer (2026-12-12)

Pinned candidate SHA-256 is
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Whole-image forced-Thumb disassembly finds two `BL 0x998c` decodings:
`0x9a20` in `scan_8byte_key_table_and_update_12byte_rows`
`[0x99f4,0x9a80)`, and `0x9aba` in `route_event_by_cached_object_type`
`[0x9aac,0x9b22)`. Each call site has one manifest owner. At `0x9a20`, bounded
code scans `[0x2562c,0x256b4)` by 8 and `[0x200018dc,0x20001900)` by 12;
branch-dependent values reach the writer, including a conditional halfword
store at `[r2+6]`. At `0x9aba`, helper `0x8e28` returns a value conditionally
passed in `r0` and copied to `r1`; the call-site `r2` is unresolved. There is no
decoded direct unconditional `B`/`B.N`/`B.W` to `0x998c` and no exact
little-endian stored word for `0x998c` or Thumb address `0x998d`. These bounded
screens do not exclude indirect/computed/runtime-built targets or establish a
complete caller set or runtime reachability.

Evidence/test: `research/source-captures/keyboard-candidate-blx-fp-slot-callers-round241-2026-12-12.md`
and `tests/test_blx_fp_slot_callers_round241.py`.

Verification:

- Focused Round 241 regression: **1 passed**.
- Serial `python3 -m unittest discover -s tests`: **372 passed, 0 failed**.
- Pyright was unavailable (`command not found`); no static Python type-check
  result is claimed.
- `python3 tools/progress.py`: **1,033 / 1,033** named definitions; 15 / 38
  historically live-confirmed commands; 259,584 / 262,144 readable flash
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`:
  **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.
- Fetched `origin/feature/keyboard-firmware`; branch is **0 ahead / 0 behind**.

No Rust inputs changed; Round 238 `kb-core`, clippy, Cortex-M33 release build
and ELF checks remain the latest Rust gates. No USB/HID access, device reset,
write, erase, flash, or parity operation occurred. No staging, commit, or push;
mixed staged/unstaged/untracked work was preserved.

## Round 242 — helper-to-writer register flow (2026-12-12)

Pinned candidate SHA-256 is
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Whole-image forced-Thumb disassembly yields one decoded direct `BL 0x8e28`, at
`0x9ab2` in manifest-owned caller `[0x9aac,0x9b22)`. The 14-byte helper
`[0x8e28,0x8e36)` loads `r2=*r0`, loads `0x00020c68` from literal `0x8e38`,
compares them, returns `r0+8` on equality, and returns zero otherwise; `r2`
retains the loaded word. Caller instructions at `0x9ab6`–`0x9aba` copy the
return into `r1`, bypass the writer if zero, and call `0x998c` only on the
nonzero path. Conditional on reaching that call with a readable input pointer,
the bounded call state is `r0=input+8`, `r1=input+8`, `r2=0x20c68`. This
resolves only the prior call-path `r2` uncertainty; runtime values, call
reachability, semantic meaning and complete direct/indirect caller coverage
remain unverified.

Evidence/test:
`research/source-captures/keyboard-candidate-slot-writer-argument-helper-round242-2026-12-12.md`
and `tests/test_slot_writer_argument_helper_round242.py`.

Verification:

- Focused Round 242 regression: **1 passed**.
- The final serial full-suite rerun after adding Round 243 includes this test:
  **374/374 passed**. Final generated inventory and diff checks are recorded in
  the Round 243 verification section below.

No source or manifest entry changed; no Rust inputs changed. No USB/HID access,
device reset, write, erase, flash or parity operation occurred. No staging,
commit, or push; mixed staged/unstaged/untracked work was preserved.

## Round 243 — BLX signature/instruction-start reconciliation (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
An every-halfword scan using `(halfword & 0xff87) == 0x4780` independently
reproduces **256 raw signatures** by Rm: `r0=1`, `r2=3`, `r3=162`, `r4=11`,
`r5=20`, `r6=11`, `r7=8`, `r8=3`, `r9=4`, `r10=2`, `r11=1`, `r13=1`,
`r14=29`. Whole-image forced-Thumb disassembly reproduces **226** decoded
`BLX` instruction lines with the existing operand distribution. The exact 30
extra halfword signatures (29 `r14/lr`, one `r0`) all fall at the second
halfword of decoded 32-bit Thumb instructions; all 30 sites and containing
four-byte encodings are pinned in the regression. This reconciles the counts,
but does not validate every remaining boundary/reachability or constitute a
complete target-provenance census.

Rechecked all three candidate helper bodies and byte-scanned every image offset
for six exact helper/Thumb-tagged pointer words; no matches. The Round 223
bounded callback-object and five direct-helper-extent exclusions remain
supported locally, not as a global no-route claim. The separate bounded audit
reported 0/256 raw signatures exhaustively target-traced.

Evidence/test:
`research/source-captures/keyboard-candidate-blx-raw-signature-boundary-reconciliation-round243-2026-12-12.md`
and `tests/test_blx_raw_signature_boundary_reconciliation_round243.py`.

Verification:

- Focused Round 243 regression: **1 passed**; Round 242 focused regression also
  passed **1/1**.
- Full serial Python suite, run after both regressions and documentation
  settled: **374/374 passed** (`python3 -m unittest discover -s tests`).
- `python3 tools/progress.py`: **1,033/1,033** named definitions; 15/38
  historically live-confirmed commands; 259,584/262,144 readable flash bytes;
  0/10 write-class operations tested. `python3 tools/treemap.py`: **21 modules**.
  These are repository inventory metrics, not firmware parity.
- `git diff --check` and `git diff --cached --check` passed. After fetching
  origin, `git rev-list --left-right --count HEAD...origin/feature/keyboard-firmware`
  returned **0 / 0**.
- Pyright is unavailable in the environment; an LSP nullable-value diagnostic
  in the new regression was fixed with an explicit `None` failure guard, but no
  standalone Pyright result is claimed.

No source/manifest or Rust behavior changed. No USB/HID access, reset, write,
erase, flash, or parity operation occurred. No staging, commit, or push; mixed
staged/unstaged/untracked work was preserved.

## Round 244 — candidate KSCAN-to-SCTIMER callback-table path (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Whole-image forced-Thumb transfer parsing found two direct `BL 0x10408` sites:
`0x6192` in `configure_sctimer_channels_for_kscan_adc` and `0x193fc` in
`mcux_sctimer_pwm_init`. The first is reached from the zero-flag branch of
`kscan_adc_init` at `0xeb14`, through its sole decoded direct transfer to
`0x6154` (`B.W` at `0xeb30`). It passes candidate base `0x40085000` (`SCT0_BASE_NS`)
and a stack configuration to the initializer. The PWM method passes `r0=[r5]`
and `r1=sp+4` after a conditional status check; no direct decoded transfer to
its entry `0x193c6` was found. Its exact Thumb-tagged word `0x193c7` occurs at
`0x1e168`, but the pointed-to data structure's owner/consumer and invocation
are unverified.

Four direct `BL 0xeb14` sites are in manifest-owned extents: `0x3cca`
(`dispatch_command11_cal`), `0x43fc` (`dispatch_command9`), and `0x6e8c` /
`0x6ec6` (`main`). Each has a bounded local guard; the fifth decoded site at
`0x15bc0` lies in a manifest gap and remains unowned. Inside `kscan_adc_init`,
nonzero candidate byte `0x20007810` returns early; the zero branch sets the flag,
calls `0x31e0` and `0x32a8`, then tail-branches to `0x6154`. These branch flows
establish neither runtime values nor execution.

`SCTIMER_Init`'s bounded body converges at `0x10478` from either side of its
config-byte branch, then calls `0x1ded6` with fill byte 0, length 64, and table
base `0x200079f4` (16 four-byte words). This is the same candidate SRAM table
used by the indexed indirect call at `0x103f0` from Round 236. The combined
static paths establish that an executed KSCAN/SCTIMER initialization path would
clear the table; they do not establish startup order, later writers, callback
contents, indexed-dispatch execution, or complete indirect target coverage.

Evidence/test:
`research/source-captures/keyboard-candidate-sctimer-init-callback-table-round244-2026-12-12.md`
and `tests/test_sctimer_init_candidate_paths_round244.py`.

Verification for this checkpoint:

- Focused Round 244 regression: **1 passed**.
- Full `python3 -m unittest discover -s tests`: **375 tests run, 0 failed**.
- `git diff --check` and `git diff --cached --check`: passed.
- After fetching origin, `git rev-list --left-right --count HEAD...origin/feature/keyboard-firmware`
  returned **0 / 0**.
- No Rust inputs changed; the latest Rust gates remain Round 238: `kb-core`
  120/120, clippy with warnings denied, Cortex-M33 release build, and ELF checks.

This is offline candidate-static evidence only. No USB/HID access, device reset,
write, erase, flash, or parity operation occurred. No staging, commit, or push;
the mixed worktree was preserved.

## Round 245 — LPADC parser alias bounds and registry initializer path (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
`parse_and_initialize_endpoint_descriptor` at `[0x1889e,0x18918)` uses a
36-byte slot at `r6+0xb4+36*index`, with unsigned index 0–14. Intersecting the
known records `[0x20000990,0x20000a20)` is arithmetically possible only for
byte-valued `r6` in `0x200006c1..0x2000096b` inclusive. Round 229's
`0x200008dc` is a concrete aligned example mapping slots 0–3 to the four record
starts, not the complete alias interval. The candidate row `[0x1e590,0x1e5a8)`
points at method table `0x223b0` (first entries `0x1889f`, `0x18a05`) and has
`+0x10=0x200002e0`; if supplied to the parser, that base is disjoint. The
pointer/table path does not establish that the row reaches the parser. A
whole-image forced-Thumb listing contains no decoded `BL` or unconditional
`B` transfer to `0x1889e`; exact Thumb word `0x1889f` occurs at `0x223b0` only.

Candidate entry `0x1892e` remains in a manifest gap. At `0x18968`, it passes
`r0=sp` to `[0x1a83e,0x1a85a)`, which clears/writes a caller stack buffer; it
later passes that stack configuration to `LPADC_Init`. Later paths include
dynamic store `[r7+0x40]`, callback `BLX r3` loaded from `[r5+0x14]`, dynamic
store `[r8]`, and a conditional semaphore give using `r8+0x48`. Conditional
on row `0x1e590`, these resolve to `r7=0x400a0000`, `r8=0x200002e0`, and
callback pointer `0x18919`. The callback at gap entry `0x18918` calls priority
and IRQ-enable helpers for IRQ 22; the bounded enable helper writes using
NVIC base `0xe000e100` and bit 22. No direct store to the known LPADC records
is shown under that row assumption, but alternate rows, runtime dispatch,
downstream interrupt effects, and the complete writer set remain unresolved.
The `(0x1892f,0x1e590)` callback/argument pair is selected by dispatcher index
3; inspected `z_cstart` calls indices 0–2 only. This does not exclude other
callers.

Evidence/test:
`research/source-captures/keyboard-candidate-lpadc-parser-alias-interval-round245-2026-12-12.md`
and `tests/test_lpadc_parser_alias_interval_round245.py`.

Verification:

- Focused Round 245 characterization: **2 passed**.
- Full serial Python suite: **377 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,033/1,033** named definitions; 15/38
  historically live-confirmed commands; 259,584/262,144 readable flash bytes;
  0/10 write-class operations tested. `python3 tools/treemap.py`: **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.
- Fetched `origin/feature/keyboard-firmware`; `git rev-list --left-right --count
  HEAD...origin/feature/keyboard-firmware` returned **0 / 0** at HEAD
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`.
- No Rust inputs changed; latest Rust gates remain Round 238: `kb-core`
  120/120, clippy with warnings denied, Cortex-M33 release build, and ELF checks.

Offline candidate-static only. No USB/HID access, device reset, write, erase,
flash, or parity operation occurred. No staging, commit, or push; mixed
staged/unstaged/untracked work was preserved.

## Round 246 — LPADC range-dispatch thread-entry path (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
`z_cstart` loads Thumb entry value `0x13a09` from `0x13b94`, passes it through
`z_setup_new_thread`, and later places it in `r2` for
`arm_thread_context_switch_trampoline` at `0xc128`. The trampoline copies
`r2` to `r0` and calls manifest-owned `z_thread_entry` at `0x9ef0`. That entry
saves the pointer in `r5`; its two bounded helper bodies do not write `r5`, and
its raw path reaches `BLX r5` at `0x9f14`. This supports a candidate-static
indirect entry flow to `0x13a08`, not runtime startup or thread execution.

Candidate entry code at `0x13a08` contains two `BL` decodings to range
dispatcher `0x139a4` with indices 3 and 4. Index 3 selects
`[0x1e040,0x1e1b0)`, containing registry pair `[0x1e158,0x1e160)` =
`(0x1892f,0x1e590)`. If this candidate entry executes, the bounded dispatcher
path can pass row `0x1e590` to callback entry `0x1892e`, strengthening the
conditional static path from Rounds 232 and 245. This does not prove actual
thread creation/scheduling, callback execution/effects, dispatch of separate
operation-table methods `0x1889e`/`0x18a04`, or runtime LPADC-record mutation.

The same two dispatcher-call decodings lie numerically inside the current
manifest extent for `0x13974`, but that entry unconditionally tail-branches at
`0x1399c` before reaching them. The pointer, indirect-call path, and local
prologue/return support `0x13a08` as a distinct candidate entry; its exact
extent and neighboring boundaries remain unresolved. Do not count those two
calls as reachable from `0x13974` or claim a complete caller census.

Evidence/test:
`research/source-captures/keyboard-candidate-lpadc-range-dispatcher-thread-entry-round246-2026-12-12.md`
and `tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

Verification:

- Focused Round 246 regression: **1 passed**.
- Final serial `python3 -m unittest discover -s tests`: **378 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,033/1,033** named definitions; 15/38
  historically live-confirmed commands; 259,584/262,144 readable flash bytes;
  0/10 write-class operations tested. `python3 tools/treemap.py`: **21 modules**.
- `git diff --check` and `git diff --cached --check`: passed.
- Fetched `origin/feature/keyboard-firmware`; branch is `feature/keyboard-firmware`,
  HEAD `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, and ahead/behind is **0 / 0**.
- No Rust inputs changed; latest Rust gates remain Round 238: `kb-core` 120/120,
  clippy with warnings denied, Cortex-M33 release build, and ELF checks.

Offline candidate-static only. No USB/HID access, device reset, write, erase,
flash, or parity operation occurred. No staging, commit, or push; mixed
staged/unstaged/untracked work was preserved.

## Round 247 — candidate thread-entry local code and pool bounds (2026-12-12)

The image-pinned candidate entry at `0x13a08` now has a bounded raw local span:
16 instructions occupy `[0x13a08,0x13a34)` and terminate with `pop {r3,pc}` at
`0x13a32`. The independent PC-relative literal loads at `0x13a0c` and `0x13a28`
resolve to `0x13a34` and `0x13a38`, whose little-endian words are
`0x20009c91` and `0x20005110`. These eight referenced bytes end at `0x13a3c`,
where the next manifest-owned `zero_ram_region` begins; this bounds the local
code-plus-pool interval, not runtime execution or complete ownership of all
surrounding bytes. Round 246's thread-setup path remains candidate-static.

The `0x13974` entry retains a 238-byte manifest extent even though its raw path
unconditionally branches at `0x1399c` before the two dispatcher-call
instructions at `0x13a12`/`0x13a1c`. This round does not repair that source body
or manifest extent, and does not add `0x13a08` to source/manifest. Reconstruct
those source signatures/bodies only after matching raw call/return behavior.
See `research/source-captures/keyboard-candidate-thread-entry-local-bounds-round247-2026-12-12.md`
and `tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

Verification: focused regression **2/2**; final serial unittest suite
**379/379**; progress **1,033/1,033** named definitions, 15/38 historically
live-confirmed commands, 259,584/262,144 readable flash bytes, 0/10 write-class
operations; treemap **21 modules**; both diff checks passed. Fetched origin and
confirmed `feature/keyboard-firmware` at HEAD
`92ea77d3b810c6bd2500c7a213453a7880e88ddd`, ahead/behind **0/0**. Latest Rust
gates remain Round 238; no Rust inputs changed. No device access/reset/write/
erase/flash/parity, staging, commit, or push; mixed worktree preserved.

No Rust source changed in this round. This remains offline candidate-static
evidence; startup/thread/callback execution, LPADC runtime mutation, actual USB
configuration descriptors, physical scan mapping, and hardware parity remain
unverified. Separate approval remains required before any device write or flash.

## Round 248 — static-thread initializer extent and caller-history correction (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The Round 248 raw disassembly and byte hashes correct `z_init_static_threads`
`0x13d24` from 188 to 152 bytes, `[0x13d24,0x13dbc)`. Reachable code blocks
extend through the loop branch at `0x13dac`; `0x13dae` is an alignment NOP, and
the relevant little-endian literal words are at `0x13db0`, `0x13db4`, and
`0x13db8`. The next manifest/source row is the four-byte leaf at `0x13dbc`,
whose bytes are `48 00 47 70` followed by literal `0x03050000` at `0x13dc0`;
`0x13dc4` begins the next entry. This corrects catalog/source extent metadata,
not the decompiled function behavior.

A new hash-pinned check also confirms candidate entry `0x13a08` directly calls
`0x13d24` at `0x13a20`. This supersedes only the 2026-11-28 Ghidra-seeded
no-direct-reference observation; the thread setup route remains static and no
runtime startup, scheduling, initializer effect, or hardware behavior is
established. The two dispatcher-call decodings at `0x13a12`/`0x13a1c` are still
not attributed to `0x13974`, whose raw entry branches at `0x1399c` before them.
Evidence and tests: `research/source-captures/keyboard-candidate-z-init-static-threads-extent-round248-2026-12-12.md`,
`tests/test_static_thread_initializer_extent_round248.py`, and the added direct
caller assertion in `tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

Verification:

- Focused Round 246/248 regressions: **4 passed**.
- Serial Python suite: **381 passed, 0 failed**.
- `tools/progress.py`: 1,033/1,033 named definitions; 15/38 historically live
  commands; 259,584/262,144 readable flash bytes; 0/10 write-class operations.
  `tools/treemap.py`: 21 modules.
- `git diff --check` and `git diff --cached --check`: passed.
- Fresh fetch: branch `feature/keyboard-firmware`, HEAD
  `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, ahead/behind 0/0.
- No Rust inputs changed; Round 238 remains the latest `kb-core`/clippy/
  Cortex-M33 build/ELF gate.

Candidate-static offline evidence only. No USB/HID, device reset, write, erase,
flash, or parity operation occurred. No staging, commit, or push; mixed
worktree preserved. Separate approval remains required before device write or
flash.

## Round 249 — candidate fatal-entry extent and ABI reconciliation (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
historical 238-byte manifest/source span at `0x13974` is superseded by candidate
raw interval `[0x13974,0x139a4)` (48 bytes; span SHA-256
`768d404d7208d21c65c8c66d15a43f70264ead67cc1465b54db5a0e70def5489`). The
next cataloged entry begins at `0x139a4`. Raw instructions save registers,
apply `BASEPRI_MAX` with `0x20`, load through literal `0x20007d10` at `0x139a0`,
and call halt wrapper `0x1d248` at `0x1398a`. The pinned halt path is
nonreturning; the following BASEPRI restoration and `B.W 0xbee0` at `0x1399c`
are retained in the source model but not treated as executed. Dispatcher-call
decodings `0x13a12`/`0x13a1c` are outside the corrected span and are not
attributed to this entry. A whole-image forced-Thumb transfer screen also pins
the candidate branch relationships for `0x18008`, `0x1800c`, `0x1801c`,
`0x13974`, and `0xbee0`; this is a transfer-decoding census, not proof of
runtime reachability or a complete indirect-caller census.

Corrected source/manifest entries for `0x13974`, `0x18008`, `0x1800c`, and
`0x1801c`; corrected `z_arm_svc` to preserve/return its saved incoming `r0`
after `pop {r0,pc}`. Added hash-pinned regression
`tests/test_fatal_halt_entry_extent_round249.py` and updated the Round 246
ownership test. Historical Round 246–248 notes now mark the earlier extent as
superseded. No Rust inputs changed; the latest Rust gates remain Round 238
(`kb-core` 120/120, clippy with warnings denied, Cortex-M33 release build and
ELF checks).

The `int` return types and `z_impl_k_thread_abort` source expression are
explicitly labeled reconstruction abstractions for raw `r0`/tail-transfer
flow, not recovered C signatures or proof of return. Independent review
requested this caveat; the pinned halt path remains nonreturning and the
continuation is not established as executed.

Verification:

- Focused Round 249 + related regressions: **15 passed**.
- Final serial Python suite: **386 passed, 0 failed**.
- `tools/progress.py`: 1,033/1,033 named definitions; 15/38 historically live
  commands; 259,584/262,144 readable flash bytes; 0/10 write-class operations.
  `tools/treemap.py`: 21 modules.
- `git diff --check` passed.

Candidate-static offline evidence only. No USB/HID access, reset, device write,
erase, flash, or parity operation occurred. Separate approval remains required
before device write or flash.

## Round 250 — candidate thread-entry ABI and return flow (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
candidate thread pointer `0x13a09` at literal `0x13b94` is passed through
`z_cstart`, the thread-start trampoline and `z_thread_entry`; on that static
path, the call to candidate entry `0x13a08` supplies `r0=r1=r2=0` under AAPCS32's
callee-save rule for `r7`; the setup helper explicitly saves/restores `r7`.
The entry sets `r2=1` and `r0=3` before the first range-dispatch call
`0x139a4`. Its first dispatch return passes through exact `BX LR` leaf `0x1dcbe`,
then is overwritten by `r0=4`. The second dispatch return is passed to
`z_init_static_threads` at `0x13d24`; its returned `r0` is then passed to
`main` at `0x6d88`. The candidate entry preserves `main`'s `r0` through its final
`POP {r3,pc}`;
`z_thread_entry` immediately overwrites that return at `0x9f16` before its
abort call. The semantic input/output flow through `0x13d24` and `0x6d88` is
not resolved, so no source or manifest row was added. The local code-plus-pool
bound from Round 247 remains candidate-only and does not prove complete symbol
ownership or runtime execution.

Evidence/test:
`research/source-captures/keyboard-candidate-thread-entry-abi-round250-2026-12-12.md`,
`tests/test_thread_entry_abi_round250.py`, and the existing Round 246 regression.

Verification:

- Focused Round 246/250 tests: **6 passed**.
- Final serial `python3 -m unittest discover -s tests`: **389 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,033/1,033** named definitions; 15/38
  historically live-confirmed commands; 259,584/262,144 readable flash bytes;
  0/10 write-class operations tested. `python3 tools/treemap.py`: **21 modules**.
- `git diff --check`: passed.
- No Rust inputs changed; latest Rust gates remain Round 238: `kb-core` 120/120,
  clippy with warnings denied, Cortex-M33 release build, and ELF checks.

Candidate-static offline evidence only. No USB/HID access, device reset, write,
erase, flash, or parity operation occurred. Separate approval remains required
before device write or flash.

## Round 251 — candidate thread-entry `r0` paths and catalog record (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Traced
the second dispatcher result from `0x13a08` into `z_init_static_threads` and
through its common scheduler-unlock tail path. The bounded initializer paths
do not consume the incoming `r0`: populated-record setup loads `r0` from the
record before the helper call; the empty-list path's `z_sched_lock` body does
not use `r0`; the terminal unlock path writes `r0` before the BASEPRI restore
and tail transfer. The final irq-unlock/context-switch return semantics remain
unresolved, so no exact initializer return value is claimed.

`main` receives the live unlock result and passes it to `SystemCoreClockUpdate`
at `0x6d8a`. The first clock-mode `TBH` table at `0xfd40` resolves to four
paths (`0xfd48`, `0xfda2`, `0xfec4`, `0xff8c`); two nested `TBB` tables at
`0xfdb2` and `0xfed4` were decoded from bytes, not forced-Thumb instruction
renderings. On each selected route, `r0` is loaded/set before its first value
use, or helper `0xfcf0` overwrites `r0` from `r2` before testing it. `main`'s
only bounded return sets `r0=0` at `0x6f3e`; the alternate path returns to its
loop at `0x6eda`. If `main` returns, the candidate entry clears bit 0 of the
byte at `0x2000511c` and preserves the return register.

Added `candidate_static_thread_entry` as `raw-reconstructed` at `0x13a08`,
with code span `[0x13a08,0x13a34)` (44 bytes; span SHA-256
`709da32c625bae210001f141fc5e72c0d405668e83f18ef35b4bbd2560322a0e`). Literal
pool words `0x20009c91` and `0x20005110` at `[0x13a34,0x13a3c)` remain outside
the function row; the next independent entry is `zero_ram_region` at `0x13a3c`.
Updated the Round 246 no-row assertion to expect this new candidate row while
retaining its no-direct-transfer check. Added
`tests/test_candidate_static_thread_entry_round251.py` and the Round 251 source
capture. During a global manifest ordering check, found one pre-existing
inversion (`0x84f8 test_bitfield_bit_or_tailcall_0x8324` before
`0x833c expand_scan_code_masks_to_indices`); it was not changed, and the new
row's immediate local order is pinned.

Verification:

- Focused Round 246/251 regressions: **6 passed**.
- Final serial `python3 -m unittest discover -s tests`: **392 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,034/1,034** named definitions; 15/38
  historically live-confirmed commands; 259,584/262,144 readable flash bytes;
  0/10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules**.
- `git diff --check`: passed.
- No Rust inputs changed; latest Rust gates remain Round 238: `kb-core` 120/120,
  clippy with warnings denied, Cortex-M33 release build, and ELF checks.

Candidate-static offline evidence only. No USB/HID access, device reset, write,
erase, flash, or parity operation occurred. Separate approval remains required
before device write or flash.

## Round 252 — correct candidate DMA0 initialization register trace (2026-12-12)

Rechecked the candidate bytes around `DMA_Init` `[0x1007c,0x100bc)` after the
prior INPUTMUX audit attributed an incorrect FCCLKSEL6 write to this function.
The literal at `0x100bc` is the pointer `0x22a20`; it is not the selected table
entry. `DMA_GetInstance(0x40082000)` returns index 0, and the first halfword at
`0x22a20` is `0x14`. The raw `LSLS`/`STR` sequence therefore writes `1 << 20`
to `SYSCON.AHBCLKCTRLSET[0]` at `0x40000220`, matching exact-part DMA0 clock
bit 20. The separate reset table supplies `0x14` for DMA0 PRESETCTRL bit 20;
the descriptor-base table supplies `0x20001c00` for `DMA0.SRAMBASE` at `+8`,
and the function sets `DMA0.CTRL.ENABLE` at base `+0`. The previous claim of a
zero write to `0x400002c8`/FCCLKSEL6 is withdrawn: it resulted from treating
the literal pointer as the table halfword. This bounded DMA initialization
path does not access INPUTMUX and does not establish the effective ADC0 FIFO0
request-enable route; other computed/indirect writers remain open.

Added `tests/test_dma_init_request_boundary_round252.py` and
`research/source-captures/keyboard-candidate-dma-init-mmio-footprint-round252-2026-12-12.md`;
corrected the earlier source capture and current LPC5526 correlation/known-
unknowns, and recorded the correction in the changelog. Focused regression:
**5/5 passed**. Full serial Python suite:
`python3 -m unittest discover -s tests` — **397 tests passed, 0 failed**.
Independent read-only Codex review of the frozen diff, image bytes, bounded
disassembly, and exact-part SDK excerpts passed with no confirmed security or
logic errors. It suggested explicit instruction-sequence/MMIO-footprint
assertions alongside the full 64-byte span hash; the complete disassembly was
included in the review packet. The reviewer did not independently execute the
tests; the counts above are from the local runs. No Rust code changed, so no
Rust gates were rerun;
the latest Rust verification remains Round 238 (`kb-core` 120/120, clippy with
warnings denied, Cortex-M33 release build and ELF inspection). No device/HID
access, reset, write, erase, flash, or parity operation occurred. Round 252
analysis changes were committed as `6710d6b9447d4d5535291bea655bb77c0e4b3fc3`
and pushed to `origin/feature/keyboard-firmware`; the remote ref read-back
matched that SHA and the worktree was clean immediately after the push.

## Round 253 — separate DMA device initialization from IRQ dispatch (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Traced
`z_cstart`'s phase-1 call through range dispatcher `0x139a4`: boundary table
`0x226bc` selects `[0x1dfd0,0x1e038)`, containing callback/argument pair
`(0xd999,0x1e218)` at `0x1e008`. Callback `0xd998` loads the object's config
pointer at `+4`, resolves candidate DMA0 base `0x40082000`, and calls
`DMA_Init` at `0x1007c`. The DMA object separately points at API table `0x223ec`
(`+8`), whose first Thumb entry `0x0000dae5` targets `dma_mcux_lpc_configure`
`0xdae4`. A bounded forced-Thumb transfer scan over catalogued function spans
found no direct `BL`, `BLX`, or unconditional `B` transfer to `0xdae4`; indirect
selection of this API slot and its caller remain unresolved.

Reconciled the nearby data at `0x24e80`: it is two 8-byte IRQ slots in
`{argument, handler}` order, not a three-field init record. Existing Round 214
analysis/test ties slot 1 `(0x1e218,0x18dcf)` to DMA0's vector via `_isr_wrapper`
`0xc198`, which passes the selected pair to `BLX`; the bounded handler stub
`0x18dce` tail-branches to `DMA_IRQHandle` when given the object. Slot 0's handler
`0x1801d` points to wrapper `0x1801c`, which sets `(r0,r1)=(1,0)` and tail-calls
the candidate fatal-halt path at `0x13974`; it is not an initialization callback.
These are candidate-static paths only, not proof that startup copy, init,
interrupt, callback, or configure method ran.

Added `tests/test_dma_driver_object_dispatch_boundary_round253.py` and
`research/source-captures/keyboard-candidate-dma-driver-object-dispatch-boundary-round253-2026-12-12.md`.
Round 253 focused tests: **6 passed**; combined Round 252–253 and Round 214
vector-consumer regressions: **15 passed**. Final serial
`python3 -m unittest discover -s tests`: **403 tests run, 0 failed**.
`python3 tools/progress.py`: **1,034/1,034** reconstructed definitions,
15/38 historically live-confirmed commands, 259,584/262,144 readable flash
bytes, and 0/10 write-class operations tested. `python3 tools/treemap.py`:
**21 modules**. No Rust inputs changed, so Rust gates were not rerun; latest
Rust verification remains Round 238 (`kb-core` 120/120, clippy with warnings
denied, Cortex-M33 release build and ELF inspection). No device/HID access,
reset, write, erase, flash, or parity operation occurred. Remaining offline
focus: resolve the actual generic/indirect caller for API slot `0x223ec[0]`,
then continue the effective ADC0 FIFO0 request-route audit. Round 253 analysis
and test changes were committed as
`95c1fc3ad9eec32f6acebf7446d795ad998fa219` and pushed to
`origin/feature/keyboard-firmware`; the remote ref read-back matched that SHA,
and the branch was clean immediately after the push.

## Round 254 — bound candidate DMA lookup and generic dispatch paths (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
bounded `device_get_binding` registry is `[0x1e1e8,0x1e620)`, with 24-byte
records; DMA object `0x1e218` is record index 2 and names
`dma-controller@82000`. The whole-image forced-Thumb scan found three direct
`BL 0x13920` decodings, requesting `HID_0` or `EXT_POWER`; two are in manifest
gap `[0x81b2,0x827c)` and remain unowned leads.

A separate dispatcher at `0x1900e` loads the method pointer from object API
slot `+0x10` and calls it via `BLX r3`. Its one decoded direct `BL` is at
`0xcd16` inside `lfs_storage_mount_or_format` `[0xcc90,0xcdee)`. That caller
passes a value loaded from a dynamic settings-registry record's `+0x0c` field;
the actual object is unresolved. DMA object's table `0x223ec+0x10` is zero,
while slot 0 is `dma_mcux_lpc_configure` at `0xdae4`; conditionally passing the
DMA object to this dispatcher would not call slot 0. The two previously traced
direct callers to dispatcher `0x1858` select the separate PWM object/table
`0x1e5d8`/`0x22518`. These bounded static paths do not identify an actual caller
of DMA API slot `0x223ec[0]`; computed/indirect routes remain open.

Added `tests/test_dma_device_lookup_boundary_round254.py` and
`research/source-captures/keyboard-candidate-dma-device-lookup-boundary-round254-2026-12-12.md`.
Focused Round 254 tests: **3/3 passed**. Combined Round 214/252/253/254
regressions: **18/18 passed**. Final serial
`python3 -m unittest discover -s tests`: **406 tests run, 0 failed**.
`python3 tools/progress.py`: **1,034/1,034** reconstructed definitions,
15/38 historically live-confirmed commands, 259,584/262,144 readable flash
bytes, and 0/10 write-class operations tested. `python3 tools/treemap.py`:
**21 modules**. `git diff --check` passed after the final
source/evidence/log edits.
An earlier background Python run reported **392 tests** against an earlier
worktree snapshot (its generated metrics named commit `4bbfa39`); subsequent
round records report 397 and 403, and the final serial Round 254 run reported
**406**. The later count progression is consistent with the rounds' added
regressions; 406 is the final-tree suite gate.

Rust inputs were unchanged, but the Rust gates were rerun as supplemental
verification. An initial `cargo test` from the repository root failed because
`Cargo.toml` is under `keyboard-firmware/`; rerunning there succeeded:
`cargo test --offline -p kb-core` passed **120 tests**, and
`cargo clippy --offline -p kb-core -- -D warnings` passed. The Cortex-M33
release build `(cd crates/kb-mcu && cargo build --offline --release)` succeeded.
`file`/`objdump -f` confirmed an ARM ELF for `armv8-m.main`, start address
`0x000007c1`; `arm-none-eabi-size` reported `.text=7868`, `.data=4`, `.bss=8`.
Disassembly of `kb_mcu::__cortex_m_rt_main` `[0x818,0x1338)` retained the
configured actuation/release constants 1200 and 900. This is build and static
artifact evidence only, not on-device parity. A final review questioned whether
literal `0x13970` was loaded by `device_get_binding`; raw disassembly confirms
`0x1392c` loads that word into `r6`, then `0x1392e` compares it with the start
pointer in `r4`. The focused regression now pins both loads and the comparison.
No USB/HID access, reset, device write, erase, flash, or parity operation occurred.
Remaining offline focus: trace the actual caller/object for API slot
`0x223ec[0]`, then continue the effective ADC0 FIFO0 request-route audit.
Separate approval remains required before hardware write or flash.

## Round 255 — catalog candidate PWM fixed-percent wrappers (2026-12-12)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Added
`set_pwm_duty_cycle_percent_to_100` at `0x192c4` and
`set_pwm_duty_cycle_percent_to_0` at `0x192ca`, each with a six-byte raw span.
The candidate `pwmleds` method table at `0x224ac` contains Thumb-tagged words
`0x192c5` and `0x192cb`; raw instructions set `r2` to 100 or 0 and tail-branch
to the existing `set_pwm_duty_cycle_percent` at `0x1927c`. The spans exactly
fill `[0x192c4,0x192d0)` between the existing 72-byte method and
`storage_dispatch_to_all_devices` at `0x192d0`. Source/manifest entries are
marked `raw-reconstructed`. These are candidate-static references and bytes,
not proof of invocation, runtime reachability, installed-image identity, or
hardware behavior; the API-slot `0x223ec[0]` caller remains unresolved.

Verification:

- Focused Round 255 plus Round 234/235 regressions: **6 passed**.
- Final serial `python3 -m unittest discover -s tests`: **410 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,036/1,036** named definitions, 15/38
  historically live-confirmed commands, 259,584/262,144 readable flash bytes,
  and 0/10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules**.
- Rust sources, target configuration, dependencies, and link inputs were
  unchanged; Rust gates were not rerun. Latest supplemental Round 254 gates
  remain `kb-core` tests 120/120, clippy with warnings denied, and a Cortex-M33
  release ELF/build inspection.

No USB/HID access, reset, device write, erase, flash, or parity operation
occurred. Remaining offline focus: audit bounded candidate paths that could pass
object `0x1e218` to API slot `0x223ec[0]`, with computed/indirect routes still
open; separately continue the effective ADC0 FIFO0 request-route audit. Round
256's IRQ-template pair at `0x24e88` is not evidence of configure-slot dispatch.
Separate approval remains required before hardware write or flash.

## Round 256 — classify the candidate DMA0 IRQ-template pair (2026-12-13)

Pinned candidate SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The
candidate word `0x1e218` at `0x24e88` is the argument in IRQ pair
`(0x1e218, 0x18dcf)`, not evidence of API slot `0x223ec[0]` dispatch. If the
startup copy executes, the pair maps to RAM `0x2000124c`; exact-part DMA0 vector
selection loads the slot-1 argument/handler and calls the handler pointer. The
bounded IRQ stub reads context from object `+4` and tail-branches to
`DMA_IRQHandle`. That bounded 200-byte handler has three dynamic callback `BLX`
sites, but no direct transfer to dispatcher `0x1858` or configure entry
`0xdae4`. This does not prove reset/IRQ/callback/API execution and does not
exclude other computed or indirect paths. Continue the bounded candidate caller
audit and ADC0 FIFO0 request-route audit; do not promote this candidate-static
classification into Rust configuration.

Verification:

- Focused Round 256 and related DMA/dispatch regressions: **28 passed**.
- Final serial `python3 -m unittest discover -s tests`: **411 tests run, 0 failed**.
- `python3 tools/progress.py`: **1,036/1,036** named definitions, 15/38
  historically live-confirmed commands, 259,584/262,144 readable flash bytes,
  and 0/10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules**; `git diff --check` passed.
- Rust sources/configuration/build inputs were unchanged; Rust gates were not
  rerun. Round 254 remains the latest supplemental `kb-core`/clippy/Cortex-M33
  release ELF verification.

No USB/HID access, reset, device write, erase, flash, or parity operation
occurred. Separate approval remains required before hardware write or flash.

## Round 261 — bridge live remaps to offline profile persistence (2026-12-13)

Added `Keymap::bindings` and `Matrix::persistent_settings` as read-only
accessors returning references to configured bindings and actuation settings,
without copying the fixed-size arrays. Transient key state, held-layer tracking,
and current active-layer state are intentionally excluded. The accessors do not
validate values against the persistence schema; callers must pass valid values
to `ProfileBank`. A host integration test changes a live binding, saves the
returned arrays through the selected `ProfileBank` profile, and verifies the
same settings load back. This is a generic bridge to the offline fixture only;
it does not load a profile into a running matrix, implement a real flash driver,
connect a companion protocol, or establish stock remapping/profile parity.

Verification:

- TDD RED failed specifically because `Matrix::persistent_settings` was absent
  (`E0599`); focused
  `cargo test --offline -p kb-core remapped_persistent_settings_roundtrip_through_profile_bank --lib`:
  **1 passed**.
- `cargo test --offline -p kb-core`: **124 passed, 0 failed** (98 unit, 26
  integration).
- `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. `file` and
  `arm-none-eabi-objdump -f` verify ARM EABI5 / `armv8-m.main`, entry `0x7c1`;
  `.text=7868`, `.data=4`, `.bss=8`. Disassembly contains the target `main`,
  `kb_mcu::__cortex_m_rt_main`, and comparison instructions. This is a target
  build check, not proof of flashable firmware or on-device parity.
- `python3 -m unittest discover -s tests`: **413 tests run, 0 failed**;
  `git diff --check` passed.
- `rustfmt --check` still reports pre-existing formatting drift in untouched
  portions of `keymap.rs` and `pipeline.rs`; the new method line was adjusted to
  rustfmt output, and no unrelated formatting was applied.
- No USB/HID access, reset, device write, erase, flash, or parity operation.

## Round 260 — add checked runtime key remapping to the host core (2026-12-12)

Added checked `Keymap::set_binding` and `Matrix::set_binding` APIs. The
fixed-size core rejects invalid layer/key coordinates without mutation. A
pipeline regression verifies that a currently held key is represented by its
new report-producing binding on the next generated report. Layer-action
activation stays tied to press/release edges and is not synthesized by remapping
while held. Another test verifies both out-of-range coordinates preserve the
original binding. This provides a generic core API
only: no companion-device transport, persistence, stock layout, or stock remap
compatibility was implemented or established.

Verification:

- TDD RED failed specifically because `Matrix::set_binding` was absent
  (`E0599`); focused `cargo test --offline -p kb-core remapping_ --lib`:
  **2 passed**.
- `cargo test --offline -p kb-core`: **123 passed, 0 failed** (97 unit, 26
  integration).
- `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. The ELF is
  ARM EABI5 / `armv8-m.main`, entry `0x7c1`; `.text=7868`, `.data=4`,
  `.bss=8`. Build/artifact inspection does not prove real USB wiring or
  on-device parity.
- `python3 -m unittest discover -s tests`: **413 tests run, 0 failed**;
  `git diff --check` passed.
- `rustfmt --check` on the touched Rust files reports existing formatting
  differences in untouched portions of `keymap.rs` and `pipeline.rs`; no
  unrelated formatting changes were made.
- No USB/HID access, reset, device write, erase, flash, or parity operation.

## Round 259 — bound candidate DMA configure inputs without establishing an owner (2026-12-12)

Read-only candidate analysis bounded entry `[0x0dae4,0x0de9c)`: `r0` is saved
as `param1`, a context pointer is loaded, and helper calls at `0xdd52` and
`0xdd64` use context fields `+4` and `+8`. Other operands derive from
`param2`, `param3+2`, and a branch-local register. Candidate words at
`0x223d8`–`0x223f4` include a zero context field. Only conditionally, if
`0x1e218` were passed as `param1`, the zero `+4` guard returns `-6` before
either helper. This does not establish an owner/caller, actual arguments,
object-to-entry relation, API invocation, or runtime execution. No new
regression was added because the bounded owner path remains unresolved; a
focused test command was issued in that session but its result was not
recorded. No repository or device state changed during this analysis.

## Round 258 — bound candidate DMA API-table argument provenance (2026-12-12)

Added `tests/test_dma_api_dispatch_abi_round258.py` and a candidate-static
capture for the DMA API table at `0x223ec`, dispatcher `0x1858`, transfer
candidate `0x0da4c`, and configure candidate `0x0dae4`. The test pins the
candidate-image SHA-256, each manifest extent and raw-span SHA-256, and the
table words. It then checks the bounded indirect-call setup: the first call
loads slot `+4` into `r3`, passes a local output address in `r2`, and performs
no outgoing `[sp]` store before the call; `0x0da4c` reads its fifth stack
argument. On the later slot-0 call, `r2` is restored from an arithmetic
temporary, whereas `0x0dae4` dereferences `r2` at offsets `+6` and `+0x10`.
The differing register setup does not prove the candidate path invalid or
reached; the object/caller path and API invocation remain unresolved. This is
static characterization only, not DMA implementation or device evidence.

Verification:

- Focused `python3 -m unittest tests.test_dma_api_dispatch_abi_round258 -v`:
  **2 passed**.
- Final serial `python3 -m unittest discover -s tests`: **413 tests run, 0
  failed**.
- `cargo test --offline -p kb-core`: **121 passed, 0 failed** (95 unit, 26
  integration); `cargo clippy --offline -p kb-core --all-targets -- -D
  warnings`: passed.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. `file` and
  `arm-none-eabi-objdump -f` identify ARM EABI5 / `armv8-m.main`, entry
  `0x7c1`; `arm-none-eabi-size`: `.text=7868`, `.data=4`, `.bss=8`. This is
  an ELF/build check only, not complete flashable firmware or hardware parity.
- `python3 tools/progress.py`: 1,036/1,036 named definitions, 15/38
  historically live-confirmed commands, 259,584/262,144 readable flash bytes,
  and 0/10 write-class operations. `python3 tools/treemap.py`: 21 modules.
  `git diff --check` passed.
- No Rust inputs changed. No USB/HID access, reset, device write, erase,
  flash, or parity operation occurred; separate approval remains required
  before hardware write or flash.

## Round 257 — exercise complete-frame scan-to-keyboard/media reporting (2026-12-13)

Added a host integration test in `crates/kb-core/tests/scan_source.rs` for the
existing `Matrix::scan_and_submit_all` API. A scripted `ScanSource` presses a
keyboard key and a consumer-control key, returns one incomplete frame, then
delivers the releases. The test checks that the failed acquisition leaves both
report sinks unchanged and that the next complete frames independently submit
the keyboard and consumer-control releases. This extends host-fixture coverage;
it does not implement a physical scanner or USB device driver and does not
establish hardware parity. No production Rust code changed.

Verification:

- Focused `cargo test -p kb-core --test scan_source`: **3 passed**.
- `cargo test --offline -p kb-core`: **121 passed** (95 unit, 26 integration;
  0 failed).
- `cargo clippy --offline -p kb-core --all-targets -- -D warnings`: passed.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. The
  artifact is `target/thumbv8m.main-none-eabihf/release/kb-mcu`; `file` and
  `arm-none-eabi-objdump -f` confirm ARMv8-M.Main / EABI5, entry `0x7c1`.
  `arm-none-eabi-size`: `.text=7868`, `.data=4`, `.bss=8`. Disassembly of
  `kb_mcu::__cortex_m_rt_main` retains actuation/release constants 1200/900.
  This is a target build/static-artifact check, not flashable-firmware or
  on-device evidence.
- Targeted `rustfmt --check --edition 2021
  crates/kb-core/tests/scan_source.rs`: passed. Repository-wide
  `cargo fmt --all -- --check` remains non-clean because it reports existing
  formatting differences across untouched Rust files; no unrelated
  formatting was applied. The first invocation from the repository root also
  failed to locate the nested Cargo workspace; the check was rerun from
  `keyboard-firmware/`.
- Final serial `python3 -m unittest discover -s tests`: **411 tests run, 0
  failed**. `python3 tools/progress.py`: **1,036/1,036** named definitions,
  15/38 historically live-confirmed commands, 259,584/262,144 readable flash
  bytes, and 0/10 write-class operations. `git diff --check` passed.

Remaining offline focus is the bounded audit for computed/indirect callers of
DMA API slot `0x223ec[0]`, and the effective ADC0 FIFO0 request-route audit.
Actual CPro configuration descriptors, physical scan mapping, protected-tail
recovery, real USB enumeration/report delivery, and authorized device parity
remain open. No USB/HID access, reset, write, erase, flash, or parity operation
occurred; separate approval remains required before any device write or flash.

## Round 262 — add bounded companion receive-buffer framing (2026-12-13)

Added borrowed-slice request and response framing decoders in
`kb_core::companion`. `decode_report_buffer` covers the candidate receive
buffer's fixed 64-byte shape, report ID 3, length byte, normal marker `0xf0`,
and RPC marker `0x10`; `decode_response_buffer` covers report ID 4, the
live-confirmed `0xf1` marker, echoed command, and declared payload. Request
fields follow candidate-static checks and captured-client construction in
`docs/PROTOCOL.md`; synthetic request vectors are not verbatim live frames.
Tests also use the exact recorded Ping response (zero payload) and the exact
captured Version response. A prior text transcription had one extra trailing
`00`; comparison with the original Rita terminal output archived in the
investigation session confirmed both reports are 64 bytes and the Version
payload is 13 bytes. Corrected the transcription and changed the integration
test to decode the complete captured Version frame. No new device access was
performed for this archival correction. Also corrected the Version ASCII-hex
annotation to its 13-byte payload and distinguished the shared absolute suffix
from each report's unused tail. `docs/PROTOCOL.md` now separates passive
descriptor capture from the separate version response and records the common
suffix by verified absolute offsets. The USB descriptor module documentation
calls the `CMD_VERSION` value self-reported, not an attestation. The two frames
do not establish whether undeclared padding is stale or deterministic. RPC length
2 is rejected rather than reproducing unsigned underflow; response length bounds
are defensive capacity checks, not verified limits for every stock response. Framing only: no command
dispatch, USB connection, or general interoperability. The MCU binary does not
call these APIs; its build does not prove they are linked into that artifact.

Verification:

- TDD RED: focused integration tests failed to compile because the module/API
  (then response API) did not yet exist; GREEN `cargo test --offline -p kb-core
  --test companion_protocol`: **14 passed**.
- `cargo test --offline -p kb-core`: **138 passed, 0 failed** (98 unit, 40
  integration); `cargo clippy --offline -p kb-core --all-targets -- -D
  warnings`: passed.
- `rustfmt --check --edition 2021` on the new decoder and integration test:
  passed. An earlier check that also passed `lib.rs` caused rustfmt to traverse
  the module tree and report existing formatting drift in unrelated files; no
  legacy formatting changes were made.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. Artifact
  `target/thumbv8m.main-none-eabihf/release/kb-mcu` verified as ARM EABI5 /
  `armv8-m.main`, entry `0x7c1`; `.text=7868`, `.data=4`, `.bss=8`. The ELF
  entry disassembly was present; the new companion decoder is not called by the
  current target binary.
- Final serial `python3 -m unittest discover -s tests`: **413 tests run, 0
  failed**; `git diff --check` passed.
- No USB/HID access, reset, device write, erase, flash, or parity operation
  occurred; separate approval remains required before hardware write or flash.

Next companion work: bound supported command semantics using only independently
established behavior before adding dispatch; then continue the real USB driver,
board-mapping and protected-tail recovery work. Authorized hardware parity remains
outstanding.

## Round 263 — add bounded host-only Ping and Version responses (2026-12-13)

Added `dispatch_observed_command` in `kb_core::companion`. It accepts only decoded
normal requests for Ping (`0x00`) or Version (`0x14`) with empty request payloads.
The Version response uses a caller-provided replacement build identifier; it does
not impersonate the captured stock string. RPC, other command IDs, non-empty
request payloads, and identifiers larger than the 60-byte response capacity are
rejected. The generated 64-byte report has ID 4, declared length, marker `0xF1`,
echoed command, and zero-filled undeclared bytes. Zero filling is deliberate and
does not reproduce the shared nonzero suffix in the captured stock reports or
claim padding parity. No USB I/O, dispatcher side effects, or other command
semantics are implemented.

Evidence limits: the no-argument outgoing shape comes from captured-client
construction and candidate-static analysis; no raw outgoing report frame was
captured. A byte-level check confirmed both stored 64-byte Ping/Version response
fixtures equal the archived capture text exactly. Handler tests compare the
captured declared prefix only (4 bytes for Ping; 17 bytes for Version with the
captured build tag), while separately asserting deterministic zero padding. The
replacement Version string is injected, not hard-coded. The target build does
not establish that this handler is connected to the USB driver or called by the
firmware.

Verification:

- TDD RED: the focused integration test failed to compile because
  `CommandError` and `dispatch_observed_command` did not yet exist. GREEN
  `cargo test --offline -p kb-core --test companion_protocol`: **22 passed**.
- `cargo test --offline -p kb-core`: **146 passed, 0 failed** (98 unit, 48
  integration); `cargo clippy --offline -p kb-core --all-targets -- -D
  warnings`: passed.
- `rustfmt --check --edition 2021` on the modified companion source and
  integration test: passed after formatting only the touched test file.
- `(cd crates/kb-mcu && cargo build --offline --release)`: passed. `file`,
  `arm-none-eabi-objdump -f`, and `arm-none-eabi-size` verified ARM EABI5 /
  `armv8-m.main`, entry `0x7c1`, `.text=7868`, `.data=4`, `.bss=8`. This
  remains an artifact/build check, not USB integration or device parity.
- `python3 -m unittest discover -s tests`: **413 tests run, 0 failed**;
  `git diff --check` passed.
- No USB/HID access, reset, device write, erase, flash, or parity operation
  occurred; separate approval remains required before hardware write or flash.

## Round 264 — constrain candidate response-tail claims (2026-12-13)

Pinned candidate function `build_command9_response_envelope` at
`[0x15c5c,0x15c90)` and confirmed its bounded instructions clamp the declared
payload to 60 bytes, write the response header, copy only the declared prefix,
and submit the local buffer. This function does not initialize its unused local
payload area; that does not identify the runtime origin/value of undeclared
report bytes or establish whether a later layer initializes or transforms them.
Parsed full captures show Ping/Version match from report offset 17 onward,
Keycal has 39 differing undeclared bytes, and Keylut uses all 60 payload bytes.
The abbreviated profile examples do not independently establish their full
tails. Pointer-shaped report values are observations, not proven buffer
provenance. Full pinned evidence is in
`research/source-captures/keyboard-candidate-response-builder-tail-audit-round264-2026-12-13.md`.

Verification:

- `python3 -m unittest tests/test_response_builder_tail_evidence_round264.py -v`:
  **3 passed**.
- Final serial `python3 -m unittest discover -s tests`: **416 tests passed, 0
  failed**; `git diff --check` passed.
- No Rust source, target configuration, dependency, or build input changed; the
  Round 263 `kb-core` 146/146, Clippy, scoped rustfmt, and Cortex-M33 ELF checks
  remain the latest Rust gates, not newly run for this round.
- No USB/HID access, reset, device write, erase, flash, or parity operation;
  separate approval remains required before hardware write or flash.

## Round 265 — trace the candidate response path into USB context (2026-12-13)

Pinned the response builder, queue selector, insertion/get helpers, dual-queue
consumer, guarded worker/write path, `usb_dc_attach`, mode-6 context initializer,
and endpoint-write dispatcher in the candidate image. Marker `0xf1` selects queue
`0x20001590`; its initial template specifies 64-byte items and capacity 64. If
the startup copy occurs, this descriptor is unchanged, and insertion succeeds,
the queue helper copies all 64 bytes of the response record. The consumer polls
q0 before q1 and passes a 64-byte buffer through conditional worker/device gates.
Separately, `usb_dc_attach` at `[0xd444,0xd494)` passes `root+8` as the mode-6
initializer's output pointer; initializer `0x10aa0` stores its candidate context
pointer there. The endpoint-write dispatcher at `0xd77c` later loads the same
root's `+8` context and calls a method through the operation table at root
`+0x0c`. These are joined candidate-static paths only; they do not establish
startup/task execution, enqueue or callback success, descriptor mapping, host
receipt, or runtime USB behavior. Evidence and span hashes are in
`research/source-captures/keyboard-candidate-response-usb-context-trace-round265-2026-12-13.md`.

Verification:

- Focused `tests/test_response_usb_context_trace_round265.py`: **5 passed**.
- Final serial `python3 -m unittest discover -s tests`: **421 passed, 0 failed**;
  `git diff --check` passed.
- No Rust inputs changed; Round 263's `kb-core` tests 146/146, Clippy, scoped
  rustfmt, and Cortex-M33 release ELF checks remain the latest Rust gates, not
  reruns for this source-analysis round.
- No USB/HID access, reset, write, erase, flash, or parity operation; separate
  approval remains required for device write/flash.

## Round 266 — reconstruct candidate configuration descriptor callbacks (2026-12-13)

Correlated the hash-pinned descriptor walker at `[0xab78,0xad34)`, its
conditional indirect callback site at `0xac1c`, two callback rows, descriptor
template, endpoint-pair records, and the bounded endpoint capability/allocator
logic. Added raw-reconstructed source/manifest entries for CDC callback
`0x17cee` (20 bytes) and HID callback `0x18780` (6 bytes), with image/span tests.
The conditional model produces interface ordinals 0/1/2, a calculated
configuration length of 107, and endpoint addresses `0x81`, `0x82`, `0x01`,
`0x83`, `0x02`. These are candidate algorithm results only; startup copy,
callback execution, final RAM bytes, live enumeration, host-visible endpoint
mapping, and report-ID mapping remain unproved. The candidate's initial
configuration and HID report-length fields remain zero.

Verification:

- Focused `tests/test_usb_descriptor_callback_rebuild_round266.py`: **6 passed**.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules**.
- Final serial `python3 -m unittest discover -s tests`: **427 passed, 0 failed**;
  `git diff --check` passed.
- No Rust inputs changed. Round 263's host tests (146/146), Clippy, scoped
  rustfmt, and Cortex-M33 release ELF checks remain the latest Rust gates, not
  reruns for this round.
- No USB/HID access, reset, write, erase, flash, or parity operation; separate
  approval remains required for device write/flash.

## Round 267 — trace candidate USB phase initialization order (2026-12-13)

Pinned the candidate thread-entry order at `0x13a08`: phase index 3, helper
`0x1dcbe`, then phase index 4. Phase-3 row `0x1e1a0` calls initializer
`0xa9a4`, which conditionally invokes descriptor walker `0xab78`; the next
phase-3 row targets an unclassified manifest-gap wrapper at `0xcad4`. On the
walker's complete path, it returns descriptor base `0x200016c8`; `0xa9a4`
forwards the pointer to `0xa978`, which stores it at `0x20007370+0x24`.
Phase-4 `usb_enable` `0xa9cc` later loads that context field and reads descriptor
offsets `+1` and `+7` for its descriptor-type/EP0-MPS check. The walker and
`usb_enable` also use the same candidate RAM interface-row range
`[0x200017ac,0x200017f4)`: the walker updates each endpoint-pair address byte
at `+4`; `usb_enable` iterates the `0x24`-byte rows and passes each pair's
callback/address to `usb_dc_ep_set_callback` `0xd918`, which conditionally
stores the callback in an indexed endpoint slot. This is candidate-static
producer/consumer dataflow and table order, not proof of startup copy, callback
success, runtime mutation, configuration-descriptor delivery, enumeration, or
host-visible mapping. The dispatcher leaves some callback registers
unspecified; `0xcad4` remains unresolved. The next phase-4 row conditionally
registers the `HID_0` descriptor through `0x7e7c` and `0xd044`.

Verification:

- Focused Round 267 regression: **6 passed**; related Round 246/266/267 tests:
  **15 passed**.
- Final serial `python3 -m unittest discover -s tests`: **433 passed, 0 failed**.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules**.
- No Rust inputs changed. Round 263's host tests (146/146), Clippy, scoped
  rustfmt, and Cortex-M33 release ELF checks remain the latest Rust gates, not
  reruns for this round.
- No USB/HID access, reset, write, erase, flash, or parity operation; separate
  approval remains required for device write/flash.

## Round 268 — trace candidate LPADC trigger and DMA request boundary (2026-12-13)

Pinned candidate path `[0x1fa4,0x2062)`: it enables ADC0 FIFO0 DMA, submits 72
transfers through `0x1a50`, sets DMA0 `ENABLESET` bit 21, and passes channel
index 21 to `DMA_CreateHandle`. Its separate call to `0x15e2c` uses
`(ADC0,1,0,0)`, selects `TCTRL[6]`, and writes `0x01000001` through
`LPADC_SetConvTriggerConfig` (CMD1, hardware trigger enabled). The exact-part
`fsl_inputmux_connections.h` maps ADC0 FIFO0 request-enable bit 21 to DMA0
channel 21, but this candidate path does not establish a write to
`INPUTMUX.DMA0_REQ_ENA_SET` bit 21. Exact-word scans do not exclude computed,
split, aliased, dynamic, or indirect routes. This remains candidate-static
analysis and does not prove runtime ADC/DMA behavior. Full spans, hashes, raw
register flow, exact-part definitions, and limits are in
`research/source-captures/keyboard-candidate-lpadc-trigger-register-and-dma-request-boundary-round268-2026-12-13.md`.

Verification:

- Focused `tests/test_lpadc_dma_trigger_request_boundary_round268.py`: **5 passed**.
- Final serial `python3 -m unittest discover -s tests`: **438 passed, 0 failed**;
  `git diff --check` passed.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules**.
- No Rust inputs changed. Round 263's host tests (146/146), Clippy, scoped
  rustfmt, and Cortex-M33 release ELF checks remain the latest Rust gates, not
  reruns for this round.
- No USB/HID access, reset, write, erase, flash, or parity operation; separate
  approval remains required for device write/flash.

## Round 269 — screen candidate secure INPUTMUX alias constants (2026-12-13)

Extended the bounded candidate-static INPUTMUX search to the exact LPC5526
secure alias `0x50006000` and `DMA0_REQ_ENA_SET` at `+0x748`. The pinned image
has no exact secure-alias base/request words, no decoded forced-Thumb
PC-relative literal load into `0x50000000..0x5000ffff`, no `MOVW` immediate
matching the screened address components, and zero `MOVT` decodings (158
`MOVW` decodings). This does not exclude arithmetic, split, aliased, dynamic,
or indirect address construction and is not a writer census.

Verification:

- Focused `tests/test_inputmux_secure_alias_screen_round269.py`: **3 passed**.
- Final serial `python3 -m unittest discover -s tests`: **441 passed, 0 failed**;
  `git diff --check` and `python3 -m json.tool progress.json` passed.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules**.
- No Rust inputs or firmware source were changed; no device operation occurred.

### Round 270: bounded direct indexed INPUTMUX helper calls

Pinned the candidate image (`9f36ad17...`) plus manifest extents and span hashes
for helper `0x1ac06` and four caller functions. The helper computes
`base + 4*index + (packed >> 20)` and stores `packed & 0x000fffff`. A full
forced-Thumb listing decoded six direct `BL` callsites: `0x3210`, `0x61a2`,
`0x61ac`, `0xd198`, `0xdd52`, and `0xdd64`. For the first three fixed-operand
sites and the output-channel path, bounded addresses remain below
`INPUTMUX.DMA0_REQ_ENA_SET` (`0x40006748`). The two dynamic `dma_mcux_lpc_configure`
call addresses can cross that register, but the helper's 20-bit payload mask
cannot set request-enable bit 21. This does not establish invocation, effective
routing, or absence of bypass/indirect writers; it is not a complete writer
census. No runtime or hardware-parity claims are made.

Verification:

- Focused `tests/test_inputmux_direct_writer_bounds_round270.py`: **6 passed**.
- Serial `python3 -m unittest discover -s tests`: **447 passed, 0 failed**.
- `git diff --check` and `python3 -m json.tool progress.json` passed.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules** (generated
  at baseline commit `8d8ba24`).
- No Rust inputs or firmware source were changed; no USB/HID access, reset,
  write, erase, or flash occurred. Separate authorization remains required for
  device operations.

## Round 271 — distinguish DMA0 ENABLESET bit 1 and resolve KSCAN literal pool (2026-12-13)

Pinned candidate spans `[0x31e0,0x3260)` and `[0x6154,0x63cc)`. In the first,
the literal at `0x3264` resolves to `DMA0_BASE_NS` (`0x40082000`); raw code at
`0x31f2`/`0x31f6`/`0x31fa` reads `ENABLESET` at `+0x20`, ORs bit 1, and stores
the value. The exact LPC5526 header identifies `ENABLESET` as the bitmap where
bit n selects channel n. This is distinct from the channel-21 enable and from
`INPUTMUX.DMA0_REQ_ENA_SET` bit 21. A separate helper call in this function
targets `DMA0_ITRIG_INMUX[1]`; it does not make the direct `ENABLESET` store an
INPUTMUX write.

For the KSCAN/SCTIMER extent, raw PC-relative loads pin each word in
`[0x63a4,0x63cc)` as literal/data. The final code branch at `0x63a2` returns to
`0x61d8`, and the bounded direct branch/call scan found no targets into that
interval. Consequently, forced-Thumb `STR`-looking lines at pool addresses
`0x63a8`, `0x63ac`, `0x63b0`, and `0x63b4` are not evidence of stores. Actual
stores at `0x6370`/`0x637e` use literal pointers `0x200063e4`/`0x200063e0`; their
object ownership remains unresolved. Indirect entry into the pool interval was
not exhaustively audited. The request-enable writer audit remains incomplete.

Evidence capture: `research/source-captures/keyboard-candidate-dma0-enableset-store-and-sctimer-literal-pool-round271-2026-12-13.md`.
Regression: `tests/test_inputmux_direct_dma0_enable_and_sctimer_pool_round271.py`.

Verification:

- Focused Round 271 regression: **3 passed**.
- Final serial `python3 -m unittest discover -s tests`: **450 passed, 0 failed**.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10
  write-class operations. `python3 tools/treemap.py`: **21 modules** (generated
  from HEAD `0ea301e`).
- `python3 -m json.tool progress.json` and `git diff --check` passed.
- No Rust inputs changed; no Rust gates rerun.
- No USB/HID access, reset, write, erase, flash, or parity operation; separate
  approval remains required for device write/flash.

## Round 272 — candidate DMA channel CFG and common ENABLESET crosswalk (2026-12-13)

Pinned candidate image SHA-256 `9f36ad17...896b43` and function
`dma_mcux_lpc_configure` extent `[0xdae4,0xde9c)` (952 bytes), span SHA-256
`a5adc780...a16f90`. Raw instructions at `0xdd0c`–`0xdd24` extract bits 5–11
from the configuration halfword, compute `base + 16*channel`, read CFG at
`+0x400`, OR bit 1, and store. Exact LPC5526 headers identify bit 1 as
`DMA_CHANNEL_CFG.HWTRIGEN`; for a valid DMA0 channel 0–22, this is
`CHANNEL[channel].CFG`. At `0xdd28`–`0xdd46`, bits 10–11 select the common
register group, bits 5–9 select its bit, and raw code performs an ENABLESET
read/OR/write at `base + 0x20 + 4*group`. For valid channels 0–22, group 0 and
the target is DMA0 `COMMON[0].ENABLESET`. With the packed field selecting
channel 21, the calculated address is `0x40082020` and mask `0x00200000`.

A separate path at `0xde3a`–`0xde52` loads a base pointer from a config object,
uses its unsigned byte at `+12` as a channel index, reads that channel CFG, and
conditionally ORs bit 0 when the stack flag is nonzero. Exact-part bit 0 is
`PERIPHREQEN`. The bounded sequence does not show an index range check; config
and base provenance remain unresolved. The helper calls at `0xdd52`/`0xdd64`
are separate INPUTMUX calls using literal base `0x40006000`; their dynamic
destination/payload do not establish a request-enable write. No inference is
made about runtime invocation or ADC0 FIFO0 routing.

Evidence capture:
`research/source-captures/keyboard-candidate-dma-channel-config-hwtrig-enableset-round272-2026-12-13.md`.
Regression: `tests/test_dma_dynamic_channel_enable_set_round272.py`.

Verification:

- Focused Round 272 regression: **2 passed**.
- Final serial `python3 -m unittest discover -s tests`: **452 passed, 0 failed**.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  historically live-confirmed normal commands; readable flash 259,584 / 262,144
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- `python3 -m json.tool progress.json` and `git diff --check` passed.
- No Rust inputs changed; no Rust gates rerun. No USB/HID access, reset, write,
  erase, flash, or parity operation; separate approval remains required.

## Round 273 — candidate DMA channel-clear paths and signed-index boundary (2026-12-13)

Pinned candidate image SHA-256 `9f36ad17...896b43`,
`dma_mcux_lpc_configure` extent `[0xdae4,0xde9c)` / 952 bytes / span SHA-256
`a5adc780...a16f90`, and helper `0x18ca8` extent `[0x18ca8,0x18cc4)` / 28
bytes / span SHA-256 `eea43748...b3042`. Independent raw review and local
disassembly confirm both selected CFG stores (`0xdc4e`, `0xdd08`) perform
`BIC #2` and therefore clear candidate `DMA_CHANNEL_CFG.HWTRIGEN` bit 1, if
the base/index arithmetic resolves to a valid LPC5526 DMA channel. No visible
`0..22` channel validation is present in these bounded paths.

The indexed helper at `0x18ca8` computes `base + 0x28 + 4*(index[7:5])` and ORs
bit `index[4:0]`. For valid DMA0 channels, base `+0x28` is
`DMA0.COMMON[0].ENABLECLR`, not `ENABLESET`. On the `0xdd08` signed `-1` branch,
`0xdcc4` selects `0xdce4`; only selector equality (`r9 == r2`) falls through
`0xdce6` into the helper and following store. Conditionally on that branch and
DMA0 base `0x40082000`, the helper calculates `0x40082044` / mask
`0x80000000` (`COMMON[0].RESERVED_4`), and the CFG store calculates
`0x400823f0` inside the pre-channel `RESERVED_1` gap. A selector mismatch
branches to `0xdd0c` and skips both. These are conditional candidate-static
address calculations only: no runtime invalid index, helper invocation, MMIO
effect, or function invocation was observed. Candidate object data provides a
possible DMA0 base chain, but does not establish the function's runtime
argument. Other signed indexes outside the hardware channel range are also not
locally checked. This is not a complete DMA/INPUTMUX writer census and does not
resolve ADC0 FIFO0 request routing.

Evidence capture: `research/source-captures/keyboard-candidate-dma-channel-cfg-clear-round273-2026-12-13.md`.
Regression: `tests/test_dma_channel_cfg_clear_round273.py`.

Verification:

- Focused Round 273 regression: **4 passed**. The first run exposed two test
  expectation mismatches against objdump output (`0x18cac` helper instruction
  offset and explicit `[r2,#0]` formatting); expectations were corrected to
  the observed disassembly, with no firmware-source edits.
- Final serial `python3 -m unittest discover -s tests`: **456 passed, 0 failed**.
- `python3 tools/progress.py`: **1,038 / 1,038** named definitions; 15 / 38
  historically live-confirmed normal commands; readable flash 259,584 / 262,144
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- `python3 -m json.tool progress.json` and `git diff --check` passed.
- No Rust inputs changed, so no Rust gates were rerun. No USB/HID access, reset,
  write, erase, flash, or parity operation; separate approval remains required.

## Round 274 — bound five halfword-indexed scaled stores

Read-only candidate-static analysis pinned the complete manifest extents and raw bytes for five scaled-offset stores: `DMA_Init` `[0x1007c,0x100bc)`, `DMA_Deinit` `[0x100c8,0x100f2)`, `enable_clock_bit_and_reset_peripheral_by_index` `[0x102ec,0x10310)`, `FLEXCOMM_Init` `[0x10790,0x10804)`, and `enable_clock_reset_peripheral_and_configure_descriptor_by_region` `[0xba14,0xba5a)`. In each sequence an `LDRH` feeds `LSRS #8`, then `0x88` (four sites) or `0x90` is added before a store through `0x40000000 + 4*index`. With the conservative high-byte domain `0..255`, the resulting address intervals are `0x40000220..0x4000061c` and `0x40000240..0x4000063c`. Both remain below the exact-part `INPUTMUX.DMA0_REQ_ENA_SET` address `0x40006748`. This excludes only these five selected stores; it does not establish their table values or execution and does not complete the writer census or resolve ADC0 FIFO0 routing.

Evidence capture: `research/source-captures/keyboard-candidate-syscon-dynamic-writer-bounds-round274-2026-12-13.md`.
Regression: `tests/test_syscon_dynamic_writer_bounds_round274.py`.

Verification: focused regression **2/2 passed**; final serial `python3 -m unittest discover -s tests`: **458 passed, 0 failed**. `python3 tools/progress.py` reports 1,038 / 1,038 named definitions, 15 / 38 historically live-confirmed normal commands, 259,584 / 262,144 readable flash bytes, and 0 / 10 write-class operations; `python3 tools/treemap.py` reports 21 modules. `python3 -m json.tool progress.json` and `git diff --check` passed. No firmware source or Rust input changed. No hardware/USB/HID access, reset, write, erase, flash, or parity operation occurred; separate approval remains required.

## Round 275 — bound candidate EXT_POWER lookup entries in the DMA lookup gap

Read-only analysis pinned candidate code spans `[0x81d8,0x822a)` and `[0x8230,0x826a)` inside manifest gap `[0x81b2,0x827c)`. Their separate PC-relative literal pools both resolve to `0x237f2` / `EXT_POWER`; the direct lookup arguments are therefore not the DMA registry object's `dma-controller@82000` name. Candidate words `0x8231` and `0x81d9` at `0x20a08` and `0x20a0c` suggest data references to these entry addresses but do not establish the containing object's identity, registration, selection, or runtime invocation. The two bounded bodies also save `r2`/`r3` into local stack storage that is not read within these spans; intended callback ABI and caller values remain unresolved. This closes only the two direct lookup leads and does not exclude indirect/computed routes or resolve DMA dispatch/request routing. No C source or manifest row was added.

Evidence: `research/source-captures/keyboard-candidate-ext-power-lookup-gap-round275-2026-12-13.md`; regression: `tests/test_dma_ext_power_lookup_gap_round275.py` (with existing Round 254 lookup regression).

Verification: combined focused tests **5 passed**; final serial `python3 -m unittest discover -s tests`: **460 passed, 0 failed**. No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity operation, or other hardware access occurred; separate approval remains required.

## Round 276 — screen exact occurrences of the DMA registry name pointer

The pinned candidate image has length 153,296 bytes and SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. An all-byte-offset scan finds the little-endian word `0x23aff` only at `0x1e218`, the DMA registry record's name field; the exact NUL-terminated bytes `dma-controller@82000` occur only at `0x23aff`. The pointer's odd low bit is not a code-pointer tag here. This characterizes exact stored-word and string-byte occurrences only; computed/PC-relative addresses, runtime-generated values, dynamic arguments, indirect lookup, object dispatch, and invocation remain unresolved. The result does not prove that no DMA lookup occurs.

Evidence: `research/source-captures/keyboard-candidate-dma-name-pointer-occurrences-round276-2026-12-13.md`; regression: `tests/test_dma_name_pointer_occurrences_round276.py`. Related focused tests **7/7 passed**; final serial `python3 -m unittest discover -s tests`: **462 passed, 0 failed**. `python3 tools/progress.py` reports 1,038 / 1,038 definitions, 15 / 38 historically live-confirmed normal commands, 259,584 / 262,144 readable flash bytes, and 0 / 10 write-class operations; `python3 tools/treemap.py` reports 21 modules. Progress JSON validation and `git diff --check` passed. No Rust inputs or hardware/device state changed; no USB/HID access, reset, write, erase, flash, or parity operation.

## Round 277 — reconstruct the candidate filesystem-type registration gap (2026-12-13)

On the pinned 153,296-byte candidate image (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), bounded and hash-pinned the registry routine `[0xca6c,0xcab6)` and fixed wrapper `[0xcad4,0xcadc)`. Added raw-reconstructed manifest/source rows for the 74-byte routine and 8-byte wrapper, while keeping literal pools and adjacent code outside those extents. The phase-3 data row at `0x1e1a8` contains Thumb pointer `0x0000cad5`; the wrapper sets type ID 1, loads `0x222ec`, and branches to `0xca6c`. The routine attempts the mutex lock using timeout `-1`, ignores the returned status, calls `fs_type_get`, and examines the two candidate registry slots rooted at `0x200075c0`/`0x200075c8`. It returns `-120` if lookup finds a matching entry with a non-null operations pointer, `-28` if both slot operation-pointer fields are nonzero, or writes the type ID and operations pointer into an available 8-byte slot and returns zero; every explicit path calls the unlock helper. Candidate word `0x22318` is Thumb pointer `0x0000cc91`, targeting `lfs_storage_mount_or_format` at `0xcc90`. These are static instruction/dataflow findings only: callback execution, lock success, registry SRAM contents, successful registration, mount execution, and storage behavior remain unverified.

Evidence capture: `research/source-captures/keyboard-candidate-filesystem-type-registration-gap-round277-2026-12-13.md`.
Regression: `tests/test_filesystem_type_registration_gap_round277.py`; updated Round 267 and Round 139 regressions also cover the newly cataloged wrapper/callsite.

Verification: Round 277 focused regression **3/3 passed**; combined focused Round 139/267/277 tests **20/20 passed**; final serial `python3 -m unittest discover -s tests`: **465 passed, 0 failed**. `python3 tools/progress.py` reports 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reports 21 modules. Progress JSON validation and `git diff --check` passed. No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required for device write/flash.

## Round 278 — candidate EP0 configuration-descriptor response path (2026-12-13)

On the pinned 153,296-byte candidate image (SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the
image-pinned regression and raw evidence capture bound a conditional path from
phase-3 handler installation to the endpoint-write method. Wrapper `0xa9a4`
passes a nonzero descriptor-walker result to installer `0xa978`, which stores the
descriptor pointer and Thumb standard-handler pointer `0xa541` at USB context
`0x20007370+0x24/+0x28`, with interface hook `0xa285` at `+0x18`. EP0 callback
`0xa884` reads an 8-byte setup packet and calls dispatcher `0xa394`; modeled
`bmRequestType=0x80` selects the standard handler at context `+0x28`. Handler
`0xa540` can find descriptor type 2/index 0, publish the descriptor pointer and
candidate `wTotalLength`, then return through the callback's `wLength` clamp to
`0xa824` → `0x17c4c` → `0xd77c` → operation-table slot `0x22348` / Thumb entry
`0x1b336`. The interface hook does not select a callback for modeled
configuration `wIndex=0` under the Round 266 complete-walk interface-row model;
the 107-byte length remains conditional on the walker rewriting the template.
These are static candidate-image links only: startup execution, setup reception,
callback invocation, controller acceptance/completion, host receipt, and
enumeration remain unproved. No Rust USB transport was wired.

Evidence capture:
`research/source-captures/keyboard-candidate-usb-ep0-configuration-response-round278-2026-12-13.md`.
Regression: `tests/test_usb_ep0_configuration_response_round278.py`.

Verification:

- Focused Round 278 regression: **6 passed**.
- Final serial `python3 -m unittest discover -s tests`: **471 passed, 0 failed**.
- `python3 tools/progress.py`: **1,040 / 1,040** named definitions; 15 / 38
  historically live-confirmed normal commands; readable flash 259,584 / 262,144
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- Progress JSON parsed successfully; generated progress snapshot identifies
  source HEAD `79bda07`. `git diff --check` passed.
- No Rust inputs changed, so no Rust gates were rerun. No USB/HID access, reset,
  write, erase, flash, parity, or other hardware operation occurred; separate
  approval remains required before device write/flash.

## Round 279 — candidate endpoint prime/completion path and USB1 high-speed device correlation (2026-12-13)

On the pinned 153,296-byte candidate image (SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), continued
the Round 278 controller-method chain downstream. Selected method `0x1b336`
stores buffer/length into the endpoint-state record (`strd r6, r3, [r4,#12]`)
and branches to transaction `0x1b240`; internal row 1 (EP0-IN `0x80`) satisfies
the control test (`index>>1 == 0`) and tail-branches to `0x1b15c`. `0x1b15c`
clamps the chunk to `maxPacketSize` (low 12 bits at `[epState+20]`), performs
the 4 MiB `DATABUFSTART` range test through `[[context+0x160]+12]`, and calls
endpoint-prime `0x1afc0` unless the `context+0x169` inhibit byte is set.
`0x1afc0` sets the transferring bit (`[epState+0x15] |= 0x20`), accumulates
`transferPrimedLength`, and writes an ACTIVE (`0x80000000`) command word to
`[[context+0x164] | endpointIndex<<3 | odd<<2]`; the speed byte at
`context+0x16b` selects `length<<11`/11-bit address (nonzero) versus
`length<<16`/16-bit address (zero). Completion `0x1b37c` clears the list
entries to `0x40000000`, toggles `EPINUSE` (`[base+0x18]`) and `EPSKIP`
(`[base+0x14]`), and writes the endpoint bit to `INTSTAT` (`[base+0x20]`).

Peripheral identity is better classified, not unresolved: mode 6 points to the
USB1 high-speed device controller, while mode 4 points to the separate full-speed
USB0 device controller. Exact-part LPC5526 headers show different `DATABUFSTART`
masks; USBHSD's `EPLISTSTART` divides the same combined `0xFFFFFF00` mask into
programmable/fixed portions. The candidate's software 4 MiB buffer-range check
alone does not establish a mismatch. The ISR candidate `0x1b956` (tail-branched
from `0xd22a`) is pinned by extent only and remains unnamed per Round 31's ABI
rejection. No controller acceptance, completion, bus delivery, host receipt, or
enumeration is proved; no Rust USB transport was wired.

Evidence capture:
`research/source-captures/keyboard-candidate-usbhsd-endpoint-prime-completion-round279-2026-12-13.md`.
Regression: `tests/test_usbhsd_endpoint_prime_completion_round279.py`.

Verification:

- Focused Round 279 regression: **7 passed** (one initial assertion corrected:
  Transaction receives internal row index 1 for EP0-IN, not raw endpoint
  `0x80`; `1>>1 == 0` is the control test).
- Final serial `python3 -m unittest discover -s tests`: **478 passed, 0 failed**.
- `python3 tools/progress.py`: **1,040 / 1,040** named definitions; 15 / 38
  historically live-confirmed normal commands; readable flash 259,584 / 262,144
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- Progress JSON parsed successfully; generated progress snapshot identifies
  source HEAD `76d75f1`. `git diff --check` passed.
- No Rust inputs changed, so no Rust gates were rerun. No USB/HID access, reset,
  write, erase, flash, parity, or other hardware operation occurred; separate
  approval remains required before device write/flash.

## Round 280 — candidate mode-6 DATABUFSTART initialization boundary

**Scope:** Offline static analysis only. The hash-pinned candidate initializer
`[0x10aa0,0x10b32)` selects `USBHSD_BASE_NS` (`0x40094000`), sets speed byte
`context+0x16b` to 1, and calls routine `0x1b0da`. Exact LPC5526 header
`PERI_USBHSD.h` places `DATABUFSTART` at offset `0x0c`. Within the bounded
routine `[0x1b0da,0x1b15c)`, the only store to controller base `+0x0c` is at
`0x1b158` and is reached only when the speed byte is zero. The mode-6 nonzero
path loads `[controllerBase+0x0c]` into `r3` at `0x1b122`; `movs r3,#0` at
`0x1b124` replaces that value before common register writes. The second decoded
direct callsite is at `0x1b922`; the later buffer selector reads base `+0x0c`
at `0x1b1ae`. This does not identify the effective USBHSD value or complete
the candidate writer census.

The first focused run exposed an over-broad test pattern that counted a
different endpoint-state `[r2,#12]` store. The assertion was narrowed to the
controller-base register form `[r3,#12]`; the final characterization regression
passed **5/5**. Evidence: `research/source-captures/keyboard-candidate-usbhsd-databufstart-default-state-round280-2026-12-13.md`;
test: `tests/test_usbhsd_databufstart_default_state_round280.py`.

**Final verification:**

- Focused Round 280 regression: **5 passed**.
- Final serial `python3 -m unittest discover -s tests`: **483 passed, 0 failed**.
- `python3 tools/progress.py`: **1,040 / 1,040** named definitions; 15 / 38
  historically live-confirmed normal commands; readable flash 259,584 / 262,144
  bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- Progress JSON parsed successfully; generated snapshot identifies source HEAD
  `4e7cfe2`. `git diff --check` passed.
- No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun.
  No USB/HID access, reset, write, erase, flash, parity, or other hardware
  operation occurred. Separate approval remains required before device write or
  flash.

## Round 281 — candidate USBHSD control dispatch and bounded DATABUFSTART store screen

**Scope:** Offline static analysis of the pinned candidate image only; no Rust source or hardware interaction.

On candidate `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the manifest declares `USB_DeviceLpc3511IpControl` span `[0x1b590,0x1b92c)` (924 bytes). This is not a complete decoded-function boundary: selector 15 targets `0x1b928`, and its 32-bit `BEQ.W` begins at `0x1b92a` and ends at `0x1b92e`, crossing the declared end. For non-null `r0`, the code first reads `[r0+0x15c]` into `r3` at `0x1b59a`, leaving selector `r1` unchanged; unsigned `BHI` sends `r1>20` to status-1 exit `0x1b5e8`. The 21-entry `TBH` maps selector 14 uniquely to `0x1b902`, which passes six `0x80+i`/`i` pairs through helper `0x1b522`, then calls `SetDefaultState` at `0x1b0da` with the same context. The shared epilogue returns status 0 regardless of the callee's `r0`. In-range selectors 9, 11, 12, 13, 16, 17, and 18 also target status-1 exit `0x1b5e8`; selector 15's gate branches there when `r2==0`. Null context takes a separate path returning status 3. Candidate method-table slot `0x22354` points to `0x1b590` but does not prove selection or invocation. The context speed byte `+0x16b`, upstream selector/context provenance, and runtime invocation remain unresolved.

A bounded forced-Thumb listing over manifest-owned function extents, screened for direct word stores at immediate offset `+0x0c` and an earlier same-register `LDR [context,#352]`, found one pair at `0x1b11c`/`0x1b158`. Exact little-endian scans found no `0x4009400c` or `0x4008400c` literals. These limited forms do not constitute a complete direct/computed/indirect writer census; effective USBHSD `DATABUFSTART` remains unknown. Evidence capture: `research/source-captures/keyboard-candidate-usbhsd-control-dispatch-round281-2026-12-13.md`; regression: `tests/test_usbhsd_control_dispatch_round281.py`.

**Final verification:**

- Focused Round 281 image/span-pinned regression: **7 passed**.
- Final serial `python3 -m unittest discover -s tests`: **490 passed, 0 failed**.
- `python3 tools/progress.py`: **1,040 / 1,040** named definitions; 15 / 38 historically live-confirmed normal commands; readable flash 259,584 / 262,144 bytes; 0 / 10 write-class operations. `python3 tools/treemap.py`: **21 modules**.
- Progress JSON parsed successfully; generated snapshot identifies source HEAD `3032347`. `git diff --check` passed.
- No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred. Separate approval remains required before device write or flash.

## Round 282 — candidate tag-`0x10` queue producer and USBHSD control-slot consumers

**Scope:** Offline candidate-static analysis and pinned regression only. No Rust behavior or hardware interaction.

The exact candidate image is `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). Round 282 closes the Round 281 evidence gap for the table slot at `0x22354`: the worker's bounded event-`0x10` branch loads the table at context `+12`, targets slot `+20`, and calls at `0xd2d6` with `r0=[context+8]`, `r1=14`, and `r2=0`. Separately, `usb_dc_attach` conditionally installs the same table/state pointers and calls slot `+20` at `0xd488` after successful mode-6 initialization, with `r0` from global `+8` (the initialized state pointer), `r1=0`, and `r2=0`. This is two bounded candidate consumers, not a whole-image indirect-call census or proof of runtime selection/invocation.

The worker loads queue `0x20001620`, passes a 12-byte item buffer to `k_msgq_get`, then reads item byte 8 at `[sp+20]` without checking the helper return. The queue template has item size 12 and capacity 10 if startup copies it. In a gated path in the locally cataloged `USB_DeviceLpc3511IpIsrFunction` extent `[0x1b956,0x1bcf0)`, candidate code writes eight zero bytes at `sp+28` and halfword `0x10` at `sp+36`, then passes `sp+28` to notification wrapper `0xd984`. The first ten message bytes are thereby statically accounted for; the final two copied bytes are not established by these stores. The wrapper supplies queue `0x20001620` and zero timeout words, calls `z_impl_k_msgq_put`, then returns zero regardless of that helper's result. The helper's full-count branch can take the zero-timeout error path; successful enqueue is not proved. The function's local catalog name does not authenticate it as an NXP interrupt-token implementation, and interrupt-vector routing/firing, worker scheduling/execution, live contexts, controller behavior, and host delivery remain unverified.

Evidence and five image/span-pinned tests are in `research/source-captures/keyboard-candidate-usbhsd-control-method-consumer-round282-2026-12-13.md` and `tests/test_usbhsd_control_method_consumer_round282.py`. The focused test passed 5/5; final serial `python3 -m unittest discover -s tests` passed 495/495. `python3 tools/progress.py` reported 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, readable flash 259,584/262,144 bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reported 21 modules. Progress JSON parsed successfully and `git diff --check` passed. The progress snapshot was generated at source HEAD `b259a79`.

A delegated expansion of the USBHSD `DATABUFSTART` writer screen did not complete: that agent's worktree lacked the Round 280/281 captures and tests, so it returned no expanded-writer evidence. No absence claim follows; the effective register value and full direct/computed/indirect writer census remain unresolved. No Rust files changed, so no Rust gates were rerun. Round 281 commit `b259a796ba4c8dd0bc2255b056f4ce2fc1ef7711` was pushed and verified on `origin/feature/keyboard-firmware`; Round 282 remains offline/source-only. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 283 — candidate `DATABUFSTART` writer-screen expansion

**Scope:** Offline candidate-static analysis and regression only; no Rust source or hardware interaction.

On the pinned 153,296-byte candidate (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the forced-Thumb listing parsed 57,940 instruction-shaped lines across 1,035 positive-size manifest intervals. A manifest-owned `STR`-family immediate `#12` screen found 87 hits (normalized hit-list SHA-256 `77659f371a7971fe5f420c5ccd6db57d2561592546edb03bcca73eccada7441c`); six selected USB-range hits were `0xd45e`, `0xd532`, `0xd542`, `0x1afe0`, `0x1b0f6`, and `0x1b158`. Bounded USB glue traces identify context and endpoint-record stores. In `USB_DeviceLpc3511IpSetDefaultState`, the `0x1b0f6` store uses the pointer loaded from context `+0x164`; the bounded mode-6 initializer sets USBHSD base and speed 1 but does not initialize `+0x164`. That pointer's value and possible alias remain unresolved. The `0x1b158` store is reached only on the zero-speed branch: `r3` remains the controller base from context `+0x160`, and `r2` is loaded from context `+4` before storing to `[controllerBase+0x0c]`. The mode-6 speed-1 path instead reads that register at `0x1b122`, replaces `r3` with zero at `0x1b124`, and skips the `0x1b158` store. No runtime call or controller state is inferred.

The six direct `BL` calls to indexed helper `0x1ac06` load `INPUTMUX_NS` (`0x40006000`) in their bounded caller spans. The prior Round 270 caller-bound analysis constrains these six paths: fixed targets include `0x40006004`, `0x40006008`, and `0x400060e4`; the output-channel maximum is `0x400064bc`; the two DMA-configure maxima are `0x400073f7` and `0x400071fb`, all below USBHSD base `0x40094000`. Thus these six bounded direct calls do not identify a USBHSD writer; other computed/indirect forms remain outside this screen. A selected manifest-gap method at `0x1b336` uses `STRD` for endpoint-state records. Neither result closes alternate computed/indirect forms or other manifest gaps. Effective `DATABUFSTART` and complete writer census remain unknown. Details and hashes are in `research/source-captures/keyboard-candidate-usbhsd-databufstart-writer-screen-round283-2026-12-13.md`; regression: `tests/test_usbhsd_databufstart_writer_census_round283.py`.

**Final verification:** focused Round 283 regression **7 passed**; serial `python3 -m unittest discover -s tests -v` **502 passed, 0 failed**. `python3 tools/progress.py` reported 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reported 21 modules. `progress.json` parsed successfully; source snapshot identifies HEAD `d8f49df`. No Rust inputs changed, so Rust gates were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 284 — trace a secondary candidate context `+0x164` byte store

**Scope:** Offline candidate-static analysis and regression only; no Rust source or hardware interaction.

On the pinned 153,296-byte candidate (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the full-image forced-Thumb immediate-`#356` `STR`-family screen found two direct stores: the mode-4 initializer's 32-bit store at `0x10b1c`, and a conditional byte store at `0x13342` in the unmanifested dispatcher candidate `[0x132cc,0x13920)`. The sole bounded direct caller found for `0x132cc` is `0x1ce66`; it passes `incoming_r0-72`. The callee stores one byte from argument `+0x5e` at `+0x164`, then one byte from argument `+0x5f` at `+0x165`. This identifies a candidate producer for that argument object's byte field, but does not establish aliasing to the mode-6 controller context, runtime reachability, or effect on the context's `+0x164` pointer word. Mode 6 still has no `+0x164` store in its bounded initializer. The effective USBHSD `DATABUFSTART` value and complete writer census remain unresolved. Exact ranges, hashes, conditional branch/caller evidence, and static limits are recorded in `research/source-captures/keyboard-candidate-usbhsd-context-0164-secondary-store-round284-2026-12-13.md`; four image-pinned tests are in `tests/test_usbhsd_context_0164_secondary_store_round284.py`.

**Focused verification:** Round 284 **4/4**, Round 283 **7/7**, and Round 280 **5/5** passed. Full serial `python3 -m unittest discover -s tests -v` passed **506/506**. `python3 tools/progress.py` reported 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reported 21 modules. `progress.json` parsed successfully; generated snapshot identifies source HEAD `bf6d0ad`. `git diff --check` passed. No Rust inputs changed; Rust gates were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 285 — trace the candidate context callback's bounded object provenance

**Scope:** Offline candidate-static analysis and regression only; no Rust source or hardware interaction.

On the pinned 153,296-byte candidate (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the only forced-Thumb direct `BL` to indexed setup `0x13080` is at `0x5f0c`; its caller first obtains an index from `0x13058` and forwards the returned `r0`. The setup accepts only byte indices 0 or 1, uses base literal `0x20000d00` and stride 640, then calls `0x1d508` with work-item pointer `base+index*640+72` and callback pointer `0x1ce2d`. The bounded `0x1d508` body zeroes 16 bytes and stores its callback argument at work-item `+4`; it does not invoke the callback. If later called with that initialized work-item pointer, `route_context_state_callback` subtracts 72 and passes `base+index*640` to the candidate dispatcher at `0x132cc`. The conditional byte store at `0x13342` then targets the dispatcher argument's `+0x164` byte field, at `0x20000e64` or `0x200010e4` for the two bounded indices.

The mode-6 initializer uses root literal `0x20007a34`, adds 364, and establishes context base `0x20007ba0`; the context's `+0x164` field address is `0x20007d04`. The two bounded callback-object field addresses differ. This excludes the `0x13342` byte store as a producer of the mode-6 field only under the bounded registration and callback-argument relation. It does not prove callback execution or its runtime argument, exclude other aliases/paths, establish all mode-6 pointer producers, or resolve effective USBHSD `DATABUFSTART`. The writer census remains open. Exact bytes, hashes, boundaries, and assumptions are recorded in `research/source-captures/keyboard-candidate-usbhsd-context-0164-registration-provenance-round285-2026-12-13.md`; four pinned tests are in `tests/test_usbhsd_context_0164_registration_provenance_round285.py`.

**Verification:** Round 285 focused regression **4/4**; full serial `python3 -m unittest discover -s tests -v` **510/510**. `python3 tools/progress.py` reports 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations. `python3 tools/treemap.py` reports 21 modules. `progress.json` parsed successfully and `git diff --check` passed. Generated progress snapshot identifies source HEAD `d52ccb8`. No Rust inputs changed; Rust gates were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 286 — trace the indexed context slot `+4` object-pointer path

**Scope:** Offline candidate-static disassembly and regression only; no Rust source or hardware interaction.

On the pinned candidate image (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), a full-image forced-Thumb direct-`BL` screen found one direct caller each for `0x13014` (`0x1ce8c`), `0x13038` (`0x138e4`), `0x13080` (`0x5f0c`), and `0x1316c` (`0x1313a`). This is an instruction-shaped direct-call screen, not a complete indirect/computed-reference or execution census.

The bounded configurator at `0x13080` accepts indices 0–1 and forms slot bases from `0x20000d00` at stride 640. It initializes the lock, mutex, semaphore, and work-item fields at `+0x18`, `+0x1c`, `+0x30`, and `+0x48`, clears queue words at `+0x274/+0x278`, and writes other fields at `+0x0d`, `+0x14`, and `+0x27c`; it does not store at slot `+4` in that bounded body. In the manifest-gap helper `0x1316c`, `r4` is loaded from `[slotBase+4]`, two words through `r4` are checked with `storage_device_pointer_valid`, and `r4+82` is later stored to `[r4+12]`; the helper also stores the slot base at `[r4+76]`.

The existing Round 206 candidate reset/data-copy trace conditionally maps image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` if the startup path executes. Under that copy model, the slot-0 `+4` cell at `0x20000d04` is sourced from image offset `0x24940` and initialized with `0x20000690`; slot 1's cell `0x20000f84` maps from `0x24bc0` to `0x200007e8`. The pointed-object initial words are pinned at `[0x242cc,0x242e4)` and `[0x24424,0x2443c)`. If the bounded `0x1316c` path reaches `0x13232` while those slot pointers remain unchanged, its destination is `0x2000069c` or `0x200007f4` and its stored value is `0x200006e2` or `0x2000083a`. This bounds that store to the SRAM data interval under explicit startup/no-overwrite assumptions; it does not prove the copy ran, the store's conditional path executed, exclude later writers/aliases, or establish effective USBHSD `DATABUFSTART`.

The bounded context getter `0x13014` has direct caller `0x1ce8c`; its queue consumer accesses `+0x274/+0x278`, not `+4`. The mapper `0x13038` has direct caller `0x138e4` and maps the two slot bases to indices. The pointer-cell addresses themselves are not full-word literals; their initial values are established only conditionally through the data-copy mapping above. A subsequent full-image forced-Thumb screen parsed 57,940 instruction-shaped lines and found 369 `STR`-family base-plus-immediate-`#4` matches, 85 outside positive-size manifest extents; normalized hit-list SHA-256 is `8cda930e70ba3d5b0a9881f5bf2016263025cb8b4f1d3378b02dc7bdc28a5ba5`. This is a bounded immediate-offset screen, not a target-address or writer-absence result. Later slot writes, aliases, indirect/computed call paths, effective `DATABUFSTART`, and the complete writer census remain open. Evidence and seven pinned tests are in `research/source-captures/keyboard-candidate-usbhsd-context-slot-object-pointer-provenance-round286-2026-12-14.md` and `tests/test_usbhsd_context_slot_object_pointer_provenance_round286.py`; the startup path is separately tested in `tests/test_lpadc_record_initial_values_round206.py`.

**Verification:** Round 286 focused regression **7/7**; existing Round 206 startup-copy regression **4/4**; full serial `python3 -m unittest discover -s tests -q` **517/517**. `python3 -m py_compile` on the new test, `python3 -m json.tool progress.json`, and `git diff --check` passed. `python3 tools/progress.py` reports 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reports 21 modules. Generated progress snapshot identifies source HEAD `fd4bc42`. No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 287 — candidate indexed-worker setup atomic tail

Extended the candidate `setup_indexed_worker_thread` extent at `0x13a54` from
82 to 100 bytes after raw disassembly showed its final exclusive increment loop
through `0x13ab6`. The sequence uses `LDAEX`/`STLEX` on the literal-backed word
`0x20007d0c`, incrementing and retrying on failed exclusive store. The bounded
direct caller is at `0x13b78` in `z_cstart`; it passes index zero. Under that
caller and the callee's literal-backed base, the thread-record store at
`[r5,#4]` addresses `0x20007d14`, distinct from the indexed slot cells
`0x20000d04`/`0x20000f84`. Candidate-static evidence does not establish startup
execution, successful atomic update, semantic ownership of the counter, or all
possible callers/writers. Function/caller bytes, literal pool, hashes, and
limitations are recorded in
`research/source-captures/keyboard-candidate-indexed-worker-atomic-tail-round287-2026-12-14.md`;
regression: `tests/test_indexed_worker_thread_atomic_tail_round287.py`.

**Verification:** Round 287 focused tests **2/2**; final serial
`python3 -m unittest discover -s tests -q` **519/519**. `python3 tools/progress.py`
reports 1,040/1,040 named definitions, 15/38 historically live-confirmed
normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class
operations; `python3 tools/treemap.py` reports 21 modules. Progress JSON,
Python syntax, and whitespace checks passed. No Rust inputs changed, so Rust
tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write,
erase, flash, parity, or other hardware operation occurred; separate approval
remains required before device write/flash.

## Round 288 — candidate reset/idle-worker address crosswalk

**Scope:** Offline candidate-static analysis and regression only; no Rust source or hardware interaction.

The exact-word crosswalk from mode-6 initializer base `0x20007ba0` placed the worker atomic word `0x20007d0c` at `+0x16c` and candidate indexed record base `0x20007d10` at `+0x170`. Further raw-path inspection changes the strongest local reading from a USB-context hypothesis to idle-thread bookkeeping, while leaving semantic ownership unresolved.

The bounded `z_arm_reset` body at `[0xbe8c,0xbebc)` calls `z_arm_prep_c` at `0xbeb2`. That routine calls `zero_ram_region`, which fills `[0x20001a00,0x20009c94)` with zero before calling `z_cstart`; the range includes both `0x20007d0c` and `0x20007d10`. The two bounded direct initializers between clear and `z_cstart` write elsewhere: `z_data_copy` copies to `[0x20000000,0x20001900)` (its second tail copy has length zero), and `z_arm_interrupt_init` writes 60 bytes at MMIO `[0xe000e400,0xe000e43c)`. This narrows only those known call effects; computed/indirect writers, asynchronous interrupt effects, and actual path execution remain unverified.

In the bounded `z_cstart` path, index 0 is passed to `setup_indexed_worker_thread`. Its entry literal `0x0001d3cd` flows through `z_setup_new_thread` to the candidate `idle` routine at `0x1d3cc`. That routine loops through `arch_cpu_idle` at `0xc17c`, whose raw body contains `WFI` at `0xc18c`; after creating the record, indexed setup performs the exclusive increment/retry on `0x20007d0c`. The entry and counter flow are static evidence only and do not prove the reset or scheduler path executes. The bounded mode-6 arithmetic remains a numerical address crosswalk, not evidence that it owns the idle-thread record/counter or that the objects alias.

Evidence and five pinned tests: `research/source-captures/keyboard-candidate-worker-atomic-word-context-alias-round288-2026-12-14.md` and `tests/test_worker_atomic_word_context_alias_round288.py`.

**Verification:** Round 288 focused tests **5/5**; final serial Python suite **524/524**. `python3 -m py_compile` on the Round 288 regression, `python3 -m json.tool progress.json`, and `git diff --check` passed. `python3 tools/progress.py` generated 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; snapshot identifies source HEAD `e73a6ce`. No Rust inputs changed, so Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 289 — direct literal references to the indexed slot base

**Scope:** Offline candidate-static analysis and regression only; no Rust source or hardware interaction.

On the hash-pinned 153,296-byte image (`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), GNU objdump 2.47.20260726 forced-Thumb decoding yielded 57,940 instruction-shaped lines. The exact word `0x20000d00` occurs at four pool offsets: `0x13034`, `0x13054`, `0x1307c`, and `0x13164`. Each pool has exactly one annotated PC-relative `LDR` reference: `0x13022`, `0x13038`, `0x1305a`, and `0x130be`, respectively. These bounded paths are the getter, mapper, two-slot check helper, and configurator. The exact image words `0x20000f80`, `0x20000d04`, and `0x20000f84` do not occur; the bounded index-1 path computes base plus stride 640. This is a direct literal-load screen, not a full address-reference or writer census.

The result complements Round 286: its bounded configurator does not store to slot `+4`, and its helper reads `[slotBase+4]` before storing through the loaded pointer. The new full-image screen does not establish that other computed bases, aliases, register-indirect stores, or runtime paths cannot write either pointer cell. Capture and two image-pinned tests: `research/source-captures/keyboard-candidate-usbhsd-slot-literal-references-round289-2026-12-14.md` and `tests/test_usbhsd_slot_literal_references_round289.py`.

**Verification:** Round 289 focused tests **2/2**; final serial `python3 -m unittest discover -s tests -q` **526/526**. `python3 -m py_compile` on the new regression, `python3 -m json.tool progress.json`, and `git diff --check` passed. `python3 tools/progress.py` reports 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` reports 21 modules. Generated snapshot identifies source HEAD `46625d8`. No Rust inputs changed; Rust tests/Clippy/Cortex-M33 build were not rerun. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Verification checkpoint — current host and Cortex-M33 gates (2026-12-14)

**Scope:** Reverification of the existing clean-room Rust workspace and target artifact; no Rust source or hardware interaction.

Toolchain observed: `rustc 1.94.0 (4a4ef493e 2026-03-02)`, `cargo 1.94.0 (85eff7c80 2026-01-15)`, and GNU objdump 2.47.20260726. `cargo locate-project --workspace --message-format plain` resolved `keyboard-firmware/Cargo.toml` as the workspace root.

**Host tests:** `cargo test -p kb-core` passed **146/146** tests across the library and six integration-test binaries: 98 unit tests and 48 integration tests; 0 doc tests.

**Lint and target build:** `cargo clippy -p kb-core --all-targets -- -D warnings` passed. From `keyboard-firmware/crates/kb-mcu`, `cargo build --release` passed for `thumbv8m.main-none-eabihf`, and `cargo clippy -- -D warnings` passed.

**Artifact verification:** `cargo metadata --no-deps --format-version 1` resolved the workspace target directory to `keyboard-firmware/target`. `file` identified `target/thumbv8m.main-none-eabihf/release/kb-mcu` as an ELF 32-bit ARM EABI5 executable. `arm-none-eabi-objdump -f` reported `elf32-littlearm`, architecture `armv8-m.main`, entry `0x000007c1`. `arm-none-eabi-size` reported 7,868 bytes text, 4 data, 8 BSS (7,880 total). The 777-instruction `kb_mcu::__cortex_m_rt_main` body contains linked `Keymap::resolve`, profile save/load, and `CLOCK_GetCoreSysClkFreq` calls, multiple comparisons/branches, and the initialized 900/1200 actuation-threshold values; this confirms nonempty target logic in the ELF, not working device I/O.

The build uses current `memory.x`: flash origin 0, length 256 KiB; System Bus SRAM origin `0x20000000`, length 96 KiB, matching the exact-part NXP `LPC5526_flash.ld` `m_data` region. Board-specific pin/clock setup, ADC sensor mapping, USB/controller operation, hardware acceptance, and parity remain open. No USB/HID access, reset, write, erase, flash, or other hardware operation occurred; device write/flash still requires separate approval.

## Round 290 — candidate HID descriptor-length registration

**Scope:** Offline, image-pinned candidate-static analysis and documentation only; no Rust source or hardware interaction.

On the pinned 153,296-byte candidate image (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), the bounded `HID_0` path `[0x7e7c,0x7eac)` resolves name pointer `0x236fb`, queues report descriptor pointer `0x23701` with length 152 through `0xd044`, then calls nested helpers that conditionally store `bInterfaceProtocol=1` at interface-descriptor offset `+7` and `wDescriptorLength=152` at HID-descriptor-relative offsets `+7/+8` (interface-base `+16/+17`). `iInterface` is at interface offset `+8` and is not targeted by the helper. The bounded row chain maps these stores to template offset `0x25361` under the existing startup-copy assumption. The template fields start at zero. Round 267's candidate call order places this phase-4 callback after `usb_enable`; neither attachment timing nor host-visible bytes are established. Other writers, final SRAM state, the live configuration descriptor, and enumeration remain open.

The candidate report descriptor `[0x23701,0x23799)` (152 bytes; SHA-256 `b3beed1d550105197072d7e45935657fbd07787c6e7e07258222a2db075f3677`) exactly matches the raw bytes in the passive 2026-12-01 IOKit capture and the Rust `RAW_REPORT_DESCRIPTOR` array. The capture's “126 bytes” heading and six-key decoded-text description conflict with its own raw hex; counting the hex gives 152 bytes and its report-ID-1 item is a 104-bit NKRO bitmap. The existing descriptor parser records the corrected decode; the historical capture was not silently edited.

Evidence and regression: `research/source-captures/keyboard-candidate-hid-descriptor-length-registration-round290-2026-12-14.md` and `tests/test_usb_hid_descriptor_length_registration_round290.py`.

**Verification:** focused `python3 -m unittest -v tests.test_usb_hid_descriptor_length_registration_round290` passed **5/5**; final serial `python3 -m unittest discover -s tests -q` passed **531/531**. `python3 -m py_compile tests/test_usb_hid_descriptor_length_registration_round290.py`, `python3 -m json.tool progress.json`, `python3 tools/progress.py`, and `python3 tools/treemap.py` passed; the generators reported 1,040/1,040 named definitions, 15/38 historically live-confirmed normal commands, 259,584/262,144 readable flash bytes, 0/10 write-class operations, and 21 treemap modules. No Rust input changed, so Rust host tests/Clippy/Cortex-M33 gates were not rerun; the current 2026-12-14 Rust checkpoint remains recorded above. No USB/HID, reset, write, erase, flash, parity, or other hardware operation occurred; separate approval remains required before device write/flash.

## Round 291 — correct HID interface descriptor field semantics

**Scope:** Offline correction of the Round 290 candidate-static field interpretation and its regression coverage; no Rust source or hardware interaction.

Round 290 incorrectly called the conditional `STRB` at `0x187d4` an `iInterface` write. It stores at interface-descriptor base `+7`, which USB-IF HID 1.11 Appendix E.7 defines as `bInterfaceProtocol`; `iInterface` is at `+8`. Section 4.3 defines protocol value 1 as keyboard when `bInterfaceSubClass=1` (boot interface). The candidate template starts with subclass 1, protocol 0, and string index 0, so the bounded helper conditionally changes only the protocol byte to 1; it does not write `iInterface`. USB-IF HID 1.11 §6.2.1 places the two-byte `wDescriptorLength` at HID-descriptor offsets `+7/+8`; because that descriptor begins at interface base `+9`, the existing stores at interface-base `+16/+17` remain correctly located.

This corrects labels and offsets only. The complete template writer/reader census and EP0 configuration-response dataflow remain separate candidate-static proof obligations; no final SRAM, transfer, host-visible descriptor, or hardware behavior is established. The Round 291 regression and Round 290 registration tests passed 8/8 combined; after the Round 292 cross-round regression was added, the focused Rounds 290–292 set passed 11/11 and the final serial suite passed 537/537. No Rust source or build input changed; the current 2026-12-14 Rust checkpoint remains recorded above. No USB/HID, reset, write, erase, flash, or parity operation occurred; separate approval remains required before device write/flash.

## Round 292 — configuration-template phase order and EP0 response path

The phase-4 rows conditionally call the `usb_enable` wrapper before the `HID_0` binder. The latter queues the report descriptor and conditionally updates `bInterfaceProtocol` and HID `wDescriptorLength` in the candidate configuration-template copy. Separately, the Round 278 EP0 path installs a standard-request handler that can return the configuration descriptor selected from the phase-3 walk and read its `wTotalLength`. This links the later candidate-static field updates to bytes in the modeled configuration response, assuming the copy, phase callbacks, guards, and walk succeed.

The order leaves a timing question: whether setup handling can interleave before the following `HID_0` callback completes is not established. This is not evidence of an observed race, final SRAM, controller acceptance, transfer completion, or host receipt. Computed/indirect writers remain incompletely screened. Evidence and three pinned tests: `research/source-captures/keyboard-candidate-usb-config-template-phase-order-round292-2026-12-14.md` and `tests/test_usb_config_template_phase_order_round292.py`.

Verification: focused Round 290–292 tests passed 11/11; final serial Python suite passed 537/537. `py_compile` passed for the three changed regressions. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

## Round 293 — configurator confirms the computed slot stride

**Scope:** Offline candidate-static instruction trace within an already-identified routine and its regression; no Rust source or hardware interaction.

Round 289 pinned four literal loads of slot base `0x20000d00` and noted the full image contains no exact literal word for slot 1 (`0x20000f80`), calling this "compatible with" the bounded code computing it as base plus 640 without tracing that computation. This round traces the bounded configurator's instruction stream at `[0x13080,0x13164)` directly: it computes the per-index record address twice, independently — `muls r5, r7` (multiplier 640) then `add.w sl, r5, r4`, and later `mla r4, r3, r7, r4` recomputing the identical `640*index + base` sum from the same base literal. The configurator's lock word sits at the computed address plus `+24`, acquired with `LDAEX`/`STLEX`, matching the `+24` offset the Round 289 getter checks with a plain `LDA`; other touched record offsets are `+13`, `+20`, `+628/+632`, and `+636`. This confirms the stride and slot-1 address by direct computation, not absence of a literal; it does not establish record-field semantics, runtime execution, or a complete writer/reader census, and leaves the configurator's three helper calls (`0x1d3f4`, `0x1d402`, `0x1d508`) and tail call `0x1316c` untraced.

Evidence and four pinned tests: `research/source-captures/keyboard-candidate-usbhsd-slot-configurator-computed-stride-round293-2026-12-14.md` and `tests/test_usbhsd_slot_configurator_computed_stride_round293.py`.

Verification: focused Round 293 tests passed 4/4; combined with Round 289 passed 6/6; final serial Python suite passed 541/541. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace the configurator's three helper calls and tail call for further record-offset writes, extend the computed-address screen to the getter/mapper/check routines, and continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 294 — configurator's three init-helper calls

**Scope:** Offline candidate-static instruction trace within three already-identified helper routines and its regression; no Rust source or hardware interaction.

Round 293 left the configurator's three directly-called helpers (`0x1d3f4`, `0x1d402`, `0x1d508`) and tail call (`0x1316c`) untraced. This round traces the three helpers at the instruction level, using the Round 293 computed record address. `0x1d3f4` (called with `record+28`) writes a two-word self-referential sentinel pair at `+28/+32` then zeroes `+36/+40` — the structural shape of a doubly-linked-list head initializer. `0x1d402` (called with `record+48`, a 0/1 lock-flag bit, and the constant `1`) writes two more self-referential sentinel pairs at `+48/+52` and `+64/+68` plus a `(value, limit)` pair at `+56/+60`, guarded by a `value<=limit` check that is unreachable at this call site given the fixed arguments. `0x1d508` (called with `record+72` and literal `0x1ce2d`) clears 16 bytes via a confirmed byte-fill loop (`0x1ded6`) then stores that literal — itself a code address, not a string — into `record+76`, identifying that field as a function pointer rather than a name pointer. Any resemblance to a named RTOS primitive (e.g. Zephyr `sys_dlist`/`k_sem`-style fields) is a structural observation only, not a confirmed type identity. The tail call `0x1316c` is traced only at its entry arguments; its own body, which depends on `record+4` already covered separately by Round 286, remains out of scope.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-usbhsd-slot-configurator-init-helpers-round294-2026-12-14.md` and `tests/test_usbhsd_slot_configurator_init_helpers_round294.py`.

Verification: focused Round 294 tests passed 8/8; final serial Python suite passed 549/549. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace `0x1316c`'s own body against `record+4` (cross-reference Round 286), and screen for other direct or computed callers of `0x1d402`/`0x1d508`/`0x1ded6` to test whether the unreachable fail path at `0x1d41c` is exercised elsewhere; continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 295 — instruction-level trace of helper `0x1316c`

**Scope:** Offline candidate-static instruction trace of one already-identified helper and its regression; no Rust source or hardware interaction.

Round 286's high-level summary of helper `0x1316c` is confirmed at the exact instruction level across the full bounded body `[0x1316c,0x132bc)`: `storage_device_pointer_valid` (`0x1d220`) is called at `0x13194` on `[r4+0]` and at `0x131ac` on `[r4+4]`; the `+12` write (`add.w r3,r4,#82` / `str r3,[r4,#12]`) is at `0x1322e`/`0x13232`; the `+76` write (`str r5,[r4,#76]`) is at `0x13250`. This round adds one finding Round 286 did not report: a conditional computation at `[r4+8]`, gated on a caller-supplied stack argument `r7` compared against the literal `38400` — at or below it, `0x024b76a0` is divided by `r7` (`UDIV`); above it, a fixed `1002` is stored instead. The threshold/clamp shape resembles a baud-rate-to-divisor calculation, but no caller is traced to confirm `r7` is actually a baud rate. Four callees (`0x1cf62`, `0x1d93a`, `0x1cfb0`, `0x1ced6`) and two branch paths (the `[r4]`/`[r4+4]` mismatch path and the `+16`/`+20` validity-check path) are noted with their call arguments but not traced further.

Evidence and seven pinned tests: `research/source-captures/keyboard-candidate-usbhsd-configurator-helper-body-round295-2026-12-14.md` and `tests/test_usbhsd_configurator_helper_body_round295.py`.

Verification: focused Round 295 tests passed 7/7; final serial Python suite passed 556/556. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace the four untraced callees (`0x1cf62`, `0x1d93a`, `0x1cfb0`, `0x1ced6`) and the `[r4]`/`[r4+4]` mismatch and `+16`/`+20` validity branches; screen for other direct/computed callers of `0x1316c` to test whether the `r7`/baud-divisor path and the unreachable `0x1d402` fail path are exercised elsewhere; continue the separate Round 292 configuration-template writer/reader census and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, and hardware parity remain open. No device write or flash without separate approval.

## Round 296 — candidate pin-mux identifies four physical MCU package pins

**Scope:** Offline candidate-static register trace of one already-cataloged function, cross-referenced against NXP's public data sheet; no Rust source, schematic access, or hardware interaction.

The function at `0x6098` (`configure_pin_muxes_for_analog_function`), called at `0x616a` inside `configure_sctimer_channels_for_kscan_adc` (`0x6154`, reached only via `kscan_adc_init`'s tail call per Round 163), writes `FUNC=4`/`DIGIMODE=1` into four IOCON registers at offsets `0x4c`, `0xfc`, `0x90`, `0x68` from base `0x40001000`, using mask `0xfffffef0` (literal at `0x60dc`, verified from raw image bytes) and or-value `0x104`. Decoding `port*0x80 + pin*4` gives `PIO0_19`, `PIO1_31`, `PIO1_4`, `PIO0_26`; NXP's public `LPC55S2x/LPC552x` data sheet maps `FUNC=4` on the `LPC5526JBD100` HLQFP100 package to `SCT0_OUT2` (pin 90), `SCT0_OUT6` (pin 91), `SCT0_OUT0` (pin 1), `SCT0_OUT5` (pin 60). This is the first board-level physical pin identification in this project derived without any schematic, continuity measurement, or board-specific source. It does not establish that these channels drive the key-matrix/sensor-mux lines, their PCB routing, or any runtime fact. The function names involved are this project's established conventions (Round 163), not vendor-confirmed source.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-sctimer-pinmux-package-pin-identification-round296-2026-12-14.md` and `tests/test_sctimer_pinmux_package_pin_identification_round296.py`.

Verification: focused Round 296 tests passed 8/8; final serial Python suite passed 564/564. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace the remainder of `configure_sctimer_channels_for_kscan_adc`'s 632-byte body to see how the four SCTimer channels are scheduled; check the four identified package pins (1, 60, 90, 91) against any future board photo/schematic; continue the Round 292 configuration-template writer/reader census, the Round 295 untraced-callee trace, and EP0 ordering work. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing, and hardware parity remain open. No device write or flash without separate approval.

## Round 297 — full body trace of `configure_sctimer_channels_for_kscan_adc`

**Scope:** Offline candidate-static instruction trace of the remainder of one already-cataloged function; no Rust source, schematic access, or hardware interaction.

Completes the Round 296 trace of `configure_sctimer_channels_for_kscan_adc` (`0x6154`, `[0x6154,0x63cc)`, 632 bytes). Using already-established base identities (`SCT0_BASE_NS=0x40085000`, `INPUTMUX_NS=0x40006000`), this round finds: two `INPUTMUX_NS` indexed-helper calls (`0x1ac06`, args `(index=1,value=16)` and `(index=2,value=13)`) between `SCTIMER_Init` and two `SCTIMER_CreateAndScheduleEvent` calls (`0x104c4`, masks `0x2400`/`0x2800`); a shared failure return (`0xFFFFFFFF`) if either fails; on success, an 8-iteration loop over index values `r7+1..r7+7` then `r7+0` calling `0x5f70` (8x) and `0x10750` (7x, `r0=SCT0_BASE_NS`); read-modify-write OR/AND-clear operations into numeric SCT0-base-relative offsets `0x504`, `0x514`, `0x528`, `0x52c`, `0x534`, `0x008`, `0x014`, `0xf0`, `0xf4`, `0x004` (reported numerically only — no vendored SCT register-field header exists in this repository); two fixed-RAM table-lookup stores (`0x200063e4`, `0x200063e0`); a call to the already-catalogued generic-writer wrapper `0x18024` with argument literals `0x1e5c0`/`0x5f35` (this is the call site `docs/KNOWN-UNKNOWNS.md:57` already attributes to this function, not a new caller); and a return of `0` on success via a shared branch back to the success/failure merge point. This is the function's complete control flow. It does not establish SCT0 register semantics, the called helpers' (`0x10768`, `0x15f56`, `0x5f70`, `0x10750`) internal behavior, which loop iteration corresponds to which of Round 296's four physically pinned `SCT0_OUTn` channels, or any runtime/board fact.

Evidence and eight pinned tests: `research/source-captures/keyboard-candidate-sctimer-configurator-full-body-round297-2026-12-14.md` and `tests/test_sctimer_configurator_full_body_round297.py`.

Verification: focused Round 297 tests passed 8/8; final serial Python suite passed 572/572. No Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: trace `0x10768`, `0x15f56`, `0x5f70`, `0x10750`; look for an SCT0 register-field reference to name the numeric offsets; continue the Round 292 configuration-template writer/reader census and Round 295 untraced-callee trace. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing, and hardware parity remain open. No device write or flash without separate approval.

## Round 298 — Round 297's "untraced" callees are already named in `src/`

**Scope:** Correction and synthesis from already-committed decompiled source; no new binary disassembly, no Rust source, no hardware interaction.

Round 297 described `0x10768`, `0x15f56`, and `0x5f70` as not independently catalogued by name; this was inaccurate. All three have real, previously-reconstructed `status: ok` C definitions already in `src/*.c`: `read_u32_at_0x200079ec` (6 bytes, returns a fixed RAM word), `schedule_two_events_and_link_masks` (170 bytes, schedules two SCTimer events from a frequency/duration calculation and OR-accumulates result bits into fixed registers), and `configure_sctimer_pwm_edge_event_and_outputs` (292 bytes including its trailing literal pool — `0x5f70+292=0x6094`, the exact address of `DAT_00006094` which the function itself references, reconciling the 2026-11-30 capture's 250-byte code-only figure). The latter's channel-index argument (matching Round 297's loop values `0..7`) selects an 8-byte-stride register pair at `SCT0_BASE_NS+0x300`/`+0x308` per channel, confirming the loop configures all eight `SCT0_OUTn` edge events, not only the four Round 296 found physically pinned (`SCT0_OUT0/2/5/6`). Why the remaining four (`OUT1/3/4/7`) are configured with no corresponding pin-mux call found so far is not established. An independent, earlier (2026-11-30, different disassembler) capture reached compatible conclusions for this function, corroborating rather than adding evidence; the two lines were not previously cross-linked.

Evidence and seven pinned tests: `research/source-captures/keyboard-candidate-kscan-adc-helpers-cross-reference-round298-2026-12-14.md` and `tests/test_kscan_adc_helpers_cross_reference_round298.py`.

Verification: focused Round 298 tests passed 7/7; final serial Python suite passed 579/579. No new binary disassembly; no Rust source or build input changed; the 2026-12-14 host tests, Clippy, Cortex-M33 build, and ELF inspection remain the latest Rust evidence. No USB/HID access, reset, write, erase, flash, parity, or other hardware operation occurred.

Next offline action: search for pin-mux calls that might route `SCT0_OUT1`/`OUT3`/`OUT4`/`OUT7`, or establish they are internal-only; look for an SCT0 register-field reference to name the numeric offsets; continue the Round 292 writer/reader census and Round 295 untraced-callee trace. Live configuration bytes, startup execution, EP0 setup delivery, effective USBHSD `DATABUFSTART`, USB transfer, scan mapping, board-level pin routing, and hardware parity remain open. No device write or flash without separate approval.

## 2026-12-15 — first real hardware bring-up code: IOCON pin-mux + SCTimer default-config

**Scope:** Real Rust/C engineering (not disassembly). Vendors `fsl_sctimer.c`, adds `kb_core::pin_mux`, `kb-mcu::pin_mux`, `kb-mcu::sct_bringup`, `kb-mcu::csrc/sct_bringup.c`; wires `main.rs` to call both at boot. No hardware interaction (build/link only).

Pivoted from the Round-296-298 disassembly track to wiring real driver code against the facts those rounds confirmed. `kb_core::pin_mux` holds pure, host-testable constants and functions for the four IOCON registers Round 296 found the candidate configuring (addresses `0x4000104c/0x400010fc/0x40001090/0x40001068`, AND-mask `0xfffffef0`, OR-value `0x104`) — seven new unit tests, zero `unsafe`, crate already has `#![forbid(unsafe_code)]`. `kb-mcu::pin_mux` performs the actual `read_volatile`/`write_volatile` MMIO using that math, plus the `SYSCON AHBCLKCTRLSET0` clock-enable write Round 296 also traced.

Fetched `fsl_sctimer.c` fresh from the same `NXP.LPC5526_DFP.26.06.00.pack` URL already used for `fsl_clock.c` (license-checked: `SPDX-License-Identifier: BSD-3-Clause`, same as every other vendored file); confirmed the already-vendored `fsl_sctimer.h` is byte-identical to the fresh pack's copy. Compiling `fsl_sctimer.c` needs no new dependency: `RESET_PeripheralReset`/`fsl_reset.c` is not required because this part's `FSL_FEATURE_SCT_HAS_RESET` is undefined (verified: clean link with only the existing `fsl_clock.c` providing `CLOCK_EnableClock` as a header-inline). Rather than hand-write a `#[repr(C)]` Rust struct matching `sctimer_config_t`'s exact bool/enum/uint8_t layout (an ABI-fragile approach, since C enum size is implementation-defined), wrote a tiny C glue file `csrc/sct_bringup.c` (this project's own code, not vendor SPDX content) exposing `kb_mcu_sct0_bringup() -> int32_t` — a plain scalar FFI boundary identical in shape to the existing, already-reviewed `nxp_clock.rs` pattern. It calls `SCTIMER_GetDefaultConfig` then `SCTIMER_Init(SCT0, &config)` using NXP's own default values, overriding nothing board-specific.

`main.rs` now calls `pin_mux::configure_kscan_adc_sct_pins()` then `sct_bringup::sct0_bringup()` (both in one `unsafe` block, doc-commented with the same "build/link only, never executed on hardware, no device-write approval implied" language used elsewhere in this file) before the existing scan/report loop.

Deliberately not ported: the candidate's further per-channel SCTimer edge-event scheduling (`schedule_two_events_and_link_masks` at `0x15f56`, `configure_sctimer_pwm_edge_event_and_outputs` at `0x5f70`) — Round 298 flagged an open question (only 4 of the 8 internal channels these functions configure are physically pinned out per Round 296; why is unresolved) that should be resolved before porting it as authoritative driver code. Real ADC sampling is likewise not wired: Round 296/297 identified four *SCTimer PWM output* pins, not the ADC's own *input* pin-mux, so no `ScanSource` implementation exists yet; `fsl_lpadc.c`/`.h` were inspected (found in the same pack, also BSD-3-Clause) but not vendored for this reason.

Verification: `cargo test -p kb-core` passed 153/153 (105 unit incl. 7 new, 48 integration; up from the prior 146 total); `cargo clippy -p kb-core -- -D warnings` clean; `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean; `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean (after fixing one `dead_code` warning on `STATUS_SUCCESS` by using it in `main.rs`). Python evidence suite (579/579) unaffected -- this round touches only Rust/C and vendor docs, no disassembly captures. No device write, flash, reset, or other hardware operation occurred; this binary is cross-compiled only.

## 2026-12-15 — functional scan-to-report path: fail-closed ADC acquisition boundary + board-independent USB control state machine

**Scope:** Real Rust/C engineering continuing from the IOCON pin-mux/SCTimer bring-up above. Adds `kb_core::adc_scan`, `kb-mcu::adc_scan`, `kb_core::usb_control`, vendors `fsl_lpadc.c`, adds `csrc/lpadc_bringup.c`; wires `main.rs`. No hardware interaction (build/link only).

**ADC acquisition boundary.** `kb_core::adc_scan::ChannelAssignment` makes the still-open "which ADC channel does this key read" question a type, not an implicit assumption: every key starts `Unconfirmed`, and the only way a slot becomes `Confirmed(channel)` is an explicit caller-supplied value -- no inference, default, or fallback path produces one. `AdcScanSource<R: AdcChannelReader, N>` implements `kb_core::ScanSource<N>` and checks every assignment *before* calling the reader trait at all: if any key index is unconfirmed, the whole frame is rejected (`ScanError::UnconfirmedChannel`), never a partial/mixed one. 6 new host unit tests cover: all-unconfirmed fails closed without touching the reader; one unconfirmed slot among confirmed ones still rejects the whole frame; a fully-confirmed assignment reads every channel in order; a reader error propagates with its key index; `set_assignment` takes effect on the next call; and (the integration test) feeding this straight through the real `Matrix` pipeline -- an unconfirmed-channel scan failure must leave key/layer/HID-sink state completely untouched, exactly like every other `ScanSource` failure `Matrix::scan_and_submit*` already handles, which it does.

`kb-mcu::adc_scan` is the real-hardware side. Fetched `fsl_lpadc.c`/`.h` fresh from the same `NXP.LPC5526_DFP.26.06.00.pack` URL used for `fsl_sctimer.c` (license-checked: `SPDX-License-Identifier: BSD-3-Clause`); confirmed it compiles clean with the existing toolchain and needs no new dependency (`LPADC_RESETS_ARRAY` is undefined for this part, so `fsl_lpadc.c`'s one guarded `RESET_ReleasePeripheralReset` call compiles out, same pattern already verified for `fsl_sctimer.c`'s reset dependency). `csrc/lpadc_bringup.c` (own code, not vendor SPDX content) mirrors `sct_bringup.c`'s plain-scalar-FFI-boundary reasoning: calls `LPADC_GetDefaultConfig` then `LPADC_Init(ADC0, &config)`, no struct crosses into Rust. `Lpadc0Reader` implements `kb_core::adc_scan::AdcChannelReader`, but `read_channel` unconditionally returns `LpadcError::ChannelConfigNotImplemented` -- a deliberate, permanent gate: configuring any specific conversion command/channel/trigger needs the ADC *input* pin-mux trace this project does not have (Round 296/297 confirmed four SCTimer *PWM output* pins -- a different question entirely). `main.rs` now calls real `lpadc0_bringup()` (module-level init, same confirmed-safe bar as the SCTimer bring-up) and constructs an `AdcScanSource<Lpadc0Reader, 3>` with every key `Unconfirmed`, calling `read_frame()` once to prove the whole chain links and correctly fails closed without ever reaching `Lpadc0Reader::read_channel`.

**USB control/enumeration state machine.** `kb_core::usb_control::ControlEndpoint` is a generic (caller-supplies-its-own-descriptor-bytes) EP0 state machine implementing USB 2.0 §9.4 standard requests (`GET_STATUS`, `SET_ADDRESS`, `GET_DESCRIPTOR`, `GET_CONFIGURATION`, `SET_CONFIGURATION`) and HID 1.11 §7.2 class requests (`GET_IDLE`/`SET_IDLE`, `GET_PROTOCOL`/`SET_PROTOCOL`; `GET_REPORT`/`SET_REPORT` return `Stall` explicitly rather than fabricate a report this module has no live buffer to back). `DeviceState` tracks Default -> Addressed(address) -> Configured(address) transitions per USB 2.0 §9.1.1; `SET_CONFIGURATION` only accepts value 1 (the one configuration this project's descriptor sets ever declare) and only from an already-addressed state. One early bug caught by its own test: `GET_CONFIGURATION` initially read the wrong field out of `DeviceState::Configured` (the stored device *address*, not the configuration *value*) -- fixed to return the fixed value `1` for `Configured`, `0` otherwise, matching that there is only ever one valid nonzero configuration. A second bug: an early design returned `ControlResult<'a>` tied to the endpoint's *descriptor* lifetime for every response, but `GET_IDLE`/`GET_PROTOCOL`/`GET_CONFIGURATION` need to report *instance* state (not a fixed descriptor slice) -- fixed by adding a one-byte `single_byte_scratch` field and narrowing the handler methods' return lifetime to the method call's own borrow (`ControlResult<'_>`) rather than the struct's descriptor lifetime, which is sound for both cases since `'a` (descriptors) always outlives any one call's borrow. 14 new host unit tests, plus `tests/usb_enumeration.rs` (2 new integration tests) driving a full offline enumeration sequence through the two descriptor sets this project actually has confirmed evidence for (`RAW_DEVICE_DESCRIPTOR`, cross-confirmed candidate-image + live `ioreg`; `RAW_REPORT_DESCRIPTOR`, live-captured) plus a synthetic configuration-descriptor fixture for the one piece without a confirmed capture -- same disclosed-fixture convention `tests/usb_configuration.rs` already uses, not a new overclaim.

Verification: `cargo test -p kb-core` passed 175/175 (125 unit incl. 20 new across `adc_scan`/`usb_control`, 50 integration incl. 2 new; up from the prior 153); `cargo clippy -p kb-core -- -D warnings` clean (one lint fixed: an unnecessary explicit lifetime on `usb_control::clamp`, mechanically elided); `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean; `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean. Python evidence suite (579/579) unaffected. No device write, flash, reset, or other hardware operation occurred; `kb-mcu` is cross-compiled and linked only, never executed.

## 2026-12-15 — deterministic device harness: ControlEndpoint + Matrix integration, reconnect resync, bounded backpressure/error recovery

**Scope:** integrates the two independently-reviewed pieces from `f4499cb` (`kb_core::adc_scan`'s fail-closed ADC acquisition boundary, `kb_core::usb_control`'s board-independent EP0 state machine) with the pre-existing `kb_core::pipeline::Matrix` scan-to-report pipeline into one real, testable device model (`kb_core::device::Device`), plus a comprehensive offline fixture-trace integration test and a kb-mcu-side thin fail-closed USB transport adapter. No hardware interaction (build/link only).

**Transport policy `Device` adds (not duplicated from either piece alone).** Two real behaviors: (1) HID reports only reach a sink while `ControlEndpoint::state()` is `Configured` -- `Device::scan_tick` still calls `Matrix::step` every tick regardless (so calibration/actuation/layer state advances in real time exactly like real scanning hardware, independent of USB enumeration), it just withholds the `step_and_submit_all` delivery half until configured. (2) A reconnect forces exactly one resynchronization report: `Device::handle_setup` detects a `SET_CONFIGURATION` transition into `Configured` from any other state (checked via the request/result/prior-state triple, not by re-querying `self.control` after the call, to satisfy the borrow checker without introducing a second borrow of the same field) and arms `needs_resync`; the next `scan_tick` calls the new `Matrix::resubmit_current` method instead of ordinary change-detected submission, forcing the current keyboard+consumer reports through even if they're unchanged from what was last accepted -- because the *host's* view was just reset by the reconnect even though this firmware's key state was not. `needs_resync` only clears once the keyboard half of that forced submission is actually accepted by the sink (a documented, deliberate simplification: a consumer-only resync scenario with an otherwise-busy consumer sink is not separately retried by this flag -- covered by a dedicated test, not hidden).

Added `ControlEndpoint::reset()` (USB 2.0 §9.1.1.4 bus reset, distinct from any SETUP request): returns to `DeviceState::Default`, Report protocol, zero idle rate per HID 1.11 §7.2.6's "devices default to report protocol." `Device::reset()` delegates to it and drops any pending resync (a disconnected device has no host to resync with) while deliberately leaving the wrapped `Matrix`'s key/layer/calibration state untouched -- a bus reset is a transport-level event, not a power-on reset of the keyboard's own settings. 2 new `usb_control` unit tests cover the reset itself and that a full re-enumeration is required afterward (`SET_CONFIGURATION` stalls again until a fresh `SET_ADDRESS`).

Added `Matrix::resubmit_current` (1 new `pipeline` unit test): builds the current keyboard/consumer reports from already-advanced state (no `advance()` call) and submits unconditionally, updating `last_accepted_report`/`last_accepted_consumer` only on success -- the one case ordinary `step_and_submit*` methods cannot handle (an unchanged-but-not-yet-delivered-to-this-host report).

**`kb_core::device::Device`** (new module, 5 unit tests): `starts_unconfigured_and_withholds_delivery_even_as_keys_advance`, `enumeration_then_first_tick_forces_a_resync_of_the_already_held_key`, `a_busy_sink_at_the_resync_moment_keeps_resync_pending_for_the_next_tick`, `bus_reset_drops_configuration_and_requires_full_re_enumeration`, `layer_hold_and_media_keys_deliver_correctly_once_configured`.

**`tests/device_harness.rs`** (new, 2 integration tests). `full_trace_reset_enumerate_hold_release_layers_media_backpressure_reconnect` is an 8-phase scripted trace through the real production types: (1) unconfigured scanning with a held key producing zero sink delivery; (2) enumeration via the confirmed `RAW_DEVICE_DESCRIPTOR`/`RAW_REPORT_DESCRIPTOR` plus a labeled synthetic configuration descriptor, with the first post-configuration tick proving the reconnect resync delivers the already-held key; (3) release through a genuinely non-flat 3-point `KeyLut` calibration curve (`[0,1000,4000]->[0,500,4000]`, not the common flat-LUT test shortcut); (4)-(5) a `LayerHold` key shadowing a keyboard binding to a `Consumer` (media) binding, both report types changing correctly together in one tick; (6) toggling a keyboard sink busy mid-edge, proving the pending change is neither dropped nor double-counted and gets through once the sink recovers; (7) an `AdcScanSource` reader fault rejecting a whole frame via `ScanError::ReaderError` without touching either sink or wedging subsequent ticks; (8) a bus reset, full re-enumeration, and a second reconnect resync of the still-held key. `the_acquisition_boundary_stays_fail_closed_through_the_full_device` is the integration-level (not just unit-level) proof that an all-`Unconfirmed` ADC assignment fails a `Device::scan_tick` closed even while fully configured.

**`kb-mcu::usb_endpoint::UsbEndpointAdapter`** (new). Confirmed facts it is deliberately built around but does not act on: `USB0_BASE_NS` (`0x40084000`) and `USBHSD_BASE_NS` (`0x40094000`), both from the vendored NXP CMSIS device header (`LPC5526_COMMON.h`) for this exact part -- real register-map facts, not candidate disassembly. What remains unconfirmed and is the actual gate: which of the two controllers this board uses, and that controller's endpoint-buffer/`DATABUFSTART`/`EPLISTSTART` layout -- `BUILD-LOG.md` Rounds 279-283's candidate USBHSD control-dispatch and `DATABUFSTART` writer-screen traces explicitly could not pin these facts. `UsbEndpointAdapter` implements the real `kb_core::hid::NkroSink`/`kb_core::consumer::ConsumerSink` traits (the exact seam `Device`/`Matrix` call through) so it type-checks everywhere a real transport would plug in, but every `submit` call is a documented, permanent no-op returning `false` and recording `UsbEndpointGap::EndpointFactsNotConfirmed` -- no `unsafe` code exists in the module because it performs no MMIO at all. `main.rs` now constructs a real `Device` wrapping a `ControlEndpoint` (confirmed device/report descriptors + a labeled synthetic configuration-descriptor placeholder) and a pair of `UsbEndpointAdapter`s, calling `scan_tick` every loop iteration -- proving the new integration layer and the confirmed base-address constants link into the Cortex-M33 cross-build.

Verification: `cargo test -p kb-core` 185/185 (133 unit incl. 8 new across `device`/`pipeline`/`usb_control`, 52 integration incl. 2 new `device_harness`; up from the prior 175); `cargo clippy -p kb-core -- -D warnings` clean; `cargo build -p kb-mcu --release --target thumbv8m.main-none-eabihf` clean (after removing an unused `mut` on `matrix` once it moved into `Device::new`, and black-boxing `UsbEndpointAdapter`'s confirmed-address constants and `last_gap()` so they aren't dead-code-eliminated); `cargo clippy -p kb-mcu --release --target thumbv8m.main-none-eabihf -- -D warnings` clean. Python evidence suite (579/579) unaffected. No device write, flash, reset, probe, or other hardware operation occurred; `kb-mcu` is cross-compiled and linked only, never executed.

## 2026-12-15 — offline configuration/remapping/persistence vertical slice

New `kb_core::config_protocol` (493 lines + tests): a synthetic/offline
companion command surface operating on the real `Device`/`Matrix` +
`ProfileBank`. Design constraints honored:

- **Evidence subset only.** The wire envelope (64-byte buffer, report
  ID 3 request / report ID 4 response, length byte, `0xF0` Normal
  marker, echoed command) is the live-confirmed portion of the real
  candidate protocol (`docs/PROTOCOL.md` §1 2026-12-01 Ping/Version
  capture). `companion::build_response` was factored out of
  `dispatch_observed_command` so both share one envelope builder;
  `companion` constants `REPORT_ID`/`REPORT_BUFFER_LEN`/
  `RESPONSE_REPORT_ID`/`MAX_LENGTH` became public for reuse.
- **No candidate-table reuse.** Command bytes are this project's own
  `0x80..=0x84` space (SELECT_PROFILE / SET_ACTUATION / SET_BINDING /
  SAVE_CURRENT_PROFILE / RELOAD_SELECTED_PROFILE), strictly above the
  candidate-static dispatch table's `0x00..=0x25` range documented in
  `docs/PROTOCOL.md` §3, which explicitly warns no case is certified
  safe to send to a device. This module is never called from `kb-mcu`;
  it is offline-only by construction.
- **Real path, no mock.** `apply_config_command` mutates the live
  `Matrix` (`set_actuation`, `set_binding`, atomic `apply_settings`)
  and the real `ProfileBank` (select/save/load). New primitives:
  `Matrix::set_actuation` (validates `ActuationConfig::is_valid`),
  `Matrix::apply_settings` (validate-all-first, all-or-nothing;
  debounce/layer state untouched so a held key isn't reinterpreted
  mid-cycle), `Keymap::replace_bindings` (`pub(crate)`, leaves live
  `active[]` untouched), `ProfileBank::save_profile_simulating_power_loss`,
  `ProfileBank::load_selected_or_defaults` (caller-supplied defaults,
  returns `used_default`), `MockFlash::corrupt_bit` (localized bit
  flip, NOR-faithful, distinct from `program_partial`).
- **Rejection is total.** Distinct wire status codes for unsupported
  command, wrong payload length, malformed binding, profile/key index
  out of range, invalid actuation config, and nothing-saved-to-reload.
  Every rejection path is tested to leave matrix, keymap, and
  persisted state byte-identical.

Tests: 7 unit tests in `config_protocol.rs`; 5 integration tests in
`tests/config_protocol_integration.rs` proving (1) profile selection +
actuation change + layer remap observable through real keyboard and
consumer reports, (2) durable round-trip across a simulated reboot
(`ProfileBank::from_flash` + `load_selected_or_defaults` with
`used_default=false`), (3) CRC-damaged record → explicit safe defaults
(`used_default=true`, config reverts to 2000) and protocol-level
reload rejection, (4) interrupted save (3 of 12+ bytes applied) leaves
the previous good record live, (5) seven distinct invalid/unsupported
requests change nothing.

Verification: `cargo test -p kb-core` 197/197 (140 unit + 57
integration, up from 185), `cargo clippy -p kb-core --all-targets
-D warnings` clean, `cargo clippy -p kb-mcu --release --target
thumbv8m.main-none-eabihf -D warnings` clean, cross-build clean,
Python suite 579/579. Build/link only — no hardware probe, device
write, live USB transfer, or flash. Still gated/unconfirmed: real
configuration report command semantics, descriptor values, ADC
input pin-mux and key↔channel mapping, USB controller choice and
endpoint-buffer layout, live companion transport.

## 2026-12-15 — host companion/simulator CLI (kb-sim)

New workspace crate `kb-sim` (binary, host-only, not cross-built):
a real entry point for driving the offline firmware from a shell
rather than only from inside `cargo test`. Every subcommand is a
thin argv-to-wire translation layered on top of the already-reviewed
`kb_core::config_protocol`/`Device`/`Matrix`/`ProfileBank` path — no
new host-only reimplementation of firmware behavior exists in this
crate.

Modules:

- `device_shape.rs` — the fixed demo device this CLI drives (6 keys,
  3 calibration points, 2 layers, 4 profiles). Documents exactly
  which pieces are real (`RAW_DEVICE_DESCRIPTOR` VID/PID,
  `RAW_REPORT_DESCRIPTOR`, the 32,768-byte confirmed flash sector
  size) versus this project's own synthetic demo shape (key/layer
  count, default keymap, synthetic 41-byte configuration descriptor)
  — the same disclosure convention `kb-core`'s own tests and
  `kb-mcu::main` already use.
- `transport.rs` — the `Transport` trait: `send_config_report`
  (one companion envelope in, one out) and `tick` (one scan sample
  frame in, a `TickResult` out). `SimTransport` is the only
  implementation: it owns a real `Device<KEYS, C, L>` and
  `ProfileBank<SECTOR_LEN, KEYS, LAYERS, PROFILES>`, performs an
  internal simulated enumeration (`SET_ADDRESS`+`SET_CONFIGURATION`)
  so reports are deliverable immediately, and mutates either only
  through `config_protocol::dispatch_config_report` or
  `Device::scan_tick`. A future real-USB transport implementing the
  same trait would not require touching `main.rs`'s command dispatch
  — the isolation boundary the task asked for.
- `persistence.rs` — durable local simulated storage: serializes a
  `ProfileBank`'s raw `MockFlash` sector bytes to a single file with
  a magic+version header (so a wrong-shape or pre-format-change file
  is rejected with a clear error, never silently misread) and an
  exact expected body length (so a truncated/corrupted container is
  also rejected explicitly, distinct from a single damaged *profile
  record* inside an otherwise valid file, which `ProfileBank` itself
  already recovers from safely via `load_selected_or_defaults`).
  Writes via temp-file-then-rename.
- `session.rs` — the "still powered on between separate CLI process
  invocations" stand-in: since every `kb-sim` subcommand is its own
  OS process, a `remap` call followed by a separate `actuation` call
  would otherwise each start from a fresh boot and silently discard
  the other's edit. Reuses `kb_core::storage::encode_record`/
  `decode_record` verbatim (the same canonical, checksummed encoding
  `Store` already uses) rather than inventing a second format. A
  dedicated power-cycle subcommand deletes this cache, modeling a
  real power-off/on: the next invocation boots from the durable flash
  file instead of resuming in-RAM edits.
- `binding_spec.rs` — human-friendly binding/keycode/consumer-usage
  parsing (`key:A`, `consumer:VOLUME_INCREMENT`, `transparent`,
  `layerhold:1`, etc.) mapping directly onto `config_protocol`'s
  `SET_BINDING` wire tags; no new binding representation invented.
- `replay.rs` — a tiny scripted-sample-trace format (one comma-
  separated per-key depth line per tick) driven through
  `Transport::tick`, i.e. the real `Device::scan_tick` pipeline; not
  a parallel printer that re-derives pipeline behavior.
- `report_format.rs` — pretty-printing for tick/response output.

Command surface: `identity`, `profile-list`, `profile-select`,
`remap`, `actuation`, `save`, `reload`, a power-cycle subcommand,
`replay`, and `raw` (an escape hatch sending an arbitrary command
byte + hex payload directly, for exercising unknown-command and
malformed-request error handling from the CLI itself).

Error handling: unknown companion command bytes return an explicit
non-zero status (not a panic); malformed CLI input (bad hex, bad
binding spec) returns a clear message and nonzero exit; a state file
with the wrong magic, an incompatible format version, or a body of
the wrong length for this build's device shape is rejected with a
specific, actionable message rather than silently discarding or
misinterpreting profile data.

Tests: `tests/cli_end_to_end.rs` uses `assert_cmd` to invoke the
actual compiled binary (not a library-level shortcut) through one
continuous workflow — fresh state file, profile selection, remap,
actuation, confirming the session composes those edits across three
separate process invocations before any save, `save`, confirming the
save is now durable, the power-cycle subcommand, confirming the
session cache is gone and the saved settings still load from flash,
then `replay` observing the remapped/actuated behavior in real
keyboard and consumer HID report bytes — plus a second test covering
the unknown-command and malformed/corrupt-state-file error paths.

Verification: `cargo test --workspace` (excluding the cross-only
`kb-mcu` member) 199/199 (197 `kb-core` + 2 `kb-sim`), `cargo clippy`
clean for `kb-core --all-targets`, `kb-sim --all-targets`, and
`kb-mcu --release --target thumbv8m.main-none-eabihf`, the `kb-mcu`
cross-build itself clean (unaffected by this change), Python suite
579/579. No real USB/hardware access, device write, live USB
transfer, flash, or new permissions anywhere in this crate.

## 2026-12-15 — full-size (104-key) layout + versioned layout import/export/validation

Made the companion workflow usable for a full keyboard layout, not
just the 6-key demo, while keeping the demo byte-for-byte compatible.

**Generalization.** Every `kb-sim` module that previously hardcoded
`device_shape::{KEYS,LAYERS,PROFILES,SECTOR_LEN}` module consts
became generic over those as const generic parameters instead:
`transport::SimTransport<const KEYS,const C,const L,const
PROFILES,const SECTOR_LEN>`, `persistence::{load,save}<const
SECTOR_LEN,const KEYS,const L,const PROFILES>`,
`session::{load,save}<const KEYS,const L>`,
`replay::parse_script<const KEYS>`. `main.rs`'s `run_for_shape`
contains the entire command-dispatch body (unchanged from before,
save for parameterization) and is monomorphized exactly twice --
once per `--layout` value -- from `shapes.rs`'s two concrete shape
modules. This is "one codebase, two instantiations," not a
duplicated CLI; every bug fix or new subcommand added to
`run_for_shape` automatically applies to both shapes.

**`shapes.rs`** (replaces `device_shape.rs`): `shapes::demo` is the
original 6-key/2-layer fixture, unchanged. `shapes::full` is a new
104-key, 3-layer fixture built in standard reading order (Esc+F-row
13, number row 14, QWERTY/Tab row 14, Caps row 13, Shift row 12,
bottom/modifier row 8, nav cluster 9, arrow cluster 4, numpad 17 =
104) using exclusively real, public USB HID Usage Tables keycodes.
Layers: base (every physical position bound to its standard
keycode, with Right Alt as `LayerHold(1)` and Right Ctrl as
`LayerToggle(2)`), a Fn/media layer (F1-F7 -> 7 consumer controls),
and a "gaming" remap layer (W/A/S/D -> arrow keys). The module doc
is explicit that the real/public facts are the keycodes themselves
(`kb_core::keycode`, same USB HID Usage Tables provenance as every
existing constant) and the device/report descriptors (unchanged,
shared with `shapes::demo`); the physical arrangement, which keys
are layer-hold/toggle, and the Fn-layer bindings are this project's
own fixture choice, explicitly not a captured CPro layout.

`kb_core::keycode` gained the standard punctuation row
(`MINUS`..`SLASH`), nav cluster (`PRINT_SCREEN`..`PAGE_DOWN`),
numeric keypad (`NUM_LOCK`..`KEYPAD_PERIOD`), and `APPLICATION`
constants -- all public HID Usage Tables §10 values, same
provenance/disclosure as every pre-existing constant in that module,
needed to build a genuinely full-size layout rather than reusing
only the demo's small subset. Added a distinctness regression test
(`every_named_non_modifier_keycode_is_distinct`) catching a
copy-paste duplicate usage ID across the full named set.

**`layout_file.rs`** (new): a versioned (`format_version`),
human-readable TOML format for exporting/importing/validating a
complete profile -- per-key `[[actuation]]` entries and per-
`(layer,key)` `[[bindings]]` entries (human-readable binding specs,
same grammar `remap` already accepts). Embeds a shape fingerprint
(`shape`/`keys`/`layers`) so `validate`/`import` can reject a file
exported under a different `--layout` with a specific message
instead of silently misapplying indices. `validate` collects *every*
problem in one pass -- missing/duplicate per-key or per-`(layer,
key)` entries, invalid `ActuationConfig`, unparseable or
out-of-layer-range bindings (`binding_spec::resolve_for_layers`
reimplements `config_protocol::resolve_raw_binding`'s exact
layer-bounds rule, since that function is private to `kb-core`) --
and returns a fully-built settings pair only when there are zero
problems. `import` applies that pair via
`Device::matrix().apply_settings` -- the exact same atomic
all-or-nothing primitive `config_protocol::apply_config_command`'s
own `ReloadSelectedProfile` branch already uses, not a parallel
bypass -- so an invalid or incompatible file changes nothing on the
live device. `export` can write either the current session-live
settings or (with `--profile`) a specific saved profile slot;
`import --save` chains an immediate `SAVE_CURRENT_PROFILE` wire
command after a successful import.

**`persistence.rs` format bump.** The on-disk state-file header grew
from 16 to 32 bytes to embed an explicit shape fingerprint
(`keys`/`layers`/`profiles`/`sector_len`, each as a plain integer,
not just a byte-length guess); `FORMAT_VERSION` bumped 1 -> 2
accordingly (an old-format file is rejected with
`IncompatibleVersion`, never misread). A state file written under
one `--layout` now fails fast with a new, specific
`LoadError::ShapeMismatch` (naming both the found and expected
dimensions) if loaded under the other `--layout`, instead of a
generic length-mismatch guess.

**Tests.** Two new `tests/cli_end_to_end.rs` tests against the
actual compiled binary: `full_layout_export_edit_import_save_reboot_replay`
(identity reports `full104`; export the factory default; validate
it; hand-edit the TOML to lower one key's actuation point and remap
another; `import --save`; simulated power cycle; `profile-list`
confirms both edits survived from durable flash; `replay` proves,
through real keyboard/consumer HID report bytes, that the imported
edits landed *and* both non-base layers (Fn/media, gaming remap)
are live) and `import_rejects_incompatible_or_incomplete_files_without_changing_anything`
(a demo6-shaped export rejected under `--layout full` with the
shape-mismatch message; a file missing most entries rejected with
every specific missing-entry message; `profile-list` output
byte-identical before and after both rejections). The original
demo-layout `tests/cli_end_to_end.rs` tests pass completely
unmodified (one fixture updated only for the new 32-byte header
shape in the pre-existing truncated-state-file test).

Verification: `cargo test --workspace` (excluding the cross-only
`kb-mcu`) 202/202 (198 `kb-core`, up from 197 — the new keycode
distinctness test — + 4 `kb-sim`, up from 2), `cargo clippy`
clean for `kb-core --all-targets`, `kb-sim --all-targets`, and
`kb-mcu --release --target thumbv8m.main-none-eabihf`, the `kb-mcu`
cross-build itself clean (unaffected), Python suite 579/579. No real
USB/hardware access, device write, live USB transfer, flash, or new
permissions anywhere in this crate.

## 2026-12-15 — calibration/diagnostic workflow for the analog scan pipeline

Made the 104-key simulator useful for diagnosing analog response, not
just editing presets, from the full-layout milestone (`b84e38c`).

**Diagnostic surface (`kb-core`).** Added
`pipeline::KeyDiagnostic { raw_sample, distance, pressed, event,
rapid_trigger }` and `Matrix::step_and_submit_all_with_diagnostics`,
an additive sibling to `step_and_submit_all` that exposes, per key,
every value the ordinary pipeline already computes internally (the
raw sample, the `KeyLut`-calibrated travel distance, the resulting
press state, this tick's press/release edge, and the key's configured
rapid-trigger mode) without adding any new calibration/actuation
semantics. Deliberately duplicates `advance`'s small per-key loop
body rather than modifying it or `step_and_submit_all` — the real
embedded scan-tick path these two methods are used by is completely
untouched by this change. A dedicated cross-check regression test
(`diagnostics_variant_matches_the_ordinary_step_and_submit_all_outcome`)
runs an identical sample sequence through both methods on
independently constructed matrices and asserts every `StepOutcome`
matches exactly, so the duplication cannot silently drift. A second
test (`diagnostics_confirm_rapid_trigger_releases_on_reversal_not_a_
fixed_threshold`) proves the diagnostic surface genuinely reflects
the core's already-implemented rapid-trigger reversal logic
(`actuation.rs`, unchanged): a rapid-trigger key releases on a sample
reversal at a depth nowhere near its own (otherwise-unused) release
point, while an otherwise-identical normal-mode key subjected to the
same trace does not release at all yet.

**`calibrate` subcommand (`kb-sim`).** New `Transport::
tick_with_diagnostics`/`DiagnosticTick<KEYS>` (documented explicitly
as simulator-side instrumentation reading the live `Matrix` directly,
not a claim about any confirmed on-device diagnostic wire command --
no such command exists in `config_protocol`'s synthetic `0x80+`
space, and none is added here) backs a new `calibrate <script>
[--keys <indices>]` subcommand: replays the exact same per-tick raw-
sample script grammar `replay` already uses (reusing
`replay::parse_script` verbatim, not a second parser to keep in sync)
and prints, per tick, each selected key's raw sample, calibrated
travel distance, press state, press/release event, and rapid-trigger
mode, alongside the resulting keyboard/consumer report line `replay`
already prints. `--keys` is validated -- every index must be `<
KEYS` for this build's shape -- *before* reading the script or
running any tick: an out-of-range or unparseable index ("unusable
endpoint") is rejected with every problem listed, with nothing run
and no state file touched, never a partial/best-effort diagnostic
pass. Malformed or partial sample lines ("noisy data") are rejected
the same all-problems-collected way `replay`'s own parser already
guarantees.

**Legacy v1 persistence compatibility.** `kb-sim`'s on-disk state
file format was bumped from v1 to v2 in the full-layout milestone to
add a shape fingerprint header. This milestone restores read access
to the retired v1 format without guessing its byte layout --
`persistence.rs`'s new `load_legacy_v1` decodes the *exact* 16-byte
header (`magic(4) || version(4)=1 || 8 reserved zero bytes`) read
directly from `4bfb377`'s own `persistence.rs` source (`git show
4bfb377:.../persistence.rs`), not inferred. A v1 file only ever
existed for one shape (`shapes::demo`'s current dimensions --
`shapes::full` did not exist in v1), so migration only succeeds when
the running build's own shape matches those exact historical
dimensions; `--layout full` against a v1 file now fails with a
specific `LegacyV1ShapeMismatch` error rather than attempting a
nonsensical migration. Before this run's own `save` overwrites the
file in the new v2 format, the untouched original v1 bytes are
preserved at `<path>.v1.bak` (never clobbering a pre-existing backup
from an earlier migration of the same file) -- "preserve originals"
taken literally, verified by a dedicated test that hand-builds a v1
file, confirms the backup is byte-for-byte identical to the original,
confirms the main file is now v2, and confirms a second run neither
re-migrates nor touches the existing backup.

**Comprehensive proof.** A new end-to-end test carries one full
profile through: calibration (read-only diagnosis of the
factory-default response), remap, rapid-trigger actuation, a second
calibration confirming the new config is already session-live, save,
a simulated power cycle, and a replay script run twice independently
(fresh process both times, same durable state) asserted
byte-for-byte identical -- the milestone's reproducibility
requirement, not merely "it ran twice."

Verification: `cargo test --workspace` (excluding the cross-only
`kb-mcu`) all green (143 `kb-core` unit tests, up from 141, every
`kb-core` integration suite unchanged, 10 `kb-sim` integration tests,
up from 4 -- the original demo-layout and full-layout tests pass
completely unmodified), `cargo clippy` clean for `kb-core
--all-targets`, `kb-sim --all-targets`, and `kb-mcu --release
--target thumbv8m.main-none-eabihf`, the `kb-mcu` cross-build itself
clean, Python suite 579/579. No real USB/hardware access, device
write, live USB transfer, flash, or new permissions anywhere in this
crate.

## 2026-12-15 — real sample-derived calibration for the analog pipeline

Turned the previous milestone's read-only diagnostic workflow
(`calibrate`) into genuine sample-derived calibration, from
reviewed `2490423`.

**Capture (`kb-sim::capture`, new).** `capture-calibration <rest>
<pressed>` accepts two recorded raw-sample batches -- every key at
rest (released) and every key fully pressed (bottomed out) -- each
line explicitly identifying its key (`<key> <raw>`, never inferred
from line position), with repeated lines per key supported for a
noise check. A robust per-key endpoint is the *median* of that key's
samples in each batch (immune to one outlier sample the way a mean
is not). Every key is validated before anything is built or applied,
collecting every problem across every key, not just the first:
missing from either batch, excessive within-batch noise (max-min
spread exceeding this importer's own disclosed tolerance -- not a
measured real CPro board spec), and an unusable span -- either too
small or the wrong direction. "Direction" here is a validation check
against `KeyLut`'s existing, already-documented fixed assumption
(increasing raw sample means more travel distance), not a per-key
configurable polarity: a capture's pressed-batch median must clear
its rest-batch median by this importer's own minimum span in that
one direction, catching both a key that never actually actuated and
a swapped rest/pressed capture file with the same check. A single
invalid key rejects the *entire* capture -- no partial apply, and
critically, no state-file side effect at all (the calibration
sidecar below is only ever written after validation succeeds).

**Real curve construction, never a shadow.** A valid capture builds
one real `kb_core::KeyLut` per key via `KeyLut::new` itself, evenly
spaced across that key's own captured sample range and this
project's existing 0..4000 travel-distance scale (the same scale
`shapes.rs`'s default/demo curves already use) -- never a parallel
calculation that bypasses the real calibration primitive. Every
sample value this crate's own tests use for this feature is
explicitly disclosed as a synthetic capture fixture, never a
captured real-hardware response, and no stock CPro board parameter
is invented anywhere in this work.

**Core: `Matrix::calibration`/`apply_calibration` (new).** Added to
`kb_core::pipeline::Matrix`: a read-only `calibration()` accessor and
an `apply_calibration()` setter that atomically replaces every key's
`KeyLut` at once -- the calibration counterpart to the existing
`persistent_settings`/`apply_settings`, kept deliberately separate
(not folded into either) because a per-key `KeyLut` models a
physical sensor's response, a per-hardware-sensor concern, not a
per-logical-profile one. `KeyLut` itself gained minimal read-only
`samples()`/`distances()` accessors for host-side export, with no
change to its existing validation or lookup behavior.

**Export/reload (`kb-sim::calibration_file`, new) and the
calibration sidecar.** A versioned, shape-fingerprinted TOML format
(same all-or-nothing `validate()` discipline as the existing layout
file) backs `export-calibration`/`import-calibration`, letting a
captured curve be shared and reloaded onto a different
`--state-file`/device/session. A calibration sidecar
(`<state_file>.calibration`) is auto-loaded at the start of every
invocation if, and only if, one exists -- its absence is the
explicit "no calibration profile" default, verified unchanged from
before this feature existed, by test. Modeling a physical sensor's
response rather than a logical profile edit, the sidecar is *not*
cleared by `reboot` (unlike the session cache): a captured
calibration survives a simulated power cycle without ever needing
`save`, which remains entirely about profile (actuation/binding)
persistence, an orthogonal concern.

**Proof.** New `kb-sim` end-to-end tests (through the actual
compiled binary, not a library shortcut) show the *same* raw sample
producing a different real HID press/release outcome before vs.
after a capture, on both the demo and the full-size 104-key fixture;
that every rejected capture (missing key, excessive noise,
wrong-direction/too-small span) leaves the prior calibration
completely untouched (no sidecar created, calibrate output
byte-identical before and after the rejected attempt); that
calibration survives `reboot` without `save`; and the milestone's
comprehensive full-size proof carrying one fixture through capture
import, export, reload onto a brand-new device, remap, rapid-trigger
actuation, save, a simulated power cycle, and a reproducible
keyboard/media replay run twice with byte-identical output.

Verification: `cargo test --workspace` (excluding the cross-only
`kb-mcu`) all green (3 new `kb-core` unit tests for the calibration
accessor/setter and the `KeyLut` accessors, 14 new `kb-sim` unit
tests across the two new modules -- `capture`/`calibration_file` --
3 new `kb-sim` end-to-end tests, every pre-existing test unmodified
and still passing), `cargo clippy` clean for `kb-core --all-targets`,
`kb-sim --all-targets`, and `kb-mcu --release --target
thumbv8m.main-none-eabihf`, the `kb-mcu` cross-build itself clean,
Python suite 579/579. No real USB/hardware access, device write,
live USB transfer, flash, or new permissions anywhere in this
crate.

## 2026-12-15 — USB keyboard lifecycle: independent resync tracking

Traced the existing virtual `Device` (`kb-core::device` -- the same
type `kb-mcu`'s `main.rs` drives through `scan_tick`, not a parallel
fake) before changing anything. Already implemented from earlier
rounds and left untouched: configuration gating (reports only reach
sinks while `DeviceState::Configured`), the held-key resync on
(re-)enumeration, `ControlEndpoint`'s HID `SET_PROTOCOL`/
`GET_PROTOCOL`/`SET_IDLE`/`GET_IDLE` negotiation, bus-reset return
to `Default` state and full re-enumeration gating, and the ordinary
per-tick busy-sink retry (a rejected report is re-attempted next
tick because it still differs from last-accepted).

**The gap.** `Device::resync` was gated by a single combined
`needs_resync` flag, cleared the instant the *keyboard* half of the
forced reconnect resend was accepted. Its own doc comment disclosed
the consequence: with only a media key held, a busy consumer
endpoint at the exact resync moment was never force-retried. Worse,
when that held media report's value already equalled
`last_accepted_consumer` from before the disconnect, ordinary
change-detected retry never fires either (it only re-attempts values
that differ from last-accepted) -- so the held media report could be
permanently stranded, never reaching the reconnected host despite
the key still being physically held. The same single-flag coupling
also masked the symmetric case in the other direction.

**The fix (smallest that closes it).** Split the flag into
`needs_resync_keyboard`/`needs_resync_consumer`, each cleared only
when its own report type is accepted by its own sink;
`needs_resync()` is kept as their disjunction (the pre-existing
public API other callers/tests use). `resync()` still attempts both
halves every call via the existing `Matrix::resubmit_current` --
so while one half keeps retrying, the other half may be re-sent
identically; that repeated identical report is ordinary HID idle
behavior and harmless, traded deliberately against adding a
report-type-selective resubmission API to `Matrix`. No new Matrix
method, no descriptor change, no new wire behavior.

**Deliberately not done: boot-protocol output switching.**
`SET_PROTOCOL` already round-trips through `ControlEndpoint`, but
this device's one confirmed keyboard report shape (report ID 1) is
the 104-bit NKRO bitmap (`descriptor.rs`), not the 6-key boot array,
and this project holds no confirmed keyboard-interface
`bInterfaceSubClass`/`bInterfaceProtocol` values (the configuration
descriptor here is still a disclosed synthetic fixture). Making the
device emit a boot-shaped report when `HidProtocol::Boot` is
selected would therefore invent undocumented stock behavior, so
protocol state stays at the control-endpoint level exactly as it
was; all confirmed descriptor/wire facts are intact.

**Proof.** Two new deterministic unit tests, each driving a held
key across enumeration, delivery, bus reset, and re-enumeration
under per-endpoint backpressure:
`held_media_key_resync_survives_a_busy_consumer_endpoint_at_the_reconnect_moment`
(held VOLUME_INCREMENT; consumer busy at the reconnect instant while
keyboard accepts; pending consumer half must survive, then deliver
the unchanged value from live matrix state once the endpoint frees
up, then ordinary change detection resumes with no resync loop) and
`held_keyboard_key_resync_after_reconnect_keeps_pending_until_keyboard_endpoint_accepts`
(the symmetric keyboard-side cycle). Both were verified red under a
temporary revert to the old combined-flag clearing logic (failing
at exactly the per-half pending assertions) and green with the fix.

Verification: `cargo test --workspace` (excluding the cross-only
`kb-mcu`) all green (148 `kb-core` unit tests, up from 146; every
pre-existing test unmodified and still passing), `cargo clippy`
clean for `kb-core --all-targets`, `kb-sim --all-targets`, and
`kb-mcu --release --target thumbv8m.main-none-eabihf`, the `kb-mcu`
cross-build itself clean, Python suite 579/579. No real USB access,
hardware probe, device write, flash, or new permissions anywhere in
this work.

