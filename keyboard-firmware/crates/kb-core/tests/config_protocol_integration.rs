//! Offline integration proof for the configuration/remapping/persistence
//! vertical slice: accepted companion configuration requests must
//! actually reach the real `ProfileBank` + `Device`/`Matrix` path and
//! be observable through the resulting keyboard reports, a
//! save/reload round-trip must survive a simulated reboot over the
//! simulated storage, invalid requests must be rejected with no
//! partial state change, and damaged/interrupted saves must leave the
//! device on safe, explicit behavior rather than corrupting state.
//!
//! Everything here is offline: `ProfileBank` is backed by
//! `storage::MockFlash` (the existing simulated storage), `Device` by
//! the synthetic-configuration-descriptor fixture convention shared
//! with `tests/usb_enumeration.rs`/`tests/device_harness.rs`, and the
//! companion envelope is the live-confirmed report-ID-3 framing only
//! (see `config_protocol`'s module doc: command bytes are this
//! project's own synthetic `0x80+` space, not the real candidate
//! dispatch table).

use kb_core::config_protocol::{command, dispatch_config_report, ConfigError};
use kb_core::consumer::FixedConsumerSink;
use kb_core::hid::{NkroSink, NKRO_FRAME_LEN};
use kb_core::keycode::Keycode;
use kb_core::keymap::{Binding, Keymap};
use kb_core::pipeline::Matrix;
use kb_core::profiles::ProfileBank;
use kb_core::usb_control::ControlEndpoint;
use kb_core::usb_device::RAW_DEVICE_DESCRIPTOR;
use kb_core::{ActuationConfig, KeyLut};

// Synthetic, disclosed: same 41-byte fixture convention as
// tests/usb_enumeration.rs / tests/device_harness.rs -- no confirmed
// real configuration descriptor capture exists.
const SYNTHETIC_CONFIGURATION_DESCRIPTOR: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];
const SYNTHETIC_HID_REPORT_DESCRIPTOR: [u8; 2] = [0x05, 0x01];

fn make_request(cmd: u8, payload: &[u8]) -> [u8; kb_core::companion::REPORT_BUFFER_LEN] {
    let mut buf = [0u8; kb_core::companion::REPORT_BUFFER_LEN];
    buf[0] = kb_core::companion::REPORT_ID;
    buf[1] = (payload.len() + 2) as u8;
    buf[2] = 0xF0;
    buf[3] = cmd;
    buf[4..4 + payload.len()].copy_from_slice(payload);
    buf
}

fn actuation_payload(key_index: u8, actuation_point: u16) -> [u8; 8] {
    let mut payload = [0u8; 8];
    payload[0] = key_index;
    payload[1..3].copy_from_slice(&actuation_point.to_le_bytes());
    // Release just below actuation so the config is valid
    // (release_point <= actuation_point is required).
    payload[3..5].copy_from_slice(&actuation_point.saturating_sub(100).to_le_bytes());
    // rapid_trigger false, rt_sensitivity 0: bytes 5..8 stay zero.
    payload
}

fn two_key_device() -> kb_core::device::Device<'static, 2, 3, 2> {
    let control = ControlEndpoint::new(
        &RAW_DEVICE_DESCRIPTOR,
        &SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        &SYNTHETIC_HID_REPORT_DESCRIPTOR,
    );
    let lut = KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).unwrap();
    let cfg = ActuationConfig { actuation_point: 2000, release_point: 1500, rapid_trigger: false, rt_sensitivity: 0 };
    let keymap = Keymap::<2, 2>::new([
        [Binding::Key(Keycode::A), Binding::Key(Keycode::B)],
        [Binding::Transparent, Binding::Transparent],
    ]);
    kb_core::device::Device::new(control, Matrix::<2, 3, 2>::new([lut, lut], [cfg, cfg], keymap))
}

fn status_of(response: [u8; kb_core::companion::REPORT_BUFFER_LEN]) -> u8 {
    response[4]
}

#[test]
fn profile_selection_remap_layers_and_actuation_all_reach_the_real_device_path() {
    let mut device = two_key_device();
    let mut profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::new_blank();

    // Baseline: key 1 at depth 2500 presses B through the real matrix.
    assert!(device.matrix().step(&[0, 2500]).is_pressed(Keycode::B));
    assert!(!device.matrix().step(&[0, 2500]).is_pressed(Keycode::A));

    // 1. Profile selection: move to profile 1, save defaults there.
    let resp = dispatch_config_report(&make_request(command::SELECT_PROFILE, &[1]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);
    assert_eq!(profiles.selected_profile(), 1);
    let resp = dispatch_config_report(&make_request(command::SAVE_CURRENT_PROFILE, &[]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);

    // 2. Actuation update: lower key 0's actuation point to 400 so it
    //    presses at depth 500 -- observable through the matrix report.
    let resp = dispatch_config_report(&make_request(command::SET_ACTUATION, &actuation_payload(0, 400)), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);
    assert!(
        device.matrix().step(&[500, 0]).is_pressed(Keycode::A),
        "lowered actuation point must reach the real matrix"
    );

    // 3. Remap: (a) put a consumer binding on key 0's layer-1 slot, and
    //    (b) make key 1 a LayerHold(1) so holding it shadows key 0 onto
    //    layer 1 -- both through the wire protocol.
    let [lo, hi] = kb_core::consumer::usage::VOLUME_INCREMENT.to_le_bytes();
    let resp = dispatch_config_report(&make_request(command::SET_BINDING, &[1, 0, 1, lo, hi]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);
    let resp = dispatch_config_report(&make_request(command::SET_BINDING, &[0, 1, 3, 1, 0]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);

    // Hold key 1 (layer switch) and press key 0: key 0 must deliver its
    // layer-1 consumer usage instead of the base-layer A -- observable
    // on both report streams.
    let mut kbd = RecordingSink::default();
    let mut cons = FixedConsumerSink::<8>::new();
    let outcome = device.matrix().step_and_submit_all(&[2500, 2500], &mut kbd, &mut cons);
    assert!(!outcome.keyboard.is_pressed(Keycode::A), "with layer 1 held, key 0 must be remapped away from A");
    let frame = outcome.consumer.frame();
    assert!(
        frame[1..3] == kb_core::consumer::usage::VOLUME_INCREMENT.to_le_bytes(),
        "key 0 under layer 1 must deliver the consumer usage, got frame {frame:02x?}"
    );
    // Releasing the layer key restores the base layer.
    assert!(device.matrix().step(&[500, 0]).is_pressed(Keycode::A));
}

#[test]
fn durable_round_trip_survives_reboot_over_simulated_storage() {
    let mut device = two_key_device();
    let mut profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::new_blank();

    // Configure: select profile 1, lower key 0 actuation, remap key 1
    // from B to A on the base layer, then save.
    dispatch_config_report(&make_request(command::SELECT_PROFILE, &[1]), &mut device, &mut profiles).unwrap();
    dispatch_config_report(&make_request(command::SET_ACTUATION, &actuation_payload(0, 400)), &mut device, &mut profiles).unwrap();
    let a_byte = Keycode::A.0;
    dispatch_config_report(&make_request(command::SET_BINDING, &[0, 1, 0, a_byte, 0]), &mut device, &mut profiles).unwrap();
    let resp = dispatch_config_report(&make_request(command::SAVE_CURRENT_PROFILE, &[]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), 0);

    // Simulated reboot: a brand-new ProfileBank reconstructed purely
    // from the on-"flash" bytes, plus a brand-new default device.
    let (profile_sectors, selected_sectors) = profiles.into_parts();
    let rebooted_profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::from_flash(profile_sectors, selected_sectors);
    let mut rebooted_device = two_key_device();

    // Boot-time load uses load_selected_or_defaults with the firmware's
    // documented factory defaults -- here, the persisted profile must
    // win, so used_default must be false.
    let defaults = rebooted_device.matrix().persistent_settings();
    let defaults = ((*defaults.0), (*defaults.1));
    let (configs, layers, used_default) = rebooted_profiles.load_selected_or_defaults(defaults);
    assert!(!used_default, "the saved profile must decode; defaults must not substitute for it");
    assert!(
        rebooted_device.matrix().apply_settings(&configs, &layers),
        "stored data must be fully valid"
    );
    assert_eq!(configs[0].actuation_point, 400, "lowered actuation point must round-trip");
    assert_eq!(layers[0][1], Binding::Key(Keycode::A), "remapped binding must round-trip");

    // And the observable behavior matches the pre-reboot behavior.
    assert!(
        rebooted_device.matrix().step(&[500, 0]).is_pressed(Keycode::A),
        "key 0 must still press at depth 500 after reboot"
    );
    assert!(
        rebooted_device.matrix().step(&[0, 2500]).is_pressed(Keycode::A),
        "key 1 must still deliver the remapped A after reboot"
    );
    assert!(!rebooted_device.matrix().step(&[0, 2500]).is_pressed(Keycode::B));
}

#[test]
fn damaged_saved_profile_falls_back_to_explicit_defaults_not_garbage() {
    let mut device = two_key_device();
    let mut profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::new_blank();

    dispatch_config_report(&make_request(command::SET_ACTUATION, &actuation_payload(0, 400)), &mut device, &mut profiles).unwrap();
    dispatch_config_report(&make_request(command::SAVE_CURRENT_PROFILE, &[]), &mut device, &mut profiles).unwrap();

    // Damage: flip one bit inside the already-programmed active sector,
    // then rebuild the bank purely from the damaged bytes. A CRC
    // mismatch must reject the record rather than half-apply it.
    let (mut profile_sectors, selected_sectors) = profiles.into_parts();
    // Find which sector currently decodes as valid data (the active one).
    let store = kb_core::storage::Store::<64, 2, 2>::from_flash(profile_sectors[0]);
    let active = store.active_sector().unwrap_or(0);
    profile_sectors[0][active].corrupt_bit(6, 1);
    let mut damaged = ProfileBank::<64, 2, 2, 2>::from_flash(profile_sectors, selected_sectors);

    let mut rebooted_device = two_key_device();
    let defaults = rebooted_device.matrix().persistent_settings();
    let defaults = ((*defaults.0), (*defaults.1));
    let (configs, _layers, used_default) = damaged.load_selected_or_defaults(defaults);
    assert!(
        used_default,
        "a CRC-broken record must not decode as genuine data"
    );
    assert_eq!(
        configs[0].actuation_point, 2000,
        "the safe default, not the damaged 400, must apply"
    );

    // The protocol-level reload of the same damaged slot is rejected
    // explicitly (not silently substituted) per config_protocol's
    // NothingSavedToReload contract.
    let resp =
        dispatch_config_report(&make_request(command::RELOAD_SELECTED_PROFILE, &[]), &mut rebooted_device, &mut damaged)
            .unwrap();
    assert_eq!(status_of(resp), ConfigError::NothingSavedToReload.status_code());
}

#[test]
fn interrupted_save_leaves_the_previous_good_record_intact() {
    let mut profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::new_blank();

    let cfg = ActuationConfig { actuation_point: 2000, release_point: 1500, rapid_trigger: false, rt_sensitivity: 0 };
    let cfgs = [cfg, cfg];
    let layers = [
        [Binding::Key(Keycode::A), Binding::Key(Keycode::B)],
        [Binding::Transparent, Binding::Transparent],
    ];

    // A good save, then an interrupted save of a different payload: only
    // 3 of the record's bytes land, modeling power loss mid-program.
    assert!(profiles.save_profile(0, &cfgs, &layers));
    let mut changed = layers;
    changed[0][1] = Binding::NoOp;
    let interrupted = profiles.save_profile_simulating_power_loss(0, &cfgs, &changed, 3);
    assert!(interrupted);

    // The interrupted write must not have replaced the good record:
    // a fresh bank from the same bytes still decodes the original.
    let (profile_sectors, selected_sectors) = profiles.into_parts();
    let mut rebooted = ProfileBank::<64, 2, 2, 2>::from_flash(profile_sectors, selected_sectors);
    let defaults = ([cfgs, [cfg, cfg]][0], layers);
    let (_loaded_configs, loaded_layers, used_default) = rebooted.load_selected_or_defaults(defaults);
    assert!(!used_default);
    assert_eq!(
        loaded_layers[0][1], Binding::Key(Keycode::B),
        "the interrupted save must not have replaced the good record"
    );

    // And through the wire protocol, reload still succeeds with the old data.
    let mut device = two_key_device();
    let resp =
        dispatch_config_report(&make_request(command::RELOAD_SELECTED_PROFILE, &[]), &mut device, &mut rebooted).unwrap();
    assert_eq!(status_of(resp), 0);
    assert!(
        device.matrix().step(&[2500, 2500]).is_pressed(Keycode::B),
        "the pre-interruption record must still be live"
    );
}

#[test]
fn invalid_or_unsupported_requests_change_nothing() {
    let mut device = two_key_device();
    let mut profiles: ProfileBank<64, 2, 2, 2> = ProfileBank::new_blank();

    // Baseline snapshot of everything the request could touch.
    let baseline = device.matrix().persistent_settings();
    let baseline = ((*baseline.0), (*baseline.1));
    let selected_before = profiles.selected_profile();

    // A) real candidate-table command byte: must be refused outright.
    let resp = dispatch_config_report(&make_request(0x09, &[]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::UnsupportedCommand { command: 0x09 }.status_code());

    // B) wrong payload length.
    let resp = dispatch_config_report(&make_request(command::SELECT_PROFILE, &[1, 2]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::WrongPayloadLength { expected: 1, actual: 2 }.status_code());

    // C) out-of-range key index.
    let resp = dispatch_config_report(&make_request(command::SET_ACTUATION, &actuation_payload(9, 400)), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::KeyIndexOutOfRange.status_code());

    // D) out-of-range profile index.
    let resp = dispatch_config_report(&make_request(command::SELECT_PROFILE, &[7]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::ProfileIndexOutOfRange.status_code());

    // E) invalid actuation config (release above actuation).
    let mut bad = actuation_payload(0, 400);
    bad[3..5].copy_from_slice(&3000u16.to_le_bytes());
    let resp = dispatch_config_report(&make_request(command::SET_ACTUATION, &bad), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::InvalidActuationConfig.status_code());

    // F) malformed binding (layer-hold to a nonexistent layer 5).
    let resp = dispatch_config_report(&make_request(command::SET_BINDING, &[0, 0, 3, 5, 0]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::MalformedBinding.status_code());

    // G) reload with nothing saved.
    let resp = dispatch_config_report(&make_request(command::RELOAD_SELECTED_PROFILE, &[]), &mut device, &mut profiles).unwrap();
    assert_eq!(status_of(resp), ConfigError::NothingSavedToReload.status_code());

    // Nothing above may have changed any state.
    let after = device.matrix().persistent_settings();
    assert_eq!((*after.0), baseline.0, "actuation configs must be untouched by every rejected request");
    assert_eq!((*after.1), baseline.1, "bindings must be untouched by every rejected request");
    assert_eq!(profiles.selected_profile(), selected_before);
    assert_eq!(
        profiles.load_selected(),
        None,
        "no rejected request may have persisted anything"
    );
}

#[derive(Default)]
struct RecordingSink {
    frames: Vec<[u8; NKRO_FRAME_LEN]>,
}

impl NkroSink for RecordingSink {
    fn submit(&mut self, frame: &[u8; NKRO_FRAME_LEN]) -> bool {
        self.frames.push(*frame);
        true
    }
}

