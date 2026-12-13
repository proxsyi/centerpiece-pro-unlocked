//! Request fixtures are synthetic. The suite also checks recorded live Ping and
//! Version responses; neither proves command dispatch or general hardware
//! interoperability.

use kb_core::companion::{
    decode_report_buffer, decode_response_buffer, CompanionRequest, CompanionResponse, DecodeError,
};

const REPORT_ID: u8 = 0x03;
const BUFFER_LEN: usize = 64;

fn empty_report() -> [u8; BUFFER_LEN] {
    let mut buffer = [0; BUFFER_LEN];
    buffer[0] = REPORT_ID;
    buffer
}

#[test]
fn decodes_normal_command_payload_and_ignores_padding() {
    let mut buffer = empty_report();
    buffer[1] = 4; // 2-byte marker/command header plus 2 payload bytes.
    buffer[2] = 0xF0;
    buffer[3] = 0x14;
    buffer[4..6].copy_from_slice(&[0xAA, 0xBB]);
    buffer[20] = 0x5A; // The candidate parser does not validate trailing padding.

    assert_eq!(
        decode_report_buffer(&buffer),
        Ok(CompanionRequest::Command {
            command: 0x14,
            payload: &[0xAA, 0xBB],
        })
    );
}

#[test]
fn decodes_a_zero_payload_normal_command() {
    let mut buffer = empty_report();
    buffer[1] = 2;
    buffer[2] = 0xF0;
    buffer[3] = 0x00;

    assert_eq!(
        decode_report_buffer(&buffer),
        Ok(CompanionRequest::Command {
            command: 0,
            payload: &[],
        })
    );
}

#[test]
fn decodes_the_maximum_normal_payload_without_crossing_the_buffer() {
    let mut buffer = empty_report();
    buffer[1] = 62;
    buffer[2] = 0xF0;
    buffer[3] = 0x25;
    for (index, byte) in buffer[4..].iter_mut().enumerate() {
        *byte = index as u8;
    }

    match decode_report_buffer(&buffer) {
        Ok(CompanionRequest::Command { command, payload }) => {
            assert_eq!(command, 0x25);
            assert_eq!(payload.len(), 60);
            assert_eq!(payload[0], 0);
            assert_eq!(payload[59], 59);
        }
        other => panic!("unexpected decode result: {other:?}"),
    }
}

#[test]
fn decodes_rpc_payload_without_a_normal_command_byte() {
    let mut buffer = empty_report();
    buffer[1] = 5; // RPC payload length 2 plus the candidate's 3-byte count.
    buffer[2] = 0x10;
    buffer[3..5].copy_from_slice(&[0xA1, 0xB2]);

    assert_eq!(
        decode_report_buffer(&buffer),
        Ok(CompanionRequest::Rpc {
            payload: &[0xA1, 0xB2],
        })
    );
}

#[test]
fn rejects_a_buffer_with_the_wrong_fixed_report_size() {
    let buffer = [REPORT_ID; BUFFER_LEN - 1];
    assert_eq!(
        decode_report_buffer(&buffer),
        Err(DecodeError::WrongBufferLength {
            actual: BUFFER_LEN - 1
        })
    );
}

#[test]
fn rejects_an_unexpected_report_id() {
    let mut buffer = empty_report();
    buffer[0] = 4;
    assert_eq!(
        decode_report_buffer(&buffer),
        Err(DecodeError::WrongReportId { actual: 4 })
    );
}

#[test]
fn rejects_length_fields_outside_the_candidate_bounds() {
    for length in [1, 63, 255] {
        let mut buffer = empty_report();
        buffer[1] = length;
        assert_eq!(
            decode_report_buffer(&buffer),
            Err(DecodeError::LengthOutOfRange { actual: length })
        );
    }
}

#[test]
fn rejects_rpc_header_length_that_would_underflow_the_candidate_count() {
    let mut buffer = empty_report();
    buffer[1] = 2;
    buffer[2] = 0x10;
    assert_eq!(
        decode_report_buffer(&buffer),
        Err(DecodeError::RpcLengthTooShort)
    );
}

#[test]
fn stops_on_markers_outside_the_two_supported_protocol_paths() {
    let mut buffer = empty_report();
    buffer[1] = 2;
    buffer[2] = 0x42;
    assert_eq!(
        decode_report_buffer(&buffer),
        Err(DecodeError::UnsupportedMarker { actual: 0x42 })
    );
}

fn response_buffer(command: u8, payload: &[u8]) -> [u8; BUFFER_LEN] {
    let mut buffer = [0; BUFFER_LEN];
    buffer[0] = 4;
    buffer[1] = (payload.len() + 2) as u8;
    buffer[2] = 0xF1;
    buffer[3] = command;
    buffer[4..4 + payload.len()].copy_from_slice(payload);
    buffer
}

fn fixed_report_from_hex(hex: &str) -> [u8; BUFFER_LEN] {
    assert_eq!(hex.len(), BUFFER_LEN * 2);
    let mut buffer = [0; BUFFER_LEN];
    for (index, byte) in buffer.iter_mut().enumerate() {
        *byte = u8::from_str_radix(&hex[index * 2..index * 2 + 2], 16).unwrap();
    }
    buffer
}

fn captured_ping_response() -> [u8; BUFFER_LEN] {
    fixed_report_from_hex(
        "0402f1000000000000000000000000000000000000000000000000000000000000000000b794002002000000387d002000000000000000000000000000000000",
    )
}

fn captured_version_response() -> [u8; BUFFER_LEN] {
    fixed_report_from_hex(
        "040ff114302e362e322d3336326466646400000000000000000000000000000000000000b794002002000000387d002000000000000000000000000000000000",
    )
}

#[test]
fn decodes_the_captured_ping_response_and_ignores_its_undeclared_shared_tail() {
    let buffer = captured_ping_response();
    assert_eq!(buffer[4], 0x00);
    assert_eq!(
        decode_response_buffer(&buffer),
        Ok(CompanionResponse {
            command: 0x00,
            payload: &[],
        })
    );
}

#[test]
fn decodes_the_captured_live_version_response() {
    let buffer = captured_version_response();
    let payload = b"0.6.2-362dfdd";
    assert_eq!(&buffer[4..17], payload);

    assert_eq!(
        decode_response_buffer(&buffer),
        Ok(CompanionResponse {
            command: 0x14,
            payload,
        })
    );
}

#[test]
fn rejects_response_with_an_unexpected_report_id() {
    let mut buffer = response_buffer(0, &[]);
    buffer[0] = 3;
    assert_eq!(
        decode_response_buffer(&buffer),
        Err(DecodeError::WrongReportId { actual: 3 })
    );
}

#[test]
fn rejects_response_with_an_unexpected_marker() {
    let mut buffer = response_buffer(0, &[]);
    buffer[2] = 0xF0;
    assert_eq!(
        decode_response_buffer(&buffer),
        Err(DecodeError::UnsupportedResponseMarker { actual: 0xF0 })
    );
}

#[test]
fn rejects_response_lengths_outside_the_fixed_payload_capacity() {
    for length in [1, 63, 255] {
        let mut buffer = response_buffer(0, &[]);
        buffer[1] = length;
        assert_eq!(
            decode_response_buffer(&buffer),
            Err(DecodeError::LengthOutOfRange { actual: length })
        );
    }
}

#[test]
fn observed_ping_command_encodes_the_captured_semantic_prefix_and_zero_padding() {
    let captured = captured_ping_response();
    let encoded = kb_core::companion::dispatch_observed_command(
        CompanionRequest::Command {
            command: 0x00,
            payload: &[],
        },
        b"replacement-build",
    )
    .unwrap();

    assert_eq!(&encoded[..4], &captured[..4]);
    assert!(encoded[4..].iter().all(|byte| *byte == 0));
}

#[test]
fn observed_version_command_uses_the_replacement_build_identifier() {
    let build_id = b"rust-build-0.1.0";
    let encoded = kb_core::companion::dispatch_observed_command(
        CompanionRequest::Command {
            command: 0x14,
            payload: &[],
        },
        build_id,
    )
    .unwrap();

    assert_eq!(encoded[0..4], [4, (build_id.len() + 2) as u8, 0xF1, 0x14]);
    assert_eq!(&encoded[4..4 + build_id.len()], build_id);
    assert!(encoded[4 + build_id.len()..].iter().all(|byte| *byte == 0));
}

#[test]
fn candidate_build_id_reproduces_the_captured_version_prefix_only() {
    let captured = captured_version_response();
    let encoded = kb_core::companion::dispatch_observed_command(
        CompanionRequest::Command {
            command: 0x14,
            payload: &[],
        },
        b"0.6.2-362dfdd",
    )
    .unwrap();
    let declared_end = 4 + usize::from(captured[1] - 2);

    assert_eq!(&encoded[..declared_end], &captured[..declared_end]);
    assert!(encoded[declared_end..].iter().all(|byte| *byte == 0));
}

#[test]
fn rejects_commands_without_independently_bounded_semantics() {
    assert_eq!(
        kb_core::companion::dispatch_observed_command(
            CompanionRequest::Command {
                command: 0x09,
                payload: &[],
            },
            b"rust-build-0.1.0",
        ),
        Err(kb_core::companion::CommandError::UnsupportedCommand { command: 0x09 })
    );
}

#[test]
fn rejects_arguments_for_the_observed_ping_and_version_request_shapes() {
    for command in [0x00, 0x14] {
        assert_eq!(
            kb_core::companion::dispatch_observed_command(
                CompanionRequest::Command {
                    command,
                    payload: &[0xAA],
                },
                b"rust-build-0.1.0",
            ),
            Err(kb_core::companion::CommandError::UnexpectedPayload { command })
        );
    }
}

#[test]
fn rejects_rpc_until_rpc_semantics_are_established() {
    assert_eq!(
        kb_core::companion::dispatch_observed_command(
            CompanionRequest::Rpc { payload: &[] },
            b"rust-build-0.1.0",
        ),
        Err(kb_core::companion::CommandError::UnsupportedRequestKind)
    );
}

#[test]
fn accepts_the_maximum_build_identifier_that_fits_the_response_capacity() {
    let build_id = [b'x'; 60];
    let encoded = kb_core::companion::dispatch_observed_command(
        CompanionRequest::Command {
            command: 0x14,
            payload: &[],
        },
        &build_id,
    )
    .unwrap();

    assert_eq!(encoded[1], 62);
    assert_eq!(&encoded[4..], &build_id);
}

#[test]
fn rejects_a_build_identifier_that_exceeds_the_fixed_response_capacity() {
    let too_long = [b'x'; 61];
    assert_eq!(
        kb_core::companion::dispatch_observed_command(
            CompanionRequest::Command {
                command: 0x14,
                payload: &[],
            },
            &too_long,
        ),
        Err(kb_core::companion::CommandError::ResponsePayloadTooLong { actual: 61 })
    );
}
