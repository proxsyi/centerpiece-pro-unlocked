//! Bounded decoder for fields documented in NXP AN13183 Table 1.
//!
//! This only decodes six fixed-offset little-endian values. It does not
//! authenticate, validate, or establish compatibility of an image, and it has
//! no device, transport, or write API.

const REQUIRED_LEN: usize = 0x38;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Lpc55An13183HeaderFields {
    pub initial_sp: u32,
    pub initial_pc: u32,
    pub image_length: u32,
    pub image_type: u32,
    pub offset_to_specific_header: u32,
    pub image_execution_address: u32,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct HeaderTooShort {
    pub actual_len: usize,
    pub required_len: usize,
}

/// Decodes fields at offsets specified by AN13183 Table 1.
///
/// The function intentionally preserves every field value as data: it does
/// not decide whether a type, length, address, or target is acceptable.
pub fn decode_lpc55_an13183_header_fields(
    bytes: &[u8],
) -> Result<Lpc55An13183HeaderFields, HeaderTooShort> {
    if bytes.len() < REQUIRED_LEN {
        return Err(HeaderTooShort {
            actual_len: bytes.len(),
            required_len: REQUIRED_LEN,
        });
    }

    Ok(Lpc55An13183HeaderFields {
        initial_sp: word_at(bytes, 0x00),
        initial_pc: word_at(bytes, 0x04),
        image_length: word_at(bytes, 0x20),
        image_type: word_at(bytes, 0x24),
        offset_to_specific_header: word_at(bytes, 0x28),
        image_execution_address: word_at(bytes, 0x34),
    })
}

fn word_at(bytes: &[u8], offset: usize) -> u32 {
    u32::from_le_bytes([
        bytes[offset],
        bytes[offset + 1],
        bytes[offset + 2],
        bytes[offset + 3],
    ])
}
