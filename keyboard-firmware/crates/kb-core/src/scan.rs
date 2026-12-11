//! Board-neutral input for one complete matrix scan.

/// Supplies one raw sample per physical key, in keymap order.
///
/// A backend must not return `Ok` until the whole frame is available. On
/// failure it discards any partial frame; stale samples are not valid inputs.
pub trait ScanSource<const N: usize> {
    type Error;

    fn read_frame(&mut self) -> Result<[u16; N], Self::Error>;
}
