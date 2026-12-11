//! Pure consumer-control input-report encoding for the keyboard MCU.
//!
//! The stock USB descriptor exposes report ID 2 with six 16-bit usage
//! slots (hardware evidence map §3.1). This module defines the frame
//! shape only; it selects no media bindings and performs no USB I/O.

pub const CONSUMER_REPORT_ID: u8 = 2;
pub const CONSUMER_USAGE_SLOTS: usize = 6;
pub const CONSUMER_FRAME_LEN: usize = 1 + CONSUMER_USAGE_SLOTS * 2;

/// Values are already selected by the input layer; zero is an unused slot.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConsumerReport(pub [u16; CONSUMER_USAGE_SLOTS]);

impl ConsumerReport {
    pub const EMPTY: Self = Self([0; CONSUMER_USAGE_SLOTS]);

    pub fn frame(self) -> [u8; CONSUMER_FRAME_LEN] {
        let mut bytes = [0; CONSUMER_FRAME_LEN];
        bytes[0] = CONSUMER_REPORT_ID;
        for (slot, usage) in bytes[1..].chunks_exact_mut(2).zip(self.0) {
            slot.copy_from_slice(&usage.to_le_bytes());
        }
        bytes
    }
}

#[cfg(test)]
mod tests {
    use super::ConsumerReport;

    #[test]
    fn encodes_all_six_full_width_values_in_slot_order() {
        let frame = ConsumerReport([0x0001, 0, 0x0100, 0x1234, 0xabcd, 0x00ff]).frame();
        assert_eq!(
            frame,
            [2, 1, 0, 0, 0, 0, 1, 0x34, 0x12, 0xcd, 0xab, 0xff, 0]
        );
    }

    #[test]
    fn release_frame_keeps_consumer_report_id_and_clears_every_slot() {
        assert_eq!(
            ConsumerReport::EMPTY.frame(),
            [2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]
        );
    }
}
