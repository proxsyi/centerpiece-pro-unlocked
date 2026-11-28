//! Offline implementation of the checksum update core observed in the pinned
//! public MCU firmware candidate. This module performs no I/O and does not
//! authenticate or validate any physical device or firmware image.

const NIBBLE_TABLE: [u32; 16] = [
    0x0000_0000,
    0x1db7_1064,
    0x3b6e_20c8,
    0x26d9_30ac,
    0x76dc_4190,
    0x6b6b_51f4,
    0x4db2_6158,
    0x5005_713c,
    0xedb8_8320,
    0xf00f_9344,
    0xd6d6_a3e8,
    0xcb61_b38c,
    0x9b64_c2b0,
    0x86d3_d2d4,
    0xa00a_e278,
    0xbdbd_f21c,
];

/// Updates the candidate's raw reflected CRC-32 state over `bytes`.
///
/// The function is the nibble-table update core at image address `0x12fdc`.
/// It returns the raw state without a final XOR; callers provide the initial
/// state. In the candidate's registry-ID-2 record verifier, the initial state
/// is zero and the routine is applied to bytes `0..0x554`.
pub fn candidate_crc32_update(mut state: u32, bytes: &[u8]) -> u32 {
    for &byte in bytes {
        let low_index = ((state ^ u32::from(byte)) & 0x0f) as usize;
        state = NIBBLE_TABLE[low_index] ^ (state >> 4);

        let high_index = ((state ^ u32::from(byte >> 4)) & 0x0f) as usize;
        state = NIBBLE_TABLE[high_index] ^ (state >> 4);
    }
    state
}
