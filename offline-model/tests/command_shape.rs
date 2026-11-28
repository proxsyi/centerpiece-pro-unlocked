use offline_update_model::command_shape::{captured_command_shape, CommandShape};

#[test]
fn property_parameter_buffer_models_byte_count_and_fourfold_allocation() {
    assert_eq!(
        captured_command_shape(8, 8),
        Some(CommandShape {
            count_argument: 8,
            allocated_command_payload_len: 36,
            copied_backing_buffer_len: 8,
            zero_filled_tail_len: Some(24),
            copy_fits: true,
        })
    );
}

#[test]
fn address_length_memory_id_buffer_models_twelve_bytes() {
    assert_eq!(
        captured_command_shape(12, 12),
        Some(CommandShape {
            count_argument: 12,
            allocated_command_payload_len: 52,
            copied_backing_buffer_len: 12,
            zero_filled_tail_len: Some(36),
            copy_fits: true,
        })
    );
}

#[test]
fn whole_backing_buffer_copy_can_exceed_the_visible_view() {
    assert_eq!(
        captured_command_shape(4, 12),
        Some(CommandShape {
            count_argument: 4,
            allocated_command_payload_len: 20,
            copied_backing_buffer_len: 12,
            zero_filled_tail_len: Some(4),
            copy_fits: true,
        })
    );
}

#[test]
fn oversized_backing_buffer_copy_would_not_fit_the_allocation() {
    assert_eq!(
        captured_command_shape(4, 24),
        Some(CommandShape {
            count_argument: 4,
            allocated_command_payload_len: 20,
            copied_backing_buffer_len: 24,
            zero_filled_tail_len: None,
            copy_fits: false,
        })
    );
}

#[test]
fn shape_calculation_fails_closed_on_integer_overflow() {
    assert_eq!(captured_command_shape(usize::MAX, 0), None);
}

#[test]
fn flash_erase_all_four_byte_caller_shape() {
    assert_eq!(
        captured_command_shape(4, 4),
        Some(CommandShape {
            count_argument: 4,
            allocated_command_payload_len: 20,
            copied_backing_buffer_len: 4,
            zero_filled_tail_len: Some(12),
            copy_fits: true,
        })
    );
}

#[test]
fn reset_zero_byte_caller_shape() {
    assert_eq!(
        captured_command_shape(0, 0),
        Some(CommandShape {
            count_argument: 0,
            allocated_command_payload_len: 4,
            copied_backing_buffer_len: 0,
            zero_filled_tail_len: Some(0),
            copy_fits: true,
        })
    );
}
