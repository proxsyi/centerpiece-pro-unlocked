//! Power-safe calibration/keymap persistence fixtures (offline only).
//!
//! Models a classic, widely-used no_std-friendly "write to the inactive
//! slot, then promote" persistence scheme -- not vendor-specific, and
//! not yet backed by any real flash driver. `MockFlash` below is a
//! host/test-only simulation of a one-direction NOR-flash sector
//! (`erase()` sets every byte to `0xFF`; `program()` can only clear
//! bits, never set them, matching real flash semantics closely enough
//! to exercise "interrupted write" and "corrupted sector" recovery paths
//! honestly, not just a happy-path roundtrip). See
//! `docs/KEYMAP-PERSISTENCE.md` and `BUILD-LOG.md` for what's verified
//! versus still a fixture.
//!
//! This module defines the record format and the two-sector recovery
//! policy to satisfy `REBUILD-ROADMAP.md` milestone 4's exit evidence
//! ("black-box fixtures, restart/persistence tests ... pass") *before*
//! any real storage code exists. It is not wired to any real flash
//! peripheral, and it does not claim the stock device's actual on-flash
//! layout -- `docs/HARDWARE-SOFTWARE-MAP.md`/`KEYMAP-PERSISTENCE.md`
//! mark that as unconfirmed candidate evidence, not a verified fact.

use crate::actuation::ActuationConfig;
use crate::keycode::Keycode;
use crate::keymap::Binding;

pub const MAGIC: [u8; 4] = *b"KBF1";
pub const FORMAT_VERSION: u8 = 1;

/// Fixed per-key actuation-config encoding: actuation_point (u16 LE),
/// release_point (u16 LE), flags (u8, bit0 = rapid_trigger),
/// rt_sensitivity (u16 LE). 7 bytes.
pub const CONFIG_RECORD_LEN: usize = 7;

/// Fixed per-binding encoding: tag (u8) + 2 data bytes (u16 LE, meaning
/// depends on tag). 3 bytes. See `encode_binding`/`decode_binding`.
pub const BINDING_RECORD_LEN: usize = 3;

/// Bytes needed for one `encode_record`/`decode_record` payload (header
/// + configs + bindings + CRC), for `N` keys and `L` layers.
pub const fn record_len(n: usize, l: usize) -> usize {
    4 + 1 + 1 + 1 + n * CONFIG_RECORD_LEN + l * n * BINDING_RECORD_LEN + 2
}

fn encode_binding(binding: Binding) -> [u8; BINDING_RECORD_LEN] {
    let (tag, data): (u8, u16) = match binding {
        Binding::Key(code) => (0, code.0 as u16),
        Binding::Consumer(usage) => (1, usage),
        Binding::Transparent => (2, 0),
        Binding::LayerHold(layer) => (3, layer as u16),
        Binding::LayerToggle(layer) => (4, layer as u16),
        Binding::NoOp => (5, 0),
    };
    let [lo, hi] = data.to_le_bytes();
    [tag, lo, hi]
}

fn decode_binding(bytes: [u8; BINDING_RECORD_LEN], layer_count: usize) -> Option<Binding> {
    let data = u16::from_le_bytes([bytes[1], bytes[2]]);
    match bytes[0] {
        0 => Some(Binding::Key(Keycode(u8::try_from(data).ok()?))),
        1 => Some(Binding::Consumer(data)),
        2 if data == 0 => Some(Binding::Transparent),
        3 if data > 0 && usize::from(data) < layer_count => {
            Some(Binding::LayerHold(u8::try_from(data).ok()?))
        }
        4 if data > 0 && usize::from(data) < layer_count => {
            Some(Binding::LayerToggle(u8::try_from(data).ok()?))
        }
        5 if data == 0 => Some(Binding::NoOp),
        _ => None,
    }
}

fn encode_config(cfg: ActuationConfig) -> [u8; CONFIG_RECORD_LEN] {
    let mut out = [0u8; CONFIG_RECORD_LEN];
    out[0..2].copy_from_slice(&cfg.actuation_point.to_le_bytes());
    out[2..4].copy_from_slice(&cfg.release_point.to_le_bytes());
    out[4] = u8::from(cfg.rapid_trigger);
    out[5..7].copy_from_slice(&cfg.rt_sensitivity.to_le_bytes());
    out
}

fn decode_config(bytes: [u8; CONFIG_RECORD_LEN]) -> ActuationConfig {
    ActuationConfig {
        actuation_point: u16::from_le_bytes([bytes[0], bytes[1]]),
        release_point: u16::from_le_bytes([bytes[2], bytes[3]]),
        rapid_trigger: bytes[4] != 0,
        rt_sensitivity: u16::from_le_bytes([bytes[5], bytes[6]]),
    }
}

/// CRC-16/CCITT-FALSE (poly `0x1021`, init `0xFFFF`) -- a standard,
/// publicly documented checksum, not a vendor-specific algorithm.
pub fn crc16(data: &[u8]) -> u16 {
    let mut crc: u16 = 0xFFFF;
    for &byte in data {
        crc ^= (byte as u16) << 8;
        for _ in 0..8 {
            if crc & 0x8000 != 0 {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    crc
}

/// Serialize `N` actuation configs + `L` layers of `N` bindings each into
/// `buf` (header + payload + CRC). `buf` must be at least
/// `record_len(N, L)` bytes. Returns the number of bytes written.
pub fn encode_record<const N: usize, const L: usize>(
    configs: &[ActuationConfig; N],
    layers: &[[Binding; N]; L],
    buf: &mut [u8],
) -> usize {
    let len = record_len(N, L);
    assert!(buf.len() >= len, "buf too small for record_len(N, L)");
    let mut i = 0;
    buf[i..i + 4].copy_from_slice(&MAGIC);
    i += 4;
    buf[i] = FORMAT_VERSION;
    i += 1;
    buf[i] = N as u8;
    i += 1;
    buf[i] = L as u8;
    i += 1;
    for cfg in configs {
        buf[i..i + CONFIG_RECORD_LEN].copy_from_slice(&encode_config(*cfg));
        i += CONFIG_RECORD_LEN;
    }
    for layer in layers {
        for binding in layer {
            buf[i..i + BINDING_RECORD_LEN].copy_from_slice(&encode_binding(*binding));
            i += BINDING_RECORD_LEN;
        }
    }
    let crc = crc16(&buf[..i]);
    buf[i..i + 2].copy_from_slice(&crc.to_le_bytes());
    i + 2
}

/// Why `decode_record` rejected a byte slice. Each variant is checked
/// before claiming any payload bytes are trustworthy -- a caller must
/// never fall back to treating a rejected record as "mostly fine."
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DecodeError {
    TooShort,
    BadMagic,
    UnsupportedVersion(u8),
    SizeMismatch,
    ChecksumMismatch,
    BadBinding,
    BadConfig,
}

pub fn decode_record<const N: usize, const L: usize>(
    bytes: &[u8],
) -> Result<([ActuationConfig; N], [[Binding; N]; L]), DecodeError> {
    let len = record_len(N, L);
    if bytes.len() < len {
        return Err(DecodeError::TooShort);
    }
    let bytes = &bytes[..len];
    if bytes[0..4] != MAGIC {
        return Err(DecodeError::BadMagic);
    }
    if bytes[4] != FORMAT_VERSION {
        return Err(DecodeError::UnsupportedVersion(bytes[4]));
    }
    if N == 0 || L == 0 || bytes[5] as usize != N || bytes[6] as usize != L {
        return Err(DecodeError::SizeMismatch);
    }
    let crc_stored = u16::from_le_bytes([bytes[len - 2], bytes[len - 1]]);
    let crc_computed = crc16(&bytes[..len - 2]);
    if crc_stored != crc_computed {
        return Err(DecodeError::ChecksumMismatch);
    }

    let mut i = 7;
    let mut configs = [ActuationConfig {
        actuation_point: 0,
        release_point: 0,
        rapid_trigger: false,
        rt_sensitivity: 0,
    }; N];
    for cfg in configs.iter_mut() {
        let mut b = [0u8; CONFIG_RECORD_LEN];
        b.copy_from_slice(&bytes[i..i + CONFIG_RECORD_LEN]);
        let decoded = decode_config(b);
        if b[4] & !1 != 0 || !decoded.is_valid() {
            return Err(DecodeError::BadConfig);
        }
        *cfg = decoded;
        i += CONFIG_RECORD_LEN;
    }
    let mut layers = [[Binding::NoOp; N]; L];
    for layer in layers.iter_mut() {
        for binding in layer.iter_mut() {
            let mut b = [0u8; BINDING_RECORD_LEN];
            b.copy_from_slice(&bytes[i..i + BINDING_RECORD_LEN]);
            *binding = decode_binding(b, L).ok_or(DecodeError::BadBinding)?;
            i += BINDING_RECORD_LEN;
        }
    }
    Ok((configs, layers))
}

/// Host/test-only simulation of a one-direction-write NOR-flash sector:
/// `erase()` sets every byte to `0xFF`; `program()`/`program_partial()`
/// can only clear bits (AND them in), matching real flash semantics --
/// so a simulated power loss mid-program (modeled by only applying a
/// prefix of the bytes) leaves the rest of the sector still `0xFF`,
/// naturally producing a CRC mismatch on the next read: the same failure
/// signature a half-written real flash page would produce. This is not
/// a claim about the stock device's actual flash geometry or write
/// timing.
#[derive(Clone, Copy)]
pub struct MockFlash<const LEN: usize> {
    bytes: [u8; LEN],
}

impl<const LEN: usize> MockFlash<LEN> {
    pub const fn new_erased() -> Self {
        Self { bytes: [0xFF; LEN] }
    }

    pub fn erase(&mut self) {
        self.bytes = [0xFF; LEN];
    }

    /// Program `data` starting at offset 0, but only the first
    /// `applied_len` bytes actually transition (the rest stay erased) --
    /// simulating a power loss partway through the write. Pass
    /// `data.len()` (or anything `>=` it) for a clean, uninterrupted
    /// write.
    pub fn program_partial(&mut self, data: &[u8], applied_len: usize) {
        let applied_len = applied_len.min(data.len()).min(LEN);
        for (dst, &src) in self.bytes[..applied_len].iter_mut().zip(&data[..applied_len]) {
            *dst &= src; // flash program can only clear bits, never set them
        }
    }

    pub fn program(&mut self, data: &[u8]) {
        self.program_partial(data, data.len());
    }

    /// Fixture-only: clear one bit of an already-written sector,
    /// simulating a localized flash-cell corruption (a stuck/dropped
    /// bit) distinct from an interrupted *write* (`program_partial`)
    /// -- the byte must already be at least partially programmed for
    /// this to look like real corruption rather than an erase. Like
    /// real NOR flash, this can only ever clear a bit, never set one
    /// back to `1` (see this struct's module doc); `bit` is `0..8`
    /// (bit 0 = LSB). Out-of-range `offset` is a no-op, not a panic.
    pub fn corrupt_bit(&mut self, offset: usize, bit: u8) {
        if let Some(byte) = self.bytes.get_mut(offset) {
            *byte &= !(1u8 << (bit & 7));
        }
    }

    pub fn read(&self) -> &[u8] {
        &self.bytes
    }
}

impl<const LEN: usize> Default for MockFlash<LEN> {
    fn default() -> Self {
        Self::new_erased()
    }
}

fn decode_sector<const SECTOR_LEN: usize, const N: usize, const L: usize>(
    flash: &MockFlash<SECTOR_LEN>,
) -> Option<(u32, [ActuationConfig; N], [[Binding; N]; L])> {
    let bytes = flash.read();
    if bytes.len() < 4 {
        return None;
    }
    let generation = u32::from_le_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]);
    let (configs, layers) = decode_record::<N, L>(&bytes[4..]).ok()?;
    Some((generation, configs, layers))
}

/// Two-sector, power-safe store for one calibration+keymap record: a
/// save always targets the sector that is *not* currently considered
/// active, then the new sector becomes active only if its write is
/// complete and its checksum validates -- so an interrupted write never
/// corrupts the previously-good copy, and `load`'s view of "what's
/// current" is re-derivable purely from the embedded generation
/// counters, not from any volatile RAM-only flag (see
/// `Store::from_flash`, used to simulate a restart with no prior
/// in-memory state).
pub struct Store<const SECTOR_LEN: usize, const N: usize, const L: usize> {
    sectors: [MockFlash<SECTOR_LEN>; 2],
    /// Index of the sector holding the newest valid record, or `None` if
    /// neither sector currently decodes.
    active: Option<usize>,
}

impl<const SECTOR_LEN: usize, const N: usize, const L: usize> Store<SECTOR_LEN, N, L> {
    pub const fn new_blank() -> Self {
        Self {
            sectors: [MockFlash::new_erased(), MockFlash::new_erased()],
            active: None,
        }
    }

    /// Reconstruct a `Store` purely from on-"flash" bytes, as if just
    /// booted with no memory of which sector was last written -- this is
    /// the restart/persistence proof this module exists for.
    pub fn from_flash(sectors: [MockFlash<SECTOR_LEN>; 2]) -> Self {
        let mut store = Self {
            sectors,
            active: None,
        };
        store.rescan();
        store
    }

    /// Hand back the raw sector contents, e.g. to feed into
    /// `from_flash` and simulate a restart without losing "what's
    /// physically on flash."
    pub fn into_sectors(self) -> [MockFlash<SECTOR_LEN>; 2] {
        self.sectors
    }

    pub fn active_sector(&self) -> Option<usize> {
        self.active
    }

    fn rescan(&mut self) {
        let a = decode_sector::<SECTOR_LEN, N, L>(&self.sectors[0]);
        let b = decode_sector::<SECTOR_LEN, N, L>(&self.sectors[1]);
        self.active = match (a, b) {
            (Some((gen_a, ..)), Some((gen_b, ..))) => Some(if gen_b > gen_a { 1 } else { 0 }),
            (Some(_), None) => Some(0),
            (None, Some(_)) => Some(1),
            (None, None) => None,
        };
    }

    /// The most recently saved, valid calibration+keymap record, or
    /// `None` if neither sector currently decodes (both never written,
    /// or both corrupted) -- callers must treat `None` as an explicit
    /// "fall back to documented factory defaults" signal, never invent
    /// data to fill the gap.
    pub fn load(&self) -> Option<([ActuationConfig; N], [[Binding; N]; L])> {
        let idx = self.active?;
        decode_sector::<SECTOR_LEN, N, L>(&self.sectors[idx]).map(|(_, c, l)| (c, l))
    }

    fn next_generation(&self) -> u32 {
        match self
            .active
            .and_then(|idx| decode_sector::<SECTOR_LEN, N, L>(&self.sectors[idx]))
        {
            Some((generation, ..)) => generation.wrapping_add(1),
            None => 0,
        }
    }

    /// Normal, uninterrupted save: write to the currently-inactive
    /// sector (or sector 0 if neither is active yet), then re-derive
    /// which sector is active from what actually landed.
    pub fn save(&mut self, configs: &[ActuationConfig; N], layers: &[[Binding; N]; L]) {
        self.save_simulating_power_loss(configs, layers, usize::MAX);
    }

    /// Fixture-only: identical to `save`, but only `applied_bytes` of
    /// the sector write actually land, modeling a power loss mid-
    /// program. The target sector is erased first either way -- erase
    /// being effectively instantaneous/atomic is the one simplification
    /// this fixture deliberately makes (see the module doc comment); it
    /// does not model an interrupted *erase*.
    pub fn save_simulating_power_loss(
        &mut self,
        configs: &[ActuationConfig; N],
        layers: &[[Binding; N]; L],
        applied_bytes: usize,
    ) {
        let target = match self.active {
            Some(0) => 1,
            _ => 0,
        };
        let generation = self.next_generation();
        let mut buf = [0u8; SECTOR_LEN];
        buf[0..4].copy_from_slice(&generation.to_le_bytes());
        let record_bytes = encode_record::<N, L>(configs, layers, &mut buf[4..]);
        let total_len = 4 + record_bytes;

        self.sectors[target].erase();
        self.sectors[target].program_partial(&buf[..total_len], applied_bytes);
        self.rescan();
    }
}

impl<const SECTOR_LEN: usize, const N: usize, const L: usize> Default
    for Store<SECTOR_LEN, N, L>
{
    fn default() -> Self {
        Self::new_blank()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn sample_configs() -> [ActuationConfig; 2] {
        [
            ActuationConfig {
                actuation_point: 1200,
                release_point: 900,
                rapid_trigger: false,
                rt_sensitivity: 0,
            },
            ActuationConfig {
                actuation_point: 500,
                release_point: 0,
                rapid_trigger: true,
                rt_sensitivity: 300,
            },
        ]
    }

    fn sample_layers() -> [[Binding; 2]; 2] {
        [
            [Binding::LayerHold(1), Binding::Key(Keycode::A)],
            [Binding::NoOp, Binding::Consumer(0x00E9)],
        ]
    }

    #[test]
    fn record_roundtrips_exactly() {
        let configs = sample_configs();
        let layers = sample_layers();
        let mut buf = [0u8; record_len(2, 2)];
        let written = encode_record(&configs, &layers, &mut buf);
        assert_eq!(written, buf.len());

        let (decoded_configs, decoded_layers) =
            decode_record::<2, 2>(&buf).expect("valid record must decode");
        assert_eq!(decoded_configs, configs);
        assert_eq!(decoded_layers, layers);
    }

    #[test]
    fn corrupted_byte_anywhere_is_rejected_by_checksum() {
        let mut buf = [0u8; record_len(2, 2)];
        encode_record(&sample_configs(), &sample_layers(), &mut buf);
        for i in 0..buf.len() {
            let mut corrupted = buf;
            corrupted[i] ^= 0xFF;
            assert!(
                decode_record::<2, 2>(&corrupted).is_err(),
                "flipping byte {i} must be detected, not silently accepted"
            );
        }
    }

    #[test]
    fn bad_magic_and_wrong_shape_are_rejected_before_trusting_the_checksum() {
        let mut buf = [0u8; record_len(2, 2)];
        encode_record(&sample_configs(), &sample_layers(), &mut buf);

        let mut bad_magic = buf;
        bad_magic[0] = b'X';
        assert_eq!(decode_record::<2, 2>(&bad_magic), Err(DecodeError::BadMagic));

        // Decoding with the wrong N/L must fail cleanly, not panic or
        // read past the buffer.
        assert_eq!(
            decode_record::<3, 2>(&buf).unwrap_err(),
            DecodeError::TooShort
        );
    }

    #[test]
    fn checksum_valid_noncanonical_profile_fields_are_rejected() {
        let mut original = [0u8; record_len(2, 2)];
        encode_record(&sample_configs(), &sample_layers(), &mut original);
        let first_binding = 7 + 2 * CONFIG_RECORD_LEN;

        // Use a valid CRC so these assertions exercise semantic validation.
        for (offset, value) in [
            (7 + 4, 0x80),          // reserved configuration flag
            (7 + 3, 0xff),          // release greater than actuation
            (first_binding + 2, 1), // hold target exceeds the encoded u8 width
            (first_binding + 1, 2), // hold target outside the two-layer map
            (first_binding + 5, 1), // keycode above the encoded u8 width
            (first_binding + 7, 1), // NoOp must have no payload
        ] {
            let mut changed = original;
            changed[offset] = value;
            let end = changed.len() - 2;
            let crc = crc16(&changed[..end]).to_le_bytes();
            changed[end..].copy_from_slice(&crc);
            assert!(
                decode_record::<2, 2>(&changed).is_err(),
                "accepted invalid field {offset}"
            );
        }
    }

    #[test]
    fn mock_flash_erase_is_all_ones_and_program_can_only_clear_bits() {
        let mut flash: MockFlash<8> = MockFlash::new_erased();
        assert_eq!(flash.read(), [0xFF; 8]);

        flash.program(&[0x00, 0xF0, 0xFF, 0x01]);
        assert_eq!(&flash.read()[..4], &[0x00, 0xF0, 0xFF, 0x01]);
        assert_eq!(&flash.read()[4..], &[0xFF; 4]);

        // Programming again without erasing can only clear further
        // bits, never set previously-cleared ones back -- 0x0F ANDed
        // with the existing 0xF0 is 0x00, not 0xFF.
        flash.program(&[0xFF, 0x0F]);
        assert_eq!(flash.read()[0], 0x00);
        assert_eq!(flash.read()[1], 0x00);
    }

    #[test]
    fn save_then_load_roundtrips_through_a_blank_store() {
        let mut store: Store<64, 2, 2> = Store::new_blank();
        assert_eq!(store.load(), None, "nothing saved yet");

        let configs = sample_configs();
        let layers = sample_layers();
        store.save(&configs, &layers);

        let (loaded_configs, loaded_layers) = store.load().expect("just-saved record must load");
        assert_eq!(loaded_configs, configs);
        assert_eq!(loaded_layers, layers);
    }

    #[test]
    fn restart_rederives_active_sector_purely_from_flash_contents() {
        let mut store: Store<64, 2, 2> = Store::new_blank();
        let configs = sample_configs();
        let layers = sample_layers();
        store.save(&configs, &layers);
        let active_before = store.active_sector();

        // Simulate a full power-cycle: nothing survives except the raw
        // sector bytes, fed into a brand-new Store with no prior state.
        let sectors = store.into_sectors();
        let restarted: Store<64, 2, 2> = Store::from_flash(sectors);

        assert_eq!(restarted.active_sector(), active_before);
        assert_eq!(restarted.load(), Some((configs, layers)));
    }

    #[test]
    fn second_save_always_targets_the_other_sector_than_the_active_one() {
        let mut store: Store<64, 2, 2> = Store::new_blank();
        store.save(&sample_configs(), &sample_layers());
        let first_active = store.active_sector().unwrap();

        let mut second_configs = sample_configs();
        second_configs[0].actuation_point = 2000;
        store.save(&second_configs, &sample_layers());
        let second_active = store.active_sector().unwrap();

        assert_ne!(
            first_active, second_active,
            "a save must never target the sector it just promoted"
        );
        assert_eq!(store.load().unwrap().0, second_configs);
    }

    #[test]
    fn interrupted_second_save_leaves_the_first_good_copy_intact() {
        let mut store: Store<64, 2, 2> = Store::new_blank();
        let first_configs = sample_configs();
        store.save(&first_configs, &sample_layers());
        let first_active = store.active_sector().unwrap();

        // Simulate a power loss partway through the *second* save --
        // only the first 6 bytes (less than even the generation header)
        // actually land.
        let mut second_configs = sample_configs();
        second_configs[0].actuation_point = 9999;
        store.save_simulating_power_loss(&second_configs, &sample_layers(), 6);

        assert_eq!(
            store.active_sector(),
            Some(first_active),
            "the interrupted write's target sector must not become active"
        );
        assert_eq!(
            store.load().unwrap().0,
            first_configs,
            "the previously-good record must still be exactly what loads"
        );

        // And this must hold just as well after a simulated restart --
        // proving the power-safety property isn't an artifact of
        // in-memory `active` bookkeeping that happened to survive.
        let restarted: Store<64, 2, 2> = Store::from_flash(store.into_sectors());
        assert_eq!(restarted.load().unwrap().0, first_configs);
    }

    #[test]
    fn both_sectors_corrupted_or_blank_loads_as_an_explicit_none() {
        let store: Store<64, 2, 2> = Store::new_blank();
        assert_eq!(
            store.load(),
            None,
            "a store that has never been written must not fabricate a record"
        );

        // A store whose only sector write was itself interrupted beyond
        // recovery (here: 0 bytes applied, so the sector stays fully
        // erased) must behave identically -- still an explicit None, not
        // a zeroed-out "looks valid" record.
        let mut interrupted: Store<64, 2, 2> = Store::new_blank();
        interrupted.save_simulating_power_loss(&sample_configs(), &sample_layers(), 0);
        assert_eq!(interrupted.load(), None);
    }
}
