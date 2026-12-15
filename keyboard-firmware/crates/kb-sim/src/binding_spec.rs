//! Parsing human-friendly binding/keycode/consumer-usage strings for
//! CLI flags (`--binding`), and the small named-lookup tables that
//! back them. Purely a host-side convenience layer -- it produces the
//! same [`kb_core::keymap::Binding`] wire-tag bytes
//! [`kb_core::config_protocol`]'s `SET_BINDING` command already
//! defines; it does not invent a new binding representation.

use kb_core::consumer::usage;
use kb_core::keycode::Keycode;
use kb_core::keymap::Binding;

/// Keycodes this CLI knows by name, for `--binding key:<NAME>` and for
/// [`crate::transport::pressed_keycodes`]'s reverse lookup when
/// printing `replay` output. Not exhaustive of every HID usage ID --
/// just every constant `kb_core::keycode::Keycode` currently exposes.
pub const ALL_NAMED_KEYCODES: &[(&str, Keycode)] = &[
    ("A", Keycode::A),
    ("B", Keycode::B),
    ("C", Keycode::C),
    ("D", Keycode::D),
    ("E", Keycode::E),
    ("F", Keycode::F),
    ("G", Keycode::G),
    ("H", Keycode::H),
    ("I", Keycode::I),
    ("J", Keycode::J),
    ("K", Keycode::K),
    ("L", Keycode::L),
    ("M", Keycode::M),
    ("N", Keycode::N),
    ("O", Keycode::O),
    ("P", Keycode::P),
    ("Q", Keycode::Q),
    ("R", Keycode::R),
    ("S", Keycode::S),
    ("T", Keycode::T),
    ("U", Keycode::U),
    ("V", Keycode::V),
    ("W", Keycode::W),
    ("X", Keycode::X),
    ("Y", Keycode::Y),
    ("Z", Keycode::Z),
    ("1", Keycode::NUM_1),
    ("2", Keycode::NUM_2),
    ("3", Keycode::NUM_3),
    ("4", Keycode::NUM_4),
    ("5", Keycode::NUM_5),
    ("6", Keycode::NUM_6),
    ("7", Keycode::NUM_7),
    ("8", Keycode::NUM_8),
    ("9", Keycode::NUM_9),
    ("0", Keycode::NUM_0),
    ("ENTER", Keycode::ENTER),
    ("ESCAPE", Keycode::ESCAPE),
    ("BACKSPACE", Keycode::BACKSPACE),
    ("TAB", Keycode::TAB),
    ("SPACE", Keycode::SPACE),
    ("CAPS_LOCK", Keycode::CAPS_LOCK),
    ("F1", Keycode::F1),
    ("F2", Keycode::F2),
    ("F3", Keycode::F3),
    ("F4", Keycode::F4),
    ("F5", Keycode::F5),
    ("F6", Keycode::F6),
    ("F7", Keycode::F7),
    ("F8", Keycode::F8),
    ("F9", Keycode::F9),
    ("F10", Keycode::F10),
    ("F11", Keycode::F11),
    ("F12", Keycode::F12),
    ("RIGHT_ARROW", Keycode::RIGHT_ARROW),
    ("LEFT_ARROW", Keycode::LEFT_ARROW),
    ("DOWN_ARROW", Keycode::DOWN_ARROW),
    ("UP_ARROW", Keycode::UP_ARROW),
    ("LEFT_CTRL", Keycode::LEFT_CTRL),
    ("LEFT_SHIFT", Keycode::LEFT_SHIFT),
    ("LEFT_ALT", Keycode::LEFT_ALT),
    ("LEFT_GUI", Keycode::LEFT_GUI),
    ("RIGHT_CTRL", Keycode::RIGHT_CTRL),
    ("RIGHT_SHIFT", Keycode::RIGHT_SHIFT),
    ("RIGHT_ALT", Keycode::RIGHT_ALT),
    ("RIGHT_GUI", Keycode::RIGHT_GUI),
    ("MINUS", Keycode::MINUS),
    ("EQUAL", Keycode::EQUAL),
    ("LEFT_BRACKET", Keycode::LEFT_BRACKET),
    ("RIGHT_BRACKET", Keycode::RIGHT_BRACKET),
    ("BACKSLASH", Keycode::BACKSLASH),
    ("SEMICOLON", Keycode::SEMICOLON),
    ("APOSTROPHE", Keycode::APOSTROPHE),
    ("GRAVE", Keycode::GRAVE),
    ("COMMA", Keycode::COMMA),
    ("PERIOD", Keycode::PERIOD),
    ("SLASH", Keycode::SLASH),
    ("PRINT_SCREEN", Keycode::PRINT_SCREEN),
    ("SCROLL_LOCK", Keycode::SCROLL_LOCK),
    ("PAUSE", Keycode::PAUSE),
    ("INSERT", Keycode::INSERT),
    ("HOME", Keycode::HOME),
    ("PAGE_UP", Keycode::PAGE_UP),
    ("DELETE", Keycode::DELETE),
    ("END", Keycode::END),
    ("PAGE_DOWN", Keycode::PAGE_DOWN),
    ("NUM_LOCK", Keycode::NUM_LOCK),
    ("KEYPAD_SLASH", Keycode::KEYPAD_SLASH),
    ("KEYPAD_ASTERISK", Keycode::KEYPAD_ASTERISK),
    ("KEYPAD_MINUS", Keycode::KEYPAD_MINUS),
    ("KEYPAD_PLUS", Keycode::KEYPAD_PLUS),
    ("KEYPAD_ENTER", Keycode::KEYPAD_ENTER),
    ("KEYPAD_1", Keycode::KEYPAD_1),
    ("KEYPAD_2", Keycode::KEYPAD_2),
    ("KEYPAD_3", Keycode::KEYPAD_3),
    ("KEYPAD_4", Keycode::KEYPAD_4),
    ("KEYPAD_5", Keycode::KEYPAD_5),
    ("KEYPAD_6", Keycode::KEYPAD_6),
    ("KEYPAD_7", Keycode::KEYPAD_7),
    ("KEYPAD_8", Keycode::KEYPAD_8),
    ("KEYPAD_9", Keycode::KEYPAD_9),
    ("KEYPAD_0", Keycode::KEYPAD_0),
    ("KEYPAD_PERIOD", Keycode::KEYPAD_PERIOD),
    ("APPLICATION", Keycode::APPLICATION),
];

/// Consumer-control usages this CLI knows by name, for
/// `--binding consumer:<NAME>` -- every usage
/// [`kb_core::consumer::usage`] currently exposes (public HID Usage
/// Tables values, not vendor-specific).
pub const ALL_NAMED_CONSUMER_USAGES: &[(&str, u16)] = &[
    ("SCAN_NEXT_TRACK", usage::SCAN_NEXT_TRACK),
    ("SCAN_PREVIOUS_TRACK", usage::SCAN_PREVIOUS_TRACK),
    ("STOP", usage::STOP),
    ("PLAY_PAUSE", usage::PLAY_PAUSE),
    ("MUTE", usage::MUTE),
    ("VOLUME_INCREMENT", usage::VOLUME_INCREMENT),
    ("VOLUME_DECREMENT", usage::VOLUME_DECREMENT),
];

fn lookup_keycode(name: &str) -> Option<Keycode> {
    let upper = name.to_ascii_uppercase();
    ALL_NAMED_KEYCODES.iter().find(|(n, _)| *n == upper).map(|(_, c)| *c)
}

fn lookup_consumer_usage(name: &str) -> Option<u16> {
    let upper = name.to_ascii_uppercase();
    ALL_NAMED_CONSUMER_USAGES.iter().find(|(n, _)| *n == upper).map(|(_, u)| *u)
}

/// Parse `u16` either as a plain decimal or a `0x`-prefixed hex
/// literal, for `--value` and `--binding ...:<number>` shorthand.
fn parse_u16(text: &str) -> Result<u16, String> {
    let text = text.trim();
    if let Some(hex) = text.strip_prefix("0x").or_else(|| text.strip_prefix("0X")) {
        u16::from_str_radix(hex, 16).map_err(|e| format!("'{text}' is not a valid hex u16: {e}"))
    } else {
        text.parse::<u16>().map_err(|e| format!("'{text}' is not a valid decimal u16: {e}"))
    }
}

/// Parse a human-friendly binding spec into the `(tag, data)` wire
/// pair [`kb_core::config_protocol`]'s `SET_BINDING` command expects.
/// Accepted forms:
///
/// - `key:<NAME>` or `key:<0xHH>` -- a keyboard usage (tag 0)
/// - `consumer:<NAME>` or `consumer:<0xHHHH>` -- a consumer usage (tag 1)
/// - `transparent` -- falls through to a lower active layer (tag 2)
/// - `layerhold:<N>` -- momentary layer hold (tag 3)
/// - `layertoggle:<N>` -- sticky layer toggle (tag 4)
/// - `noop` -- explicitly does nothing (tag 5)
pub fn parse_binding_spec(spec: &str) -> Result<(u8, u16), String> {
    let spec = spec.trim();
    if spec.eq_ignore_ascii_case("transparent") {
        return Ok((2, 0));
    }
    if spec.eq_ignore_ascii_case("noop") {
        return Ok((5, 0));
    }
    let (kind, rest) = spec
        .split_once(':')
        .ok_or_else(|| format!("'{spec}' is not a recognized binding (expected key:/consumer:/layerhold:/layertoggle:, or the bare words transparent/noop)"))?;
    match kind.to_ascii_lowercase().as_str() {
        "key" => {
            let code = lookup_keycode(rest)
                .map(|c| c.0 as u16)
                .or_else(|| parse_u16(rest).ok())
                .ok_or_else(|| format!("unknown key name or value '{rest}'"))?;
            Ok((0, code))
        }
        "consumer" => {
            let usage = lookup_consumer_usage(rest)
                .or_else(|| parse_u16(rest).ok())
                .ok_or_else(|| format!("unknown consumer usage name or value '{rest}'"))?;
            Ok((1, usage))
        }
        "layerhold" => Ok((3, parse_u16(rest)?)),
        "layertoggle" => Ok((4, parse_u16(rest)?)),
        other => Err(format!(
            "unknown binding kind '{other}' (expected key, consumer, layerhold, or layertoggle)"
        )),
    }
}

/// Resolve a parsed `(tag, data)` wire pair into a [`Binding`],
/// bounds-checking a layer-hold/toggle target against `layer_count`
/// -- the exact same validity rule
/// `kb_core::config_protocol::resolve_raw_binding` applies internally
/// (tag 3/4 data must be `0 < data < layer_count`), reimplemented
/// here (that function is private to `kb-core`) so `layout_file.rs`'s
/// import/validate flow can reject an out-of-range layer target
/// before ever touching the live device, not just when a `remap`
/// command happens to hit the same check inside `config_protocol`
/// later. `None` means the pair is not valid for this many layers.
pub fn resolve_for_layers(tag: u8, data: u16, layer_count: usize) -> Option<Binding> {
    match tag {
        0 => u8::try_from(data).ok().map(|byte| Binding::Key(Keycode(byte))),
        1 => Some(Binding::Consumer(data)),
        2 if data == 0 => Some(Binding::Transparent),
        3 if data > 0 && usize::from(data) < layer_count => {
            u8::try_from(data).ok().map(Binding::LayerHold)
        }
        4 if data > 0 && usize::from(data) < layer_count => {
            u8::try_from(data).ok().map(Binding::LayerToggle)
        }
        5 if data == 0 => Some(Binding::NoOp),
        _ => None,
    }
}

/// Render a [`Binding`] (already resolved in-process, e.g. from
/// [`kb_core::pipeline::Matrix::persistent_settings`]) the same way,
/// for `profile list` output that doesn't go through the wire tags.
pub fn format_live_binding(binding: Binding) -> String {
    match binding {
        Binding::Key(code) => {
            let name = ALL_NAMED_KEYCODES.iter().find(|(_, c)| *c == code).map(|(n, _)| *n);
            match name {
                Some(n) => format!("key:{n}"),
                None => format!("key:0x{:02x}", code.0),
            }
        }
        Binding::Consumer(usage) => {
            let name = ALL_NAMED_CONSUMER_USAGES.iter().find(|(_, u)| *u == usage).map(|(n, _)| *n);
            match name {
                Some(n) => format!("consumer:{n}"),
                None => format!("consumer:0x{usage:04x}"),
            }
        }
        Binding::Transparent => "transparent".to_string(),
        Binding::LayerHold(n) => format!("layerhold:{n}"),
        Binding::LayerToggle(n) => format!("layertoggle:{n}"),
        Binding::NoOp => "noop".to_string(),
    }
}
