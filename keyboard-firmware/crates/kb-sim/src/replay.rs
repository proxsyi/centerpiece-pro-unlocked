//! Input replay: a tiny scripted-sample-trace format driven through
//! the real [`crate::transport::Transport::tick`] (and, by extension,
//! the real `kb_core::device::Device`/`Matrix`), emitting the
//! resulting keyboard/media HID reports -- not a parallel printer
//! that re-derives what the pipeline would do.
//!
//! Script format: one line per tick, `KEYS` comma-separated raw ADC
//! sample values (`0..=4095`-ish; this CLI's demo calibration curve
//! clamps anything outside `0..=4000`, see `shapes::demo`/
//! `shapes::full`'s `default_lut`). Blank lines and lines starting
//! with `#` are ignored. `KEYS` depends on `--layout` (6 for
//! `demo`, 104 for `full`); run `identity` to check.

#[derive(Debug)]
pub struct ReplayError {
    pub line_number: usize,
    pub message: String,
}

impl std::fmt::Display for ReplayError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "replay script line {}: {}", self.line_number, self.message)
    }
}

impl std::error::Error for ReplayError {}

/// Parse a replay script's full text into one sample frame per
/// non-comment, non-blank line. Returns every parse error it finds
/// (not just the first), each tagged with its 1-indexed line number,
/// so a scripting mistake is easy to locate.
pub fn parse_script<const KEYS: usize>(text: &str) -> Result<Vec<[u16; KEYS]>, Vec<ReplayError>> {
    let mut frames = Vec::new();
    let mut errors = Vec::new();

    for (zero_indexed, raw_line) in text.lines().enumerate() {
        let line_number = zero_indexed + 1;
        let line = raw_line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        let fields: Vec<&str> = line.split(',').map(str::trim).collect();
        if fields.len() != KEYS {
            errors.push(ReplayError {
                line_number,
                message: format!(
                    "expected exactly {KEYS} comma-separated sample values for this build's key count, found {}",
                    fields.len()
                ),
            });
            continue;
        }
        let mut frame = [0u16; KEYS];
        let mut line_ok = true;
        for (i, field) in fields.iter().enumerate() {
            match field.parse::<u16>() {
                Ok(value) => frame[i] = value,
                Err(e) => {
                    errors.push(ReplayError {
                        line_number,
                        message: format!("field {i} ('{field}') is not a valid u16 sample value: {e}"),
                    });
                    line_ok = false;
                }
            }
        }
        if line_ok {
            frames.push(frame);
        }
    }

    if errors.is_empty() {
        Ok(frames)
    } else {
        Err(errors)
    }
}

/// One line of a `replay` script, after parsing: either advance one
/// scan tick with these raw samples, or simulate a USB bus reset +
/// reconnect (see [`crate::transport::Transport::reset`]) -- a real
/// keyboard's own `kb_core::device::Device::reset` + re-enumeration
/// sequence (unplug/replug while powered, distinct from a `reboot`,
/// which this CLI already models separately as a full process
/// restart that reloads settings from the profile bank). Letting a
/// replay script trigger this is what actually exercises
/// `kb_core::device::Device`'s already-implemented and already-unit-
/// tested (`device_harness.rs`'s bus-reset-and-reconnect phase)
/// resync behavior through the real `kb-sim` CLI/`Transport` seam --
/// before this, nothing in `kb-sim` ever called `Device::reset` at
/// all, so that resync path was provably untested above the
/// `kb-core` crate boundary.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReplayEvent<const KEYS: usize> {
    Tick([u16; KEYS]),
    Reset,
}

/// Parse one already-trimmed, already-known-non-blank-non-comment
/// line into a sample frame, with the same per-field error reporting
/// `parse_script` uses.
fn parse_frame_line<const KEYS: usize>(
    line: &str,
    line_number: usize,
) -> Result<[u16; KEYS], Vec<ReplayError>> {
    let mut errors = Vec::new();
    let fields: Vec<&str> = line.split(',').map(str::trim).collect();
    if fields.len() != KEYS {
        errors.push(ReplayError {
            line_number,
            message: format!(
                "expected exactly {KEYS} comma-separated sample values for this build's key count, found {}",
                fields.len()
            ),
        });
        return Err(errors);
    }
    let mut frame = [0u16; KEYS];
    for (i, field) in fields.iter().enumerate() {
        match field.parse::<u16>() {
            Ok(value) => frame[i] = value,
            Err(e) => errors.push(ReplayError {
                line_number,
                message: format!("field {i} ('{field}') is not a valid u16 sample value: {e}"),
            }),
        }
    }
    if errors.is_empty() {
        Ok(frame)
    } else {
        Err(errors)
    }
}

/// Parse a `replay` script's full text into [`ReplayEvent`]s: every
/// non-blank, non-comment line is either a sample frame (same grammar
/// `parse_script` uses) or, case-insensitively and surrounding-
/// whitespace-insensitively, the literal word `RESET` -- a dedicated
/// grammar from `parse_script` (used unchanged by `calibrate`, where
/// a bus reset mid-capture would not be a meaningful concept) rather
/// than a shared return type, so this file's two existing behaviors
/// (plain calibration-capture frames vs. replay's lifecycle events)
/// stay independently simple instead of one type trying to serve
/// both.
pub fn parse_replay_script<const KEYS: usize>(
    text: &str,
) -> Result<Vec<ReplayEvent<KEYS>>, Vec<ReplayError>> {
    let mut events = Vec::new();
    let mut errors = Vec::new();

    for (zero_indexed, raw_line) in text.lines().enumerate() {
        let line_number = zero_indexed + 1;
        let line = raw_line.trim();
        if line.is_empty() || line.starts_with('#') {
            continue;
        }
        if line.eq_ignore_ascii_case("reset") {
            events.push(ReplayEvent::Reset);
            continue;
        }
        match parse_frame_line::<KEYS>(line, line_number) {
            Ok(frame) => events.push(ReplayEvent::Tick(frame)),
            Err(mut line_errors) => errors.append(&mut line_errors),
        }
    }

    if errors.is_empty() {
        Ok(events)
    } else {
        Err(errors)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn reset_line_is_recognized_case_and_whitespace_insensitively_between_sample_lines() {
        let script = "0,1,2\n  ReSeT  \n3,4,5\nRESET\n";
        let events = parse_replay_script::<3>(script).expect("well-formed script");
        assert_eq!(
            events,
            vec![
                ReplayEvent::Tick([0, 1, 2]),
                ReplayEvent::Reset,
                ReplayEvent::Tick([3, 4, 5]),
                ReplayEvent::Reset,
            ]
        );
    }

    #[test]
    fn reset_lines_do_not_interfere_with_blank_lines_and_comments() {
        let script = "# a comment\n\nRESET\n# another comment\n1,2,3\n";
        let events = parse_replay_script::<3>(script).expect("well-formed script");
        assert_eq!(
            events,
            vec![ReplayEvent::Reset, ReplayEvent::Tick([1, 2, 3])]
        );
    }

    #[test]
    fn a_malformed_sample_line_is_still_reported_with_its_line_number_even_alongside_resets() {
        let script = "RESET\n1,2\n"; // wrong field count for KEYS=3
        let errors =
            parse_replay_script::<3>(script).expect_err("must reject the wrong field count");
        assert_eq!(errors.len(), 1);
        assert_eq!(errors[0].line_number, 2);
    }

    #[test]
    fn a_line_that_is_only_the_word_reset_with_extra_characters_is_not_treated_as_reset() {
        // Guards against accidentally matching "RESET!" or "RESET 1,2,3" as
        // the literal directive -- it must still be parsed as a (failing,
        // in this case) sample line, not silently swallowed as a reset.
        let script = "RESET!\n";
        let errors = parse_replay_script::<3>(script).expect_err("must not be treated as RESET");
        assert_eq!(errors.len(), 1);
        assert_eq!(errors[0].line_number, 1);
    }
}

