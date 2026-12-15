//! Session cache: the host-side stand-in for "RAM contents while the
//! simulated device stays powered on between separate `kb-sim`
//! invocations."
//!
//! A real keyboard's live (unsaved) remap/actuation edits live in RAM
//! and survive until either an explicit save (flash persists them)
//! or a power cycle (RAM is cleared, the next boot reloads from
//! flash). Since each `kb-sim` subcommand is a separate OS process,
//! something has to stand in for "still powered on" across
//! invocations, or `remap` followed by a separate `actuation` call
//! would each start from a fresh boot and silently discard the other.
//! This file is that stand-in -- distinct from, and independent of,
//! [`crate::persistence`]'s durable flash file. [`crate::main`]'s
//! `reboot` subcommand deletes it, exactly modeling a power cycle:
//! the next invocation boots from flash (the selected profile's saved
//! settings, or factory defaults) instead of resuming these edits.
//!
//! Reuses [`kb_core::storage::encode_record`]/`decode_record` --
//! the exact same canonical, checksummed encoding
//! `kb_core::storage::Store` already uses for its own two-sector
//! flash records -- rather than inventing a second ad hoc format.
//! This file is written via write-to-temp-then-rename (like
//! `persistence::save`), so a process interrupted mid-write leaves
//! the previous good session intact instead of a half-written file;
//! on top of that, the checksum in `encode_record` itself still
//! catches any corruption that manages to land anyway.
//!
//! Generic over the device shape's `KEYS`/`L` dimensions, exactly
//! like `transport.rs`/`persistence.rs` -- the same session logic
//! backs both `--layout demo` and `--layout full`.

use std::fs;
use std::path::Path;

use kb_core::storage::{decode_record, encode_record, record_len, DecodeError};
use kb_core::{ActuationConfig, Binding};

/// The live (RAM) settings shape -- factored into a type alias to
/// keep clippy's `type_complexity` lint happy and avoid repeating
/// this tuple shape at every call site.
pub type LiveSettings<const KEYS: usize, const L: usize> = ([ActuationConfig; KEYS], [[Binding; KEYS]; L]);

#[derive(Debug)]
pub enum SessionError {
    Io(std::io::Error),
    /// The session file exists but does not decode as a valid record
    /// for this build's shape -- corrupted or from an incompatible
    /// build/`--layout`. Distinct from "no session file" (first
    /// boot/post-reboot), which is not an error.
    Corrupt(DecodeError),
}

impl std::fmt::Display for SessionError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            SessionError::Io(e) => write!(f, "could not read session cache: {e}"),
            SessionError::Corrupt(e) => write!(
                f,
                "session cache is corrupted or from an incompatible build/--layout ({e:?}) -- refusing \
                 to resume a possibly-garbled RAM image; run 'reboot' to discard it and start clean \
                 from flash"
            ),
        }
    }
}

impl std::error::Error for SessionError {}

/// Path for the session cache, derived from the durable state-file
/// path so `--state-file foo.bin` and its session cache travel
/// together without an extra flag.
pub fn session_path(state_file: &Path) -> std::path::PathBuf {
    let mut name = state_file.file_name().map(|n| n.to_os_string()).unwrap_or_default();
    name.push(".session");
    state_file.with_file_name(name)
}

/// Load the session cache if present. `Ok(None)` means "no session --
/// boot fresh from flash" (first run, or since the last `reboot`),
/// which is the normal, expected case, not an error.
pub fn load<const KEYS: usize, const L: usize>(path: &Path) -> Result<Option<LiveSettings<KEYS, L>>, SessionError> {
    let bytes = match fs::read(path) {
        Ok(bytes) => bytes,
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => return Ok(None),
        Err(e) => return Err(SessionError::Io(e)),
    };
    decode_record::<KEYS, L>(&bytes).map(Some).map_err(SessionError::Corrupt)
}

/// Overwrite the session cache with the live settings -- called after
/// every subcommand except `reboot` (which instead calls [`clear`]).
pub fn save<const KEYS: usize, const L: usize>(
    path: &Path,
    configs: &[ActuationConfig; KEYS],
    layers: &[[Binding; KEYS]; L],
) -> Result<(), SessionError> {
    let mut buf = vec![0u8; record_len(KEYS, L)];
    let written = encode_record(configs, layers, &mut buf);
    buf.truncate(written);

    let tmp_path = path.with_extension("session.tmp");
    fs::write(&tmp_path, &buf).map_err(SessionError::Io)?;
    fs::rename(&tmp_path, path).map_err(SessionError::Io)?;
    Ok(())
}

/// Delete the session cache -- the `reboot` subcommand's entire
/// effect, modeling a power cycle: the next invocation finds no
/// session and boots fresh from the durable flash file instead.
/// Deleting an already-absent file is not an error (reboot is
/// idempotent).
pub fn clear(path: &Path) -> Result<(), SessionError> {
    match fs::remove_file(path) {
        Ok(()) => Ok(()),
        Err(e) if e.kind() == std::io::ErrorKind::NotFound => Ok(()),
        Err(e) => Err(SessionError::Io(e)),
    }
}
