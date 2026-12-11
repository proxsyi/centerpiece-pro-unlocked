//! Minimal Cortex-M33 entry point proving `kb-core`'s key-actuation-to-
//! report pipeline (multi-layer keymap resolution plus mock USB HID
//! frame submission) cross-compiles and links for the real target
//! architecture. Deliberately does **no** hardware I/O (no ADC, no GPIO,
//! no real USB endpoint) -- per the task scope, device bring-up is saved
//! for when the keyboard is back on Rita. This binary exists to keep the
//! cross-build step honest (an actual `cargo build --release --target
//! thumbv8m.main-none-eabihf` producing a linked ELF with the real logic
//! present), not to run on a board yet.
#![no_std]
#![no_main]

use cortex_m_rt::entry;
use kb_core::hid::NullSink;
use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix};
use panic_halt as _;

#[entry]
fn main() -> ! {
    // Exercises the same public API `kb-core`'s host tests drive,
    // including the Fn-style momentary layer hold and HID frame
    // submission, so the linker has to actually pull in and fit the real
    // pipeline + keymap + framing code (not just compile an empty stub)
    // for this cross-build to count as verification of anything.
    let lut = KeyLut::<2>::new([0, 4095], [0, 4095]).unwrap();
    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let keymap = Keymap::<2, 2>::new([
        [Binding::LayerHold(1), Binding::Key(Keycode::A)],
        [Binding::NoOp, Binding::Key(Keycode::F1)],
    ]);
    let mut matrix = Matrix::<2, 2, 2>::new([lut, lut], [cfg, cfg], keymap);

    // No real USB HID endpoint exists yet -- `NullSink` discards every
    // frame. `step_and_submit` (change-detection + framing) still runs
    // for real every tick; only the final "hand the bytes to hardware"
    // step is a stand-in.
    let mut sink = NullSink;

    loop {
        // No real ADC sample source yet (no device to read from); feed
        // fixed values so the pipeline code path stays reachable,
        // wrapped in `black_box` so LTO can't prove the input/output are
        // compile-time-constant and fold the whole call away -- that
        // would silently turn this "prove kb-core links into the
        // cross-build" binary into an empty loop that proves nothing.
        let samples = core::hint::black_box([0u16, 0u16]);
        let (report, submitted) = matrix.step_and_submit(&samples, &mut sink);
        core::hint::black_box((report, submitted));
        cortex_m::asm::wfi();
    }
}
