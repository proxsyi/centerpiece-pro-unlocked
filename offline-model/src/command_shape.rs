//! Arithmetic-only characterization of the captured XPanel command allocation.
//!
//! This module reports lengths and copy-fit only. It does not encode command
//! bytes, construct reports, select a corrected format, or expose transport or
//! device access. The values describe captured client source behavior, not an
//! accepted or verified keyboard wire protocol.

/// Size relationships implied by the captured `sendCommand` implementation.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct CommandShape {
    /// The parameter view's byte length passed as the final `bbbb` field.
    pub count_argument: usize,
    /// The source allocates `4 + 4 * parameter_view_len` bytes.
    pub allocated_command_payload_len: usize,
    /// The source copies the entire backing ArrayBuffer, not the view window.
    pub copied_backing_buffer_len: usize,
    /// Remaining zero-initialized allocation after the copy, if the copy fits.
    pub zero_filled_tail_len: Option<usize>,
    /// Whether a copy at destination offset four fits the source allocation.
    pub copy_fits: bool,
}

/// Computes only the captured client's allocation/copy shape; emits no bytes.
///
/// `parameter_view_len` models JavaScript `params.length`; the separate backing
/// length models `new Uint8Array(params.buffer)`. Checked arithmetic returns
/// `None` if the host-side size calculation overflows. This is only a Rust-side
/// guard; it does not characterize JavaScript allocation limits or numeric
/// edge cases beyond the observed small caller sizes.
pub fn captured_command_shape(
    parameter_view_len: usize,
    backing_buffer_len: usize,
) -> Option<CommandShape> {
    let copied_capacity = parameter_view_len.checked_mul(4)?;
    let allocated_command_payload_len = 4usize.checked_add(copied_capacity)?;
    let copy_fits = backing_buffer_len <= copied_capacity;

    let zero_filled_tail_len = if copy_fits {
        Some(copied_capacity - backing_buffer_len)
    } else {
        None
    };

    Some(CommandShape {
        count_argument: parameter_view_len,
        allocated_command_payload_len,
        copied_backing_buffer_len: backing_buffer_len,
        zero_filled_tail_len,
        copy_fits,
    })
}
