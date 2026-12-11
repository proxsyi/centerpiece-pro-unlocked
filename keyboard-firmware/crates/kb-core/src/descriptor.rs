//! Live-captured USB HID report descriptor for the Centerpiece Pro
//! keyboard MCU, and a minimal structural validator for it.
//!
//! [`RAW_REPORT_DESCRIPTOR`] is copied byte-for-byte (not hand-typed from
//! a summary) from the actual descriptor IOKit returned for the
//! connected, already-running device -- passive enumeration only, no HID
//! report sent, no write, no reset. See `docs/PROTOCOL.md` and
//! `research/source-captures/keyboard-live-usb-hid-enumeration-
//! 2026-12-01.txt` in the main repo for the full capture and provenance.
//!
//! **Parity-critical finding from decoding these exact bytes (not
//! assumed):** report ID 1's keyboard collection is *not* a standard
//! 6-key boot-protocol array. It is 1 modifier byte (usages `0xE0..=
//! 0xE7`) + 1 reserved byte + a **104-bit array item** (`Report Size`
//! 1, `Report Count` 104, `Usage Minimum` 0, `Usage Maximum` 103) --
//! i.e. one bit per keyboard-page usage ID `0..=103`, a full N-key-
//! rollover bitmap, not an array of up to 6 pressed keycode bytes.
//! `crate::report::BootKeyboardReport` (an unverified assumption made
//! before this descriptor was decoded byte-by-byte) implements the
//! *standard* boot-protocol shape and does **not** match this report
//! ID's real 15-byte body (1+1+13). See `BUILD-LOG.md`'s dedicated entry
//! for this finding and the required follow-up: migrating
//! `pipeline::Matrix`'s keyboard-report path to an NKRO-bitmap report
//! type before report-ID-1 output can be called verified-matching.
//! Report ID 2 (consumer control, 6x16-bit array) matches
//! `crate::consumer`'s existing framing exactly -- no discrepancy there.

/// The exact 152 bytes IOKit returned for this device's HID report
/// descriptor. (The source capture file's own prose says "126 bytes" --
/// that count is wrong; parsing every byte below with no overrun and no
/// leftover trailing byte, ending in a matching `EndCollection` for
/// every `Collection`, confirms 152 is the real length. Documented here
/// rather than silently "corrected" in the older capture file.)
pub const RAW_REPORT_DESCRIPTOR: [u8; 152] = [
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x01, 0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00,
    0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, 0x05, 0x07, 0x75, 0x08, 0x95, 0x01, 0x81, 0x03,
    0x05, 0x07, 0x15, 0x00, 0x25, 0x01, 0x19, 0x00, 0x29, 0x67, 0x75, 0x01, 0x95, 0x68, 0x81, 0x02,
    0xC0, 0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02, 0x05, 0x0C, 0x15, 0x00, 0x26, 0xFF, 0x0F,
    0x19, 0x00, 0x2A, 0xFF, 0x0F, 0x75, 0x10, 0x95, 0x06, 0x81, 0x00, 0xC0, 0x06, 0x00, 0xFF, 0x09,
    0x01, 0xA1, 0x01, 0x85, 0x03, 0x19, 0x01, 0x29, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08,
    0x95, 0x3F, 0x91, 0x02, 0x85, 0x04, 0x19, 0x01, 0x29, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75,
    0x08, 0x95, 0x3F, 0x81, 0x02, 0x85, 0x05, 0x19, 0x01, 0x29, 0x01, 0x15, 0x00, 0x26, 0xFF, 0x00,
    0x75, 0x08, 0x95, 0x3F, 0x91, 0x02, 0x85, 0x06, 0x19, 0x01, 0x29, 0x01, 0x15, 0x00, 0x26, 0xFF,
    0x00, 0x75, 0x08, 0x95, 0x3F, 0x81, 0x02, 0xC0,
];

const TAG_REPORT_SIZE: u8 = 0x74;
const TAG_REPORT_COUNT: u8 = 0x94;
const TAG_REPORT_ID: u8 = 0x84;
const TAG_INPUT: u8 = 0x80;
const TAG_OUTPUT: u8 = 0x90;
const TAG_COLLECTION: u8 = 0xA0;
const TAG_END_COLLECTION: u8 = 0xC0;

/// Which HID direction an Input/Output main item belongs to.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Direction {
    Input,
    Output,
}

/// One fully-accumulated report found while walking the descriptor:
/// which Report ID, which direction, and the total bit width of that
/// one main item (`Report Size * Report Count` at the point the
/// Input/Output tag was hit -- not the whole collection's total, since a
/// collection can emit more than one Input/Output item under the same ID
/// in principle, though this specific descriptor never does).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ReportShape {
    pub report_id: u8,
    pub direction: Direction,
    pub total_bits: u32,
}

/// Maximum number of `ReportShape`s this walker can record -- six
/// Input/Output items appear in the real descriptor above; sized with
/// a little headroom rather than exactly six so a future descriptor
/// revision with one or two more reports doesn't silently truncate.
pub const MAX_REPORT_SHAPES: usize = 12;

/// Errors from walking a short-form HID report descriptor. This walker
/// only understands the item kinds this exact descriptor uses (no Long
/// items, no Feature items, no Push/Pop) -- it is a purpose-built
/// validator for this one descriptor, not a general HID parsing
/// library.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WalkError {
    /// An item's declared data size would read past the end of the
    /// descriptor bytes.
    Truncated,
    /// An Input/Output item appeared before any Report ID item set the
    /// current report ID.
    MissingReportId,
    /// More Input/Output items were found than `MAX_REPORT_SHAPES`
    /// can record.
    TooManyShapes,
}

/// Walk `descriptor` and record every Input/Output main item's
/// `(report_id, direction, total_bits)`, in the order they appear.
pub fn walk_report_shapes(
    descriptor: &[u8],
) -> Result<([Option<ReportShape>; MAX_REPORT_SHAPES], usize), WalkError> {
    let mut shapes: [Option<ReportShape>; MAX_REPORT_SHAPES] = [None; MAX_REPORT_SHAPES];
    let mut shape_count = 0usize;

    let mut report_size: u32 = 0;
    let mut report_count: u32 = 0;
    let mut report_id: Option<u8> = None;

    let mut i = 0usize;
    while i < descriptor.len() {
        let prefix = descriptor[i];
        let tag = prefix & 0xFC;
        let mut size = (prefix & 0x03) as usize;
        if size == 3 {
            size = 4;
        }
        i += 1;
        if i + size > descriptor.len() {
            return Err(WalkError::Truncated);
        }
        let mut value: u32 = 0;
        for k in 0..size {
            value |= (descriptor[i + k] as u32) << (8 * k);
        }
        i += size;

        match tag {
            TAG_REPORT_SIZE => report_size = value,
            TAG_REPORT_COUNT => report_count = value,
            TAG_REPORT_ID => report_id = Some(value as u8),
            TAG_INPUT | TAG_OUTPUT => {
                let id = report_id.ok_or(WalkError::MissingReportId)?;
                let direction = if tag == TAG_INPUT {
                    Direction::Input
                } else {
                    Direction::Output
                };
                let bits = report_size * report_count;
                // A report ID's body can be declared across more than
                // one Input/Output item (report ID 1 here is exactly
                // that: modifier byte + reserved byte + bitmap, three
                // separate Input items all under Report ID 1) -- so
                // accumulate into the existing entry for this
                // (report_id, direction) pair rather than recording a
                // new one per item.
                if let Some(existing) = shapes[..shape_count]
                    .iter_mut()
                    .flatten()
                    .find(|s| s.report_id == id && s.direction == direction)
                {
                    existing.total_bits += bits;
                } else {
                    if shape_count >= MAX_REPORT_SHAPES {
                        return Err(WalkError::TooManyShapes);
                    }
                    shapes[shape_count] = Some(ReportShape {
                        report_id: id,
                        direction,
                        total_bits: bits,
                    });
                    shape_count += 1;
                }
            }
            // Collection/EndCollection/UsagePage/Usage/UsageMin/UsageMax/
            // LogicalMin/LogicalMax and anything else: not needed for
            // the bit-width validation this module exists for.
            TAG_COLLECTION | TAG_END_COLLECTION => {}
            _ => {}
        }
    }

    Ok((shapes, shape_count))
}

/// Confirms [`RAW_REPORT_DESCRIPTOR`] still decodes to exactly the six
/// Input/Output reports documented above (report ID, direction, total
/// bit width) -- a regression check for the constant itself, not a
/// general-purpose validation API.
pub fn verify_known_report_shapes() -> Result<(), WalkError> {
    const EXPECTED: [ReportShape; 6] = [
        ReportShape { report_id: 1, direction: Direction::Input, total_bits: 120 },
        ReportShape { report_id: 2, direction: Direction::Input, total_bits: 96 },
        ReportShape { report_id: 3, direction: Direction::Output, total_bits: 504 },
        ReportShape { report_id: 4, direction: Direction::Input, total_bits: 504 },
        ReportShape { report_id: 5, direction: Direction::Output, total_bits: 504 },
        ReportShape { report_id: 6, direction: Direction::Input, total_bits: 504 },
    ];
    let (shapes, count) = walk_report_shapes(&RAW_REPORT_DESCRIPTOR)?;
    if count != EXPECTED.len() {
        return Err(WalkError::TooManyShapes);
    }
    for (actual, expected) in shapes.iter().zip(EXPECTED.iter()) {
        if actual.as_ref() != Some(expected) {
            return Err(WalkError::MissingReportId);
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn raw_descriptor_parses_cleanly_with_no_leftover_or_overrun() {
        let (_, count) = walk_report_shapes(&RAW_REPORT_DESCRIPTOR).expect("must parse cleanly");
        assert_eq!(count, 6, "exactly six Input/Output main items in this descriptor");
    }

    #[test]
    fn report_id_1_keyboard_is_a_104_bit_bitmap_not_a_6_byte_boot_array() {
        let (shapes, _) = walk_report_shapes(&RAW_REPORT_DESCRIPTOR).unwrap();
        let id1 = shapes
            .iter()
            .flatten()
            .find(|s| s.report_id == 1)
            .expect("report ID 1 must be present");
        // 8 (modifier) + 8 (reserved) + 104 (bitmap) -- NOT 8+8+48 (a
        // 6-byte array of 8-bit keycodes, which is what a standard
        // boot-protocol report would declare instead.
        assert_eq!(id1.total_bits, 120);
        assert_eq!(id1.direction, Direction::Input);
    }

    #[test]
    fn report_id_2_consumer_control_matches_crate_consumer_framing_exactly() {
        let (shapes, _) = walk_report_shapes(&RAW_REPORT_DESCRIPTOR).unwrap();
        let id2 = shapes
            .iter()
            .flatten()
            .find(|s| s.report_id == 2)
            .expect("report ID 2 must be present");
        // 6 slots * 16 bits = 96 bits = 12 bytes, matching
        // crate::consumer::CONSUMER_USAGE_SLOTS (6) * 2 bytes each.
        assert_eq!(id2.total_bits, 96);
        assert_eq!(
            id2.total_bits as usize / 8,
            crate::consumer::CONSUMER_USAGE_SLOTS * 2
        );
    }

    #[test]
    fn vendor_channel_report_ids_are_each_63_bytes_both_directions() {
        let (shapes, _) = walk_report_shapes(&RAW_REPORT_DESCRIPTOR).unwrap();
        for (id, expected_direction) in [
            (3, Direction::Output),
            (4, Direction::Input),
            (5, Direction::Output),
            (6, Direction::Input),
        ] {
            let shape = shapes
                .iter()
                .flatten()
                .find(|s| s.report_id == id)
                .unwrap_or_else(|| panic!("report ID {id} must be present"));
            assert_eq!(shape.total_bits, 504, "report ID {id} must be 63 bytes");
            assert_eq!(shape.direction, expected_direction, "report ID {id} direction");
        }
    }

    #[test]
    fn verify_known_report_shapes_passes_against_the_embedded_constant() {
        verify_known_report_shapes().expect("the embedded descriptor must match the documented shapes");
    }

    #[test]
    fn truncated_descriptor_is_rejected_not_silently_misread() {
        // Cut the descriptor off right after a Report Count prefix byte
        // (`0x95`, a 1-byte short item) with its data byte missing --
        // must error, not read garbage/out-of-bounds.
        let truncated = &RAW_REPORT_DESCRIPTOR[..21];
        assert!(matches!(
            walk_report_shapes(truncated),
            Err(WalkError::Truncated)
        ));
    }
}
