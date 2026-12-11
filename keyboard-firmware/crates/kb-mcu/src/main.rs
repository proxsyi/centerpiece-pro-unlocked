//! Minimal Cortex-M33 entry point proving `kb-core`'s full key-actuation-
//! to-report pipeline (multi-layer keymap resolution, complete-frame scan
//! acquisition, and mock USB HID keyboard + consumer-control frame
//! submission) cross-compiles and links for the real target
//! architecture. Deliberately does **no** hardware I/O (no ADC, no GPIO,
//! no real USB endpoint) -- per the task scope, device bring-up is saved
//! for when the keyboard is back on Rita. This binary exists to keep the
//! cross-build step honest (an actual `cargo build --release --target
//! thumbv8m.main-none-eabihf` producing a linked ELF with the real logic
//! present), not to run on a board yet.
#![no_std]
#![no_main]

use cortex_m_rt::entry;
use kb_core::consumer::{usage, NullConsumerSink};
use kb_core::hid::NullSink;
use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix, ScanSource};
use panic_halt as _;

/// Link the same complete-frame scanner path without touching an ADC.
struct SyntheticScan;

impl ScanSource<3> for SyntheticScan {
    type Error = core::convert::Infallible;

    fn read_frame(&mut self) -> Result<[u16; 3], Self::Error> {
        Ok(core::hint::black_box([0, 0, 0]))
    }
}

#[entry]
fn main() -> ! {
    // Exercises the same public API `kb-core`'s host tests drive,
    // including the Fn-style momentary layer hold and both HID frame
    // submission paths (keyboard + consumer-control), so the linker has
    // to actually pull in and fit the real pipeline + keymap + framing
    // code (not just compile an empty stub) for this cross-build to
    // count as verification of anything.
    let lut = KeyLut::<2>::new([0, 4095], [0, 4095]).unwrap();
    let cfg = ActuationConfig {
        actuation_point: 1200,
        release_point: 900,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let keymap = Keymap::<3, 2>::new([
        [
            Binding::LayerHold(1),
            Binding::Key(Keycode::A),
            Binding::Consumer(usage::VOLUME_INCREMENT),
        ],
        [Binding::NoOp, Binding::Key(Keycode::F1), Binding::Transparent],
    ]);
    let mut matrix = Matrix::<3, 2, 2>::new([lut, lut, lut], [cfg, cfg, cfg], keymap);

    // No real USB HID endpoint exists yet -- both sinks discard every
    // frame. `step_and_submit_all` (change-detection + framing for both
    // report streams) still runs for real every tick; only the final
    // "hand the bytes to hardware" step is a stand-in.
    let mut keyboard_sink = NullSink;
    let mut consumer_sink = NullConsumerSink;
    let mut source = SyntheticScan;

    loop {
        // SyntheticScan supplies opaque fixed samples so LTO cannot
        // replace the real scanner-to-report path with an empty loop.
        core::hint::black_box(matrix.scan_and_submit_all(
            &mut source,
            &mut keyboard_sink,
            &mut consumer_sink,
        ))
        .unwrap();
        cortex_m::asm::wfi();
    }
}
