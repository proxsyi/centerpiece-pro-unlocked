//! Minimal Cortex-M33 entry point proving `kb-core`'s key-actuation-to-
//! report pipeline cross-compiles and links for the real target
//! architecture. Deliberately does **no** hardware I/O (no ADC, no GPIO,
//! no USB) -- per the task scope, device bring-up is saved for when the
//! keyboard is back on Rita. This binary exists to keep the cross-build
//! step honest (an actual `cargo build --release --target
//! thumbv8m.main-none-eabihf` producing a linked ELF), not to run on a
//! board yet.
#![no_std]
#![no_main]

use cortex_m_rt::entry;
use kb_core::{ActuationConfig, KeyLut, Keycode, Matrix};
use panic_halt as _;

#[entry]
fn main() -> ! {
    // Exercises the same public API `kb-core`'s host tests drive, so the
    // linker has to actually pull in and fit the real pipeline code (not
    // just compile an empty stub) for this cross-build to count as
    // verification of anything.
    let lut = KeyLut::<2>::new([0, 4095], [0, 4095]).unwrap();
    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let mut matrix = Matrix::<1, 2>::new([lut], [cfg], [Keycode::A]);

    loop {
        // No real ADC sample source yet (no device to read from); feed a
        // fixed value so the pipeline code path stays reachable, wrapped
        // in `black_box` so LTO can't prove the input/output are
        // compile-time-constant and fold the whole call away -- that
        // would silently turn this "prove kb-core links into the
        // cross-build" binary into an empty loop that proves nothing.
        let sample = core::hint::black_box([0u16]);
        let report = matrix.step(&sample);
        core::hint::black_box(report);
        cortex_m::asm::wfi();
    }
}
