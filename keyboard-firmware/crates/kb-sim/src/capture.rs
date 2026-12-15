//! Scripted sample-batch capture -> real per-key calibration curves.
//!
//! Accepts two recorded raw-sample batches -- "rest" (every key
//! fully released) and "pressed" (every key fully bottomed out) --
//! each with **explicit per-key identity** per line (`<key> <raw>`,
//! never inferred from line order), so a capture file can list
//! samples for any key in any order, including repeated lines for
//! the same key (multiple samples per key enables the noise check
//! below). Every sample value here is this project's own disclosed,
//! synthetic capture fixture used by its tests -- never a captured
//! real CPro Hall-effect sensor response, and this module invents no
//! stock board parameter: the tolerances below
//! ([`MAX_NOISE_SPREAD`]/[`MIN_SPAN`]) are this host-side importer's
//! own validation thresholds, not a measured real-hardware spec.
//!
//! [`build_calibration`] computes a robust per-key endpoint (the
//! median of that key's samples in each batch, which is insensitive
//! to a single outlier sample the way a mean is not), validates
//! every key's data (missing from either batch, excessive noise
//! within a batch, or a span too small/wrong-direction to be usable)
//! collecting *every* problem before ever building anything -- the
//! same all-or-nothing discipline `layout_file::validate` already
//! uses -- and only then builds one real [`kb_core::KeyLut`] per key
//! via [`kb_core::KeyLut::new`] itself (never a parallel/shadow
//! curve calculation that bypasses it). [`kb_core::lut`]'s module
//! doc documents the fixed assumption this relies on: an increasing
//! raw sample means more travel distance, so a capture's pressed-
//! batch median must be comfortably *above* its rest-batch median
//! for the same key, not merely different -- this is also what
//! "direction" means here: not a per-key configurable polarity, but
//! a validation check against that one fixed existing contract.

use std::collections::BTreeMap;

use kb_core::KeyLut;

/// This importer's own disclosed noise tolerance (max sample - min
/// sample within one key's one-batch readings). Not a measured real
/// CPro board spec -- chosen generously relative to the synthetic
/// sample magnitudes this project's own scripts/tests already use.
pub const MAX_NOISE_SPREAD: u16 = 150;

/// This importer's own disclosed minimum usable rest->pressed span.
/// Not a measured real CPro board spec; see [`MAX_NOISE_SPREAD`].
pub const MIN_SPAN: u16 = 200;

/// The travel-distance scale a captured curve is built against --
/// the same `0..=4000` scale this project's existing default/demo
/// curves already use (`shapes.rs`), reused rather than inventing a
/// new unit.
const DISTANCE_SCALE: u32 = 4000;

/// Parse one capture batch's full text into `(key_index, raw_sample)`
/// pairs. `#` starts a trailing comment; blank lines are ignored.
/// Returns every parse error found (not just the first), each
/// pointing at its 1-indexed line, mirroring
/// `replay::parse_script`'s all-problems discipline.
pub fn parse_batch(text: &str) -> Result<Vec<(usize, u16)>, Vec<String>> {
    let mut samples = Vec::new();
    let mut errors = Vec::new();

    for (zero_indexed, raw_line) in text.lines().enumerate() {
        let line_number = zero_indexed + 1;
        let line = raw_line.split('#').next().unwrap_or("").trim();
        if line.is_empty() {
            continue;
        }
        let fields: Vec<&str> = line.split_whitespace().collect();
        if fields.len() != 2 {
            errors.push(format!(
                "line {line_number}: expected exactly '<key> <raw_sample>', found '{}'",
                raw_line.trim()
            ));
            continue;
        }
        let key = match fields[0].parse::<usize>() {
            Ok(k) => k,
            Err(e) => {
                errors.push(format!("line {line_number}: '{}' is not a valid key index: {e}", fields[0]));
                continue;
            }
        };
        let raw = match fields[1].parse::<u16>() {
            Ok(r) => r,
            Err(e) => {
                errors.push(format!("line {line_number}: '{}' is not a valid raw sample: {e}", fields[1]));
                continue;
            }
        };
        samples.push((key, raw));
    }

    if errors.is_empty() {
        Ok(samples)
    } else {
        Err(errors)
    }
}

fn group_by_key(samples: &[(usize, u16)]) -> BTreeMap<usize, Vec<u16>> {
    let mut grouped: BTreeMap<usize, Vec<u16>> = BTreeMap::new();
    for &(key, raw) in samples {
        grouped.entry(key).or_default().push(raw);
    }
    grouped
}

/// The median of `values` (sorted copy; the upper of the two middle
/// values for an even count) -- a robust single-point summary that
/// one outlier sample cannot skew the way a mean can.
fn median(values: &[u16]) -> u16 {
    let mut sorted = values.to_vec();
    sorted.sort_unstable();
    sorted[sorted.len() / 2]
}

fn spread(values: &[u16]) -> u16 {
    let max = *values.iter().max().expect("non-empty group");
    let min = *values.iter().min().expect("non-empty group");
    max - min
}

/// Validate a captured rest/pressed batch pair against this build's
/// `KEYS` shape and build one real [`KeyLut`] per key. Collects every
/// problem (missing key, excessive noise, unusable span) across every
/// key before returning `Err` -- no configuration is ever built or
/// applied from a partially-valid capture.
pub fn build_calibration<const KEYS: usize, const C: usize>(
    rest: &[(usize, u16)],
    pressed: &[(usize, u16)],
) -> Result<[KeyLut<C>; KEYS], Vec<String>> {
    let rest_grouped = group_by_key(rest);
    let pressed_grouped = group_by_key(pressed);
    let mut errors = Vec::new();

    for (label, grouped) in [("rest", &rest_grouped), ("pressed", &pressed_grouped)] {
        for &key in grouped.keys() {
            if key >= KEYS {
                errors.push(format!("{label} batch references out-of-range key {key} (this shape has {KEYS} keys)"));
            }
        }
    }

    let mut rest_median = vec![0u16; KEYS];
    let mut pressed_median = vec![0u16; KEYS];
    let mut rest_present = vec![false; KEYS];
    let mut pressed_present = vec![false; KEYS];

    for key in 0..KEYS {
        match rest_grouped.get(&key) {
            Some(values) => {
                let s = spread(values);
                if s > MAX_NOISE_SPREAD {
                    errors.push(format!(
                        "key {key}: rest batch is too noisy (spread {s} exceeds this importer's tolerance of \
                         {MAX_NOISE_SPREAD}; samples: {values:?})"
                    ));
                }
                rest_median[key] = median(values);
                rest_present[key] = true;
            }
            None => errors.push(format!("key {key}: missing from the rest (released) sample batch")),
        }
        match pressed_grouped.get(&key) {
            Some(values) => {
                let s = spread(values);
                if s > MAX_NOISE_SPREAD {
                    errors.push(format!(
                        "key {key}: pressed batch is too noisy (spread {s} exceeds this importer's tolerance of \
                         {MAX_NOISE_SPREAD}; samples: {values:?})"
                    ));
                }
                pressed_median[key] = median(values);
                pressed_present[key] = true;
            }
            None => errors.push(format!("key {key}: missing from the pressed (fully bottomed-out) sample batch")),
        }
    }

    // Direction + span: `KeyLut` (see its module doc) assumes an
    // increasing raw sample means more travel distance -- a usable
    // capture's pressed-batch median must clear the rest-batch
    // median by at least this importer's minimum span in that
    // direction, whether a smaller/negative span reflects genuine
    // sensor noise/drift, a key that never actually actuated, or a
    // swapped rest/pressed capture file. Checked for every key that
    // has both endpoints, in the same pass as the missing/noise
    // checks above, so every problem across every key is collected
    // together before this function ever returns `Err` once.
    for key in 0..KEYS {
        if !rest_present[key] || !pressed_present[key] {
            continue; // already reported as missing above
        }
        let span = i32::from(pressed_median[key]) - i32::from(rest_median[key]);
        if span < i32::from(MIN_SPAN) {
            errors.push(format!(
                "key {key}: unusable span between rest ({}) and pressed ({}) medians -- span {span} does not \
                 clear this importer's minimum of {MIN_SPAN} in the increasing direction KeyLut expects; check \
                 for a swapped rest/pressed capture or a key that never actually actuated",
                rest_median[key], pressed_median[key]
            ));
        }
    }

    if !errors.is_empty() {
        return Err(errors);
    }

    // Build one evenly-spaced C-point curve per key, spanning this
    // key's own captured rest->pressed range on the sample axis and
    // 0..DISTANCE_SCALE on the distance axis, via the real
    // `KeyLut::new` (never a shadow calculation that bypasses it).
    let denom = (C as u32).saturating_sub(1).max(1);
    let mut luts: Vec<KeyLut<C>> = Vec::with_capacity(KEYS);
    for key in 0..KEYS {
        let lo = u32::from(rest_median[key]);
        let hi = u32::from(pressed_median[key]);
        let mut samples = [0u16; C];
        let mut distances = [0u16; C];
        for (i, (sample_slot, distance_slot)) in samples.iter_mut().zip(distances.iter_mut()).enumerate() {
            *sample_slot = (lo + (hi - lo) * i as u32 / denom) as u16;
            *distance_slot = (DISTANCE_SCALE * i as u32 / denom) as u16;
        }
        let lut = KeyLut::new(samples, distances).ok_or_else(|| {
            vec![format!(
                "key {key}: internal error -- generated calibration curve failed KeyLut validation \
                 (samples={samples:?} distances={distances:?}); this should not happen for a span that \
                 already passed the minimum-span check above, please report this as a bug"
            )]
        })?;
        luts.push(lut);
    }

    Ok(core::array::from_fn(|i| luts[i]))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn batch(pairs: &[(usize, u16)]) -> Vec<(usize, u16)> {
        pairs.to_vec()
    }

    #[test]
    fn parses_explicit_per_key_lines_ignoring_comments_and_blanks() {
        let text = "# synthetic capture fixture\n0 120\n\n1 340  # trailing comment\n0 125\n";
        let parsed = parse_batch(text).unwrap();
        assert_eq!(parsed, vec![(0, 120), (1, 340), (0, 125)]);
    }

    #[test]
    fn rejects_every_malformed_line_not_just_the_first() {
        let text = "0 120\nbad line\n1 notanumber\n";
        let errors = parse_batch(text).unwrap_err();
        assert_eq!(errors.len(), 2, "{errors:?}");
        assert!(errors[0].contains("line 2"));
        assert!(errors[1].contains("line 3"));
    }

    #[test]
    fn builds_a_valid_curve_from_clean_two_key_batches() {
        let rest = batch(&[(0, 100), (0, 110), (1, 200), (1, 190)]);
        let pressed = batch(&[(0, 2500), (0, 2480), (1, 3000), (1, 3010)]);
        let luts: [KeyLut<3>; 2] = build_calibration(&rest, &pressed).unwrap();
        // Robust endpoints are the medians; key 0's rest median is
        // the upper-middle of [100,110] (110), pressed median of
        // [2480,2500] is 2500.
        assert_eq!(luts[0].samples()[0], 110);
        assert_eq!(luts[0].samples()[2], 2500);
        assert_eq!(luts[0].distances(), &[0, 2000, 4000]);
    }

    #[test]
    fn rejects_a_key_missing_from_either_batch() {
        let rest = batch(&[(0, 100)]);
        let pressed = batch(&[(0, 2500)]);
        // Key 1 has no entry in either batch.
        let errors = build_calibration::<2, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("key 1") && e.contains("rest")));
        assert!(errors.iter().any(|e| e.contains("key 1") && e.contains("pressed")));
    }

    #[test]
    fn rejects_excessive_noise_within_a_batch() {
        let rest = batch(&[(0, 100), (0, 100 + MAX_NOISE_SPREAD + 1)]);
        let pressed = batch(&[(0, 2500)]);
        let errors = build_calibration::<1, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("too noisy") && e.contains("rest")), "{errors:?}");
    }

    #[test]
    fn rejects_an_unusably_small_or_wrong_direction_span() {
        // Too small: below MIN_SPAN.
        let rest = batch(&[(0, 1000)]);
        let pressed = batch(&[(0, 1000 + (MIN_SPAN - 1))]);
        let errors = build_calibration::<1, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("unusable span")), "{errors:?}");

        // Wrong direction: pressed below rest (e.g. a swapped capture).
        let rest = batch(&[(0, 3000)]);
        let pressed = batch(&[(0, 1000)]);
        let errors = build_calibration::<1, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("unusable span")), "{errors:?}");
    }

    #[test]
    fn rejects_an_out_of_range_key_in_either_batch() {
        let rest = batch(&[(0, 100), (5, 100)]);
        let pressed = batch(&[(0, 2500), (5, 2500)]);
        let errors = build_calibration::<1, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("out-of-range key 5")), "{errors:?}");
    }

    #[test]
    fn collects_every_problem_across_multiple_keys_at_once() {
        // Key 0: fine. Key 1: missing from pressed. Key 2: bad span.
        let rest = batch(&[(0, 100), (1, 100), (2, 100)]);
        let pressed = batch(&[(0, 2500), (2, 150)]);
        let errors = build_calibration::<3, 3>(&rest, &pressed).unwrap_err();
        assert!(errors.iter().any(|e| e.contains("key 1") && e.contains("pressed")), "{errors:?}");
        assert!(errors.iter().any(|e| e.contains("key 2") && e.contains("span")), "{errors:?}");
        assert!(!errors.iter().any(|e| e.contains("key 0")), "key 0 is clean and should have no error: {errors:?}");
    }
}
