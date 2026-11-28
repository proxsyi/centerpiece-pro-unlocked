use offline_update_model::framing::{parse_response, ParseError, Response};

#[test]
fn parses_bounded_command_response_and_word_count() {
    let frame = [
        3, 0, 12, 0, // report id, reserved, payload length (little-endian)
        0xa0, 0, 0, 2, // tag, reserved, flags, parameter count in words
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    ];
    assert_eq!(
        parse_response(&frame),
        Ok(Response::Command {
            tag: 0xa0,
            parameters: &[0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88],
        })
    );
}

#[test]
fn data_report_returns_declared_payload_without_command_interpretation() {
    let frame = [4, 0, 3, 0, 0xf1, 0x1d, 0x99, 0xaa];
    assert_eq!(
        parse_response(&frame),
        Ok(Response::Data(&[0xf1, 0x1d, 0x99]))
    );
}

#[test]
fn rejects_short_header_unknown_report_and_nonzero_reserved_header() {
    assert_eq!(parse_response(&[3, 0, 0]), Err(ParseError::ShortEnvelope));
    assert_eq!(
        parse_response(&[1, 0, 0, 0]),
        Err(ParseError::UnexpectedReportId(1))
    );
    assert_eq!(
        parse_response(&[3, 1, 0, 0]),
        Err(ParseError::NonzeroReservedHeader)
    );
}

#[test]
fn rejects_declared_outer_payload_truncation() {
    assert_eq!(
        parse_response(&[4, 0, 2, 0, 0x11]),
        Err(ParseError::TruncatedPayload)
    );
}

#[test]
fn captured_parser_ignores_bytes_after_declared_outer_payload() {
    let frame = [4, 0, 1, 0, 0x55, 0xaa, 0xbb];
    assert_eq!(parse_response(&frame), Ok(Response::Data(&[0x55])));
}

#[test]
fn rejects_short_command_header_nonzero_flags_and_word_count_mismatch() {
    assert_eq!(
        parse_response(&[3, 0, 3, 0, 0xa0, 0, 0]),
        Err(ParseError::ShortCommandPayload)
    );
    assert_eq!(
        parse_response(&[3, 0, 4, 0, 0xa0, 0, 1, 0]),
        Err(ParseError::NonzeroCommandFlags)
    );
    assert_eq!(
        parse_response(&[3, 0, 7, 0, 0xa0, 0, 0, 1, 0xaa, 0xbb, 0xcc]),
        Err(ParseError::ParameterWordCountMismatch)
    );
}

#[test]
fn captured_generic_parser_does_not_validate_command_reserved_byte() {
    let frame = [3, 0, 4, 0, 0xa0, 0xff, 0, 0];
    assert_eq!(
        parse_response(&frame),
        Ok(Response::Command {
            tag: 0xa0,
            parameters: &[],
        })
    );
}

#[test]
fn parses_only_the_explicit_view_window() {
    let backing = [0xde, 0xad, 3, 0, 4, 0, 0x42, 0, 0, 0, 0xbe, 0xef];
    let view = &backing[2..10];
    assert_eq!(
        parse_response(view),
        Ok(Response::Command {
            tag: 0x42,
            parameters: &[]
        })
    );
}
