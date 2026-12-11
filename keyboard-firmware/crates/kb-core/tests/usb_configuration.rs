//! Synthetic, host-only tests for USB configuration descriptor parsing.
//! Fixture values are deliberately not attributed to CPro.

use kb_core::usb_configuration::{validate_configuration, ConfigurationSummary};

// A synthetic configuration fixture, not a captured CPro descriptor.
const SYNTHETIC_CONFIG: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

#[test]
fn validates_a_complete_synthetic_configuration_and_counts_descriptors() {
    assert_eq!(
        validate_configuration(&SYNTHETIC_CONFIG),
        Ok(ConfigurationSummary {
            total_length: 41,
            configuration_value: 1,
            declared_interfaces: 1,
            observed_interfaces: 1,
            interface_descriptors: 1,
            endpoint_descriptors: 2,
            hid_class_descriptors: 1,
        })
    );
}

#[test]
fn rejects_an_interface_whose_declared_endpoint_count_is_wrong() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[13] = 1; // Interface descriptor's bNumEndpoints.
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_a_declared_interface_count_that_does_not_match_unique_numbers() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[4] = 2;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_interface_descriptors_with_extra_bytes() {
    let bytes = [
        9, 0x02, 19, 0, 1, 1, 0, 0x80, 50, 10, 0x04, 0, 0, 0, 3, 0, 0, 0, 0xAA,
    ];
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_short_endpoint_descriptors() {
    let bytes = [
        9, 0x02, 24, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 1, 3, 0, 0, 0, 6, 0x05, 0x81, 0x03, 8, 0,
    ];
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_hid_class_descriptors_shorter_than_six_bytes() {
    let bytes = [
        9, 0x02, 23, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 0, 3, 0, 0, 0, 5, 0x21, 0x11, 0x01, 0,
    ];
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_a_truncated_configuration_header() {
    assert!(validate_configuration(&SYNTHETIC_CONFIG[..8]).is_err());
}

#[test]
fn rejects_a_configuration_total_length_mismatch() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[2] = 40;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_wrong_configuration_descriptor_length() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[0] = 8;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_wrong_configuration_descriptor_type() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[1] = 0x04;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_nested_descriptor_length_smaller_than_header() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[9] = 1;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_nested_descriptor_length_that_overruns_blob() {
    let mut bytes = SYNTHETIC_CONFIG;
    bytes[34] = 20;
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_a_trailing_partial_descriptor_header() {
    let bytes = [9, 0x02, 10, 0, 0, 1, 0, 0x80, 50, 1];
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn rejects_endpoint_descriptors_without_an_interface() {
    let bytes = [
        9, 0x02, 16, 0, 0, 1, 0, 0x80, 50, 7, 0x05, 0x81, 0x03, 8, 0, 10,
    ];
    assert!(validate_configuration(&bytes).is_err());
}

#[test]
fn treats_alternate_settings_as_one_interface_number() {
    let bytes = [
        9, 0x02, 27, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 0, 3, 0, 0, 0, 9, 0x04, 0, 1, 0, 3, 0, 0,
        0,
    ];
    assert_eq!(
        validate_configuration(&bytes).map(|summary| summary.observed_interfaces),
        Ok(1)
    );
}

#[test]
fn skips_unknown_subordinate_descriptors_using_their_declared_length() {
    let bytes = [9, 0x02, 14, 0, 0, 1, 0, 0x80, 50, 5, 0xFF, 0xA5, 1, 2];
    assert_eq!(
        validate_configuration(&bytes).map(|summary| summary.total_length),
        Ok(14)
    );
}
