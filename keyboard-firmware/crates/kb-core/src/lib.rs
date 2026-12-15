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
//! keymap protocol. `hid.rs`'s report framing uses the one live-confirmed
//! Report ID number for the boot keyboard report; the `HidSink` trait and
//! its mock implementations have no real USB peripheral code behind them
//! yet (see `BUILD-LOG.md` module 4). `nkro.rs`'s report shape (1
//! modifier byte + 1 reserved byte + a 104-bit keyboard-usage bitmap) is
//! not an assumption like the boot-protocol shape was -- it is decoded
//! byte-by-byte from the device's own live HID report descriptor
//! (`descriptor.rs`, `BUILD-LOG.md` module 10), which is the one real
//! shape of report ID 1 on this device.
//!
//! `#![no_std]` with no heap allocation, so the exact same logic that is
//! unit- and simulation-tested on the host in `cargo test` is what gets
//! cross-compiled into the Cortex-M33 target by `kb-mcu` — there is no
//! separate "host model" that could drift from the embedded behavior.
#![cfg_attr(not(test), no_std)]
#![forbid(unsafe_code)]

pub mod actuation;
pub mod adc_scan;
pub mod companion;
pub mod config_protocol;
pub mod consumer;
pub mod descriptor;
pub mod device;
pub mod hid;
pub mod keycode;
pub mod keymap;
pub mod lut;
pub mod nkro;
pub mod pin_mux;
pub mod pipeline;
pub mod profiles;
pub mod report;
pub mod scan;
pub mod storage;
pub mod usb_configuration;
pub mod usb_control;
pub mod usb_device;

pub use actuation::{ActuationConfig, KeyEvent, KeyState};
pub use consumer::{ConsumerReport, ConsumerSink};
pub use hid::{HidSink, NkroSink, KEYBOARD_FRAME_LEN, KEYBOARD_REPORT_ID, NKRO_FRAME_LEN};
pub use keycode::Keycode;
pub use keymap::{Binding, Keymap};
pub use lut::KeyLut;
pub use nkro::NkroKeyboardReport;
pub use pipeline::{KeyDiagnostic, Matrix, StepOutcome};
pub use profiles::{ActiveProfileStore, ProfileBank};
pub use report::BootKeyboardReport;
pub use scan::ScanSource;
pub use storage::{DecodeError, MockFlash, Store};
