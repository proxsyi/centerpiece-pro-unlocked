//! Host-testable framing for the candidate keyboard companion protocol.
//!
//! Request offsets follow the candidate-static receive trace and captured-client
//! construction summarized in `docs/PROTOCOL.md` §1–2; those request fixtures are
//! synthetic. Response framing is checked against the recorded live Ping and
//! Version frames; the Version transcript was corrected against original probe
//! output archived in the investigation session. The pure command handler covers
//! only the observed zero-argument Ping and Version requests. It zero-fills
//! undeclared response bytes rather than emulating captured trailing data, and
//! does not perform I/O or claim general command/transport parity.

/// Normal-mode vendor report ID in the candidate companion protocol.
pub const REPORT_ID: u8 = 3;
/// The candidate receive buffer includes the report ID and 63 data bytes.
pub const REPORT_BUFFER_LEN: usize = 64;
const NORMAL_MARKER: u8 = 0xF0;
const RPC_MARKER: u8 = 0x10;
pub const RESPONSE_REPORT_ID: u8 = 4;
const RESPONSE_MARKER: u8 = 0xF1;
const MIN_LENGTH: u8 = 2;
pub const MAX_LENGTH: u8 = 62;

/// A decoded request borrowed directly from the fixed receive buffer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CompanionRequest<'a> {
    /// Normal-mode command byte followed by its payload.
    Command { command: u8, payload: &'a [u8] },
    /// RPC marker path; the payload begins immediately after the marker.
    Rpc { payload: &'a [u8] },
}

/// A decoded response borrowed directly from the fixed receive buffer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct CompanionResponse<'a> {
    /// Command byte echoed in the response.
    pub command: u8,
    /// Bytes covered by the response's declared length field.
    pub payload: &'a [u8],
}

/// Rejection reasons for the supported candidate framing paths.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DecodeError {
    WrongBufferLength {
        actual: usize,
    },
    WrongReportId {
        actual: u8,
    },
    LengthOutOfRange {
        actual: u8,
    },
    /// The candidate subtracts three for RPC payload length; reject the
    /// boundary value that would underflow that subtraction in replacement code.
    RpcLengthTooShort,
    /// Other request markers take a separate candidate path that is not implemented here.
    UnsupportedMarker {
        actual: u8,
    },
    UnsupportedResponseMarker {
        actual: u8,
    },
}

/// Decode a candidate-style 64-byte receive buffer without copying its payload.
///
/// The input includes report ID 3 at byte 0. Normal commands use payload length
/// `buffer[1] - 2`, marker `0xF0`, command byte 3, and payload at byte 4. RPC
/// uses marker `0x10`, payload length `buffer[1] - 3`, and payload at byte 3.
/// The candidate accepts advertised lengths 2 through 62. RPC length 2 is
/// rejected here rather than reproducing the candidate's unsigned underflow.
/// Trailing padding is ignored, matching the observed candidate checks.
pub fn decode_report_buffer(buffer: &[u8]) -> Result<CompanionRequest<'_>, DecodeError> {
    if buffer.len() != REPORT_BUFFER_LEN {
        return Err(DecodeError::WrongBufferLength {
            actual: buffer.len(),
        });
    }
    if buffer[0] != REPORT_ID {
        return Err(DecodeError::WrongReportId { actual: buffer[0] });
    }

    let length = buffer[1];
    if !(MIN_LENGTH..=MAX_LENGTH).contains(&length) {
        return Err(DecodeError::LengthOutOfRange { actual: length });
    }

    match buffer[2] {
        NORMAL_MARKER => {
            let payload_len = usize::from(length - 2);
            let payload_end = 4 + payload_len;
            Ok(CompanionRequest::Command {
                command: buffer[3],
                payload: &buffer[4..payload_end],
            })
        }
        RPC_MARKER => {
            if length < 3 {
                return Err(DecodeError::RpcLengthTooShort);
            }
            let payload_len = usize::from(length - 3);
            let payload_end = 3 + payload_len;
            Ok(CompanionRequest::Rpc {
                payload: &buffer[3..payload_end],
            })
        }
        marker => Err(DecodeError::UnsupportedMarker { actual: marker }),
    }
}

/// Decode a candidate/live-confirmed 64-byte vendor response buffer.
///
/// The input includes report ID 4, marker `0xF1`, and the echoed command byte.
/// The length field counts marker, command, and payload; returned payload is
/// limited to those declared bytes, so undeclared trailing bytes are ignored.
/// The 2..=62 bound enforces the fixed report's available payload capacity; it
/// is not a claim that every response length was exercised on stock firmware.
pub fn decode_response_buffer(buffer: &[u8]) -> Result<CompanionResponse<'_>, DecodeError> {
    if buffer.len() != REPORT_BUFFER_LEN {
        return Err(DecodeError::WrongBufferLength {
            actual: buffer.len(),
        });
    }
    if buffer[0] != RESPONSE_REPORT_ID {
        return Err(DecodeError::WrongReportId { actual: buffer[0] });
    }

    let length = buffer[1];
    if !(MIN_LENGTH..=MAX_LENGTH).contains(&length) {
        return Err(DecodeError::LengthOutOfRange { actual: length });
    }
    if buffer[2] != RESPONSE_MARKER {
        return Err(DecodeError::UnsupportedResponseMarker { actual: buffer[2] });
    }

    let payload_end = 4 + usize::from(length - 2);
    Ok(CompanionResponse {
        command: buffer[3],
        payload: &buffer[4..payload_end],
    })
}

/// The deliberately narrow set of request behaviors modeled from live captures.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CommandError {
    /// RPC behavior has not been established for this replacement handler.
    UnsupportedRequestKind,
    /// No independently bounded behavior is implemented for this command.
    UnsupportedCommand { command: u8 },
    /// The observed Ping and Version request shapes carry no payload.
    UnexpectedPayload { command: u8 },
    /// The version identifier does not fit in the fixed response report.
    ResponsePayloadTooLong { actual: usize },
}

/// Build a candidate/live-confirmed-shape 64-byte vendor response buffer:
/// report ID 4, marker `0xF1`, echoed `command`, and `payload` -- the
/// exact framing [`dispatch_observed_command`] uses for its own two
/// observed commands, factored out so other dispatchers in this crate
/// (e.g. `crate::config_protocol`, for commands that are *not* part of
/// the observed candidate set) can reuse the one piece of this module
/// that genuinely is live-confirmed -- the response envelope itself --
/// without reusing or implying anything about unconfirmed command
/// semantics. Returns `Err` if `payload` does not fit the fixed
/// report's available capacity (60 bytes); never panics or truncates
/// silently.
pub fn build_response(command: u8, payload: &[u8]) -> Result<[u8; REPORT_BUFFER_LEN], CommandError> {
    let max_payload_len = usize::from(MAX_LENGTH - 2);
    if payload.len() > max_payload_len {
        return Err(CommandError::ResponsePayloadTooLong { actual: payload.len() });
    }

    let mut buffer = [0; REPORT_BUFFER_LEN];
    buffer[0] = RESPONSE_REPORT_ID;
    buffer[1] = (payload.len() + 2) as u8;
    buffer[2] = RESPONSE_MARKER;
    buffer[3] = command;
    buffer[4..4 + payload.len()].copy_from_slice(payload);
    Ok(buffer)
}

/// Handle only the observed zero-argument Ping and Version requests.
///
/// `replacement_build_id` is supplied by the caller so this firmware reports
/// its own identifier rather than impersonating the captured stock build.
/// The response includes report ID 4, marker `0xF1`, and the echoed command.
/// Unused bytes are zero-filled for deterministic, non-leaking behavior; this
/// does not reproduce the captured response's undeclared trailing bytes.
pub fn dispatch_observed_command(
    request: CompanionRequest<'_>,
    replacement_build_id: &[u8],
) -> Result<[u8; REPORT_BUFFER_LEN], CommandError> {
    let (command, request_payload) = match request {
        CompanionRequest::Command { command, payload } => (command, payload),
        CompanionRequest::Rpc { .. } => return Err(CommandError::UnsupportedRequestKind),
    };

    if !request_payload.is_empty() {
        return Err(CommandError::UnexpectedPayload { command });
    }

    let response_payload = match command {
        0x00 => &[][..],
        0x14 => replacement_build_id,
        other => return Err(CommandError::UnsupportedCommand { command: other }),
    };
    build_response(command, response_payload)
}
