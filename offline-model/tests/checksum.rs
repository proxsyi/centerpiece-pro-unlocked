use offline_update_model::checksum::candidate_crc32_update;

fn bitwise_reference(mut state: u32, bytes: &[u8]) -> u32 {
    for &byte in bytes {
        state ^= u32::from(byte);
        for _ in 0..8 {
            state = if state & 1 != 0 {
                (state >> 1) ^ 0xedb8_8320
            } else {
                state >> 1
            };
        }
    }
    state
}

#[test]
fn crc_core_matches_raw_reflected_state_from_pinned_candidate() {
    assert_eq!(candidate_crc32_update(0, b"123456789"), 0x2dfd_2d88);
    assert_eq!(
        candidate_crc32_update(0xffff_ffff, b"123456789"),
        0x340b_c6d9
    );
}

#[test]
fn nibble_table_matches_independent_bitwise_reference() {
    let bytes = (0_u8..=u8::MAX).collect::<Vec<_>>();
    let inputs: [&[u8]; 3] = [&[], b"123456789", &bytes];
    for seed in [0, 0xffff_ffff, 0x1234_5678] {
        for input in inputs {
            assert_eq!(
                candidate_crc32_update(seed, input),
                bitwise_reference(seed, input)
            );
        }
    }
}

#[test]
fn crc_core_matches_full_byte_range_vector() {
    let bytes = (0_u8..=u8::MAX).collect::<Vec<_>>();
    assert_eq!(candidate_crc32_update(0, &bytes), 0x2493_092b);
}

#[test]
fn crc_core_supports_incremental_chunk_updates() {
    let data = b"Centerpiece Pro settings record";
    let whole = candidate_crc32_update(0, data);
    let after_first_chunk = candidate_crc32_update(0, &data[..11]);
    let split = candidate_crc32_update(after_first_chunk, &data[11..]);
    assert_eq!(split, whole);
}

#[test]
fn empty_input_preserves_the_supplied_raw_state() {
    assert_eq!(candidate_crc32_update(0x1234_5678, b""), 0x1234_5678);
}
