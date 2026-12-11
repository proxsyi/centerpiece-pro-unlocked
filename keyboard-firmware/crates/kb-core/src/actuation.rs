//! Per-key actuation decision: travel distance -> press/release events.
//!
//! This is an **original** state machine, not a reproduction of the
//! vendor's unreconstructed rapid-trigger algorithm (`docs/HARDWARE-
//! SOFTWARE-MAP.md` explicitly flags that pipeline as "primarily static
//! analysis" and never fully traced). It implements the general, publicly
//! known *concept* of analog-switch actuation with an optional rapid-
//! trigger mode (continuous local-extremum tracking instead of a fixed
//! press/release threshold), informed only by the independently
//! live-verified facts: there is a per-key actuation point, a release
//! point, and an enable/sensitivity pair for rapid trigger
//! (`CMD_SET_ACT_POINT`, `CMD_SET_RT_ENABLE`, `CMD_SET_RT_SENSITIVITY`
//! dispatcher cases). The exact on-device algorithm remains unverified and
//! is explicitly not claimed here.

/// Configuration for one key's actuation behavior, in travel-distance units
/// (the same `0..=u16::MAX` scale `KeyLut` produces; 0 = released).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ActuationConfig {
    /// Distance at or above which the key actuates (presses) in normal
    /// (non-rapid-trigger) mode.
    pub actuation_point: u16,
    /// Distance at or below which the key releases in normal mode. Must be
    /// `<= actuation_point`; the gap between them is the hysteresis band
    /// that prevents chatter right at the threshold.
    pub release_point: u16,
    /// When true, use continuous rapid-trigger logic instead of the fixed
    /// actuation/release points.
    pub rapid_trigger: bool,
    /// Rapid-trigger mode: the minimum reversal (in the same distance
    /// units) from the local extremum required to flip state.
    pub rt_sensitivity: u16,
}

impl ActuationConfig {
    /// Returns `true` if this config is internally consistent (release
    /// point at or below actuation point, non-zero rapid-trigger
    /// sensitivity whenever rapid trigger is enabled). Call this once when
    /// a config is loaded/changed rather than on every sample.
    pub const fn is_valid(&self) -> bool {
        self.release_point <= self.actuation_point && (!self.rapid_trigger || self.rt_sensitivity > 0)
    }
}

/// A press or release decision produced by [`KeyState::update`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum KeyEvent {
    Pressed,
    Released,
}

/// Per-key debounced actuation state. One instance per physical key;
/// holds no calibration data (that lives in [`crate::KeyLut`]) and no
/// keymap binding (that's the caller's lookup table), only the minimal
/// state needed to turn a stream of travel-distance samples into edge
/// events.
#[derive(Debug, Clone, Copy)]
pub struct KeyState {
    pressed: bool,
    /// While released: the lowest distance seen since the last release
    /// (used by rapid trigger to detect a re-press reversal).
    /// While pressed: the highest distance seen since the last press
    /// (used by rapid trigger to detect a release reversal).
    extreme: u16,
}

impl KeyState {
    pub const fn new() -> Self {
        Self {
            pressed: false,
            extreme: u16::MAX,
        }
    }

    pub const fn is_pressed(&self) -> bool {
        self.pressed
    }

    /// Feed one new travel-distance sample (from [`crate::KeyLut`]) and
    /// get back `Some(event)` exactly when this sample flips the key's
    /// press state, or `None` if the state is unchanged.
    pub fn update(&mut self, distance: u16, cfg: &ActuationConfig) -> Option<KeyEvent> {
        if !self.pressed {
            if distance < self.extreme {
                self.extreme = distance;
            }
            let should_press = if cfg.rapid_trigger {
                distance >= cfg.actuation_point
                    && distance.saturating_sub(self.extreme) >= cfg.rt_sensitivity
            } else {
                distance >= cfg.actuation_point
            };
            if should_press {
                self.pressed = true;
                self.extreme = distance;
                return Some(KeyEvent::Pressed);
            }
            None
        } else {
            if distance > self.extreme {
                self.extreme = distance;
            }
            let should_release = if cfg.rapid_trigger {
                self.extreme.saturating_sub(distance) >= cfg.rt_sensitivity
            } else {
                distance <= cfg.release_point
            };
            if should_release {
                self.pressed = false;
                self.extreme = distance;
                return Some(KeyEvent::Released);
            }
            None
        }
    }
}

impl Default for KeyState {
    fn default() -> Self {
        Self::new()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn normal_cfg() -> ActuationConfig {
        ActuationConfig {
            actuation_point: 2000,
            release_point: 1500,
            rapid_trigger: false,
            rt_sensitivity: 0,
        }
    }

    fn rt_cfg() -> ActuationConfig {
        ActuationConfig {
            actuation_point: 500, // rapid trigger floor
            release_point: 0,
            rapid_trigger: true,
            rt_sensitivity: 300,
        }
    }

    #[test]
    fn config_validity_checks() {
        assert!(normal_cfg().is_valid());
        assert!(rt_cfg().is_valid());
        assert!(!ActuationConfig {
            actuation_point: 100,
            release_point: 200,
            rapid_trigger: false,
            rt_sensitivity: 0,
        }
        .is_valid());
        assert!(!ActuationConfig {
            actuation_point: 100,
            release_point: 0,
            rapid_trigger: true,
            rt_sensitivity: 0,
        }
        .is_valid());
    }

    #[test]
    fn normal_mode_presses_at_actuation_point_and_releases_at_release_point() {
        let cfg = normal_cfg();
        let mut key = KeyState::new();

        assert_eq!(key.update(0, &cfg), None);
        assert_eq!(key.update(1999, &cfg), None);
        assert!(!key.is_pressed());
        assert_eq!(key.update(2000, &cfg), Some(KeyEvent::Pressed));
        assert!(key.is_pressed());

        // Dropping below actuation but above release point must not
        // release yet -- that's the hysteresis band doing its job.
        assert_eq!(key.update(1600, &cfg), None);
        assert!(key.is_pressed());

        assert_eq!(key.update(1500, &cfg), Some(KeyEvent::Released));
        assert!(!key.is_pressed());
    }

    #[test]
    fn normal_mode_never_double_fires_while_held_at_the_same_depth() {
        let cfg = normal_cfg();
        let mut key = KeyState::new();
        assert_eq!(key.update(2500, &cfg), Some(KeyEvent::Pressed));
        for _ in 0..10 {
            assert_eq!(key.update(2500, &cfg), None);
        }
    }

    #[test]
    fn rapid_trigger_presses_on_small_downward_then_fires_on_reversal() {
        let cfg = rt_cfg();
        let mut key = KeyState::new();

        // Descend past the actuation floor but by less than the
        // sensitivity -- must not press yet.
        assert_eq!(key.update(600, &cfg), None);
        assert_eq!(key.update(700, &cfg), None);

        // Now cross the sensitivity delta from the local min (600): press.
        assert_eq!(key.update(900, &cfg), Some(KeyEvent::Pressed));
        assert!(key.is_pressed());
    }

    #[test]
    fn rapid_trigger_releases_on_reversal_from_local_max_without_full_release() {
        let cfg = rt_cfg();
        let mut key = KeyState::new();

        // Establish a released baseline (local min = 0) before jumping,
        // same as a key starting fully at rest.
        assert_eq!(key.update(0, &cfg), None);
        assert_eq!(key.update(1000, &cfg), Some(KeyEvent::Pressed));

        // Push deeper, establishing a new local max.
        assert_eq!(key.update(1500, &cfg), None);

        // A small bounce up (toward released) that's under the
        // sensitivity threshold must not release yet.
        assert_eq!(key.update(1300, &cfg), None);
        assert!(key.is_pressed());

        // Crossing the sensitivity delta from the local max (1500) releases
        // -- notably without needing to return anywhere near fully
        // released, which is the entire point of rapid trigger.
        assert_eq!(key.update(1199, &cfg), Some(KeyEvent::Released));
        assert!(!key.is_pressed());
    }

    #[test]
    fn rapid_trigger_can_re_press_immediately_after_a_partial_release() {
        let cfg = rt_cfg();
        let mut key = KeyState::new();
        assert_eq!(key.update(0, &cfg), None); // released baseline
        assert_eq!(key.update(1500, &cfg), Some(KeyEvent::Pressed));
        assert_eq!(key.update(1199, &cfg), Some(KeyEvent::Released));

        // From here the local min is 1199; re-pressing needs only
        // sensitivity more depth, not a full fresh actuation from zero.
        assert_eq!(key.update(1300, &cfg), None);
        assert_eq!(key.update(1500, &cfg), Some(KeyEvent::Pressed));
    }
}
