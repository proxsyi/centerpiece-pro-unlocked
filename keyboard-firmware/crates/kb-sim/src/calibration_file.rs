//! Versioned, human-readable per-key calibration curve export/
//! import format.
//!
//! Lets a `kb-sim` calibration (captured via `capture-calibration`,
//! see `capture.rs`, or hand-authored) be exported to disk and
//! reloaded later, on a different `--state-file`, or by a different
//! session -- independent of the ordinary actuation/binding profile
//! format ([`crate::layout_file`]): a per-key [`kb_core::KeyLut`]
//! models a physical sensor's response, a per-hardware-sensor
//! concern, not a per-logical-profile one, so it is deliberately not
//! folded into [`crate::layout_file::LayoutFile`].
//!
//! Same discipline as `layout_file.rs`: an explicit
//! `format_version` and a `shape` fingerprint (`keys`/
//! `calibration_points`) so a file exported for one `--layout` can
//! never be silently misapplied to another, and [`validate`]
//! collects *every* problem before ever returning `Ok` -- there is
//! no partial calibration apply.
//!
//! The calibration sidecar at [`sidecar_path`] is this format,
//! auto-loaded by `main.rs`'s `run_for_shape` if (and only if) it
//! exists -- its absence is the explicit "no calibration profile"
//! case, which leaves every key on this shape's compiled-in default
//! curve exactly as before this feature existed.

use std::path::Path;

use kb_core::KeyLut;
use serde::{Deserialize, Serialize};

/// Bumped if this file format's own shape (not the device shape it
/// describes) ever changes.
pub const FORMAT_VERSION: u32 = 1;

#[derive(Debug, Serialize, Deserialize)]
pub struct CalibrationFile {
    pub format_version: u32,
    /// The `--layout` name this file was exported for (`"demo6"` or
    /// `"full104"`) -- see `shapes.rs`.
    pub shape: String,
    pub keys: usize,
    pub calibration_points: usize,
    pub curves: Vec<CurveEntry>,
}

#[derive(Debug, Serialize, Deserialize)]
pub struct CurveEntry {
    pub key: usize,
    pub samples: Vec<u16>,
    pub distances: Vec<u16>,
}

/// Build a [`CalibrationFile`] from the live calibration curves for
/// `shape_name` -- used by the `export-calibration` subcommand and
/// internally whenever a successful `capture-calibration`/
/// `import-calibration` persists the calibration sidecar.
pub fn build<const KEYS: usize, const C: usize>(shape_name: &str, luts: &[KeyLut<C>; KEYS]) -> CalibrationFile {
    let curves = luts
        .iter()
        .enumerate()
        .map(|(key, lut)| CurveEntry { key, samples: lut.samples().to_vec(), distances: lut.distances().to_vec() })
        .collect();
    CalibrationFile { format_version: FORMAT_VERSION, shape: shape_name.to_string(), keys: KEYS, calibration_points: C, curves }
}

/// Validate `file` against this invocation's actual shape (`KEYS`,
/// `C`, and `expected_shape_name`), collecting every problem found.
/// Returns the fully-built, fully-validated per-key [`KeyLut`] array
/// only if there are zero problems -- see module doc.
pub fn validate<const KEYS: usize, const C: usize>(
    file: &CalibrationFile,
    expected_shape_name: &str,
) -> Result<[KeyLut<C>; KEYS], Vec<String>> {
    let mut errors = Vec::new();

    if file.format_version != FORMAT_VERSION {
        errors.push(format!(
            "unsupported calibration file format_version {} (this build supports {FORMAT_VERSION})",
            file.format_version
        ));
    }
    if file.shape != expected_shape_name {
        errors.push(format!(
            "file shape '{}' does not match the running --layout shape '{expected_shape_name}' -- re-export \
             with the matching --layout, or re-run this command with the --layout whose shape name is '{}'",
            file.shape, file.shape
        ));
    }
    if file.keys != KEYS {
        errors.push(format!("file declares keys={} but this shape has {KEYS} keys", file.keys));
    }
    if file.calibration_points != C {
        errors.push(format!(
            "file declares calibration_points={} but this shape has {C} calibration point(s) per key",
            file.calibration_points
        ));
    }

    // A shape mismatch makes every index/length in the file suspect
    // -- don't even attempt to build per-key arrays from it.
    if !errors.is_empty() {
        return Err(errors);
    }

    let mut curves: [Option<KeyLut<C>>; KEYS] = [None; KEYS];
    for entry in &file.curves {
        if entry.key >= KEYS {
            errors.push(format!("curve entry references out-of-range key {} (max {})", entry.key, KEYS - 1));
            continue;
        }
        if curves[entry.key].is_some() {
            errors.push(format!("curve entry for key {} is duplicated", entry.key));
            continue;
        }
        if entry.samples.len() != C || entry.distances.len() != C {
            errors.push(format!(
                "curve entry for key {} has {} sample(s)/{} distance(s), expected exactly {C} of each",
                entry.key,
                entry.samples.len(),
                entry.distances.len()
            ));
            continue;
        }
        let samples: [u16; C] = entry.samples.clone().try_into().expect("length checked above");
        let distances: [u16; C] = entry.distances.clone().try_into().expect("length checked above");
        match KeyLut::new(samples, distances) {
            Some(lut) => curves[entry.key] = Some(lut),
            None => errors.push(format!(
                "curve entry for key {} is not a valid calibration curve (samples must be strictly \
                 increasing and distances non-decreasing)",
                entry.key
            )),
        }
    }
    for (key, slot) in curves.iter().enumerate() {
        if slot.is_none() {
            errors.push(format!("missing calibration curve entry for key {key}"));
        }
    }

    if !errors.is_empty() {
        return Err(errors);
    }

    Ok(core::array::from_fn(|i| curves[i].expect("checked complete above")))
}

/// Parse `path`'s contents as a [`CalibrationFile`] (TOML). A
/// malformed or unparseable file is a clear error, never a panic.
pub fn read_from_file(path: &Path) -> Result<CalibrationFile, String> {
    let text = std::fs::read_to_string(path)
        .map_err(|e| format!("could not read calibration file '{}': {e}", path.display()))?;
    toml::from_str(&text)
        .map_err(|e| format!("could not parse '{}' as a kb-sim calibration file: {e}", path.display()))
}

/// Serialize and write `file` to `path`, via write-to-temp-then-
/// rename (same safety pattern as `persistence::save`/`session::save`/
/// `layout_file::write_to_file`) so a process interrupted mid-export
/// never leaves a half-written calibration file where a complete one
/// used to be.
pub fn write_to_file(path: &Path, file: &CalibrationFile) -> Result<(), String> {
    let text = toml::to_string_pretty(file).map_err(|e| format!("failed to serialize calibration file: {e}"))?;
    let tmp_path = path.with_extension("calibration.tmp");
    std::fs::write(&tmp_path, text).map_err(|e| format!("could not write '{}': {e}", tmp_path.display()))?;
    std::fs::rename(&tmp_path, path).map_err(|e| format!("could not finalize '{}': {e}", path.display()))?;
    Ok(())
}

/// Path for the auto-loaded calibration sidecar, derived from the
/// durable state-file path exactly like `session::session_path` --
/// `--state-file foo.bin` and its calibration travel together
/// without an extra flag. Its absence is the explicit "no
/// calibration profile" case: every key stays on this shape's
/// compiled-in default curve, unchanged from before this feature
/// existed. Unlike the session cache, this file is *not* cleared by
/// `reboot` -- a per-key calibration curve models a physical
/// sensor's response, which does not reset on a power cycle the way
/// unsaved profile edits do.
pub fn sidecar_path(state_file: &Path) -> std::path::PathBuf {
    let mut name = state_file.file_name().map(|n| n.to_os_string()).unwrap_or_default();
    name.push(".calibration");
    state_file.with_file_name(name)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn sample_lut() -> KeyLut<3> {
        KeyLut::new([0, 2000, 4000], [0, 2000, 4000]).unwrap()
    }

    #[test]
    fn build_and_validate_round_trips_exactly() {
        let luts = [sample_lut(), sample_lut()];
        let file = build("demo6", &luts);
        let validated: [KeyLut<3>; 2] = validate(&file, "demo6").unwrap();
        assert_eq!(validated[0].samples(), luts[0].samples());
        assert_eq!(validated[1].distances(), luts[1].distances());
    }

    #[test]
    fn rejects_a_shape_mismatch() {
        let luts = [sample_lut()];
        let file = build("demo6", &luts);
        let errors = validate::<1, 3>(&file, "full104").unwrap_err();
        assert!(errors.iter().any(|e| e.contains("shape")));
    }

    #[test]
    fn rejects_a_keys_mismatch() {
        let luts = [sample_lut()];
        let file = build("demo6", &luts);
        let errors = validate::<2, 3>(&file, "demo6").unwrap_err();
        assert!(errors.iter().any(|e| e.contains("keys=1")));
    }

    #[test]
    fn rejects_a_missing_curve_entry() {
        let mut file = build("demo6", &[sample_lut(), sample_lut()]);
        file.curves.remove(0);
        let errors = validate::<2, 3>(&file, "demo6").unwrap_err();
        assert!(errors.iter().any(|e| e.contains("missing calibration curve entry for key 0")), "{errors:?}");
    }

    #[test]
    fn rejects_an_internally_invalid_curve() {
        let mut file = build("demo6", &[sample_lut()]);
        file.curves[0].samples = vec![100, 100, 200]; // not strictly increasing
        let errors = validate::<1, 3>(&file, "demo6").unwrap_err();
        assert!(errors.iter().any(|e| e.contains("not a valid calibration curve")), "{errors:?}");
    }

    #[test]
    fn write_then_read_round_trips_through_disk() {
        let dir = tempfile::tempdir().unwrap();
        let path = dir.path().join("calib.toml");
        let file = build("full104", &[sample_lut()]);
        write_to_file(&path, &file).unwrap();
        let read_back = read_from_file(&path).unwrap();
        let validated: [KeyLut<3>; 1] = validate(&read_back, "full104").unwrap();
        assert_eq!(validated[0].samples(), sample_lut().samples());
    }
}
