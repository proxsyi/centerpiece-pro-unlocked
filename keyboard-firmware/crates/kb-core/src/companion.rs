//! Host-testable framing for the candidate keyboard companion protocol.
//!
//! Request offsets follow the candidate-static receive trace and captured-client
//! construction summarized in `docs/PROTOCOL.md` §1–2; those request fixtures are
//! synthetic. Response framing is checked against the recorded live Ping and
//! Version frames; the Version transcript was corrected against original probe
//! output archived in the investigation session. These decoders validate framing
//! only; they do not dispatch or perform I/O.

/// Normal-mode vendor report ID in the candidate companion protocol.
const REPORT_ID: u8 = 3;
/// The candidate receive buffer includes the report ID and 63 data bytes.
const REPORT_BUFFER_LEN: usize = 64;
const NORMAL_MARKER: u8 = 0xF0;
const RPC_MARKER: u8 = 0x10;
const RESPONSE_REPORT_ID: u8 = 4;
const RESPONSE_MARKER: u8 = 0xF1;
const MIN_LENGTH: u8 = 2;
const MAX_LENGTH: u8 = 62;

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
