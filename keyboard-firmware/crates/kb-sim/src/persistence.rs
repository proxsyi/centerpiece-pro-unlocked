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
//! Generic over the device shape's const dimensions, exactly like
//! `transport.rs` -- the same load/save logic backs both `--layout
//! demo` and `--layout full`. The on-disk header embeds those
//! dimensions (`KEYS`/`LAYERS`/`PROFILES`/`SECTOR_LEN`) as an
//! explicit shape fingerprint, so pointing `--state-file` at a file
//! written under a *different* `--layout` produces a specific,
//! actionable [`LoadError::ShapeMismatch`] instead of a generic
//! length-mismatch guess.
//!
//! File layout (fixed, versioned): `header (32 bytes) || PROFILES * 2
//! * SECTOR_LEN bytes (profile sectors) || 2 * 16 bytes
//!   (active-profile-selection sectors)`.
//!
//! **Legacy v1 compatibility.** Before the shape fingerprint fields
//! existed, `kb-sim` (committed as `4bfb377`) wrote a 16-byte header
//! (`magic(4) || version(4)=1 || 8 reserved zero bytes`) and only
//! ever had one device shape -- `shapes::demo`'s current dimensions
//! (`keys=6, layers=2, profiles=4, sector_len=32768`). That is not a
//! guess: it is read directly from that exact commit's
//! `persistence.rs` (`git show 4bfb377:.../persistence.rs`), not
//! inferred. [`load`] still recognizes that exact legacy header and
//! migrates it in place -- but *only* when the running build's shape
//! matches those exact historical dimensions byte-for-byte (i.e.
//! only `shapes::demo`; `shapes::full` did not exist in v1 and so can
//! never have a v1 file of its own, and `load` refuses to guess
//! otherwise). Before letting this run's own `save` overwrite the
//! original file in the new v2 format, [`load`] preserves the
//! untouched original v1 bytes alongside it at `<path>.v1.bak` (never
//! clobbering a pre-existing backup from an earlier migration).

use std::fs;
use std::io;
use std::path::Path;

use kb_core::storage::MockFlash;
use kb_core::ProfileBank;

const MAGIC: [u8; 4] = *b"KSIM";
/// Bumped if the on-disk *container* layout itself ever changes
/// (distinct from the shape fingerprint fields, which vary per
/// `--layout` and are checked separately) -- lets a stale file from
/// an older build be rejected with a clear error instead of being
/// misinterpreted byte-for-byte. Bumped from 1 to 2 when the shape
/// fingerprint fields (keys/layers/profiles/sector_len) were added to
/// the header.
const FORMAT_VERSION: u32 = 2;
/// magic(4) + version(4) + keys(4) + layers(4) + profiles(4) +
/// sector_len(8) + reserved(4) = 32 bytes.
const HEADER_LEN: usize = 32;

/// The retired v1 container format's version number and header
/// length -- see the module doc's "Legacy v1 compatibility" section.
const LEGACY_V1_FORMAT_VERSION: u32 = 1;
const LEGACY_V1_HEADER_LEN: usize = 16;
/// The exact (and, since v1 never had a shape fingerprint, only ever
/// implicit) dimensions every v1 file was written against -- taken
/// directly from `4bfb377`'s `device_shape.rs`, not guessed. A v1
/// file can only ever be migrated when the running build's own shape
/// matches these exactly.
const LEGACY_V1_KEYS: u32 = 6;
const LEGACY_V1_LAYERS: u32 = 2;
const LEGACY_V1_PROFILES: u32 = 4;
const LEGACY_V1_SECTOR_LEN: u64 = 32_768;

fn expected_body_len(profiles: usize, sector_len: usize) -> usize {
    profiles * 2 * sector_len + 2 * 16
}

#[derive(Debug)]
pub enum LoadError {
    Io(io::Error),
    /// The file does not start with this format's magic bytes --
    /// almost certainly not a `kb-sim` state file at all.
    NotAStateFile,
    /// The file is a `kb-sim` state file, but from an incompatible
    /// container format version (predates the shape fingerprint
    /// header fields, or some future format this build predates).
    IncompatibleVersion { found: u32, expected: u32 },
    /// Right magic and version, but the embedded shape fingerprint
    /// (keys/layers/profiles/sector_len) does not match this
    /// invocation's `--layout` -- e.g. a `demo6` state file loaded
    /// while running `--layout full`.
    ShapeMismatch {
        found_keys: u32,
        expected_keys: u32,
        found_layers: u32,
        expected_layers: u32,
        found_profiles: u32,
        expected_profiles: u32,
        found_sector_len: u64,
        expected_sector_len: u64,
    },
    /// Right magic, version, and shape fingerprint, but the body is
    /// the wrong length -- truncated file or disk corruption (less
    /// likely than a shape mismatch, since the fingerprint already
    /// matched).
    TruncatedOrCorruptLength { found: usize, expected: usize },
    /// The file is a legacy v1 state file (no shape fingerprint),
    /// but this build's own shape does not match the exact
    /// dimensions every v1 file was ever written against (see the
    /// module doc) -- a v1 file can only ever be `shapes::demo`'s
    /// shape, so this fires for e.g. `--layout full`, where no v1
    /// file could ever legitimately belong.
    LegacyV1ShapeMismatch {
        expected_keys: u32,
        expected_layers: u32,
        expected_profiles: u32,
        expected_sector_len: u64,
    },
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
                 -- refusing to guess; move the old file aside or point --state-file at a fresh path"
            ),
            LoadError::ShapeMismatch {
                found_keys,
                expected_keys,
                found_layers,
                expected_layers,
                found_profiles,
                expected_profiles,
                found_sector_len,
                expected_sector_len,
            } => write!(
                f,
                "state file shape (keys={found_keys} layers={found_layers} profiles={found_profiles} \
                 sector_len={found_sector_len}) does not match this invocation's --layout shape \
                 (keys={expected_keys} layers={expected_layers} profiles={expected_profiles} \
                 sector_len={expected_sector_len}) -- this file was written under a different --layout; \
                 use the matching --layout or point --state-file at a fresh path"
            ),
            LoadError::TruncatedOrCorruptLength { found, expected } => write!(
                f,
                "state file is {found} bytes, expected exactly {expected} for this build's device shape \
                 -- it looks truncated or corrupted at the container level (distinct from a single \
                 damaged profile record, which kb-core already recovers from safely); refusing to load \
                 a partial file to avoid silently discarding profile data. Move it aside to start fresh."
            ),
            LoadError::LegacyV1ShapeMismatch { expected_keys, expected_layers, expected_profiles, expected_sector_len } => write!(
                f,
                "state file is in the retired v1 format (no shape fingerprint), which only ever existed \
                 for the shape keys={expected_keys} layers={expected_layers} profiles={expected_profiles} \
                 sector_len={expected_sector_len} -- this build's --layout shape does not match, so this \
                 file cannot be a legitimate v1 file for it; refusing to guess. Point --state-file at a \
                 fresh path, or load it with the --layout whose shape is keys=6 layers=2 profiles=4 \
                 sector_len=32768."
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

/// Load a [`ProfileBank`] from `path`, returning whether this call
/// migrated a legacy v1 file (see the module doc) so the caller can
/// surface that to the user. A missing file is a normal, expected
/// "first run" state, not an error -- returns a blank bank (no
/// profiles saved, profile 0 selected) exactly like
/// [`ProfileBank::new_blank`]. An existing file that fails to parse
/// at the *container* level (wrong magic/version/shape/length) is a
/// hard [`LoadError`] rather than a silent fallback, so an
/// interrupted or corrupted write -- or a file from the wrong
/// `--layout` -- is never mistaken for "nothing saved yet."
///
/// A single damaged *profile record* inside an otherwise well-formed
/// file is **not** an error here -- that is the scenario
/// `kb_core::storage::Store`/`ProfileBank` already recover from
/// safely (checksum rejection, fall back to documented defaults);
/// this function only validates the container.
pub fn load<const SECTOR_LEN: usize, const KEYS: usize, const L: usize, const PROFILES: usize>(
    path: &Path,
) -> Result<(ProfileBank<SECTOR_LEN, KEYS, L, PROFILES>, bool), LoadError> {
    let bytes = match fs::read(path) {
        Ok(bytes) => bytes,
        Err(e) if e.kind() == io::ErrorKind::NotFound => return Ok((ProfileBank::new_blank(), false)),
        Err(e) => return Err(e.into()),
    };

    if bytes.len() < 8 || bytes[0..4] != MAGIC {
        return Err(LoadError::NotAStateFile);
    }
    let found_version = u32::from_le_bytes([bytes[4], bytes[5], bytes[6], bytes[7]]);

    if found_version == LEGACY_V1_FORMAT_VERSION {
        let bank = load_legacy_v1::<SECTOR_LEN, KEYS, L, PROFILES>(&bytes)?;
        preserve_legacy_v1_original(path)?;
        return Ok((bank, true));
    }
    if found_version != FORMAT_VERSION {
        return Err(LoadError::IncompatibleVersion { found: found_version, expected: FORMAT_VERSION });
    }
    if bytes.len() < HEADER_LEN {
        return Err(LoadError::TruncatedOrCorruptLength { found: bytes.len(), expected: HEADER_LEN });
    }

    let found_keys = u32::from_le_bytes(bytes[8..12].try_into().unwrap());
    let found_layers = u32::from_le_bytes(bytes[12..16].try_into().unwrap());
    let found_profiles = u32::from_le_bytes(bytes[16..20].try_into().unwrap());
    let found_sector_len = u64::from_le_bytes(bytes[20..28].try_into().unwrap());
    let (expected_keys, expected_layers, expected_profiles, expected_sector_len) =
        (KEYS as u32, L as u32, PROFILES as u32, SECTOR_LEN as u64);
    if found_keys != expected_keys
        || found_layers != expected_layers
        || found_profiles != expected_profiles
        || found_sector_len != expected_sector_len
    {
        return Err(LoadError::ShapeMismatch {
            found_keys,
            expected_keys,
            found_layers,
            expected_layers,
            found_profiles,
            expected_profiles,
            found_sector_len,
            expected_sector_len,
        });
    }

    let body = &bytes[HEADER_LEN..];
    let expected = expected_body_len(PROFILES, SECTOR_LEN);
    if body.len() != expected {
        return Err(LoadError::TruncatedOrCorruptLength { found: body.len(), expected });
    }

    Ok((decode_body::<SECTOR_LEN, KEYS, L, PROFILES>(body), false))
}

/// Decode the `profile sectors || selected-profile sectors` body
/// shared by both the current (v2) and legacy (v1) container
/// formats -- the sector encoding itself never changed between them,
/// only the header did.
fn decode_body<const SECTOR_LEN: usize, const KEYS: usize, const L: usize, const PROFILES: usize>(
    body: &[u8],
) -> ProfileBank<SECTOR_LEN, KEYS, L, PROFILES> {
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

    ProfileBank::from_flash(profile_sectors, selected_sectors)
}

/// Decode a legacy v1 file's body -- only ever valid when this
/// build's own shape matches the exact historical v1 dimensions (see
/// the module doc); any other shape is a hard
/// [`LoadError::LegacyV1ShapeMismatch`], never a guess.
fn load_legacy_v1<const SECTOR_LEN: usize, const KEYS: usize, const L: usize, const PROFILES: usize>(
    bytes: &[u8],
) -> Result<ProfileBank<SECTOR_LEN, KEYS, L, PROFILES>, LoadError> {
    if KEYS as u32 != LEGACY_V1_KEYS
        || L as u32 != LEGACY_V1_LAYERS
        || PROFILES as u32 != LEGACY_V1_PROFILES
        || SECTOR_LEN as u64 != LEGACY_V1_SECTOR_LEN
    {
        return Err(LoadError::LegacyV1ShapeMismatch {
            expected_keys: LEGACY_V1_KEYS,
            expected_layers: LEGACY_V1_LAYERS,
            expected_profiles: LEGACY_V1_PROFILES,
            expected_sector_len: LEGACY_V1_SECTOR_LEN,
        });
    }

    let body_expected = expected_body_len(PROFILES, SECTOR_LEN);
    if bytes.len() < LEGACY_V1_HEADER_LEN {
        return Err(LoadError::TruncatedOrCorruptLength {
            found: bytes.len(),
            expected: LEGACY_V1_HEADER_LEN + body_expected,
        });
    }
    let body = &bytes[LEGACY_V1_HEADER_LEN..];
    if body.len() != body_expected {
        return Err(LoadError::TruncatedOrCorruptLength { found: body.len(), expected: body_expected });
    }

    Ok(decode_body::<SECTOR_LEN, KEYS, L, PROFILES>(body))
}

/// Preserve a legacy v1 file's exact original bytes at `<path>.v1.bak`
/// before this run's eventual `save()` overwrites `path` in the new
/// v2 format -- "keep older state readable... preserve originals"
/// (see the module doc). Never clobbers a pre-existing backup (e.g.
/// from an earlier migration of the same file), so re-running this
/// binary repeatedly against an already-migrated file does not lose
/// the one true original.
fn preserve_legacy_v1_original(path: &Path) -> Result<(), LoadError> {
    let backup_path = legacy_v1_backup_path(path);
    if backup_path.exists() {
        return Ok(());
    }
    fs::copy(path, &backup_path)?;
    Ok(())
}

/// `<path>.v1.bak`, appended to the full file name (not
/// `Path::with_extension`, which would replace `path`'s existing
/// extension instead of appending to it -- e.g. `state.bin` must
/// back up to `state.bin.v1.bak`, not `state.v1.bak`).
pub fn legacy_v1_backup_path(path: &Path) -> std::path::PathBuf {
    let mut name = path.file_name().map(|n| n.to_os_string()).unwrap_or_default();
    name.push(".v1.bak");
    path.with_file_name(name)
}

/// Flush `bank`'s raw sector bytes back to `path`, overwriting it.
/// Consumes `bank` (mirrors `ProfileBank::into_parts`'s ownership) --
/// callers that still need the bank after saving should not call this
/// until they are done with it for this process run, matching how a
/// real flash write is the last thing you'd do before the CLI exits.
pub fn save<const SECTOR_LEN: usize, const KEYS: usize, const L: usize, const PROFILES: usize>(
    path: &Path,
    bank: ProfileBank<SECTOR_LEN, KEYS, L, PROFILES>,
) -> Result<(), LoadError> {
    let (profile_sectors, selected_sectors) = bank.into_parts();

    let mut out = Vec::with_capacity(HEADER_LEN + expected_body_len(PROFILES, SECTOR_LEN));
    out.extend_from_slice(&MAGIC);
    out.extend_from_slice(&FORMAT_VERSION.to_le_bytes());
    out.extend_from_slice(&(KEYS as u32).to_le_bytes());
    out.extend_from_slice(&(L as u32).to_le_bytes());
    out.extend_from_slice(&(PROFILES as u32).to_le_bytes());
    out.extend_from_slice(&(SECTOR_LEN as u64).to_le_bytes());
    out.extend_from_slice(&[0u8; 4]); // reserved for future use, zero-filled
    debug_assert_eq!(out.len(), HEADER_LEN);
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
