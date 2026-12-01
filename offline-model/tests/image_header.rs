use offline_update_model::image_header::{
    decode_lpc55_an13183_header_fields, Lpc55An13183HeaderFields,
};

const CANDIDATE: &[u8] = include_bytes!("../../firmware/cp-pro-mcu-0.6.2-362dfdd.bin");

#[test]
fn decodes_known_offsets_as_little_endian_without_type_whitelist() {
    let mut bytes = [0; 0x38];
    for (offset, value) in [
        (0x00_usize, 0x1122_3344_u32),
        (0x04, 0x5566_7788),
        (0x20, 0x99aa_bbcc),
        (0x24, 0xdead_beef),
        (0x28, 0x0102_0304),
        (0x34, 0x0506_0708),
    ] {
        bytes[offset..offset + 4].copy_from_slice(&value.to_le_bytes());
    }

    assert_eq!(
        decode_lpc55_an13183_header_fields(&bytes),
        Ok(Lpc55An13183HeaderFields {
            initial_sp: 0x1122_3344,
            initial_pc: 0x5566_7788,
            image_length: 0x99aa_bbcc,
            image_type: 0xdead_beef,
            offset_to_specific_header: 0x0102_0304,
            image_execution_address: 0x0506_0708,
        })
    );
}

#[test]
fn rejects_input_shorter_than_the_last_documented_field() {
    let too_short = [0; 0x37];
    assert_eq!(
        decode_lpc55_an13183_header_fields(&too_short),
        Err(offline_update_model::image_header::HeaderTooShort {
            actual_len: 0x37,
            required_len: 0x38,
        })
    );
}

#[test]
fn decodes_candidate_fields_from_the_documented_header_offsets() {
    assert_eq!(
        decode_lpc55_an13183_header_fields(CANDIDATE),
        Ok(Lpc55An13183HeaderFields {
            initial_sp: 0x2000_e858,
            initial_pc: 0x0000_be8d,
            image_length: 0,
            image_type: 0,
            offset_to_specific_header: 0,
            image_execution_address: 0,
        })
    );
}
