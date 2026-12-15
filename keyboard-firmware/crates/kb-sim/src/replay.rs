//! Input replay: a tiny scripted-sample-trace format driven through
//! the real [`crate::transport::Transport::tick`] (and, by extension,
//! the real `kb_core::device::Device`/`Matrix`), emitting the
//! resulting keyboard/media HID reports -- not a parallel printer
//! that re-derives what the pipeline would do.
//!
//! Script format: one line per tick, `KEYS` comma-separated raw ADC
//! sample values (`0..=4095`-ish; this CLI's demo calibration curve
//! clamps anything outside `0..=4000`, see `device_shape::default_lut`).
//! Blank lines and lines starting with `#` are ignored. Example for
//! this build's `KEYS = 6`:
//!
//! ```text
//! # hold key 0 (layer-hold) and key 1 together
//! 2500,2500,0,0,0,0
//! 2500,2500,0,0,0,0
//! 0,0,0,0,0,0
//! ```

use crate::device_shape::KEYS;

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
pub fn parse_script(text: &str) -> Result<Vec<[u16; KEYS]>, Vec<ReplayError>> {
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
