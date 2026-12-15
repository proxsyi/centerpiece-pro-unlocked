//! Per-key analog-sample-to-travel-distance calibration curve.
//!
//! The live-confirmed device behavior (`docs/HARDWARE-SOFTWARE-MAP.md` §4.1,
//! `CMD_GET_KEYLUT`) returns a monotonically increasing table of 16-bit
//! values describing a Hall-effect sensor's analog-sample-to-travel-distance
//! response curve. This module is an original reimplementation of "a
//! monotonic lookup table searched to turn a raw sample into a normalized
//! travel distance" — the *shape* of the mechanism, not any vendor data or
//! code. Calibration data is supplied by the caller (e.g. a factory
//! calibration routine, out of scope for this crate) and stored as a plain
//! fixed-size array; this crate performs no I/O and holds no vendor bytes.

/// A fixed-capacity, monotonically-non-decreasing calibration curve mapping
/// a raw ADC sample to a normalized "travel distance" in the range
/// `0..=u16::MAX` (0 = fully released, `u16::MAX` = fully bottomed out).
///
/// `N` is the number of calibration points; the live device's own
/// `CMD_GET_KEYLUT` table had on the order of dozens of entries, so a small
/// fixed `N` (no heap) is representative and keeps this `no_std`-friendly.
#[derive(Debug, Clone, Copy)]
pub struct KeyLut<const N: usize> {
    /// Raw ADC samples, strictly increasing, defining the x-axis buckets.
    samples: [u16; N],
    /// Travel distance at each sample point, non-decreasing.
    distances: [u16; N],
}

impl<const N: usize> KeyLut<N> {
    /// Build a LUT from parallel `samples`/`distances` arrays. Both must be
    /// non-decreasing and the same length (enforced by the array size
    /// parameter); `samples` must additionally be strictly increasing so
    /// binary search has a well-defined bucket for every input. Returns
    /// `None` if those invariants don't hold, so a malformed or corrupt
    /// calibration table is rejected at construction time rather than
    /// producing silently wrong distances later.
    pub fn new(samples: [u16; N], distances: [u16; N]) -> Option<Self> {
        if N < 2 {
            return None;
        }
        for i in 1..N {
            if samples[i] <= samples[i - 1] {
                return None;
            }
            if distances[i] < distances[i - 1] {
                return None;
            }
        }
        Some(Self { samples, distances })
    }

    /// Map a raw ADC sample to a travel distance via binary search over
    /// `samples`, linearly interpolating between the two bracketing
    /// calibration points. Samples below the first or above the last
    /// calibration point are clamped to the nearest endpoint's distance.
    pub fn distance_for_sample(&self, sample: u16) -> u16 {
        if sample <= self.samples[0] {
            return self.distances[0];
        }
        if sample >= self.samples[N - 1] {
            return self.distances[N - 1];
        }

        // Binary search for the bracketing interval [lo, hi) such that
        // samples[lo] <= sample < samples[lo + 1].
        let mut lo = 0usize;
        let mut hi = N - 1;
        while hi - lo > 1 {
            let mid = lo + (hi - lo) / 2;
            if self.samples[mid] <= sample {
                lo = mid;
            } else {
                hi = mid;
            }
        }

        let (s0, s1) = (self.samples[lo] as u32, self.samples[lo + 1] as u32);
        let (d0, d1) = (self.distances[lo] as u32, self.distances[lo + 1] as u32);
        if s1 == s0 {
            return self.distances[lo];
        }
        let interpolated = d0 + (d1 - d0) * (sample as u32 - s0) / (s1 - s0);
        interpolated as u16
    }

    /// The raw-sample x-axis this curve was built from -- read-only,
    /// for host-side export/inspection (e.g. `kb-sim`'s calibration
    /// file format). The pipeline itself only ever calls
    /// [`KeyLut::distance_for_sample`]; nothing here changes that.
    pub const fn samples(&self) -> &[u16; N] {
        &self.samples
    }

    /// The calibrated travel-distance y-axis this curve was built
    /// from -- see [`KeyLut::samples`]'s doc.
    pub const fn distances(&self) -> &[u16; N] {
        &self.distances
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn linear_lut() -> KeyLut<5> {
        // sample -> distance, a simple linear ramp for predictable math.
        KeyLut::new([0, 100, 200, 300, 400], [0, 1000, 2000, 3000, 4000]).unwrap()
    }

    #[test]
    fn rejects_non_increasing_samples() {
        assert!(KeyLut::new([0, 100, 100, 300], [0, 1, 2, 3]).is_none());
    }

    #[test]
    fn rejects_decreasing_distance() {
        assert!(KeyLut::new([0, 100, 200, 300], [0, 10, 5, 20]).is_none());
    }

    #[test]
    fn rejects_too_few_points() {
        assert!(KeyLut::<1>::new([0], [0]).is_none());
    }

    #[test]
    fn exact_calibration_points_round_trip() {
        let lut = linear_lut();
        assert_eq!(lut.distance_for_sample(0), 0);
        assert_eq!(lut.distance_for_sample(100), 1000);
        assert_eq!(lut.distance_for_sample(400), 4000);
    }

    #[test]
    fn interpolates_between_points() {
        let lut = linear_lut();
        assert_eq!(lut.distance_for_sample(150), 1500);
        assert_eq!(lut.distance_for_sample(250), 2500);
    }

    #[test]
    fn clamps_below_first_and_above_last() {
        let lut = linear_lut();
        assert_eq!(lut.distance_for_sample(0), lut.distance_for_sample(0));
        // Below first sample (can't go negative on u16): clamp to [0]'s distance.
        assert_eq!(lut.distance_for_sample(0), 0);
        // Above last sample: clamp to [N-1]'s distance.
        assert_eq!(lut.distance_for_sample(u16::MAX), 4000);
    }

    #[test]
    fn monotonic_curve_never_produces_a_distance_decrease() {
        let lut = linear_lut();
        let mut last = 0u16;
        for s in (0..=400u16).step_by(7) {
            let d = lut.distance_for_sample(s);
            assert!(d >= last, "distance decreased at sample {s}: {d} < {last}");
            last = d;
        }
    }

    #[test]
    fn samples_and_distances_accessors_expose_exactly_what_the_lut_was_built_from() {
        let lut = linear_lut();
        assert_eq!(lut.samples(), &[0, 100, 200, 300, 400]);
        assert_eq!(lut.distances(), &[0, 1000, 2000, 3000, 4000]);
    }
}
