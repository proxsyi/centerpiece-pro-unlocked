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

### 2026-12-11 offline DMA helper register cross-check

Continued bounded forced-Thumb analysis of the candidate helper at
`0x1007c`, reached from the descriptor path at `0x1a50`. With DMA0 base
`0x40082000`, the helper's controller-index function returns 0 and the
selected halfword is `0x2a20`. Its low byte becomes shift count `0x20`,
which yields a 32-bit zero; its high byte `0x2a` plus `0x88` forms word
offset `0xb2`. The helper therefore stores zero at
`0x40000000 + 4*0xb2 = 0x400002c8` for this path.

The exact LPC5526 CMSIS headers identify `0x40000000` as `SYSCON_BASE_NS`
and offset `0x2c8` as `SYSCON.FCCLKSEL6` (Flexcomm 6 fractional-rate clock
source select). The exact-part `INPUTMUX` base is `0x40006000`; its
`DMA0_REQ_ENA_SET` register is at `+0x748`, and the exact-part connection
enum names ADC0 FIFO0 to DMA0 channel 21 as request-enable bit 21. The
candidate selector number therefore remains a numerical match, while this
bounded helper write is not the exact-part INPUTMUX route. Other candidate
code may configure INPUTMUX; that has not been excluded. The discrepancy
and unresolved role of the FCCLKSEL6 write are recorded in
`research/source-captures/keyboard-candidate-lpadc-dma-exact-part-crosscheck-2026-12-11.md`
and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`.

This was offline only: no keyboard connection, reset, write, erase,
programming, or hardware observation occurred. Do not reproduce the
candidate store in replacement firmware. Next, inventory other candidate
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

The distinct candidate setup range `[0x31e0,0x3260)` passes encoded value
`0x000e1300` to the same helper for `SCT0_INMUX[1]`. The exact LPC5526
selector mask is `0x1f`; the written value has low five bits zero and also
sets bits outside that field. Its intent and reserved-bit behavior are
unresolved; do not treat it as a validated setting. A PINTSEL setup path
and generic DMA input/output-trigger routing are also present, but those
do not themselves prove that ADC request-enable bit 21 is enabled.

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
`0x40000220`. Six candidate `BL` decodings in a full-image forced-Thumb
scan were characterized; these are not confirmed instruction boundaries or
reachable callers, and do not form a complete call-site census.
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
