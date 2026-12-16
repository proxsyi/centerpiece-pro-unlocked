//! `kb-sim`: a host companion/simulator CLI for the CPro replacement
//! keyboard firmware.
//!
//! Every subcommand here is a thin translation from argv into the
//! real [`kb_core::config_protocol`] wire envelope (or a direct
//! [`kb_core::device::Device::scan_tick`] call for `replay`) --
//! see `transport.rs`'s module doc for the isolation boundary this
//! is built on. This binary performs no real USB/hardware access: it
//! is entirely offline, backed by [`kb_core::storage::MockFlash`]
//! serialized to a local file (`persistence.rs`). Unverified wire IDs,
//! descriptor content, and board facts are called out explicitly in
//! `shapes.rs`'s module doc; this CLI never claims to match real
//! CPro hardware behavior beyond what `kb-core` itself already has
//! evidence for.
//!
//! `--layout demo|full` selects which fixed device shape every
//! subcommand operates on (`shapes::demo`, the original 6-key demo,
//! unchanged and still the default; or `shapes::full`, a 104-key
//! full-size layout). Both run through the exact same generic
//! `run_for_shape` below -- one codebase, two monomorphizations, not
//! a duplicated CLI.

mod binding_spec;
mod calibration_file;
mod capture;
mod layout_file;
mod persistence;
mod replay;
mod report_format;
mod session;
mod shapes;
mod transport;

use std::path::PathBuf;
use std::process::ExitCode;

use clap::{Parser, Subcommand, ValueEnum};
use kb_core::companion::{REPORT_BUFFER_LEN, REPORT_ID};
use kb_core::config_protocol::{command, ConfigError};
use kb_core::descriptor::RAW_REPORT_DESCRIPTOR;
use kb_core::usb_device::RAW_DEVICE_DESCRIPTOR;
use kb_core::{ActuationConfig, Binding, KeyLut};

use binding_spec::{format_live_binding, parse_binding_spec};
use transport::{SimTransport, Transport};

#[derive(Parser)]
#[command(name = "kb-sim", version, about = "Offline companion/simulator CLI for the CPro replacement keyboard firmware")]
struct Cli {
    /// Which fixed device shape to operate on -- see `shapes.rs`.
    /// `demo` (default) is the original 6-key fixture; `full` is a
    /// 104-key full-size layout.
    #[arg(long, global = true, value_enum, default_value_t = Layout::Demo)]
    layout: Layout,

    /// Path to the durable local simulated storage file (see
    /// `persistence.rs`). Defaults to a fixed path under the OS temp
    /// directory, namespaced by `--layout` -- override for multiple
    /// independent simulated devices.
    #[arg(long, global = true)]
    state_file: Option<PathBuf>,

    #[command(subcommand)]
    command: Command,
}

#[derive(Clone, Copy, PartialEq, Eq, ValueEnum)]
enum Layout {
    Demo,
    Full,
}

#[derive(Subcommand)]
enum Command {
    /// Print device identity, capabilities, and which facts are
    /// confirmed vs. this CLI's own synthetic demo shape.
    Identity,
    /// List every profile slot (saved or not) and which is selected.
    ProfileList,
    /// Select a profile by index (0-based).
    ProfileSelect { index: u8 },
    /// Remap one key's binding on one layer.
    ///
    /// BINDING accepts: key:<NAME>, consumer:<NAME>, transparent,
    /// layerhold:<N>, layertoggle:<N>, noop. Run `identity` to see the
    /// current key/layer counts for this build.
    Remap {
        layer: u8,
        key: u8,
        binding: String,
    },
    /// Set one key's actuation/release points and rapid-trigger mode.
    Actuation {
        key: u8,
        #[arg(long)]
        actuation_point: u16,
        #[arg(long)]
        release_point: u16,
        #[arg(long)]
        rapid_trigger: bool,
        #[arg(long, default_value_t = 0)]
        rt_sensitivity: u16,
    },
    /// Persist the current (session-live) settings into the selected
    /// profile slot.
    Save,
    /// Reload the selected profile's last-saved settings, discarding
    /// any unsaved session-live edits.
    Reload,
    /// Simulate a power cycle: discard any unsaved session-live edits
    /// (the next invocation boots fresh from the selected profile's
    /// saved settings, or factory defaults). Distinct from `reload`,
    /// which is itself a wire command that only takes effect while
    /// still "powered on" and is recorded in the session like any
    /// other edit.
    Reboot,
    /// Replay a scripted sample trace (see `replay.rs`'s module doc
    /// for the file format) through the real scan/actuation/layer
    /// pipeline and print every resulting keyboard/media report.
    Replay { script: PathBuf },
    /// Diagnose per-key analog response: replay a scripted sample
    /// trace (same format as `replay`) through the real scan/
    /// actuation/layer pipeline and print each selected key's raw
    /// sample, calibrated travel distance, press state, press/
    /// release event, and rapid-trigger mode -- not just the final
    /// keyboard/media report `replay` shows.
    Calibrate {
        script: PathBuf,
        /// Comma-separated key indices to report on (0-based). Every
        /// index must be within this build's key count -- an
        /// out-of-range or unparseable index is rejected before any
        /// tick runs. Defaults to every key.
        #[arg(long)]
        keys: Option<String>,
    },
    /// Export the current session-live settings (or a specific saved
    /// profile with `--profile`) to a versioned, human-readable
    /// layout file -- see `layout_file.rs`'s module doc.
    Export {
        file: PathBuf,
        /// Export this saved profile slot instead of the current
        /// session-live settings.
        #[arg(long)]
        profile: Option<u8>,
    },
    /// Import a layout file, validating it completely before
    /// applying anything -- an invalid or shape-incompatible file
    /// changes nothing on the live device (all-or-nothing). See
    /// `layout_file.rs`'s module doc.
    Import {
        file: PathBuf,
        /// Immediately persist the imported settings into the
        /// selected profile after a successful import (equivalent to
        /// running `save` right afterward).
        #[arg(long)]
        save: bool,
    },
    /// Check a layout file for completeness/validity/shape
    /// compatibility without applying or persisting anything.
    Validate { file: PathBuf },
    /// Capture rest (released) and pressed (fully bottomed-out) raw
    /// sample batches with explicit per-key identity, validate them
    /// (missing keys, excessive noise, unusable spans) collecting
    /// every problem before changing anything, and apply the
    /// resulting per-key calibration curves through the real
    /// `KeyLut`/`Matrix` path -- see `capture.rs`'s module doc. On
    /// success the calibration is persisted to this state file's
    /// calibration sidecar so later invocations keep using it
    /// (including across a `reboot`).
    CaptureCalibration {
        /// Batch file: every key at rest (released), one `<key> <raw>`
        /// line per sample (repeats allowed, for noise assessment).
        rest: PathBuf,
        /// Batch file: every key fully pressed (bottomed out), same
        /// format as `rest`.
        pressed: PathBuf,
        /// Also export the resulting calibration curves to this file
        /// (same format `export-calibration` writes), in addition to
        /// applying and persisting them to the sidecar.
        #[arg(long)]
        out: Option<PathBuf>,
    },
    /// Export the current session-live per-key calibration curves to
    /// a versioned calibration file -- see `calibration_file.rs`'s
    /// module doc.
    ExportCalibration { file: PathBuf },
    /// Import a calibration file, validating it completely before
    /// applying anything -- an invalid or shape-incompatible file
    /// changes nothing (all-or-nothing). On success it is applied
    /// immediately and persisted to this state file's calibration
    /// sidecar, exactly like a successful `capture-calibration`.
    ImportCalibration { file: PathBuf },
    /// Raw hex-encoded companion report buffer sent directly,
    /// bypassing every built-in subcommand's own validation -- for
    /// exercising unknown-command and malformed-request error
    /// handling from the CLI.
    Raw {
        /// Decimal or `0x`-prefixed hex command byte.
        command: String,
        /// Hex-encoded payload bytes (e.g. `0a0b0c`), or empty for none.
        #[arg(default_value = "")]
        payload_hex: String,
    },
}

fn default_state_file(layout: Layout) -> PathBuf {
    let name = match layout {
        Layout::Demo => "kb-sim-state-demo.bin",
        Layout::Full => "kb-sim-state-full.bin",
    };
    std::env::temp_dir().join(name)
}

fn build_request(cmd: u8, payload: &[u8]) -> Result<[u8; REPORT_BUFFER_LEN], String> {
    if payload.len() > usize::from(kb_core::companion::MAX_LENGTH) - 2 {
        return Err(format!(
            "payload of {} bytes exceeds the companion envelope's maximum of {} bytes",
            payload.len(),
            usize::from(kb_core::companion::MAX_LENGTH) - 2
        ));
    }
    let mut buf = [0u8; REPORT_BUFFER_LEN];
    buf[0] = REPORT_ID;
    buf[1] = (payload.len() + 2) as u8;
    buf[2] = 0xF0; // Normal-command marker -- the live-confirmed path.
    buf[3] = cmd;
    buf[4..4 + payload.len()].copy_from_slice(payload);
    Ok(buf)
}

fn status_description(status: u8) -> &'static str {
    match status {
        0 => "ok",
        s if s == ConfigError::UnsupportedCommand { command: 0 }.status_code() => "unsupported command",
        s if s == ConfigError::WrongPayloadLength { expected: 0, actual: 0 }.status_code() => "wrong payload length",
        s if s == ConfigError::MalformedBinding.status_code() => "malformed binding",
        s if s == ConfigError::ProfileIndexOutOfRange.status_code() => "profile index out of range",
        s if s == ConfigError::KeyIndexOutOfRange.status_code() => "key index out of range",
        s if s == ConfigError::InvalidActuationConfig.status_code() => "invalid actuation config",
        s if s == ConfigError::NothingSavedToReload.status_code() => "nothing saved to reload",
        0xFF => "malformed request buffer (rejected before command dispatch)",
        _ => "unknown status code",
    }
}

fn parse_u8_flexible(text: &str) -> Result<u8, String> {
    let text = text.trim();
    if let Some(hex) = text.strip_prefix("0x").or_else(|| text.strip_prefix("0X")) {
        u8::from_str_radix(hex, 16).map_err(|e| format!("'{text}' is not a valid hex byte: {e}"))
    } else {
        text.parse::<u8>().map_err(|e| format!("'{text}' is not a valid decimal byte: {e}"))
    }
}

fn parse_hex_payload(text: &str) -> Result<Vec<u8>, String> {
    let text = text.trim();
    if text.is_empty() {
        return Ok(Vec::new());
    }
    if !text.len().is_multiple_of(2) {
        return Err("hex payload must have an even number of digits".to_string());
    }
    (0..text.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&text[i..i + 2], 16).map_err(|e| format!("invalid hex byte at offset {i}: {e}")))
        .collect()
}

/// Parse and validate a `--keys` filter for `calibrate`: a
/// comma-separated list of 0-based key indices, every one of which
/// must be a real, usable endpoint for this build's shape (`< KEYS`)
/// -- an unparseable or out-of-range index is reported clearly and
/// rejects the whole filter (no partial/best-effort subset), exactly
/// like `layout_file::validate`'s all-or-nothing discipline, so a
/// typo'd key index can never silently be dropped from a diagnostic
/// run instead of being flagged.
fn parse_key_filter(text: &str, keys: usize) -> Result<Vec<usize>, String> {
    let mut indices = Vec::new();
    let mut errors = Vec::new();
    let fields: Vec<&str> = text.split(',').map(str::trim).filter(|f| !f.is_empty()).collect();
    if fields.is_empty() {
        return Err("--keys must name at least one key index".to_string());
    }
    for field in fields {
        match field.parse::<usize>() {
            Ok(i) if i < keys => indices.push(i),
            Ok(i) => errors.push(format!(
                "key index {i} is not a usable endpoint for this build -- valid range is 0..{keys}"
            )),
            Err(e) => errors.push(format!("'{field}' is not a valid key index: {e}")),
        }
    }
    if errors.is_empty() {
        Ok(indices)
    } else {
        Err(format!("invalid --keys filter ({} problem(s)): {}", errors.len(), errors.join("; ")))
    }
}

/// All of this CLI's command logic, generic over one device shape's
/// const dimensions -- `main` calls this once per `--layout` value
/// with that shape's own concrete defaults (see `shapes.rs`). This is
/// the "one codebase, two monomorphizations" generalization that
/// lets `--layout full` reuse every byte of logic `--layout demo`
/// already had, instead of a duplicated CLI.
#[allow(clippy::too_many_arguments)]
fn run_for_shape<const SECTOR_LEN: usize, const KEYS: usize, const C: usize, const L: usize, const PROFILES: usize>(
    command: Command,
    state_file: PathBuf,
    shape_name: &'static str,
    default_lut: [KeyLut<C>; KEYS],
    default_configs: [ActuationConfig; KEYS],
    default_layers: [[Binding; KEYS]; L],
    synthetic_configuration_descriptor: &'static [u8],
) -> Result<(), String> {
    let session_file = session::session_path(&state_file);
    let calibration_sidecar = calibration_file::sidecar_path(&state_file);

    let bank = persistence::load::<SECTOR_LEN, KEYS, L, PROFILES>(&state_file).map_err(|e| e.to_string())?;
    let (bank, migrated_from_v1) = bank;
    if migrated_from_v1 {
        eprintln!(
            "note: migrated state file '{}' from the retired v1 format (no shape fingerprint) to the \
             current v2 format; the original v1 bytes were preserved at '{}.v1.bak' before this run's \
             save overwrites the file in-place",
            state_file.display(),
            state_file.display()
        );
    }
    let session_state = session::load::<KEYS, L>(&session_file).map_err(|e| e.to_string())?;
    let (mut transport, used_default) = SimTransport::new(
        bank,
        session_state,
        default_lut,
        default_configs,
        default_layers,
        synthetic_configuration_descriptor,
    );
    if used_default {
        eprintln!(
            "note: selected profile had no saved (or no decodable) data -- running with factory defaults"
        );
    }

    // Load the calibration sidecar if (and only if) it exists -- its
    // absence is the explicit "no calibration profile" case, which
    // leaves every key on this shape's compiled-in default curve
    // exactly as before this feature existed. A sidecar that exists
    // but fails validation is a hard error (fail closed), never a
    // silent fallback to defaults, since that would mask a corrupted
    // or foreign calibration file.
    if calibration_sidecar.exists() {
        let parsed = calibration_file::read_from_file(&calibration_sidecar)?;
        let luts = calibration_file::validate::<KEYS, C>(&parsed, shape_name).map_err(|errors| {
            let mut message = format!(
                "calibration sidecar '{}' is incompatible or invalid ({} problem(s)); refusing to boot with a \
                 partially-applied or foreign calibration -- fix or remove it:",
                calibration_sidecar.display(),
                errors.len()
            );
            for e in &errors {
                message.push_str(&format!("\n  {e}"));
            }
            message
        })?;
        transport.apply_calibration(luts);
    }

    if matches!(command, Command::Reboot) {
        session::clear(&session_file).map_err(|e| e.to_string())?;
        persistence::save(&state_file, transport.into_profiles()).map_err(|e| e.to_string())?;
        println!("rebooted: session-live edits discarded; next run boots from the selected profile's saved settings");
        return Ok(());
    }

    match command {
        Command::Identity => {
            println!("kb-sim offline companion/simulator CLI");
            println!("layout: {shape_name}");
            println!("state file: {}", state_file.display());
            println!();
            println!("-- live/candidate-confirmed facts (see kb_core::usb_device / kb_core::descriptor) --");
            println!(
                "  device descriptor: idVendor=0x{:04x} idProduct=0x{:04x} ({} bytes)",
                u16::from_le_bytes([RAW_DEVICE_DESCRIPTOR[8], RAW_DEVICE_DESCRIPTOR[9]]),
                u16::from_le_bytes([RAW_DEVICE_DESCRIPTOR[10], RAW_DEVICE_DESCRIPTOR[11]]),
                RAW_DEVICE_DESCRIPTOR.len(),
            );
            println!("  HID report descriptor: {} bytes (live-captured)", RAW_REPORT_DESCRIPTOR.len());
            println!();
            println!("-- this CLI's own synthetic demo shape (NOT confirmed real CPro facts; see shapes.rs) --");
            println!("  keys: {KEYS}  calibration points/key: {C}  layers: {L}  profiles: {PROFILES}");
            println!(
                "  configuration descriptor: {} bytes (synthetic, disclosed -- no real capture exists)",
                synthetic_configuration_descriptor.len()
            );
            println!("  simulated flash sector size: {SECTOR_LEN} bytes (this one IS the real confirmed value)");
            println!();
            println!("selected profile: {}", transport.profiles().selected_profile());
        }
        Command::ProfileList => {
            for i in 0..PROFILES {
                let marker = if i == transport.profiles().selected_profile() { "*" } else { " " };
                match transport.profiles().load_profile(i) {
                    Some((configs, layers)) => {
                        println!("{marker} profile {i}: saved");
                        for (k, cfg) in configs.iter().enumerate() {
                            println!(
                                "    key {k}: actuation={} release={} rapid_trigger={} rt_sensitivity={}",
                                cfg.actuation_point, cfg.release_point, cfg.rapid_trigger, cfg.rt_sensitivity
                            );
                        }
                        for (l, layer) in layers.iter().enumerate() {
                            let bindings: Vec<String> = layer.iter().map(|b| format_live_binding(*b)).collect();
                            println!("    layer {l}: {}", bindings.join(", "));
                        }
                    }
                    None => println!("{marker} profile {i}: (nothing saved -- factory defaults in effect if selected)"),
                }
            }
        }
        Command::ProfileSelect { index } => {
            let req = build_request(command::SELECT_PROFILE, &[index])?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Remap { layer, key, binding } => {
            let (tag, data) = parse_binding_spec(&binding)?;
            let [lo, hi] = data.to_le_bytes();
            let req = build_request(command::SET_BINDING, &[layer, key, tag, lo, hi])?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Actuation { key, actuation_point, release_point, rapid_trigger, rt_sensitivity } => {
            let mut payload = [0u8; 8];
            payload[0] = key;
            payload[1..3].copy_from_slice(&actuation_point.to_le_bytes());
            payload[3..5].copy_from_slice(&release_point.to_le_bytes());
            payload[5] = u8::from(rapid_trigger);
            payload[6..8].copy_from_slice(&rt_sensitivity.to_le_bytes());
            let req = build_request(command::SET_ACTUATION, &payload)?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Save => {
            let req = build_request(command::SAVE_CURRENT_PROFILE, &[])?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Reload => {
            let req = build_request(command::RELOAD_SELECTED_PROFILE, &[])?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Replay { script } => {
            let text = std::fs::read_to_string(&script)
                .map_err(|e| format!("could not read replay script '{}': {e}", script.display()))?;
            let events = replay::parse_replay_script::<KEYS>(&text).map_err(|errors| {
                let mut message = format!("replay script '{}' has {} error(s):", script.display(), errors.len());
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;
            if events.is_empty() {
                eprintln!("note: replay script contained no sample or RESET lines; nothing to do");
            }
            for (index, event) in events.iter().enumerate() {
                match event {
                    replay::ReplayEvent::Tick(frame) => {
                        let result = transport.tick(frame);
                        println!("{}", report_format::format_tick(index, frame, &result));
                    }
                    replay::ReplayEvent::Reset => {
                        transport.reset();
                        println!("reset {index:>4} | bus reset + reconnect (unplug/replug) -- settings unchanged");
                    }
                }
            }
        }
        Command::Calibrate { script, keys } => {
            // Validate the key filter *before* reading/parsing the
            // script or running any tick -- an unusable endpoint
            // (out-of-range or unparseable key index) must never
            // produce a partial diagnostic run.
            let key_filter: Vec<usize> = match &keys {
                Some(text) => parse_key_filter(text, KEYS)?,
                None => (0..KEYS).collect(),
            };
            let text = std::fs::read_to_string(&script)
                .map_err(|e| format!("could not read calibration script '{}': {e}", script.display()))?;
            // Reuses the exact same script grammar and all-problems
            // (not just first) error collection as `replay` -- a
            // calibration trace is the same per-tick raw-sample
            // format, just interpreted at a finer-grained, per-key
            // level, not a second parser to keep in sync.
            let frames = replay::parse_script::<KEYS>(&text).map_err(|errors| {
                let mut message =
                    format!("calibration script '{}' has {} error(s):", script.display(), errors.len());
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;
            if frames.is_empty() {
                eprintln!("note: calibration script contained no sample lines; nothing to do");
            }
            for (index, frame) in frames.iter().enumerate() {
                let tick = transport.tick_with_diagnostics(frame);
                println!("{}", report_format::format_tick(index, frame, &tick.result));
                for line in report_format::format_calibration_tick(index, &tick.keys, &key_filter) {
                    println!("{line}");
                }
            }
        }
        Command::Export { file, profile } => {
            let (configs, layers) = match profile {
                Some(index) => transport.profiles().load_profile(usize::from(index)).ok_or_else(|| {
                    format!("profile {index} has nothing saved -- nothing to export")
                })?,
                None => {
                    let live = transport.live_settings();
                    (live.0, live.1)
                }
            };
            let layout = layout_file::build(shape_name, &configs, &layers);
            layout_file::write_to_file(&file, &layout)?;
            println!(
                "exported {} key(s) x {} layer(s) ({shape_name}) to {}",
                layout.keys,
                layout.layers,
                file.display()
            );
        }
        Command::Import { file, save } => {
            let parsed = layout_file::read_from_file(&file)?;
            let (configs, layers) = layout_file::validate::<KEYS, L>(&parsed, shape_name).map_err(|errors| {
                let mut message =
                    format!("layout file '{}' is incompatible or invalid, nothing was applied ({} problem(s)):", file.display(), errors.len());
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;
            let applied = transport.apply_settings(&configs, &layers);
            if !applied {
                return Err(format!(
                    "layout file '{}' passed validation but the live matrix rejected it -- this should not \
                     happen for a validated import; please report this as a bug",
                    file.display()
                ));
            }
            println!("imported {} key(s) x {} layer(s) from {}", KEYS, L, file.display());
            if save {
                let req = build_request(command::SAVE_CURRENT_PROFILE, &[])?;
                let resp = transport.send_config_report(&req);
                println!("{}", report_format::format_response_buffer(&resp));
                println!("status: {}", status_description(resp[4]));
            }
        }
        Command::Validate { file } => {
            let parsed = layout_file::read_from_file(&file)?;
            match layout_file::validate::<KEYS, L>(&parsed, shape_name) {
                Ok(_) => println!(
                    "{} is a valid {shape_name} layout file ({} key(s) x {} layer(s))",
                    file.display(),
                    parsed.keys,
                    parsed.layers
                ),
                Err(errors) => {
                    return Err(format!(
                        "layout file '{}' has {} problem(s):\n  {}",
                        file.display(),
                        errors.len(),
                        errors.join("\n  ")
                    ))
                }
            }
        }
        Command::CaptureCalibration { rest, pressed, out } => {
            let rest_text = std::fs::read_to_string(&rest)
                .map_err(|e| format!("could not read rest batch file '{}': {e}", rest.display()))?;
            let pressed_text = std::fs::read_to_string(&pressed)
                .map_err(|e| format!("could not read pressed batch file '{}': {e}", pressed.display()))?;

            let rest_samples = capture::parse_batch(&rest_text).map_err(|errors| {
                let mut message = format!("rest batch file '{}' has {} error(s):", rest.display(), errors.len());
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;
            let pressed_samples = capture::parse_batch(&pressed_text).map_err(|errors| {
                let mut message =
                    format!("pressed batch file '{}' has {} error(s):", pressed.display(), errors.len());
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;

            let luts: [KeyLut<C>; KEYS] =
                capture::build_calibration(&rest_samples, &pressed_samples).map_err(|errors| {
                    let mut message = format!(
                        "calibration capture is invalid, nothing was changed ({} problem(s)):",
                        errors.len()
                    );
                    for e in &errors {
                        message.push_str(&format!("\n  {e}"));
                    }
                    message
                })?;

            transport.apply_calibration(luts);
            let calib = calibration_file::build(shape_name, &luts);
            calibration_file::write_to_file(&calibration_sidecar, &calib)?;
            println!(
                "captured and applied calibration for {KEYS} key(s) ({shape_name}) from rest='{}' pressed='{}'; \
                 persisted to {}",
                rest.display(),
                pressed.display(),
                calibration_sidecar.display()
            );
            if let Some(out_path) = out {
                calibration_file::write_to_file(&out_path, &calib)?;
                println!("also exported to {}", out_path.display());
            }
        }
        Command::ExportCalibration { file } => {
            let luts = *transport.calibration();
            let calib = calibration_file::build(shape_name, &luts);
            calibration_file::write_to_file(&file, &calib)?;
            println!(
                "exported {} key(s) x {} calibration point(s) ({shape_name}) to {}",
                calib.keys,
                calib.calibration_points,
                file.display()
            );
        }
        Command::ImportCalibration { file } => {
            let parsed = calibration_file::read_from_file(&file)?;
            let luts: [KeyLut<C>; KEYS] = calibration_file::validate(&parsed, shape_name).map_err(|errors| {
                let mut message = format!(
                    "calibration file '{}' is incompatible or invalid, nothing was applied ({} problem(s)):",
                    file.display(),
                    errors.len()
                );
                for e in &errors {
                    message.push_str(&format!("\n  {e}"));
                }
                message
            })?;
            transport.apply_calibration(luts);
            let calib = calibration_file::build(shape_name, &luts);
            calibration_file::write_to_file(&calibration_sidecar, &calib)?;
            println!(
                "imported and applied {KEYS} key(s) x {C} calibration point(s) from {}; persisted to {}",
                file.display(),
                calibration_sidecar.display()
            );
        }
        Command::Raw { command: cmd_text, payload_hex } => {
            let cmd = parse_u8_flexible(&cmd_text)?;
            let payload = parse_hex_payload(&payload_hex)?;
            let req = build_request(cmd, &payload)?;
            let resp = transport.send_config_report(&req);
            println!("{}", report_format::format_response_buffer(&resp));
            println!("status: {}", status_description(resp[4]));
        }
        Command::Reboot => unreachable!("handled before the match via an early return"),
    }

    let live = transport.live_settings();
    persistence::save(&state_file, transport.into_profiles()).map_err(|e| e.to_string())?;
    session::save(&session_file, &live.0, &live.1).map_err(|e| e.to_string())?;
    Ok(())
}

fn main() -> ExitCode {
    let cli = Cli::parse();
    let layout = cli.layout;
    let state_file = cli.state_file.unwrap_or_else(|| default_state_file(layout));

    let result = match layout {
        Layout::Demo => run_for_shape::<
            { shapes::demo::SECTOR_LEN },
            { shapes::demo::KEYS },
            { shapes::demo::CALIBRATION_POINTS },
            { shapes::demo::LAYERS },
            { shapes::demo::PROFILES },
        >(
            cli.command,
            state_file,
            shapes::demo::NAME,
            shapes::demo::default_lut_bank(),
            shapes::demo::default_configs(),
            shapes::demo::default_layers(),
            &shapes::SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        ),
        Layout::Full => run_for_shape::<
            { shapes::full::SECTOR_LEN },
            { shapes::full::KEYS },
            { shapes::full::CALIBRATION_POINTS },
            { shapes::full::LAYERS },
            { shapes::full::PROFILES },
        >(
            cli.command,
            state_file,
            shapes::full::NAME,
            shapes::full::default_lut_bank(),
            shapes::full::default_configs(),
            shapes::full::default_layers(),
            &shapes::SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        ),
    };

    match result {
        Ok(()) => ExitCode::SUCCESS,
        Err(message) => {
            eprintln!("error: {message}");
            ExitCode::FAILURE
        }
    }
}
