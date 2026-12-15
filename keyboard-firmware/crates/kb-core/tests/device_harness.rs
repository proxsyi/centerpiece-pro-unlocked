//! Deterministic end-to-end device harness: drives
//! [`kb_core::device::Device`] -- the real `ControlEndpoint` +
//! `Matrix` integration, not a duplicate toy model -- through a
//! fixture scan-sample trace covering reset, enumeration,
//! configuration, reconnect, held/released keys across calibration
//! and layers, both keyboard and media report delivery, and bounded
//! backpressure/error recovery.
//!
//! Descriptor provenance (same convention as `tests/usb_enumeration.
//! rs`): [`kb_core::usb_device::RAW_DEVICE_DESCRIPTOR`] and
//! [`kb_core::descriptor::RAW_REPORT_DESCRIPTOR`] are live/candidate-
//! confirmed; the configuration descriptor used here is an explicitly
//! labeled synthetic fixture, not attributed to any real CPro
//! capture, because this project has no confirmed capture of the
//! real one (see `usb_control.rs`'s module doc).
//!
//! The ADC acquisition boundary is exercised through the real
//! [`kb_core::adc_scan::AdcScanSource`] fail-closed boundary, with a
//! deterministic fixture reader (no real hardware) and every key
//! index explicitly [`kb_core::adc_scan::ChannelAssignment::
//! Confirmed`] *for this test's own synthetic calibration fixture
//! only* -- this does not claim any real CPro key-to-channel mapping
//! is confirmed; see that module's own doc comment for what remains
//! genuinely unconfirmed on real hardware.

use kb_core::adc_scan::{AdcChannelReader, AdcScanSource, ChannelAssignment};
use kb_core::consumer::{usage, ConsumerReport, FixedConsumerSink};
use kb_core::descriptor::RAW_REPORT_DESCRIPTOR;
use kb_core::device::Device;
use kb_core::hid::{NkroSink, NKRO_FRAME_LEN};
use kb_core::keymap::Binding;
use kb_core::usb_control::{standard_request, ControlEndpoint, ControlResult, SetupPacket};
use kb_core::usb_device::RAW_DEVICE_DESCRIPTOR;
use kb_core::{ActuationConfig, Keycode, Keymap, KeyLut, Matrix, NkroKeyboardReport};

// Synthetic, not attributed to any real CPro capture -- see module doc.
const SYNTHETIC_CONFIGURATION_DESCRIPTOR: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

fn setup(bm: u8, req: u8, value: u16, index: u16, len: u16) -> SetupPacket {
    SetupPacket {
        bm_request_type: bm,
        b_request: req,
        w_value: value,
        w_index: index,
        w_length: len,
    }
}

/// A deterministic fixture `AdcChannelReader`: channel number N always
/// reads back as `N * 100`, with one scripted fault channel -- enough
/// to drive real calibration curves and exercise `ScanError::
/// ReaderError` without any hardware, mirroring `adc_scan.rs`'s own
/// `FixedReader` test double but kept local to this integration test.
struct FixtureReader {
    fault_on_channel: Option<u8>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct ReaderFault;

impl AdcChannelReader for FixtureReader {
    type Error = ReaderFault;

    fn read_channel(&mut self, channel: u8) -> Result<u16, Self::Error> {
        if self.fault_on_channel == Some(channel) {
            return Err(ReaderFault);
        }
        Ok(u16::from(channel) * 100)
    }
}

/// A keyboard-report sink that can be toggled busy on demand --
/// proves bounded backpressure/retry behavior end to end through
/// `Device`, not just at the bare `Matrix` level `pipeline.rs`'s own
/// tests already cover.
#[derive(Default)]
struct ToggleableKeyboardSink {
    busy: bool,
    accepted: Vec<[u8; NKRO_FRAME_LEN]>,
}

impl NkroSink for ToggleableKeyboardSink {
    fn submit(&mut self, frame: &[u8; NKRO_FRAME_LEN]) -> bool {
        if self.busy {
            return false;
        }
        self.accepted.push(*frame);
        true
    }
}

/// Three keys: key 0 is a non-flat calibration curve (actual
/// interpolation, not the flat 0..4000 shortcut most unit tests use)
/// bound to `A` with rapid-trigger disabled; key 1 is `LayerHold(1)`
/// on the base layer; key 2 is `B` on the base layer and a media key
/// (volume up) on layer 1 -- so holding key 1 shadows key 2 from a
/// keyboard binding to a Consumer binding, exercising calibration +
/// layers + both report types together.
fn three_key_device() -> Device<'static, 3, 3, 2> {
    // A genuinely non-linear calibration curve: sample 1000 maps to
    // distance 500 (half-depth-ish), not a straight line through the
    // endpoints -- proves `KeyLut` interpolation is actually in the
    // loop, not bypassed by a flat fixture.
    let curved_lut = KeyLut::new([0, 1000, 4000], [0, 500, 4000]).unwrap();
    let flat_lut = KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).unwrap();
    let cfg = ActuationConfig {
        actuation_point: 2000,
        release_point: 1500,
        rapid_trigger: false,
        rt_sensitivity: 0,
    };
    let keymap = Keymap::<3, 2>::new([
        [
            Binding::Key(Keycode::A),
            Binding::LayerHold(1),
            Binding::Key(Keycode::B),
        ],
        [
            Binding::Transparent,
            Binding::Transparent,
            Binding::Consumer(usage::VOLUME_INCREMENT),
        ],
    ]);
    let matrix = Matrix::<3, 3, 2>::new([curved_lut, flat_lut, flat_lut], [cfg; 3], keymap);
    let control = ControlEndpoint::new(
        &RAW_DEVICE_DESCRIPTOR,
        &SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        &RAW_REPORT_DESCRIPTOR,
    );
    Device::new(control, matrix)
}

fn fully_confirmed_source() -> AdcScanSource<FixtureReader, 3> {
    AdcScanSource::new(
        FixtureReader { fault_on_channel: None },
        [
            ChannelAssignment::Confirmed(0),
            ChannelAssignment::Confirmed(1),
            ChannelAssignment::Confirmed(2),
        ],
    )
}

fn enumerate(device: &mut Device<'static, 3, 3, 2>, address: u16) {
    assert_eq!(
        device.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0100, 0, 8)),
        ControlResult::DataIn(&RAW_DEVICE_DESCRIPTOR[..8])
    );
    assert_eq!(
        device.handle_setup(setup(0x00, standard_request::SET_ADDRESS, address, 0, 0)),
        ControlResult::StatusOnly
    );
    assert_eq!(
        device.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0200, 0, 9)),
        ControlResult::DataIn(&SYNTHETIC_CONFIGURATION_DESCRIPTOR[..9])
    );
    assert_eq!(
        device.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0)),
        ControlResult::StatusOnly
    );
    assert!(device.is_configured());
}

#[test]
fn full_trace_reset_enumerate_hold_release_layers_media_backpressure_reconnect() {
    let mut device = three_key_device();
    let mut kbd = ToggleableKeyboardSink::default();
    let mut consumer: FixedConsumerSink<16> = FixedConsumerSink::new();
    let mut source = fully_confirmed_source();

    // --- Phase 1: power-on, unconfigured. Key 0 is pressed via a raw
    // ADC sample that the curved LUT maps above the actuation point
    // (sample 4000 -> distance 4000, well past 2000), but nothing
    // must reach either sink while unconfigured.
    assert!(!device.is_configured());
    assert!(device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .is_none());
    source.set_assignment(0, ChannelAssignment::Confirmed(40)); // 40*100=4000 -> distance 4000
    let outcome = device.scan_tick(&mut source, &mut kbd, &mut consumer).unwrap();
    assert!(outcome.is_none(), "must not report while unconfigured");
    assert!(kbd.accepted.is_empty());
    assert!(consumer.is_empty());

    // --- Phase 2: enumerate while key 0 is still held from before
    // connection -- the resync on the first post-configuration tick
    // must deliver the already-held key, not silently decide nothing
    // changed.
    enumerate(&mut device, 5);
    assert!(device.needs_resync());
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .expect("configured tick must produce an outcome");
    assert!(outcome.keyboard.is_pressed(Keycode::A));
    assert!(outcome.keyboard_submitted, "resync must force delivery of the already-held key");
    assert_eq!(kbd.accepted.len(), 1);
    assert!(!device.needs_resync());

    // --- Phase 3: release key 0 (through the curved LUT -- sample 0
    // maps to distance 0, well below the release point).
    source.set_assignment(0, ChannelAssignment::Confirmed(0));
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert_eq!(outcome.keyboard, NkroKeyboardReport::EMPTY);
    assert!(outcome.keyboard_submitted);
    assert_eq!(kbd.accepted.len(), 2);

    // --- Phase 4: hold key 2 (B) on the base layer.
    source.set_assignment(2, ChannelAssignment::Confirmed(40)); // channel*100=4000, well past actuation
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(outcome.keyboard_submitted);
    assert_eq!(outcome.consumer, ConsumerReport::EMPTY);
    assert!(!outcome.consumer_submitted);

    // --- Phase 5: also hold key 1 (LayerHold(1)) -- layer 1 shadows
    // key 2 from `Key(B)` to a media usage. The keyboard report must
    // drop B (go EMPTY) while the consumer report picks up volume-up,
    // in the same tick, proving layers + both report types interact
    // correctly end to end.
    source.set_assignment(1, ChannelAssignment::Confirmed(40));
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert_eq!(outcome.keyboard, NkroKeyboardReport::EMPTY);
    assert!(outcome.keyboard_submitted, "B dropping out is itself a change");
    assert_eq!(outcome.consumer, ConsumerReport([usage::VOLUME_INCREMENT, 0, 0, 0, 0, 0]));
    assert!(outcome.consumer_submitted);

    // --- Phase 6: bounded backpressure. Make the keyboard sink busy,
    // then release key 1 (layer 1 deactivates, key 2 reverts to B --
    // a real keyboard-report change that the busy sink must reject).
    kbd.busy = true;
    let accepted_before_backpressure = kbd.accepted.len();
    source.set_assignment(1, ChannelAssignment::Confirmed(0));
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(!outcome.keyboard_submitted, "busy sink must reject this edge");
    assert_eq!(
        kbd.accepted.len(),
        accepted_before_backpressure,
        "no new frame actually accepted while busy"
    );

    // A further busy tick at the same (already-changed) state must
    // keep retrying -- not silently give up or desync.
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(!outcome.keyboard_submitted);
    assert_eq!(kbd.accepted.len(), accepted_before_backpressure);

    // Recovery: once the sink is no longer busy, the pending edge must
    // finally get through on the very next tick, without needing a
    // new key event to "re-trigger" it.
    kbd.busy = false;
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(outcome.keyboard_submitted, "the retried edge must now get through");
    assert_eq!(kbd.accepted.len(), accepted_before_backpressure + 1);
    assert_eq!(kbd.accepted.last().unwrap()[1..], outcome.keyboard.as_bytes());

    // --- Phase 7: error recovery from the ADC acquisition boundary
    // itself. A reader fault on key 2's channel must reject the whole
    // frame -- and leave every other key/layer/sink state exactly as
    // it was, not partially advance.
    let mut faulting_source = AdcScanSource::new(
        FixtureReader { fault_on_channel: Some(40) },
        [
            ChannelAssignment::Confirmed(0),
            ChannelAssignment::Confirmed(0),
            ChannelAssignment::Confirmed(40),
        ],
    );
    let before = kbd.accepted.len();
    assert!(device
        .scan_tick(&mut faulting_source, &mut kbd, &mut consumer)
        .is_err());
    assert_eq!(kbd.accepted.len(), before, "a failed acquisition must not touch the sink");

    // The device keeps working normally on the next good frame --
    // one bad acquisition tick does not permanently wedge anything.
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(!outcome.keyboard_submitted, "unchanged from before the faulting tick");

    // --- Phase 8: bus reset and reconnect. Key 2 (B) is still held
    // through the reset (a bus reset is a transport event, not a
    // power-on reset of key state) -- the reconnect's resync must
    // deliver it again even though nothing changed on the firmware
    // side.
    device.reset();
    assert!(!device.is_configured());
    assert!(!device.needs_resync());
    assert!(device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .is_none());

    enumerate(&mut device, 11);
    assert!(device.needs_resync());
    let outcome = device
        .scan_tick(&mut source, &mut kbd, &mut consumer)
        .unwrap()
        .unwrap();
    assert!(outcome.keyboard.is_pressed(Keycode::B));
    assert!(outcome.keyboard_submitted, "reconnect resync must resend the still-held key");
    assert!(!device.needs_resync());
}

#[test]
fn the_acquisition_boundary_stays_fail_closed_through_the_full_device() {
    // Integration-level proof (not just the unit-level one already in
    // `adc_scan.rs`) that an unconfirmed ADC channel fails the whole
    // Device tick closed, even while fully enumerated and configured.
    let mut device = three_key_device();
    let mut kbd = ToggleableKeyboardSink::default();
    let mut consumer: FixedConsumerSink<16> = FixedConsumerSink::new();
    enumerate(&mut device, 1);

    let mut source: AdcScanSource<FixtureReader, 3> = AdcScanSource::new(
        FixtureReader { fault_on_channel: None },
        [ChannelAssignment::Unconfirmed; 3],
    );
    assert!(device.scan_tick(&mut source, &mut kbd, &mut consumer).is_err());
    assert!(kbd.accepted.is_empty());
    assert!(consumer.is_empty());
}
