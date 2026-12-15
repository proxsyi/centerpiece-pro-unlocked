//! Offline configuration/remapping/persistence companion protocol.
//!
//! This is the one piece the milestone asked for: a wire-level way for
//! a companion app to select a profile, change a key's actuation
//! curve or binding, and persist or reload those changes, that
//! actually drives the real [`crate::device::Device`] +
//! [`crate::profiles::ProfileBank`] (no parallel mock model) -- and
//! whose effect is only ever provable through the resulting keyboard/
//! media HID reports, the same way a real companion app's user would
//! experience it.
//!
//! **What is reused because it is evidence-backed, and what is not.**
//! The 64-byte request/response envelope (report ID 3 in / report ID 4
//! out, length byte, marker byte, echoed command byte) is the one part
//! of the real candidate companion protocol with live confirmation
//! behind it (`docs/PROTOCOL.md` §1's 2026-12-01 Ping/Version capture;
//! see `crate::companion`'s module doc). This module reuses that exact
//! envelope via [`crate::companion::decode_report_buffer`] and
//! [`crate::companion::build_response`].
//!
//! The **command byte values** below are deliberately *not* reused
//! from the real device's candidate dispatch table (`docs/PROTOCOL.md`
//! §3, commands `0x00`..`0x25`). That table is candidate-static only
//! -- even its two cases with the deepest corroboration (GET/SET
//! actuation, §"Cases with deeper, corroborated analysis") are not
//! live-confirmed wire formats, and `docs/PROTOCOL.md` explicitly
//! warns "no case ... can be called side-effect-free or certified
//! safe to send to a device." Reusing those byte values here would
//! misrepresent this project's own, independently-designed offline
//! configuration surface as if it replicated that unconfirmed table.
//! Instead every command byte in [`command`] is `>= 0x80`, strictly
//! above the real table's documented `0x00..=0x25` range, so a sent
//! byte can never be mistaken for (or collide with) a real command --
//! and this module's very existence is itself the disclosure: a
//! project-defined protocol, synthetic by construction, never sent to
//! any device (`kb-mcu` does not call into this module; see
//! `BUILD-LOG.md`).
//!
//! **What "evidence-backed subset" means for the commands actually
//! implemented.** Rather than reconstruct the real device's unproven
//! per-key settings table (68 logical slots, unconfirmed physical
//! mapping, `docs/PROTOCOL.md` §3's case 9/10 discussion), every
//! command below addresses a key by the same flat `0..N` physical-key
//! index this crate's own `Matrix<N, C, L>` already uses everywhere
//! else (`pipeline.rs`) -- there is no invented "logical slot" layer
//! and no claim about the real device's indexing.

use crate::actuation::ActuationConfig;
use crate::companion::{self, CommandError, CompanionRequest, REPORT_BUFFER_LEN};
use crate::device::Device;
use crate::keycode::Keycode;
use crate::keymap::Binding;
use crate::profiles::ProfileBank;

/// This project's own synthetic command-ID space (see module doc).
pub mod command {
    pub const SELECT_PROFILE: u8 = 0x80;
    pub const SET_ACTUATION: u8 = 0x81;
    pub const SET_BINDING: u8 = 0x82;
    pub const SAVE_CURRENT_PROFILE: u8 = 0x83;
    pub const RELOAD_SELECTED_PROFILE: u8 = 0x84;
}

/// `key_index(1) + actuation_point(2 LE) + release_point(2 LE) +
/// flags(1, bit0 = rapid_trigger) + rt_sensitivity(2 LE)`. This wire
/// shape happens to resemble `storage::CONFIG_RECORD_LEN`'s on-flash
/// layout, but is defined independently here -- a transport format and
/// a persistence-at-rest format are different concerns that should not
/// be silently coupled, even when, as here, they agree on byte count.
const SET_ACTUATION_PAYLOAD_LEN: usize = 8;
/// `layer(1) + key_index(1) + tag(1) + data(2 LE)`.
const SET_BINDING_PAYLOAD_LEN: usize = 5;

/// A decoded, not-yet-applied configuration request.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConfigCommand {
    SelectProfile { index: u8 },
    SetActuation { key_index: u8, config: ActuationConfig },
    /// `raw_binding` is intentionally not yet resolved to a
    /// [`Binding`] -- resolving `LayerHold`/`LayerToggle` needs the
    /// keymap's layer count `L`, which this decode step (generic only
    /// over nothing) does not have. [`resolve_raw_binding`] finishes
    /// the job once `L` is known.
    SetBinding { layer: u8, key_index: u8, raw_binding: RawBinding },
    SaveCurrentProfile,
    ReloadSelectedProfile,
}

/// The not-yet-layer-checked wire form of a [`Binding`]; see
/// [`ConfigCommand::SetBinding`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct RawBinding {
    tag: u8,
    data: u16,
}

/// Resolve a [`RawBinding`] into a real [`Binding`], given the
/// keymap's actual layer count `layer_count` -- independent encoding
/// from `storage::decode_binding`'s on-flash tag scheme (see this
/// module's doc comment on not coupling transport and persistence
/// formats), though both happen to use the same small tag numbering
/// for the same six cases.
fn resolve_raw_binding(raw: RawBinding, layer_count: usize) -> Option<Binding> {
    match raw.tag {
        0 => Some(Binding::Key(Keycode(u8::try_from(raw.data).ok()?))),
        1 => Some(Binding::Consumer(raw.data)),
        2 if raw.data == 0 => Some(Binding::Transparent),
        3 if raw.data > 0 && usize::from(raw.data) < layer_count => {
            Some(Binding::LayerHold(u8::try_from(raw.data).ok()?))
        }
        4 if raw.data > 0 && usize::from(raw.data) < layer_count => {
            Some(Binding::LayerToggle(u8::try_from(raw.data).ok()?))
        }
        5 if raw.data == 0 => Some(Binding::NoOp),
        _ => None,
    }
}

/// Why a request was rejected -- either framing-level (never reached
/// an apply attempt) or apply-level (framing was fine, the requested
/// change itself was rejected). Every variant carries a distinct
/// wire status code via [`ConfigError::status_code`] so a companion
/// app can tell these apart without guessing.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConfigError {
    /// Not one of this module's own `command::*` bytes. In particular,
    /// every byte in the real device's `0x00..=0x25` candidate table
    /// lands here too -- this module never attempts to interpret them.
    UnsupportedCommand { command: u8 },
    WrongPayloadLength { expected: usize, actual: usize },
    MalformedBinding,
    ProfileIndexOutOfRange,
    KeyIndexOutOfRange,
    InvalidActuationConfig,
    /// [`ConfigCommand::ReloadSelectedProfile`] on a profile slot that
    /// has never been saved, or whose saved record no longer decodes
    /// (see `profiles::ProfileBank::load_selected`'s doc comment).
    /// Deliberately returned as an explicit rejection here rather than
    /// silently substituting a default -- a companion app asking to
    /// reload should learn there was nothing to reload, not be left
    /// guessing whether its own last save actually landed. Callers that
    /// want a default fallback instead should use
    /// `profiles::ProfileBank::load_selected_or_defaults` directly.
    NothingSavedToReload,
}

impl ConfigError {
    /// A stable one-byte status code for the wire response. `0` is
    /// reserved for success ([`dispatch_config_report`]'s `Ok` path)
    /// and is never returned here.
    pub const fn status_code(self) -> u8 {
        match self {
            ConfigError::UnsupportedCommand { .. } => 1,
            ConfigError::WrongPayloadLength { .. } => 2,
            ConfigError::MalformedBinding => 3,
            ConfigError::ProfileIndexOutOfRange => 4,
            ConfigError::KeyIndexOutOfRange => 5,
            ConfigError::InvalidActuationConfig => 6,
            ConfigError::NothingSavedToReload => 7,
        }
    }
}

/// Decode a command byte + payload into a [`ConfigCommand`]. Purely a
/// framing step: this never touches a [`Device`] or [`ProfileBank`],
/// and a successfully decoded command is not yet validated against
/// the live matrix dimensions (`N`/`L`) or config validity -- that
/// happens in [`apply_config_command`], which can reject a
/// successfully-decoded command too.
pub fn decode_config_command(command: u8, payload: &[u8]) -> Result<ConfigCommand, ConfigError> {
    match command {
        command::SELECT_PROFILE => {
            let [index] = *expect_len::<1>(payload)?;
            Ok(ConfigCommand::SelectProfile { index })
        }
        command::SET_ACTUATION => {
            let bytes = expect_len::<SET_ACTUATION_PAYLOAD_LEN>(payload)?;
            let key_index = bytes[0];
            let config = ActuationConfig {
                actuation_point: u16::from_le_bytes([bytes[1], bytes[2]]),
                release_point: u16::from_le_bytes([bytes[3], bytes[4]]),
                rapid_trigger: bytes[5] & 1 != 0,
                rt_sensitivity: u16::from_le_bytes([bytes[6], bytes[7]]),
            };
            Ok(ConfigCommand::SetActuation { key_index, config })
        }
        command::SET_BINDING => {
            let bytes = expect_len::<SET_BINDING_PAYLOAD_LEN>(payload)?;
            Ok(ConfigCommand::SetBinding {
                layer: bytes[0],
                key_index: bytes[1],
                raw_binding: RawBinding { tag: bytes[2], data: u16::from_le_bytes([bytes[3], bytes[4]]) },
            })
        }
        command::SAVE_CURRENT_PROFILE => {
            expect_len::<0>(payload)?;
            Ok(ConfigCommand::SaveCurrentProfile)
        }
        command::RELOAD_SELECTED_PROFILE => {
            expect_len::<0>(payload)?;
            Ok(ConfigCommand::ReloadSelectedProfile)
        }
        other => Err(ConfigError::UnsupportedCommand { command: other }),
    }
}

fn expect_len<const LEN: usize>(payload: &[u8]) -> Result<&[u8; LEN], ConfigError> {
    payload.try_into().map_err(|_| ConfigError::WrongPayloadLength { expected: LEN, actual: payload.len() })
}

/// Apply a decoded [`ConfigCommand`] to the real [`Device`] (for
/// profile selection and live key/report behavior, via its wrapped
/// `Matrix`) and [`ProfileBank`] (for persistence), rejecting the
/// whole request -- never a partial change -- on any validation
/// failure. This is the integration point the milestone asked for:
/// every accepted request here changes exactly what a subsequent
/// `Device::scan_tick` call will actually report.
pub fn apply_config_command<
    const SECTOR_LEN: usize,
    const N: usize,
    const C: usize,
    const L: usize,
    const PROFILES: usize,
>(
    cmd: ConfigCommand,
    device: &mut Device<'_, N, C, L>,
    profiles: &mut ProfileBank<SECTOR_LEN, N, L, PROFILES>,
) -> Result<(), ConfigError> {
    match cmd {
        ConfigCommand::SelectProfile { index } => {
            if profiles.select_profile(usize::from(index)) {
                Ok(())
            } else {
                Err(ConfigError::ProfileIndexOutOfRange)
            }
        }
        ConfigCommand::SetActuation { key_index, config } => {
            if !config.is_valid() {
                return Err(ConfigError::InvalidActuationConfig);
            }
            if device.matrix().set_actuation(usize::from(key_index), config) {
                Ok(())
            } else {
                Err(ConfigError::KeyIndexOutOfRange)
            }
        }
        ConfigCommand::SetBinding { layer, key_index, raw_binding } => {
            let binding = resolve_raw_binding(raw_binding, L).ok_or(ConfigError::MalformedBinding)?;
            if device.matrix().set_binding(usize::from(layer), usize::from(key_index), binding) {
                Ok(())
            } else {
                Err(ConfigError::KeyIndexOutOfRange)
            }
        }
        ConfigCommand::SaveCurrentProfile => {
            let (configs, layers) = device.matrix().persistent_settings();
            let (configs, layers) = (*configs, *layers);
            profiles.save_selected(&configs, &layers);
            Ok(())
        }
        ConfigCommand::ReloadSelectedProfile => match profiles.load_selected() {
            Some((configs, layers)) => {
                // `apply_settings` only fails if a stored config is
                // invalid, which cannot happen for data this module's
                // own `SaveCurrentProfile`/`SetActuation` path wrote --
                // every config reaching `ProfileBank::save_*` already
                // passed `is_valid()`. A foreign/corrupted record that
                // happens to still pass its checksum but decode to an
                // invalid config is exactly what `storage::decode_record`
                // itself already rejects at the checksum/semantic-
                // validation layer (`storage.rs`'s
                // `checksum_valid_noncanonical_profile_fields_are_rejected`
                // test) before `ProfileBank::load_selected` could ever
                // return it, so this branch is unreachable in practice,
                // not silently ignored.
                if device.matrix().apply_settings(&configs, &layers) {
                    Ok(())
                } else {
                    Err(ConfigError::InvalidActuationConfig)
                }
            }
            None => Err(ConfigError::NothingSavedToReload),
        },
    }
}

/// End-to-end: decode a raw 64-byte companion report buffer (the
/// live-confirmed envelope, via [`companion::decode_report_buffer`]),
/// decode and apply its command, and build a response buffer with a
/// one-byte status code (`0` = success, else [`ConfigError::
/// status_code`]). RPC-marker requests and framing errors are
/// rejected before ever reaching command decoding, exactly like
/// [`companion::dispatch_observed_command`]'s own contract.
pub fn dispatch_config_report<
    const SECTOR_LEN: usize,
    const N: usize,
    const C: usize,
    const L: usize,
    const PROFILES: usize,
>(
    buffer: &[u8],
    device: &mut Device<'_, N, C, L>,
    profiles: &mut ProfileBank<SECTOR_LEN, N, L, PROFILES>,
) -> Result<[u8; REPORT_BUFFER_LEN], CommandError> {
    let request = companion::decode_report_buffer(buffer).map_err(|_| CommandError::UnsupportedRequestKind)?;
    let (command, payload) = match request {
        CompanionRequest::Command { command, payload } => (command, payload),
        CompanionRequest::Rpc { .. } => return Err(CommandError::UnsupportedRequestKind),
    };

    let status = match decode_config_command(command, payload) {
        Err(err) => err.status_code(),
        Ok(cmd) => match apply_config_command(cmd, device, profiles) {
            Ok(()) => 0,
            Err(err) => err.status_code(),
        },
    };

    companion::build_response(command, &[status])
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::keymap::Keymap;
    use crate::lut::KeyLut;
    use crate::pipeline::Matrix;
    use crate::usb_control::ControlEndpoint;

    const DEVICE_DESCRIPTOR: [u8; 18] = [
        0x12, 0x01, 0x00, 0x02, 0xEF, 0x02, 0x01, 0x40, 0x1D, 0x36, 0x00, 0x02, 0x05, 0x03, 0x01, 0x02,
        0x03, 0x01,
    ];
    const CONFIGURATION_DESCRIPTOR: [u8; 9] = [9, 0x02, 9, 0, 1, 1, 0, 0x80, 50];
    const HID_REPORT_DESCRIPTOR: [u8; 4] = [0x05, 0x01, 0x09, 0x06];

    fn flat_lut() -> KeyLut<2> {
        KeyLut::new([0, 4000], [0, 4000]).unwrap()
    }

    fn normal_cfg(actuation_point: u16) -> ActuationConfig {
        ActuationConfig {
            actuation_point,
            release_point: actuation_point.saturating_sub(500),
            rapid_trigger: false,
            rt_sensitivity: 0,
        }
    }

    fn two_key_device() -> Device<'static, 2, 2, 1> {
        let control = ControlEndpoint::new(&DEVICE_DESCRIPTOR, &CONFIGURATION_DESCRIPTOR, &HID_REPORT_DESCRIPTOR);
        let matrix = Matrix::<2, 2, 1>::new(
            [flat_lut(), flat_lut()],
            [normal_cfg(2000), normal_cfg(2000)],
            Keymap::flat([Keycode::A, Keycode::B]),
        );
        Device::new(control, matrix)
    }

    fn make_request(command: u8, payload: &[u8]) -> [u8; companion::REPORT_BUFFER_LEN] {
        let mut buf = [0u8; companion::REPORT_BUFFER_LEN];
        buf[0] = companion::REPORT_ID;
        buf[1] = (payload.len() + 2) as u8;
        buf[2] = 0xF0;
        buf[3] = command;
        buf[4..4 + payload.len()].copy_from_slice(payload);
        buf
    }

    fn status_of(response: [u8; companion::REPORT_BUFFER_LEN]) -> u8 {
        response[4]
    }

    #[test]
    fn decode_rejects_real_candidate_table_bytes_and_wrong_lengths() {
        assert_eq!(
            decode_config_command(0x09, &[]),
            Err(ConfigError::UnsupportedCommand { command: 0x09 }),
            "a real candidate-table command byte must never be accepted here"
        );
        assert_eq!(
            decode_config_command(command::SELECT_PROFILE, &[1, 2]),
            Err(ConfigError::WrongPayloadLength { expected: 1, actual: 2 })
        );
    }

    #[test]
    fn set_actuation_through_the_report_changes_the_live_matrix_actuation_point() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        // At depth 500, key 0's default actuation point (2000) does
        // not press.
        assert!(!device.matrix().step(&[500, 0]).is_pressed(Keycode::A));

        // Lower key 0's actuation point to 400 via the wire protocol.
        let mut payload = [0u8; 8];
        payload[1..3].copy_from_slice(&400u16.to_le_bytes());
        let req = make_request(command::SET_ACTUATION, &payload);
        let resp = dispatch_config_report(&req, &mut device, &mut profiles).unwrap();
        assert_eq!(status_of(resp), 0, "a valid in-range actuation change must succeed");

        let report = device.matrix().step(&[500, 0]);
        assert!(report.is_pressed(Keycode::A), "the lowered actuation point must now press at depth 500");
    }

    #[test]
    fn set_binding_through_the_report_changes_the_next_keyboard_report() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        assert!(device.matrix().step(&[2500, 0]).is_pressed(Keycode::A));

        // Remap key 0 (layer 0) from A to the Consumer volume-increment
        // usage: tag 1 = Consumer, data = usage ID.
        let usage = crate::consumer::usage::VOLUME_INCREMENT;
        let [lo, hi] = usage.to_le_bytes();
        let req = make_request(command::SET_BINDING, &[0, 0, 1, lo, hi]);
        let resp = dispatch_config_report(&req, &mut device, &mut profiles).unwrap();
        assert_eq!(status_of(resp), 0);

        let report = device.matrix().step(&[2500, 0]);
        assert!(!report.is_pressed(Keycode::A), "key 0 must no longer resolve to A");
    }

    #[test]
    fn select_profile_out_of_range_is_rejected_and_leaves_selection_unchanged() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        let req = make_request(command::SELECT_PROFILE, &[9]);
        let resp = dispatch_config_report(&req, &mut device, &mut profiles).unwrap();
        assert_eq!(status_of(resp), ConfigError::ProfileIndexOutOfRange.status_code());
        assert_eq!(profiles.selected_profile(), 0, "a rejected select must not change the live selection");
    }

    #[test]
    fn invalid_actuation_config_is_rejected_without_changing_behavior() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        // release_point (3000) > actuation_point (400): invalid.
        let mut payload = [0u8; 8];
        payload[0] = 0; // key_index
        payload[1..3].copy_from_slice(&400u16.to_le_bytes());
        payload[3..5].copy_from_slice(&3000u16.to_le_bytes());
        let req = make_request(command::SET_ACTUATION, &payload);
        let resp = dispatch_config_report(&req, &mut device, &mut profiles).unwrap();
        assert_eq!(status_of(resp), ConfigError::InvalidActuationConfig.status_code());

        // Original (2000-actuation) behavior must be completely intact.
        assert!(!device.matrix().step(&[500, 0]).is_pressed(Keycode::A));
        assert!(device.matrix().step(&[2500, 0]).is_pressed(Keycode::A));
    }

    #[test]
    fn save_then_reload_round_trips_through_the_report_protocol() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        let mut payload = [0u8; 8];
        payload[1..3].copy_from_slice(&400u16.to_le_bytes());
        let req = make_request(command::SET_ACTUATION, &payload);
        assert_eq!(status_of(dispatch_config_report(&req, &mut device, &mut profiles).unwrap()), 0);
        let req = make_request(command::SAVE_CURRENT_PROFILE, &[]);
        assert_eq!(status_of(dispatch_config_report(&req, &mut device, &mut profiles).unwrap()), 0);

        // A fresh device (simulating a reboot before reload) starts
        // back at the construction-time defaults.
        let mut rebooted = two_key_device();
        assert!(!rebooted.matrix().step(&[500, 0]).is_pressed(Keycode::A));

        let req = make_request(command::RELOAD_SELECTED_PROFILE, &[]);
        assert_eq!(status_of(dispatch_config_report(&req, &mut rebooted, &mut profiles).unwrap()), 0);
        assert!(
            rebooted.matrix().step(&[500, 0]).is_pressed(Keycode::A),
            "reload must pull the saved lowered actuation point back in"
        );
    }

    #[test]
    fn reload_with_nothing_saved_is_rejected_explicitly_not_silently_defaulted() {
        let mut device = two_key_device();
        let mut profiles: ProfileBank<64, 2, 1, 2> = ProfileBank::new_blank();

        let req = make_request(command::RELOAD_SELECTED_PROFILE, &[]);
        let resp = dispatch_config_report(&req, &mut device, &mut profiles).unwrap();
        assert_eq!(status_of(resp), ConfigError::NothingSavedToReload.status_code());
        // Behavior must be whatever it already was -- unchanged, not
        // quietly replaced by a fabricated default.
        assert!(!device.matrix().step(&[500, 0]).is_pressed(Keycode::A));
    }
}
