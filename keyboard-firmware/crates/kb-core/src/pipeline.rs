//! Ties [`crate::KeyLut`] + [`crate::actuation`] + [`crate::report`]
//! together into one fixed-size, no-alloc "scan one matrix tick" step:
//! raw ADC samples in, a boot keyboard report out. This is the
//! "key-actuation-to-report slice" itself; `kb-mcu` calls
//! [`Matrix::step`] once per scan tick and submits the resulting report
//! bytes to the USB HID endpoint (not yet implemented -- device bring-up
//! is explicitly out of scope until the hardware is available).

use crate::actuation::{ActuationConfig, KeyState};
use crate::keycode::Keycode;
use crate::lut::KeyLut;
use crate::report::BootKeyboardReport;

/// A fixed `N`-key matrix: one calibration curve, one actuation config,
/// one debounce state, and one keymap binding per physical key index.
/// `L` is the number of calibration points each key's [`KeyLut`] holds.
pub struct Matrix<const N: usize, const L: usize> {
    luts: [KeyLut<L>; N],
    configs: [ActuationConfig; N],
    states: [KeyState; N],
    keymap: [Keycode; N],
}

impl<const N: usize, const L: usize> Matrix<N, L> {
    pub fn new(
        luts: [KeyLut<L>; N],
        configs: [ActuationConfig; N],
        keymap: [Keycode; N],
    ) -> Self {
        Self {
            luts,
            configs,
            states: [KeyState::new(); N],
            keymap,
        }
    }

    /// Feed one raw ADC sample per key and produce the resulting boot
    /// keyboard report for this tick. Pure function of (previous debounce
    /// state, this tick's samples) -- no I/O, so it is identical whether
    /// called from a host test loop or the real scan-timer ISR.
    pub fn step(&mut self, raw_samples: &[u16; N]) -> BootKeyboardReport {
        // Indexes three parallel fixed-size arrays (luts/states/configs)
        // together; an iterator/zip would need all three chained at once
        // for marginal benefit, so a plain range loop reads clearer here.
        #[allow(clippy::needless_range_loop)]
        for i in 0..N {
            let distance = self.luts[i].distance_for_sample(raw_samples[i]);
            self.states[i].update(distance, &self.configs[i]);
        }

        let keymap = &self.keymap;
        let states = &self.states;
        BootKeyboardReport::build((0..N).filter(|&i| states[i].is_pressed()).map(|i| keymap[i]))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn flat_lut() -> KeyLut<2> {
        KeyLut::new([0, 4000], [0, 4000]).unwrap()
    }

    fn normal_cfg() -> ActuationConfig {
        ActuationConfig {
            actuation_point: 2000,
            release_point: 1500,
            rapid_trigger: false,
            rt_sensitivity: 0,
        }
    }

    #[test]
    fn two_key_matrix_reports_both_keys_once_both_cross_actuation() {
        let mut matrix = Matrix::<2, 2>::new(
            [flat_lut(), flat_lut()],
            [normal_cfg(), normal_cfg()],
            [Keycode::A, Keycode::B],
        );

        let report = matrix.step(&[0, 0]);
        assert_eq!(report, BootKeyboardReport::EMPTY);

        let report = matrix.step(&[2500, 0]);
        assert_eq!(report.keys[0], Keycode::A.0);
        assert_eq!(report.keys[1], 0);

        let report = matrix.step(&[2500, 2500]);
        assert!(report.keys.contains(&Keycode::A.0));
        assert!(report.keys.contains(&Keycode::B.0));

        let report = matrix.step(&[1000, 2500]);
        assert!(!report.keys.contains(&Keycode::A.0));
        assert!(report.keys.contains(&Keycode::B.0));
    }
}
