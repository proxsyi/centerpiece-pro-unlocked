//! Offline characterization of the captured XPanel bootloader response parser.
//!
//! This module only parses caller-supplied bytes. It has no transport, I/O,
//! command-construction, or device API. The source's inputreport adapter passes
//! the entire backing buffer instead of respecting DataView bounds; callers here
//! must pass the exact view slice, so this module characterizes the parser, not
//! that buggy adapter or any real on-wire behavior.

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ParseError {
    ShortEnvelope,
    NonzeroReservedHeader,
    TruncatedPayload,
    UnexpectedReportId(u8),
    ShortCommandPayload,
    NonzeroCommandFlags,
    ParameterWordCountMismatch,
}

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Response<'a> {
    Command { tag: u8, parameters: &'a [u8] },
    Data(&'a [u8]),
}

/// Parses one exact report view using the captured client's response rules.
///
/// The four-byte envelope is `[report_id, reserved, payload_len_le16]`.
/// Report 3 contains a command payload whose fourth byte is a 32-bit-word
/// count; report 4 returns its payload without command-level parsing. As in
/// the capture, bytes beyond the declared outer payload are ignored.
pub fn parse_response(view: &[u8]) -> Result<Response<'_>, ParseError> {
    if view.len() < 4 {
        return Err(ParseError::ShortEnvelope);
    }
    if view[1] != 0 {
        return Err(ParseError::NonzeroReservedHeader);
    }

    let payload_len = usize::from(u16::from_le_bytes([view[2], view[3]]));
    let end = 4usize
        .checked_add(payload_len)
        .ok_or(ParseError::TruncatedPayload)?;
    if view.len() < end {
        return Err(ParseError::TruncatedPayload);
    }
    let payload = &view[4..end];

    match view[0] {
        3 => parse_command_payload(payload),
        4 => Ok(Response::Data(payload)),
        other => Err(ParseError::UnexpectedReportId(other)),
    }
}

fn parse_command_payload(payload: &[u8]) -> Result<Response<'_>, ParseError> {
    if payload.len() < 4 {
        return Err(ParseError::ShortCommandPayload);
    }

    let tag = payload[0];
    // The captured generic parser reads but does not validate payload[1].
    let flags = payload[2];
    if flags != 0 {
        return Err(ParseError::NonzeroCommandFlags);
    }

    let parameter_count = usize::from(payload[3]);
    let expected_len = parameter_count
        .checked_mul(4)
        .ok_or(ParseError::ParameterWordCountMismatch)?;
    let parameters = &payload[4..];
    if parameters.len() != expected_len {
        return Err(ParseError::ParameterWordCountMismatch);
    }

    Ok(Response::Command { tag, parameters })
}
