//! Pretty-printing for `TickResult`/companion response output.

use kb_core::companion::REPORT_BUFFER_LEN;
use kb_core::{ConsumerReport, NkroKeyboardReport};

use crate::binding_spec::ALL_NAMED_CONSUMER_USAGES;
use crate::transport::{pressed_keycodes, TickResult};

pub fn format_tick(index: usize, samples: &[u16], result: &TickResult) -> String {
    let keys = pressed_keycodes(&result.keyboard);
    let key_names: Vec<&str> = keys
        .iter()
        .map(|code| {
            crate::binding_spec::ALL_NAMED_KEYCODES
                .iter()
                .find(|(_, c)| c == code)
                .map(|(n, _)| *n)
                .unwrap_or("?")
        })
        .collect();
    let consumer_names: Vec<&str> = result
        .consumer
        .0
        .iter()
        .filter(|&&usage| usage != 0)
        .map(|usage| {
            ALL_NAMED_CONSUMER_USAGES.iter().find(|(_, u)| u == usage).map(|(n, _)| *n).unwrap_or("?")
        })
        .collect();

    format!(
        "tick {index:>4} | samples {samples:?} | configured={} | keyboard[{}]={} submitted={} | consumer[{}]={} submitted={}",
        result.configured,
        key_names.join("+"),
        format_keyboard_hex(&result.keyboard),
        result.keyboard_submitted,
        consumer_names.join("+"),
        format_consumer_hex(&result.consumer),
        result.consumer_submitted,
    )
}

fn format_keyboard_hex(report: &NkroKeyboardReport) -> String {
    format_hex(&report.as_bytes())
}

fn format_consumer_hex(report: &ConsumerReport) -> String {
    format_hex(&report.frame())
}

fn format_hex(bytes: &[u8]) -> String {
    let mut out = String::with_capacity(bytes.len() * 2);
    for byte in bytes {
        out.push_str(&format!("{byte:02x}"));
    }
    out
}

pub fn format_response_buffer(response: &[u8; REPORT_BUFFER_LEN]) -> String {
    format!(
        "report_id=0x{:02x} length={} marker=0x{:02x} command=0x{:02x} status=0x{:02x} raw={}",
        response[0],
        response[1],
        response[2],
        response[3],
        response[4],
        format_hex(response),
    )
}
