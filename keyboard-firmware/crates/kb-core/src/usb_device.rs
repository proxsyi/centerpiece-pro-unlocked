//! Live-and-candidate-confirmed USB device descriptor for the
//! Centerpiece Pro keyboard MCU, and a minimal structural decoder for
//! it.
//!
//! [`RAW_DEVICE_DESCRIPTOR`] is copied byte-for-byte from two
//! independent sources that were cross-checked and found identical:
//!
//! 1. The candidate CDN firmware image (`cp-pro-mcu-0.6.2-362dfdd.bin`,
//!    SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`)
//!    at image bytes `[0x25304,0x25316)` (`docs/PROTOCOL.md` §1).
//! 2. Live, passive, read-only macOS `ioreg` enumeration of the user's
//!    actual connected device on 2026-12-01 -- no HID report was sent,
//!    no bootloader entry, no write, no reset
//!    (`research/source-captures/keyboard-live-usb-hid-enumeration-
//!    2026-12-01.txt`).
//!
//! Every field decoded below (`idVendor`, `idProduct`, `bcdDevice`,
//! `bDeviceClass`/`SubClass`/`Protocol`, `bMaxPacketSize0`) is a
//! byte-for-byte match between those two sources. This is the
//! project's first confirmed static-image-to-live-device correlation
//! for the USB *device* descriptor specifically (the HID *report*
//! descriptor in `descriptor.rs` was confirmed separately). A separate
//! live `CMD_VERSION` response is documented in `docs/PROTOCOL.md`; it is
//! a self-reported version string, not a hash, authenticated attestation,
//! or full code readback, so the exact executing binary remains unverified.
//! This is not itself an enumeration driver: no USB controller, endpoint,
//! or configuration descriptor bring-up exists yet. See
//! `docs/UPDATE-READINESS.md` for the remaining open gates.
//!
//! The one-byte difference between what a real device returns for a
//! `GET_DESCRIPTOR(DEVICE)` request and what is stored here is none:
//! both sources already include the full 18-byte structure, including
//! `bLength` and `bDescriptorType` themselves, so [`RAW_DEVICE_DESCRIPTOR`]
//! can be compared directly against a captured USB control-transfer
//! payload without any header reconstruction.

/// The exact 18 bytes shared by the candidate firmware image and the
/// live device's own USB device descriptor. Field layout per USB 2.0
/// §9.6.1 (`bLength`, `bDescriptorType`, `bcdUSB`, `bDeviceClass`,
/// `bDeviceSubClass`, `bDeviceProtocol`, `bMaxPacketSize0`, `idVendor`,
/// `idProduct`, `bcdDevice`, `iManufacturer`, `iProduct`,
/// `iSerialNumber`, `bNumConfigurations`).
pub const RAW_DEVICE_DESCRIPTOR: [u8; 18] = [
    0x12, 0x01, 0x00, 0x02, 0xEF, 0x02, 0x01, 0x40, 0x1D, 0x36, 0x00, 0x02, 0x05, 0x03, 0x01, 0x02,
    0x03, 0x01,
];

/// Errors decoding [`RAW_DEVICE_DESCRIPTOR`] (or any other candidate
/// device-descriptor byte slice) into [`DeviceDescriptor`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DecodeError {
    /// Fewer than 18 bytes were supplied.
    Truncated,
    /// More than 18 bytes were supplied (a device descriptor is
    /// always exactly 18 bytes; anything longer is not this
    /// descriptor type, not a truncation of it).
    TooLong,
    /// `bLength` did not read back as 18.
    WrongLength,
    /// `bDescriptorType` was not `0x01` (DEVICE).
    WrongDescriptorType,
}

/// A decoded USB device descriptor (USB 2.0 §9.6.1), restricted to the
/// fields this project currently has verified evidence for.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DeviceDescriptor {
    pub bcd_usb: u16,
    pub device_class: u8,
    pub device_sub_class: u8,
    pub device_protocol: u8,
    pub max_packet_size0: u8,
    pub id_vendor: u16,
    pub id_product: u16,
    pub bcd_device: u16,
    pub i_manufacturer: u8,
    pub i_product: u8,
    pub i_serial_number: u8,
    pub num_configurations: u8,
}

/// Decode a raw 18-byte USB device descriptor. Rejects anything that
/// is not exactly 18 bytes, or whose own `bLength`/`bDescriptorType`
/// fields are inconsistent with being a DEVICE descriptor -- this is
/// a structural sanity check, not proof that the *content* is
/// correct for any particular device.
pub fn decode_device_descriptor(bytes: &[u8]) -> Result<DeviceDescriptor, DecodeError> {
    if bytes.len() < 18 {
        return Err(DecodeError::Truncated);
    }
    if bytes.len() > 18 {
        return Err(DecodeError::TooLong);
    }
    if bytes[0] != 18 {
        return Err(DecodeError::WrongLength);
    }
    if bytes[1] != 0x01 {
        return Err(DecodeError::WrongDescriptorType);
    }
    let le16 = |lo: usize| -> u16 { u16::from_le_bytes([bytes[lo], bytes[lo + 1]]) };
    Ok(DeviceDescriptor {
        bcd_usb: le16(2),
        device_class: bytes[4],
        device_sub_class: bytes[5],
        device_protocol: bytes[6],
        max_packet_size0: bytes[7],
        id_vendor: le16(8),
        id_product: le16(10),
        bcd_device: le16(12),
        i_manufacturer: bytes[14],
        i_product: bytes[15],
        i_serial_number: bytes[16],
        num_configurations: bytes[17],
    })
}

/// Confirms [`RAW_DEVICE_DESCRIPTOR`] still decodes to exactly the
/// documented, cross-source-confirmed field values -- a regression
/// check for the constant itself, not a general-purpose validation
/// API.
pub fn verify_known_device_descriptor() -> Result<(), DecodeError> {
    let decoded = decode_device_descriptor(&RAW_DEVICE_DESCRIPTOR)?;
    const EXPECTED: DeviceDescriptor = DeviceDescriptor {
        bcd_usb: 0x0200,
        device_class: 0xEF,
        device_sub_class: 0x02,
        device_protocol: 0x01,
        max_packet_size0: 64,
        id_vendor: 0x361D,
        id_product: 0x0200,
        bcd_device: 0x0305,
        i_manufacturer: 1,
        i_product: 2,
        i_serial_number: 3,
        num_configurations: 1,
    };
    if decoded != EXPECTED {
        return Err(DecodeError::WrongDescriptorType);
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn raw_descriptor_decodes_cleanly_at_exactly_eighteen_bytes() {
        let decoded = decode_device_descriptor(&RAW_DEVICE_DESCRIPTOR);
        assert!(decoded.is_ok(), "the embedded constant must decode cleanly");
    }

    #[test]
    fn decoded_fields_match_live_and_candidate_confirmed_values() {
        let decoded = decode_device_descriptor(&RAW_DEVICE_DESCRIPTOR).unwrap();
        // idVendor/idProduct/bcdDevice/class triple/max-packet-size all
        // matched byte-for-byte between the candidate firmware image's
        // embedded descriptor and this unit's live `ioreg` enumeration
        // (docs/PROTOCOL.md; research/source-captures/keyboard-live-
        // usb-hid-enumeration-2026-12-01.txt). bcdUSB 0x0200 means USB
        // 2.0, not a claim about this specific device's negotiated
        // speed.
        assert_eq!(decoded.bcd_usb, 0x0200);
        assert_eq!(decoded.device_class, 0xEF, "Miscellaneous/composite");
        assert_eq!(decoded.device_sub_class, 0x02);
        assert_eq!(
            decoded.device_protocol, 0x01,
            "Interface Association Descriptor"
        );
        assert_eq!(decoded.max_packet_size0, 64);
        assert_eq!(decoded.id_vendor, 0x361D);
        assert_eq!(decoded.id_product, 0x0200);
        assert_eq!(decoded.bcd_device, 0x0305);
        assert_eq!(decoded.num_configurations, 1);
    }

    #[test]
    fn decoder_reads_changed_identity_fields_from_runtime_bytes() {
        let mut descriptor = RAW_DEVICE_DESCRIPTOR;
        descriptor[8..10].copy_from_slice(&[0x34, 0x12]);
        descriptor[10..12].copy_from_slice(&[0x78, 0x56]);

        let decoded = decode_device_descriptor(&descriptor).unwrap();
        assert_eq!(decoded.id_vendor, 0x1234);
        assert_eq!(decoded.id_product, 0x5678);
    }

    #[test]
    fn verify_known_device_descriptor_passes_against_the_embedded_constant() {
        verify_known_device_descriptor()
            .expect("the embedded descriptor must match the documented, cross-confirmed fields");
    }

    #[test]
    fn truncated_bytes_are_rejected_not_silently_zero_extended() {
        assert_eq!(
            decode_device_descriptor(&RAW_DEVICE_DESCRIPTOR[..17]),
            Err(DecodeError::Truncated)
        );
    }

    #[test]
    fn oversized_bytes_are_rejected_not_silently_truncated() {
        let mut too_long = RAW_DEVICE_DESCRIPTOR.to_vec();
        too_long.push(0x00);
        assert_eq!(
            decode_device_descriptor(&too_long),
            Err(DecodeError::TooLong)
        );
    }

    #[test]
    fn wrong_blength_byte_is_rejected() {
        let mut bad = RAW_DEVICE_DESCRIPTOR;
        bad[0] = 17;
        assert_eq!(
            decode_device_descriptor(&bad),
            Err(DecodeError::WrongLength)
        );
    }

    #[test]
    fn wrong_bdescriptortype_byte_is_rejected() {
        let mut bad = RAW_DEVICE_DESCRIPTOR;
        bad[1] = 0x02; // CONFIGURATION, not DEVICE
        assert_eq!(
            decode_device_descriptor(&bad),
            Err(DecodeError::WrongDescriptorType)
        );
    }
}
