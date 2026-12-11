//! `kb-core`: the hardware-independent key-actuation-to-HID-report pipeline
//! for the CPro replacement keyboard firmware.
//!
//! This crate is original, clean-room code. It is *informed* by the
//! independently verified behavior map in `docs/HARDWARE-SOFTWARE-MAP.md`
//! (analog Hall-effect key sensing, a monotonic sensor-distance calibration
//! curve, per-key actuation/release points, optional rapid-trigger mode,
//! and a standard USB HID boot-protocol keyboard report) and by the public
//! USB HID Usage Tables specification. It contains no code derived from the
//! decompiled vendor pseudocode in `src/` and reuses no vendor binary
//! constants beyond publicly documented HID usage IDs. The multi-layer
//! keymap model (`keymap.rs`) is likewise a generic, widely-used design
//! (momentary layer-hold / toggle / transparent fallthrough), not a
//! reproduction of the vendor's unreconstructed ZMK-Studio-compatible
//! keymap protocol.
//!
//! `#![no_std]` with no heap allocation, so the exact same logic that is
//! unit- and simulation-tested on the host in `cargo test` is what gets
//! cross-compiled into the Cortex-M33 target by `kb-mcu` — there is no
//! separate "host model" that could drift from the embedded behavior.
#![cfg_attr(not(test), no_std)]
#![forbid(unsafe_code)]

pub mod actuation;
pub mod keycode;
pub mod keymap;
pub mod lut;
pub mod pipeline;
pub mod report;

pub use actuation::{ActuationConfig, KeyEvent, KeyState};
pub use keycode::Keycode;
pub use keymap::{Binding, Keymap};
pub use lut::KeyLut;
pub use pipeline::Matrix;
pub use report::BootKeyboardReport;
