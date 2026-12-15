//! Versioned, human-readable layout/profile import/export/validation
//! file format -- the deliverable this milestone adds so the
//! companion workflow can carry an entire keyboard's actuation and
//! keyboard/media bindings, not just one `remap`/`actuation` command
//! at a time, and so a full-size layout (104 keys) is actually usable
//! from this CLI rather than only the 6-key demo.
//!
//! Format: TOML (human-editable in any text editor), with an
//! explicit `format_version` and a `shape` fingerprint
//! (`keys`/`layers`) so a file written for one `--layout` can never
//! be silently misapplied to another -- [`validate`] rejects a
//! mismatch with a specific, actionable message, collecting *every*
//! problem in the file rather than stopping at the first.
//!
//! [`validate`] only ever returns `Ok` for a file that is **complete
//! and 100% valid**: every key has exactly one actuation entry
//! (itself passing [`kb_core::actuation::ActuationConfig::is_valid`]),
//! and every `(layer, key)` pair has exactly one binding entry that
//! parses and resolves (including layer-hold/toggle bounds-checking
//! against this shape's actual layer count). There is no partial
//! success -- [`crate::main`]'s `import` subcommand only ever applies
//! the fully-built, fully-validated arrays via
//! [`kb_core::pipeline::Matrix::apply_settings`] (itself already
//! atomic/all-or-nothing), so an invalid or incompatible import
//! changes nothing on the live device.

use std::path::Path;

use kb_core::keymap::Binding;
use kb_core::ActuationConfig;
use serde::{Deserialize, Serialize};

/// Bumped if this file format's own shape (not the device shape it
/// describes) ever changes.
pub const FORMAT_VERSION: u32 = 1;

#[derive(Debug, Serialize, Deserialize)]
pub struct LayoutFile {
    pub format_version: u32,
    /// The `--layout` name this file was exported for (`"demo6"` or
    /// `"full104"`) -- see `shapes.rs`.
    pub shape: String,
    pub keys: usize,
    pub layers: usize,
    pub actuation: Vec<ActuationEntry>,
    pub bindings: Vec<BindingEntry>,
}

#[derive(Debug, Serialize, Deserialize)]
pub struct ActuationEntry {
    pub key: usize,
    pub actuation_point: u16,
    pub release_point: u16,
    pub rapid_trigger: bool,
    pub rt_sensitivity: u16,
}

#[derive(Debug, Serialize, Deserialize)]
pub struct BindingEntry {
    pub layer: usize,
    pub key: usize,
    /// Human-readable form, same grammar
    /// [`crate::binding_spec::parse_binding_spec`] accepts on the
    /// `remap` subcommand (`key:A`, `consumer:VOLUME_INCREMENT`,
    /// `transparent`, `layerhold:1`, `layertoggle:2`, `noop`).
    pub binding: String,
}

/// Build a [`LayoutFile`] from the live/saved configs+layers for
/// `shape_name` -- used by the `export` subcommand.
pub fn build<const KEYS: usize, const L: usize>(
    shape_name: &str,
    configs: &[ActuationConfig; KEYS],
    layers: &[[Binding; KEYS]; L],
) -> LayoutFile {
    let actuation = configs
        .iter()
        .enumerate()
        .map(|(key, cfg)| ActuationEntry {
            key,
            actuation_point: cfg.actuation_point,
            release_point: cfg.release_point,
            rapid_trigger: cfg.rapid_trigger,
            rt_sensitivity: cfg.rt_sensitivity,
        })
        .collect();

    let mut bindings = Vec::with_capacity(KEYS * L);
    for (layer, row) in layers.iter().enumerate() {
        for (key, binding) in row.iter().enumerate() {
            bindings.push(BindingEntry { layer, key, binding: crate::binding_spec::format_live_binding(*binding) });
        }
    }

    LayoutFile { format_version: FORMAT_VERSION, shape: shape_name.to_string(), keys: KEYS, layers: L, actuation, bindings }
}

pub type ValidatedShape<const KEYS: usize, const L: usize> = ([ActuationConfig; KEYS], [[Binding; KEYS]; L]);

/// Validate `file` against this invocation's actual shape (`KEYS`,
/// `L`, and `expected_shape_name`), collecting every problem found.
/// Returns the fully-built, fully-validated `(configs, layers)` pair
/// only if there are zero problems -- see module doc for why this is
/// the all-or-nothing guarantee `import` relies on.
pub fn validate<const KEYS: usize, const L: usize>(
    file: &LayoutFile,
    expected_shape_name: &str,
) -> Result<ValidatedShape<KEYS, L>, Vec<String>> {
    let mut errors = Vec::new();

    if file.format_version != FORMAT_VERSION {
        errors.push(format!(
            "unsupported layout file format_version {} (this build supports {FORMAT_VERSION})",
            file.format_version
        ));
    }
    if file.shape != expected_shape_name {
        errors.push(format!(
            "file shape '{}' does not match the running --layout shape '{expected_shape_name}' \
             -- re-export with the matching --layout, or re-run this command with the --layout \
             whose shape name is '{}'",
            file.shape, file.shape
        ));
    }
    if file.keys != KEYS {
        errors.push(format!("file declares keys={} but this shape has {KEYS} keys", file.keys));
    }
    if file.layers != L {
        errors.push(format!("file declares layers={} but this shape has {L} layers", file.layers));
    }

    // A shape mismatch makes every index in the file suspect --
    // don't even attempt to build per-key arrays from it.
    if !errors.is_empty() {
        return Err(errors);
    }

    let mut configs: [Option<ActuationConfig>; KEYS] = [None; KEYS];
    for entry in &file.actuation {
        if entry.key >= KEYS {
            errors.push(format!("actuation entry references out-of-range key {} (max {})", entry.key, KEYS - 1));
            continue;
        }
        if configs[entry.key].is_some() {
            errors.push(format!("actuation entry for key {} is duplicated", entry.key));
            continue;
        }
        let cfg = ActuationConfig {
            actuation_point: entry.actuation_point,
            release_point: entry.release_point,
            rapid_trigger: entry.rapid_trigger,
            rt_sensitivity: entry.rt_sensitivity,
        };
        if !cfg.is_valid() {
            errors.push(format!(
                "actuation entry for key {} is invalid (release_point must be <= actuation_point, \
                 and rt_sensitivity must be > 0 when rapid_trigger is set)",
                entry.key
            ));
            continue;
        }
        configs[entry.key] = Some(cfg);
    }
    for (key, slot) in configs.iter().enumerate() {
        if slot.is_none() {
            errors.push(format!("missing actuation entry for key {key}"));
        }
    }

    let mut bindings: Vec<[Option<Binding>; KEYS]> = (0..L).map(|_| [None; KEYS]).collect();
    for entry in &file.bindings {
        if entry.layer >= L || entry.key >= KEYS {
            errors.push(format!(
                "binding entry references out-of-range layer/key ({}, {}) for this {L}-layer, {KEYS}-key shape",
                entry.layer, entry.key
            ));
            continue;
        }
        if bindings[entry.layer][entry.key].is_some() {
            errors.push(format!("binding entry for layer {} key {} is duplicated", entry.layer, entry.key));
            continue;
        }
        match crate::binding_spec::parse_binding_spec(&entry.binding) {
            Ok((tag, data)) => match crate::binding_spec::resolve_for_layers(tag, data, L) {
                Some(binding) => bindings[entry.layer][entry.key] = Some(binding),
                None => errors.push(format!(
                    "binding '{}' for layer {} key {} is not valid for this shape's {L} layers \
                     (e.g. a layer-hold/toggle target out of range)",
                    entry.binding, entry.layer, entry.key
                )),
            },
            Err(e) => {
                errors.push(format!("binding '{}' for layer {} key {} could not be parsed: {e}", entry.binding, entry.layer, entry.key))
            }
        }
    }
    for (layer, row) in bindings.iter().enumerate() {
        for (key, slot) in row.iter().enumerate() {
            if slot.is_none() {
                errors.push(format!("missing binding entry for layer {layer} key {key}"));
            }
        }
    }

    if !errors.is_empty() {
        return Err(errors);
    }

    let configs: [ActuationConfig; KEYS] = core::array::from_fn(|i| configs[i].expect("checked complete above"));
    let layers: [[Binding; KEYS]; L] =
        core::array::from_fn(|l| core::array::from_fn(|k| bindings[l][k].expect("checked complete above")));
    Ok((configs, layers))
}

/// Parse `path`'s contents as a [`LayoutFile`] (TOML). A malformed or
/// unparseable file is a clear error, never a panic.
pub fn read_from_file(path: &Path) -> Result<LayoutFile, String> {
    let text =
        std::fs::read_to_string(path).map_err(|e| format!("could not read layout file '{}': {e}", path.display()))?;
    toml::from_str(&text).map_err(|e| format!("could not parse '{}' as a kb-sim layout file: {e}", path.display()))
}

/// Serialize and write `file` to `path`, via write-to-temp-then-
/// rename (same safety pattern as `persistence::save`/`session::save`)
/// so a process interrupted mid-export never leaves a half-written
/// layout file where a complete one used to be.
pub fn write_to_file(path: &Path, file: &LayoutFile) -> Result<(), String> {
    let text = toml::to_string_pretty(file).map_err(|e| format!("failed to serialize layout file: {e}"))?;
    let tmp_path = path.with_extension("layout.tmp");
    std::fs::write(&tmp_path, text)
        .map_err(|e| format!("could not write '{}': {e}", tmp_path.display()))?;
    std::fs::rename(&tmp_path, path).map_err(|e| format!("could not finalize '{}': {e}", path.display()))?;
    Ok(())
}
