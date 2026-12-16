//! The synthetic offline transport boundary this CLI talks to.
//!
//! [`Transport`] is the seam a real-USB backend would implement later
//! without the CLI command code in `main.rs` changing at all: it only
//! knows "send this companion report buffer, get a response buffer
//! back" and "advance one scan tick with these raw samples, see what
//! got delivered." [`SimTransport`] is the only implementation today
//! -- it drives the real [`kb_core::device::Device`] +
//! [`kb_core::profiles::ProfileBank`] + [`kb_core::config_protocol`]
//! path entirely in memory, with no real USB/hardware access. A
//! future `UsbTransport` implementing the same trait against a real
//! enumerated device is out of scope here (no device write, live USB
//! transfer, or hardware probing is performed by this crate) but
//! would not require touching `main.rs`'s command dispatch.
//!
//! Generic over the device shape's const dimensions (`KEYS`, `C`
//! calibration points, `L` layers, `PROFILES`, `SECTOR_LEN`) so the
//! exact same transport logic backs both `--layout demo` and
//! `--layout full` (see `shapes.rs`/`main.rs`'s `run_for_shape`) --
//! one monomorphization per shape, no duplicated logic.

use kb_core::companion::REPORT_BUFFER_LEN;
use kb_core::config_protocol;
use kb_core::consumer::NullConsumerSink;
use kb_core::descriptor::RAW_REPORT_DESCRIPTOR;
use kb_core::device::Device;
use kb_core::hid::NullNkroSink;
use kb_core::keycode::Keycode;
use kb_core::nkro::NkroKeyboardReport;
use kb_core::usb_control::{standard_request, ControlEndpoint, ControlResult, SetupPacket};
use kb_core::usb_device::RAW_DEVICE_DESCRIPTOR;
use kb_core::ConsumerReport;
use kb_core::Matrix;
use kb_core::ProfileBank;
use kb_core::{ActuationConfig, Binding, KeyLut};

/// Everything one `tick` produced, in a form the `replay` subcommand
/// can print without re-deriving the pipeline's own change-detection
/// or transport-gating logic.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct TickResult {
    pub keyboard: NkroKeyboardReport,
    pub keyboard_submitted: bool,
    pub consumer: ConsumerReport,
    pub consumer_submitted: bool,
    /// `false` while the (simulated) device has not yet completed
    /// enumeration -- [`SimTransport`] always enumerates eagerly at
    /// construction, so this stays `true` for every tick this CLI
    /// ever produces, but the field is real device/transport state,
    /// not a cosmetic flag, so a future transport that can genuinely
    /// be unconfigured has somewhere to report it truthfully.
    pub configured: bool,
}

/// One scripted tick's [`TickResult`] plus a per-key
/// [`kb_core::pipeline::KeyDiagnostic`] snapshot, from
/// [`Transport::tick_with_diagnostics`] -- used by the `calibrate`
/// subcommand to show per-key raw sample/calibrated depth/press-
/// release/rapid-trigger data, not just the resulting HID reports.
#[derive(Debug, Clone, Copy)]
pub struct DiagnosticTick<const KEYS: usize> {
    pub keys: [kb_core::pipeline::KeyDiagnostic; KEYS],
    pub result: TickResult,
}

/// The transport boundary -- see module doc. Generic only over the
/// key count, since that is all a report-level transport needs to
/// know about the device shape to exchange ticks/companion reports.
pub trait Transport<const KEYS: usize> {
    /// Send one companion configuration-protocol report buffer
    /// (`kb_core::companion`'s live-confirmed envelope over
    /// `kb_core::config_protocol`'s synthetic command space) and
    /// return the response buffer.
    fn send_config_report(&mut self, request: &[u8; REPORT_BUFFER_LEN]) -> [u8; REPORT_BUFFER_LEN];

    /// Advance one scan tick with the given raw per-key sample
    /// depths, returning whatever got (or didn't get) delivered.
    fn tick(&mut self, samples: &[u16; KEYS]) -> TickResult;

    /// Like [`Transport::tick`], but also returns a per-key
    /// diagnostic snapshot (raw sample, calibrated travel distance,
    /// press state, this tick's press/release event, and rapid-
    /// trigger mode) from the exact same tick -- see
    /// [`kb_core::pipeline::Matrix::step_and_submit_all_with_diagnostics`].
    /// This is a simulator-side instrumentation hook, not a claim
    /// about any real on-device diagnostic wire command: no such
    /// command is confirmed to exist on real CPro hardware, so this
    /// method is deliberately *not* wired through
    /// `kb_core::config_protocol`'s companion envelope the way
    /// `send_config_report` is. A future real-USB transport would
    /// need its own evidence-backed on-device readback mechanism to
    /// implement this meaningfully; today only [`SimTransport`]
    /// implements it, by reading the in-memory [`Matrix`] directly.
    fn tick_with_diagnostics(&mut self, samples: &[u16; KEYS]) -> DiagnosticTick<KEYS>;

    /// Simulate a USB bus reset followed immediately by a full
    /// reconnect/re-enumeration -- "unplug and replug a still-
    /// powered-on device," distinct from the `reboot` CLI subcommand
    /// (a full process restart/power cycle that reloads settings
    /// from the profile bank). Key/layer/calibration state is left
    /// untouched (a bus reset is a transport-level event, not a
    /// power-on reset of the keyboard's own settings -- see
    /// [`kb_core::device::Device::reset`]'s doc); only the device's
    /// USB configuration state is dropped and then immediately
    /// re-established, which is what makes the *next* tick's
    /// reconnect resync observable. Exercises the exact same
    /// `kb_core::device::Device::reset`/re-enumeration path
    /// `device_harness.rs` already proves at the `kb-core` unit
    /// level, now reachable from `kb-sim`'s own CLI.
    fn reset(&mut self);
}

fn setup(bm: u8, req: u8, value: u16, index: u16, len: u16) -> SetupPacket {
    SetupPacket { bm_request_type: bm, b_request: req, w_value: value, w_index: index, w_length: len }
}

/// Offline, in-memory implementation of [`Transport`] -- see module
/// doc. Owns both the real [`Device`] (ephemeral scan/layer/actuation
/// state, exactly like real firmware RAM) and the real
/// [`ProfileBank`] (the only part that persists across process runs,
/// via [`crate::persistence`]) and only ever mutates either one
/// through [`config_protocol::dispatch_config_report`] or
/// [`Device::scan_tick`] -- never a parallel shortcut.
pub struct SimTransport<const KEYS: usize, const C: usize, const L: usize, const PROFILES: usize, const SECTOR_LEN: usize>
{
    device: Device<'static, KEYS, C, L>,
    profiles: ProfileBank<SECTOR_LEN, KEYS, L, PROFILES>,
}

impl<const KEYS: usize, const C: usize, const L: usize, const PROFILES: usize, const SECTOR_LEN: usize>
    SimTransport<KEYS, C, L, PROFILES, SECTOR_LEN>
{
    /// Build a transport from a loaded [`ProfileBank`], this shape's
    /// compiled-in defaults, and an optional session-cache override
    /// (see `crate::session`'s module doc): if `session` is `Some`,
    /// those settings are applied as-is (this is "resuming a
    /// still-powered-on device"); otherwise the selected profile's
    /// saved settings are applied, falling back to the documented
    /// factory defaults if nothing is saved/decodable (this is
    /// "booting fresh," i.e. first run or since the last `reboot`).
    /// Either way, internally completes USB enumeration
    /// (`SET_ADDRESS` + `SET_CONFIGURATION`) so the simulated device
    /// is immediately ready to deliver reports -- a simulated/offline
    /// enumeration sequence for CLI convenience, not a real USB
    /// negotiation with a host. The returned `bool` is `true` when
    /// factory defaults were used because nothing else was available
    /// (never true when resuming a session).
    #[allow(clippy::too_many_arguments)]
    pub fn new(
        profiles: ProfileBank<SECTOR_LEN, KEYS, L, PROFILES>,
        session: Option<crate::session::LiveSettings<KEYS, L>>,
        default_lut: [KeyLut<C>; KEYS],
        default_configs: [ActuationConfig; KEYS],
        default_layers: [[Binding; KEYS]; L],
        synthetic_configuration_descriptor: &'static [u8],
    ) -> (Self, bool) {
        let control =
            ControlEndpoint::new(&RAW_DEVICE_DESCRIPTOR, synthetic_configuration_descriptor, &RAW_REPORT_DESCRIPTOR);
        let matrix = Matrix::<KEYS, C, L>::new(default_lut, default_configs, kb_core::Keymap::new(default_layers));
        let mut device = Device::new(control, matrix);

        let used_default = match session {
            Some((configs, layers)) => {
                let applied = device.matrix().apply_settings(&configs, &layers);
                debug_assert!(applied, "a session cache this binary wrote must always re-apply cleanly");
                false
            }
            None => {
                let defaults = (default_configs, default_layers);
                let (configs, layers, used_default) = profiles.load_selected_or_defaults(defaults);
                // `apply_settings` only fails if a loaded config is
                // invalid, which cannot happen for data this binary's
                // own `config_protocol`/layout-import path ever wrote
                // (every config it accepts already passed
                // `ActuationConfig::is_valid`); a config this binary
                // did not write (a hand-edited/foreign state file)
                // could still be rejected here, so handle it rather
                // than asserting it away -- fall back to the
                // compiled-in defaults already live on
                // `device.matrix()` and report it.
                let applied = device.matrix().apply_settings(&configs, &layers);
                used_default || !applied
            }
        };

        let mut transport = Self { device, profiles };
        transport.enumerate();
        (transport, used_default)
    }

    fn enumerate(&mut self) {
        let _ = self.device.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 1, 0, 0));
        let result = self.device.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        debug_assert_eq!(result, ControlResult::StatusOnly, "internal simulated enumeration must succeed");
    }

    /// The live (session) settings for this run, to be written back
    /// to the session cache -- see `crate::session::save`.
    pub fn live_settings(&mut self) -> crate::session::LiveSettings<KEYS, L> {
        let (configs, layers) = self.device.matrix().persistent_settings();
        (*configs, *layers)
    }

    /// Apply a complete, already-validated settings set directly to
    /// the live [`Device`]'s [`Matrix`] via
    /// [`kb_core::pipeline::Matrix::apply_settings`] -- the exact
    /// same atomic all-or-nothing primitive
    /// `config_protocol::apply_config_command`'s own
    /// `ReloadSelectedProfile` branch already uses internally, not a
    /// parallel bypass. Used by `main.rs`'s `import` subcommand after
    /// [`crate::layout_file::validate`] has already fully validated
    /// the file -- this call cannot itself reject anything a
    /// validated layout file produced, but still returns the real
    /// `bool` rather than assuming success.
    pub fn apply_settings(&mut self, configs: &[ActuationConfig; KEYS], layers: &[[Binding; KEYS]; L]) -> bool {
        self.device.matrix().apply_settings(configs, layers)
    }

    /// Borrow the current per-key calibration curves, for the
    /// `export-calibration` subcommand -- see
    /// [`kb_core::pipeline::Matrix::calibration`].
    pub fn calibration(&mut self) -> &[KeyLut<C>; KEYS] {
        self.device.matrix().calibration()
    }

    /// Apply a complete set of per-key calibration curves directly to
    /// the live [`Device`]'s [`Matrix`] via
    /// [`kb_core::pipeline::Matrix::apply_calibration`] -- used by
    /// `main.rs`'s `capture-calibration`/`import-calibration`
    /// subcommands and by `run_for_shape`'s calibration-sidecar
    /// auto-load, after the curves have already been fully validated
    /// (either by `crate::capture::build_calibration` or
    /// `crate::calibration_file::validate`). Never a parallel bypass
    /// of the real `KeyLut`/`Matrix` path.
    pub fn apply_calibration(&mut self, luts: [KeyLut<C>; KEYS]) {
        self.device.matrix().apply_calibration(luts);
    }

    /// Current profile bank, for read-only inspection (`profile
    /// list`/`export`).
    pub fn profiles(&self) -> &ProfileBank<SECTOR_LEN, KEYS, L, PROFILES> {
        &self.profiles
    }

    /// Hand back the profile bank, consuming this transport -- the
    /// CLI calls this once at the end of a run, right before flushing
    /// it to disk via `crate::persistence::save`.
    pub fn into_profiles(self) -> ProfileBank<SECTOR_LEN, KEYS, L, PROFILES> {
        self.profiles
    }
}

impl<const KEYS: usize, const C: usize, const L: usize, const PROFILES: usize, const SECTOR_LEN: usize>
    Transport<KEYS> for SimTransport<KEYS, C, L, PROFILES, SECTOR_LEN>
{
    fn send_config_report(&mut self, request: &[u8; REPORT_BUFFER_LEN]) -> [u8; REPORT_BUFFER_LEN] {
        match config_protocol::dispatch_config_report(request, &mut self.device, &mut self.profiles) {
            Ok(response) => response,
            // A malformed *request* buffer (wrong report ID, wrong
            // marker, etc.) never reaches `config_protocol`'s own
            // status-code framing -- it is rejected one layer below,
            // at the companion envelope itself. Surface it as a
            // best-effort response buffer with status byte 0xFF (not
            // one of `ConfigError::status_code`'s 0..=7 range) so the
            // CLI can still print *something* instead of panicking;
            // `main.rs` additionally validates request construction
            // before ever calling this, so this path should not be
            // reachable from any built-in subcommand -- only from
            // `raw` with a byte string the user fully controls.
            Err(_) => {
                let mut response = [0u8; REPORT_BUFFER_LEN];
                response[0] = kb_core::companion::RESPONSE_REPORT_ID;
                response[4] = 0xFF;
                response
            }
        }
    }

    fn tick(&mut self, samples: &[u16; KEYS]) -> TickResult {
        let mut kbd = NullNkroSink;
        let mut cons = NullConsumerSink;
        let outcome = self
            .device
            .scan_tick(&mut FixedFrame(*samples), &mut kbd, &mut cons)
            .expect("FixedFrame::read_frame is Infallible");
        match outcome {
            Some(step) => TickResult {
                keyboard: step.keyboard,
                keyboard_submitted: step.keyboard_submitted,
                consumer: step.consumer,
                consumer_submitted: step.consumer_submitted,
                configured: true,
            },
            None => TickResult {
                keyboard: NkroKeyboardReport::EMPTY,
                keyboard_submitted: false,
                consumer: ConsumerReport::EMPTY,
                consumer_submitted: false,
                configured: self.device.is_configured(),
            },
        }
    }

    fn tick_with_diagnostics(&mut self, samples: &[u16; KEYS]) -> DiagnosticTick<KEYS> {
        let mut kbd = NullNkroSink;
        let mut cons = NullConsumerSink;
        // Reads `self.device.matrix()` directly rather than going
        // through `Device::scan_tick` -- equivalent for this
        // simulator because `SimTransport` always enumerates eagerly
        // at construction and never arms a pending resync (see
        // `TickResult::configured`'s doc), so `scan_tick` would reach
        // the exact same `step_and_submit_all`-family call for every
        // tick this CLI ever produces. `configured: true` below
        // reflects that same always-true invariant `tick` already
        // documents, not a shortcut around it.
        let (keys, outcome) = self.device.matrix().step_and_submit_all_with_diagnostics(samples, &mut kbd, &mut cons);
        DiagnosticTick {
            keys,
            result: TickResult {
                keyboard: outcome.keyboard,
                keyboard_submitted: outcome.keyboard_submitted,
                consumer: outcome.consumer,
                consumer_submitted: outcome.consumer_submitted,
                configured: true,
            },
        }
    }

    fn reset(&mut self) {
        self.device.reset();
        // Immediately reconnect, exactly like `new()`'s initial
        // enumeration -- a real unplug/replug on a still-powered
        // device re-enumerates right away, it does not linger
        // unconfigured, and `Device::reset`'s pending-resync flags
        // are only ever armed by a fresh `Configured` transition (see
        // `Device::handle_setup`), so this `enumerate()` call is what
        // actually arms the resync the very next `tick` must observe.
        self.enumerate();
    }
}

/// A trivial one-shot [`kb_core::scan::ScanSource`] wrapping a single
/// already-acquired sample frame -- `replay` drives one of these per
/// scripted line; there is no real ADC acquisition here.
struct FixedFrame<const KEYS: usize>([u16; KEYS]);

impl<const KEYS: usize> kb_core::scan::ScanSource<KEYS> for FixedFrame<KEYS> {
    type Error = core::convert::Infallible;

    fn read_frame(&mut self) -> Result<[u16; KEYS], Self::Error> {
        Ok(self.0)
    }
}

/// Small helper so `main.rs`/`replay.rs` can pretty-print which of
/// this crate's known keycodes are pressed without reaching into
/// `kb-core` internals -- `NkroKeyboardReport` only exposes
/// `is_pressed(Keycode)`, not an enumerate-pressed iterator.
pub fn pressed_keycodes(report: &NkroKeyboardReport) -> Vec<Keycode> {
    crate::binding_spec::ALL_NAMED_KEYCODES
        .iter()
        .filter(|(_, code)| report.is_pressed(*code))
        .map(|(_, code)| *code)
        .collect()
}
