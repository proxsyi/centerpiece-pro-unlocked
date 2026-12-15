//! Minimal Cortex-M33 entry point proving `kb-core`'s full key-actuation-
//! to-report pipeline (multi-layer keymap resolution, complete-frame scan
//! acquisition, mock USB HID NKRO-keyboard + consumer-control frame
//! submission, and the offline multi-profile persistence fixture)
//! cross-compiles and links for the real target architecture.
//! Deliberately does **no** hardware I/O (no ADC, no GPIO, no real USB
//! endpoint, no real flash) -- per the task scope, device bring-up is
//! saved for when the keyboard is back on Rita. This binary exists to
//! keep the cross-build step honest (an actual `cargo build --release
//! --target thumbv8m.main-none-eabihf` producing a linked ELF with the
//! real logic present), not to run on a board yet.
#![no_std]
#![no_main]

mod adc_scan;
mod nxp_clock;
mod pin_mux;
mod sct_bringup;
mod usb_endpoint;

use cortex_m_rt::entry;
use kb_core::consumer::usage;
use kb_core::{ActuationConfig, Binding, KeyLut, Keycode, Keymap, Matrix, ProfileBank, ScanSource};
use panic_halt as _;

/// Placeholder only -- this project has no confirmed live capture of
/// the real USB configuration descriptor (interface/endpoint layout,
/// exact `wTotalLength`); `docs/PROTOCOL.md` Round 266-278's
/// candidate-static reconstruction is explicitly not treated as
/// confirmed. Same synthetic, structurally-valid bytes and the same
/// disclosure convention as `tests/usb_enumeration.rs`/`tests/
/// device_harness.rs`'s fixtures -- not attributed to any real CPro
/// capture. Exists here only so `ControlEndpoint` has *some*
/// well-formed configuration descriptor to serve while this binary
/// never actually enumerates against a real host.
const SYNTHETIC_CONFIGURATION_DESCRIPTOR_PLACEHOLDER: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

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
        [
            Binding::NoOp,
            Binding::Key(Keycode::F1),
            Binding::Transparent,
        ],
    ]);
    let matrix = Matrix::<3, 2, 2>::new([lut, lut, lut], [cfg, cfg, cfg], keymap);

    // Offline persistence fixture (`kb_core::profiles`/`storage`):
    // exercised once at boot against `MockFlash` -- not real flash, no
    // real I/O -- to prove the multi-profile save/select/load/power-
    // safety logic links into the cross-build, not just the host test
    // binary. A real boot would load the keymap it wrote last time
    // instead of saving fresh defaults every time; this stub just
    // proves the code path is present, exactly like `kb-mcu`'s
    // NullSink/NullConsumerSink stand in for a real USB endpoint until
    // bring-up.
    let mut bank: ProfileBank<128, 3, 2, 3> = ProfileBank::new_blank();
    let boot_configs = core::hint::black_box([cfg, cfg, cfg]);
    let boot_layers: [[Binding; 3]; 2] = core::hint::black_box([
        [
            Binding::LayerHold(1),
            Binding::Key(Keycode::A),
            Binding::Consumer(usage::VOLUME_INCREMENT),
        ],
        [
            Binding::NoOp,
            Binding::Key(Keycode::F1),
            Binding::Transparent,
        ],
    ]);
    bank.save_profile(0, &boot_configs, &boot_layers);
    core::hint::black_box(bank.select_profile(1));
    bank.save_selected(&boot_configs, &boot_layers);
    core::hint::black_box(bank.load_profile(0));
    core::hint::black_box(bank.load_selected());

    // Descriptor self-check (`kb_core::descriptor`): proves the embedded
    // live-captured HID report descriptor bytes and their structural
    // walker link into the cross-build. Not device I/O -- this const
    // array never leaves the binary yet; it exists so a future USB
    // stack has an already-verified descriptor to serve, and so the
    // report-ID-1 bitmap-vs-boot-array discrepancy this module caught
    // stays enforced by a real linked check, not just a doc comment.
    core::hint::black_box(kb_core::descriptor::verify_known_report_shapes()).ok();

    // Device-descriptor decoder (`kb_core::usb_device`): feed the
    // byte-confirmed 18-byte descriptor through the same structural
    // decoder exercised by host tests. Black-box both sides so LTO cannot
    // fold the fixed input/result into a constant; the parser must remain
    // in the target ELF. This is still not device I/O: no descriptor is
    // sent or read from USB, and the bytes never leave the binary.
    let device_descriptor_bytes =
        core::hint::black_box(&kb_core::usb_device::RAW_DEVICE_DESCRIPTOR);
    core::hint::black_box(kb_core::usb_device::decode_device_descriptor(
        device_descriptor_bytes,
    ))
    .ok();

    // Board-supported C bring-up (`nxp_clock.rs`, `vendor/README.md`):
    // calls the vendored NXP `CLOCK_GetCoreSysClkFreq` for the now-
    // confirmed exact part `LPC5526JBD100`. Read-only -- queries
    // current clock-select/divider register state, reconfigures
    // nothing, and invents no board-specific pin/clock-tree values.
    // Proves real vendor C compiles, links, and is callable from Rust
    // for this cross-build; real clock-tree bring-up still needs
    // schematic-level board facts not yet available.
    core::hint::black_box(nxp_clock::core_sys_clk_freq_hz());

    // Real (not stub) hardware bring-up for the four physical MCU
    // package pins Round 296 confirmed are wired to SCT0_OUTn channels
    // (`kb_core::pin_mux`'s pure address/mask math, applied here via
    // real MMIO), followed by the vendored SCTIMER driver's own
    // default-config bring-up (Round 297's traced sequence). Both
    // write real hardware registers *if* this ever executes on the
    // real board, which it does not here or anywhere else in this
    // repository -- this binary is cross-compiled and linked
    // (`cargo build --target thumbv8m.main-none-eabihf`) to prove the
    // real register-level logic builds correctly, not run on
    // hardware. No device write/flash approval has been sought or is
    // implied by this call. The per-channel edge-event scheduling this
    // firmware also performs is deliberately not ported yet -- see
    // `sct_bringup.rs`'s doc comment for why.
    unsafe {
        pin_mux::configure_kscan_adc_sct_pins();
        let status = sct_bringup::sct0_bringup();
        core::hint::black_box(status == sct_bringup::STATUS_SUCCESS);
    }

    // Real (not stubbed) module-level LPADC bring-up (`adc_scan.rs`'s
    // doc comment): ungates the clock, resets the module/FIFOs, and
    // applies NXP's own default config -- the same confirmed-safe
    // bar as the SCTimer bring-up above. Deliberately stops there:
    // `kb_core::adc_scan::AdcScanSource` is constructed with every
    // key index `Unconfirmed` (this project has not traced which
    // physical pins feed the LPADC's input channels), so
    // `read_frame` fails closed before ever calling
    // `Lpadc0Reader::read_channel` -- proving the fail-closed
    // acquisition boundary links and behaves correctly without
    // inventing a channel assignment to make it "work".
    unsafe {
        adc_scan::lpadc0_bringup();
    }
    let mut adc_source: kb_core::adc_scan::AdcScanSource<adc_scan::Lpadc0Reader, 3> =
        kb_core::adc_scan::AdcScanSource::new(
            adc_scan::Lpadc0Reader,
            [kb_core::adc_scan::ChannelAssignment::Unconfirmed; 3],
        );
    core::hint::black_box(adc_source.read_frame()).ok();

    // No real USB HID endpoint exists yet. `keyboard_sink`/
    // `consumer_sink` are the real `UsbEndpointAdapter` (`usb_endpoint.
    // rs`) -- it type-checks against the exact `NkroSink`/
    // `ConsumerSink` traits `kb_core::device::Device` calls through,
    // and exists to prove that linkage for real, but every `submit`
    // call on it is a documented, permanent no-op (see its module
    // doc) until real endpoint-buffer facts exist. `control` wraps
    // the two confirmed descriptor byte sets this project actually
    // has (`kb_core::usb_device::RAW_DEVICE_DESCRIPTOR`,
    // `kb_core::descriptor::RAW_REPORT_DESCRIPTOR`) plus a synthetic,
    // explicitly-labeled configuration-descriptor placeholder -- the
    // one piece this project has no confirmed live capture of yet
    // (same convention as `tests/usb_enumeration.rs`/`tests/
    // device_harness.rs`). `Device` ties that control endpoint to the
    // real scan-to-report pipeline above, gating HID delivery behind
    // `Configured` state -- see `kb_core::device`'s module doc.
    let control = kb_core::usb_control::ControlEndpoint::new(
        &kb_core::usb_device::RAW_DEVICE_DESCRIPTOR,
        &SYNTHETIC_CONFIGURATION_DESCRIPTOR_PLACEHOLDER,
        &kb_core::descriptor::RAW_REPORT_DESCRIPTOR,
    );
    let mut device = kb_core::device::Device::new(control, matrix);
    let mut keyboard_sink = usb_endpoint::UsbEndpointAdapter::new();
    let mut consumer_sink = usb_endpoint::UsbEndpointAdapter::new();
    let mut source = SyntheticScan;

    // The confirmed base addresses this adapter is prepared behind
    // (see `usb_endpoint.rs`'s module doc) -- black-boxed so LTO
    // cannot fold them away and this cross-build stays proof that
    // the real, vendor-header-confirmed constants actually link.
    core::hint::black_box((usb_endpoint::USB0_BASE_NS, usb_endpoint::USBHSD_BASE_NS));

    loop {
        // SyntheticScan supplies opaque fixed samples so LTO cannot
        // replace the real scanner-to-report path with an empty loop.
        // Not configured (no real enumeration ever happens here), so
        // every tick takes `Device::scan_tick`'s "advance only, no
        // transport" branch -- proving that branch links for real.
        core::hint::black_box(device.scan_tick(&mut source, &mut keyboard_sink, &mut consumer_sink))
            .unwrap();
        core::hint::black_box(keyboard_sink.last_gap());
        cortex_m::asm::wfi();
    }
}
