//! Durable local simulated storage: serializes a
//! [`kb_core::profiles::ProfileBank`]'s raw "flash" sector bytes to a
//! single file on disk and reconstructs it on the next run.
//!
//! This is explicitly **not** a real flash driver and never touches
//! real hardware -- it is the host-side stand-in for the same
//! [`kb_core::storage::MockFlash`] offline fixture `kb-core`'s own
//! tests use, just made to survive between separate CLI process
//! invocations instead of living only within one test function. Kept
//! in its own module, isolated from [`crate::transport`] (the
//! synthetic companion-protocol/report transport), so that a future
//! real-USB transport could be dropped in without touching how this
//! CLI persists profile data, and vice versa -- a future real flash
//! backend could replace this file without touching the transport.
//!
//! File layout (fixed, versioned by a magic+shape header so a
//! mismatched file is detected rather than silently misread):
//! `header (16 bytes) || PROFILES * 2 * SECTOR_LEN bytes (profile
//! sectors) || 2 * 16 bytes (active-profile-selection sectors)`.

use std::fs;
use std::io;
use std::path::Path;

use kb_core::storage::MockFlash;
use kb_core::ProfileBank;

use crate::device_shape::{KEYS, LAYERS, PROFILES, SECTOR_LEN};

const MAGIC: [u8; 4] = *b"KSIM";
/// Bumped if the on-disk layout ever changes shape; lets a stale file
/// from an older build be rejected with a clear error instead of
/// being misinterpreted byte-for-byte.
const FORMAT_VERSION: u32 = 1;
const HEADER_LEN: usize = 16;

fn expected_body_len() -> usize {
    PROFILES * 2 * SECTOR_LEN + 2 * 16
}

#[derive(Debug)]
pub enum LoadError {
    Io(io::Error),
    /// The file does not start with this format's magic bytes --
    /// almost certainly not a `kb-sim` state file at all.
    NotAStateFile,
    /// The file is a `kb-sim` state file, but from an incompatible
    /// format/shape version (different `FORMAT_VERSION`, or a build
    /// with a different `KEYS`/`LAYERS`/`PROFILES`/`SECTOR_LEN`).
    IncompatibleVersion { found: u32, expected: u32 },
    /// Right magic and version, but the body is the wrong length for
    /// this build's device shape -- truncated file, disk corruption,
    /// or (less likely, since version matched) a crafted file.
    TruncatedOrCorruptLength { found: usize, expected: usize },
}

impl std::fmt::Display for LoadError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            LoadError::Io(e) => write!(f, "could not read state file: {e}"),
            LoadError::NotAStateFile => {
                write!(f, "file does not look like a kb-sim state file (bad magic)")
            }
            LoadError::IncompatibleVersion { found, expected } => write!(
                f,
                "state file format version {found} is incompatible with this build's version {expected} \
                 (built with a different device shape?) -- refusing to guess; move the old file aside \
                 or point --state-file at a fresh path"
            ),
            LoadError::TruncatedOrCorruptLength { found, expected } => write!(
                f,
                "state file is {found} bytes, expected exactly {expected} for this build's device shape \
                 -- it looks truncated or corrupted at the container level (distinct from a single \
                 damaged profile record, which kb-core already recovers from safely); refusing to load \
                 a partial file to avoid silently discarding profile data. Move it aside to start fresh."
            ),
        }
    }
}

impl std::error::Error for LoadError {}

impl From<io::Error> for LoadError {
    fn from(e: io::Error) -> Self {
        LoadError::Io(e)
    }
}

pub type SimProfileBank = ProfileBank<SECTOR_LEN, KEYS, LAYERS, PROFILES>;

/// Load a [`SimProfileBank`] from `path`. A missing file is a normal,
/// expected "first run" state, not an error -- returns a blank bank
/// (no profiles saved, profile 0 selected) exactly like
/// [`ProfileBank::new_blank`]. An existing file that fails to parse
/// at the *container* level (wrong magic/version/length) is a hard
/// [`LoadError`] rather than a silent fallback, so an interrupted or
/// corrupted write is never mistaken for "nothing saved yet."
///
/// A single damaged *profile record* inside an otherwise well-formed
/// file is **not** an error here -- that is the scenario
/// `kb_core::storage::Store`/`ProfileBank` already recover from
/// safely (checksum rejection, fall back to documented defaults);
/// this function only validates the container.
pub fn load(path: &Path) -> Result<SimProfileBank, LoadError> {
    let bytes = match fs::read(path) {
        Ok(bytes) => bytes,
        Err(e) if e.kind() == io::ErrorKind::NotFound => return Ok(ProfileBank::new_blank()),
        Err(e) => return Err(e.into()),
    };

    if bytes.len() < HEADER_LEN || bytes[0..4] != MAGIC {
        return Err(LoadError::NotAStateFile);
    }
    let found_version = u32::from_le_bytes([bytes[4], bytes[5], bytes[6], bytes[7]]);
    if found_version != FORMAT_VERSION {
        return Err(LoadError::IncompatibleVersion { found: found_version, expected: FORMAT_VERSION });
    }

    let body = &bytes[HEADER_LEN..];
    let expected = expected_body_len();
    if body.len() != expected {
        return Err(LoadError::TruncatedOrCorruptLength { found: body.len(), expected });
    }

    let mut offset = 0;
    let profile_sectors: [[MockFlash<SECTOR_LEN>; 2]; PROFILES] = core::array::from_fn(|_| {
        core::array::from_fn(|_| {
            let chunk = &body[offset..offset + SECTOR_LEN];
            offset += SECTOR_LEN;
            let mut flash = MockFlash::<SECTOR_LEN>::new_erased();
            flash.program(chunk);
            flash
        })
    });
    let selected_sectors: [MockFlash<16>; 2] = core::array::from_fn(|_| {
        let chunk = &body[offset..offset + 16];
        offset += 16;
        let mut flash = MockFlash::<16>::new_erased();
        flash.program(chunk);
        flash
    });

    Ok(ProfileBank::from_flash(profile_sectors, selected_sectors))
}

/// Flush `bank`'s raw sector bytes back to `path`, overwriting it.
/// Consumes `bank` (mirrors `ProfileBank::into_parts`'s ownership) --
/// callers that still need the bank after saving should not call this
/// until they are done with it for this process run, matching how a
/// real flash write is the last thing you'd do before the CLI exits.
pub fn save(path: &Path, bank: SimProfileBank) -> Result<(), LoadError> {
    let (profile_sectors, selected_sectors) = bank.into_parts();

    let mut out = Vec::with_capacity(HEADER_LEN + expected_body_len());
    out.extend_from_slice(&MAGIC);
    out.extend_from_slice(&FORMAT_VERSION.to_le_bytes());
    out.extend_from_slice(&[0u8; 8]); // reserved for future use, zero-filled
    for profile in &profile_sectors {
        for sector in profile {
            out.extend_from_slice(sector.read());
        }
    }
    for sector in &selected_sectors {
        out.extend_from_slice(sector.read());
    }

    // Write to a temp file then rename, so a process interrupted
    // mid-write leaves the previous good file intact instead of a
    // half-written one -- the host-filesystem equivalent of this
    // project's own two-sector promote-after-verify flash discipline.
    let tmp_path = path.with_extension("tmp");
    fs::write(&tmp_path, &out)?;
    fs::rename(&tmp_path, path)?;
    Ok(())
}
