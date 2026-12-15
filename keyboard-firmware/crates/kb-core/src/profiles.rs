//! Multi-profile support on top of `storage::Store` (offline only).
//!
//! `REBUILD-ROADMAP.md` milestone 4 lists "profiles" as a baseline
//! capability distinct from plain calibration/keymap persistence: more
//! than one named configuration, selectable at runtime, each
//! independently saved/loaded. This module adds that on top of the
//! already-verified `Store` two-sector power-safety scheme rather than
//! replacing it: a `ProfileBank` is just `PROFILES` independent `Store`s
//! plus one small, separately power-safe "which profile is selected"
//! record (`ActiveProfileStore`) using the identical two-sector
//! promote-after-verify pattern, just for a one-byte payload instead of
//! a full calibration+keymap record.
//!
//! As with `storage.rs`, this is original design with no real flash
//! driver behind it, and it is not a claim about how (or whether) the
//! stock device actually supports multiple profiles -- that remains
//! unconfirmed candidate evidence per `docs/HARDWARE-SOFTWARE-MAP.md`.

use crate::actuation::ActuationConfig;
use crate::keymap::Binding;
use crate::storage::{crc16, MockFlash, Store};

const ACTIVE_PROFILE_MAGIC: [u8; 4] = *b"PBI1";
const ACTIVE_PROFILE_VERSION: u8 = 1;
/// generation(4) + magic(4) + version(1) + value(1) + crc16(2) = 12 bytes.
const ACTIVE_PROFILE_RECORD_LEN: usize = 12;

fn encode_active_profile(generation: u32, value: u8) -> [u8; ACTIVE_PROFILE_RECORD_LEN] {
    let mut buf = [0u8; ACTIVE_PROFILE_RECORD_LEN];
    buf[0..4].copy_from_slice(&generation.to_le_bytes());
    buf[4..8].copy_from_slice(&ACTIVE_PROFILE_MAGIC);
    buf[8] = ACTIVE_PROFILE_VERSION;
    buf[9] = value;
    let crc = crc16(&buf[..10]);
    buf[10..12].copy_from_slice(&crc.to_le_bytes());
    buf
}

fn decode_active_profile(bytes: &[u8]) -> Option<(u32, u8)> {
    if bytes.len() < ACTIVE_PROFILE_RECORD_LEN {
        return None;
    }
    let generation = u32::from_le_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]);
    if bytes[4..8] != ACTIVE_PROFILE_MAGIC || bytes[8] != ACTIVE_PROFILE_VERSION {
        return None;
    }
    let crc_stored = u16::from_le_bytes([bytes[10], bytes[11]]);
    if crc16(&bytes[..10]) != crc_stored {
        return None;
    }
    Some((generation, bytes[9]))
}

/// Two-sector, power-safe store for a single `u8` ("which profile is
/// selected") -- the exact same promote-after-verify policy as
/// `storage::Store`, just sized for a one-byte payload instead of a full
/// calibration+keymap record, so selecting a profile can never corrupt
/// the previous selection on an interrupted write any more than saving a
/// profile's own data can.
pub struct ActiveProfileStore<const SECTOR_LEN: usize> {
    sectors: [MockFlash<SECTOR_LEN>; 2],
    active: Option<usize>,
}

impl<const SECTOR_LEN: usize> ActiveProfileStore<SECTOR_LEN> {
    pub const fn new_blank() -> Self {
        Self {
            sectors: [MockFlash::new_erased(), MockFlash::new_erased()],
            active: None,
        }
    }

    pub fn from_flash(sectors: [MockFlash<SECTOR_LEN>; 2]) -> Self {
        let mut store = Self {
            sectors,
            active: None,
        };
        store.rescan();
        store
    }

    pub fn into_sectors(self) -> [MockFlash<SECTOR_LEN>; 2] {
        self.sectors
    }

    fn rescan(&mut self) {
        let a = decode_active_profile(self.sectors[0].read());
        let b = decode_active_profile(self.sectors[1].read());
        self.active = match (a, b) {
            (Some((gen_a, ..)), Some((gen_b, ..))) => Some(if gen_b > gen_a { 1 } else { 0 }),
            (Some(_), None) => Some(0),
            (None, Some(_)) => Some(1),
            (None, None) => None,
        };
    }

    /// The saved value, or `None` if neither sector currently decodes
    /// (never written, or both corrupted) -- callers must treat this as
    /// an explicit "fall back to a documented default," never invent one.
    pub fn load(&self) -> Option<u8> {
        let idx = self.active?;
        decode_active_profile(self.sectors[idx].read()).map(|(_, v)| v)
    }

    pub fn save(&mut self, value: u8) {
        self.save_simulating_power_loss(value, usize::MAX);
    }

    /// Fixture-only: identical to `save`, but only `applied_bytes` of the
    /// write actually land, modeling a power loss mid-program -- same
    /// purpose as `Store::save_simulating_power_loss`.
    pub fn save_simulating_power_loss(&mut self, value: u8, applied_bytes: usize) {
        let target = match self.active {
            Some(0) => 1,
            _ => 0,
        };
        let generation = match self.active.and_then(|idx| decode_active_profile(self.sectors[idx].read())) {
            Some((generation, ..)) => generation.wrapping_add(1),
            None => 0,
        };
        let buf = encode_active_profile(generation, value);
        self.sectors[target].erase();
        self.sectors[target].program_partial(&buf, applied_bytes);
        self.rescan();
    }
}

impl<const SECTOR_LEN: usize> Default for ActiveProfileStore<SECTOR_LEN> {
    fn default() -> Self {
        Self::new_blank()
    }
}

/// `PROFILES` independent calibration+keymap `Store`s, plus one
/// power-safe "which profile is currently selected" record. Profile 0 is
/// the documented fallback when nothing has ever been selected (a fresh
/// `ProfileBank`, or one restored from completely blank flash) --
/// `selected_profile` never panics or returns an out-of-range index.
pub struct ProfileBank<const SECTOR_LEN: usize, const N: usize, const L: usize, const PROFILES: usize>
{
    profiles: [Store<SECTOR_LEN, N, L>; PROFILES],
    selected: ActiveProfileStore<16>,
}

impl<const SECTOR_LEN: usize, const N: usize, const L: usize, const PROFILES: usize>
    ProfileBank<SECTOR_LEN, N, L, PROFILES>
{
    pub fn new_blank() -> Self {
        Self {
            profiles: core::array::from_fn(|_| Store::new_blank()),
            selected: ActiveProfileStore::new_blank(),
        }
    }

    /// Reconstruct purely from on-"flash" bytes, as if just booted with
    /// no memory of prior state -- the restart/persistence proof this
    /// module (and `storage::Store` before it) exists for.
    pub fn from_flash(
        profile_sectors: [[MockFlash<SECTOR_LEN>; 2]; PROFILES],
        selected_sectors: [MockFlash<16>; 2],
    ) -> Self {
        Self {
            profiles: core::array::from_fn(|i| Store::from_flash(profile_sectors[i])),
            selected: ActiveProfileStore::from_flash(selected_sectors),
        }
    }

    #[allow(clippy::type_complexity)]
    pub fn into_parts(self) -> ([[MockFlash<SECTOR_LEN>; 2]; PROFILES], [MockFlash<16>; 2]) {
        let profile_sectors = self.profiles.map(|store| store.into_sectors());
        (profile_sectors, self.selected.into_sectors())
    }

    /// Index of the profile considered active, re-derivable purely from
    /// flash contents (see `from_flash`). Falls back to `0` if nothing
    /// has ever been selected, or if a saved index is out of range for
    /// the current `PROFILES` -- never panics, never fabricates an
    /// arbitrary profile.
    pub fn selected_profile(&self) -> usize {
        match self.selected.load() {
            Some(value) if (value as usize) < PROFILES => value as usize,
            _ => 0,
        }
    }

    /// Switch the selected profile. Returns `false` (no change) for an
    /// out-of-range index.
    pub fn select_profile(&mut self, index: usize) -> bool {
        if index >= PROFILES {
            return false;
        }
        self.selected.save(index as u8);
        true
    }

    pub fn save_profile(
        &mut self,
        index: usize,
        configs: &[ActuationConfig; N],
        layers: &[[Binding; N]; L],
    ) -> bool {
        match self.profiles.get_mut(index) {
            Some(store) => {
                store.save(configs, layers);
                true
            }
            None => false,
        }
    }

    /// Fixture-only: identical to `save_profile`, but only
    /// `applied_bytes` of the underlying sector write actually land --
    /// see `storage::Store::save_simulating_power_loss`. Models a power
    /// loss partway through persisting one specific profile slot.
    /// Returns `false` (no attempt made) for an out-of-range index,
    /// exactly like `save_profile`.
    pub fn save_profile_simulating_power_loss(
        &mut self,
        index: usize,
        configs: &[ActuationConfig; N],
        layers: &[[Binding; N]; L],
        applied_bytes: usize,
    ) -> bool {
        match self.profiles.get_mut(index) {
            Some(store) => {
                store.save_simulating_power_loss(configs, layers, applied_bytes);
                true
            }
            None => false,
        }
    }

    pub fn load_profile(&self, index: usize) -> Option<([ActuationConfig; N], [[Binding; N]; L])> {
        self.profiles.get(index)?.load()
    }

    pub fn save_selected(&mut self, configs: &[ActuationConfig; N], layers: &[[Binding; N]; L]) {
        let idx = self.selected_profile();
        // `selected_profile()` is always `< PROFILES` by construction, so
        // this cannot hit the `false`/no-op branch.
        self.save_profile(idx, configs, layers);
    }

    pub fn load_selected(&self) -> Option<([ActuationConfig; N], [[Binding; N]; L])> {
        self.load_profile(self.selected_profile())
    }

    /// [`ProfileBank::load_selected`], but falling back to a
    /// caller-supplied, explicitly documented default instead of
    /// returning `None` when the selected profile has never been saved
    /// *or* its stored record no longer decodes (both sectors blank or
    /// corrupted past checksum recovery -- `storage::Store::load`'s own
    /// doc comment). This is the one place in this module that ever
    /// substitutes data for a load that didn't decode; it never
    /// fabricates a value out of thin air -- `defaults` is supplied by
    /// the caller (the firmware's own documented factory configuration),
    /// not invented here. Returns `(loaded, used_default)` so the
    /// caller can distinguish "flash genuinely holds this" from "flash
    /// gave nothing usable, this is the safe fallback" for logging or a
    /// companion-visible status flag, rather than the two cases being
    /// silently indistinguishable.
    pub fn load_selected_or_defaults(
        &self,
        defaults: ([ActuationConfig; N], [[Binding; N]; L]),
    ) -> ([ActuationConfig; N], [[Binding; N]; L], bool) {
        match self.load_selected() {
            Some((configs, layers)) => (configs, layers, false),
            None => (defaults.0, defaults.1, true),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::keycode::Keycode;

    fn configs(actuation_point: u16) -> [ActuationConfig; 1] {
        [ActuationConfig {
            actuation_point,
            release_point: actuation_point.saturating_sub(300),
            rapid_trigger: false,
            rt_sensitivity: 0,
        }]
    }

    fn layers() -> [[Binding; 1]; 1] {
        [[Binding::Key(Keycode::A)]]
    }

    #[test]
    fn active_profile_store_roundtrips_and_restarts_cleanly() {
        let mut store: ActiveProfileStore<16> = ActiveProfileStore::new_blank();
        assert_eq!(store.load(), None);
        store.save(2);
        assert_eq!(store.load(), Some(2));

        let restarted: ActiveProfileStore<16> = ActiveProfileStore::from_flash(store.into_sectors());
        assert_eq!(restarted.load(), Some(2));
    }

    #[test]
    fn active_profile_store_survives_an_interrupted_second_write() {
        let mut store: ActiveProfileStore<16> = ActiveProfileStore::new_blank();
        store.save(1);
        store.save_simulating_power_loss(2, 3); // nowhere near a full 12-byte record
        assert_eq!(store.load(), Some(1), "interrupted selection write must not stick");
    }

    #[test]
    fn fresh_profile_bank_defaults_to_profile_zero_with_nothing_saved() {
        let bank: ProfileBank<64, 1, 1, 3> = ProfileBank::new_blank();
        assert_eq!(bank.selected_profile(), 0);
        assert_eq!(bank.load_selected(), None);
    }

    #[test]
    fn each_profile_slot_is_independently_saved_and_loaded() {
        let mut bank: ProfileBank<64, 1, 1, 3> = ProfileBank::new_blank();
        assert!(bank.save_profile(0, &configs(1000), &layers()));
        assert!(bank.save_profile(2, &configs(2000), &layers()));

        assert_eq!(bank.load_profile(0).unwrap().0, configs(1000));
        assert_eq!(bank.load_profile(1), None, "slot 1 was never saved");
        assert_eq!(bank.load_profile(2).unwrap().0, configs(2000));

        assert!(!bank.save_profile(3, &configs(1), &layers()), "index 3 is out of range for PROFILES=3");
        assert!(bank.load_profile(3).is_none());
    }

    #[test]
    fn selecting_a_profile_changes_what_save_selected_and_load_selected_target() {
        let mut bank: ProfileBank<64, 1, 1, 3> = ProfileBank::new_blank();
        bank.save_selected(&configs(1000), &layers()); // lands in profile 0 (the default)
        assert_eq!(bank.load_profile(0).unwrap().0, configs(1000));

        assert!(bank.select_profile(1));
        assert_eq!(bank.selected_profile(), 1);
        assert_eq!(bank.load_selected(), None, "profile 1 has never been saved yet");

        bank.save_selected(&configs(1500), &layers());
        assert_eq!(bank.load_profile(1).unwrap().0, configs(1500));
        assert_eq!(
            bank.load_profile(0).unwrap().0,
            configs(1000),
            "switching the selection must not touch profile 0's own data"
        );

        assert!(!bank.select_profile(5), "out-of-range select must be rejected");
        assert_eq!(bank.selected_profile(), 1, "rejected select must not change the live selection");
    }

    #[test]
    fn restart_rederives_both_the_selection_and_every_profiles_data() {
        let mut bank: ProfileBank<64, 1, 1, 3> = ProfileBank::new_blank();
        bank.save_profile(0, &configs(1000), &layers());
        bank.select_profile(2);
        bank.save_selected(&configs(3000), &layers());

        let (profile_sectors, selected_sectors) = bank.into_parts();
        let restarted: ProfileBank<64, 1, 1, 3> =
            ProfileBank::from_flash(profile_sectors, selected_sectors);

        assert_eq!(restarted.selected_profile(), 2);
        assert_eq!(restarted.load_selected().unwrap().0, configs(3000));
        assert_eq!(restarted.load_profile(0).unwrap().0, configs(1000));
        assert_eq!(restarted.load_profile(1), None);
    }
}
