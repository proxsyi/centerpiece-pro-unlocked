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

## Dependency order for remaining modules (not yet started)

Planned next, each gated on the previous being verified exactly like
above (host tests + clippy, then cross-build + artifact check) before
moving on:

1. **Keymap/layers** — multi-layer binding table on top of the existing
   flat `[Keycode; N]` keymap in `pipeline::Matrix`, host-testable with no
   new hardware dependency.
2. **USB HID report framing** — wrap `BootKeyboardReport::as_bytes()` in
   the actual HID descriptor/endpoint submission shape; still host-
   simulatable against a mock USB stack before any real USB peripheral
   code.
3. **Board-supported C bring-up (clock/pin-mux init)** — reuse NXP
   MCUXpresso SDK board-support C (clock tree, IOCON/GPIO init) via a thin
   `cc`-crate-built static library linked into `kb-mcu`, since this is
   exactly the kind of boilerplate vendor SDKs already solve correctly and
   where "board-supported C where it makes sense" applies.
4. **ADC/kscan driver (Rust)** — real per-key analog sampling, feeding
   `kb-core`'s existing `KeyLut`/`Matrix` pipeline. This is the first
   module that needs the real device present for anything beyond a
   loopback/mock test, and is intentionally last before bring-up.
5. **USB device stack bring-up** — on Rita, once the keyboard is
   physically available again.
