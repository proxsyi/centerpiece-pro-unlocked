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

## Dependency order for remaining modules

Planned next, each gated on the previous being verified exactly like
above (host tests + clippy, then cross-build + artifact check) before
moving on:

1. **Board-supported C bring-up (clock/pin-mux init)** — reuse NXP
   MCUXpresso SDK board-support C (clock tree, IOCON/GPIO init) via a thin
   `cc`-crate-built static library linked into `kb-mcu`, since this is
   exactly the kind of boilerplate vendor SDKs already solve correctly and
   where "board-supported C where it makes sense" applies.
2. **ADC/kscan driver (Rust)** — real per-key analog sampling, feeding
   `kb-core`'s existing `KeyLut`/`Matrix` pipeline. This is the first
   module that needs the real device present for anything beyond a
   loopback/mock test, and is intentionally last before bring-up.
3. **USB device stack bring-up** — on Rita, once the keyboard is
   physically available again.

## Module 5: complete-frame scan boundary

The no-allocation `ScanSource<N>` interface supplies a complete ordered
array or an error. An incomplete scan does not enter the matrix, so it
cannot release a held layer, fabricate an empty report, or consume a
pending HID retry. When a good scan returns, the same existing pipeline
retries the newest state against the last accepted report. The Cortex-M33
stub exercises this interface with synthetic samples and a null sink.

Evidence for the board remains separate. The recorded USB identification
and stock firmware backup describe the observed unit, not permission to
write it or proof of recovery. The precise part/revision, clocks and pin
map, ADC channel order, production linker layout, and any prolonged scan
failure policy remain unverified. Consult
[the hardware evidence](../docs/HARDWARE-SOFTWARE-MAP.md) and
[the readiness gates](../docs/UPDATE-READINESS.md). This module adds no
peripheral code and makes no change to flash, USB, or board configuration.
