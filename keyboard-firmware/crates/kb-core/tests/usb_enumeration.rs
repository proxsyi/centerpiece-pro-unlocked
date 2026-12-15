//! Offline USB enumeration test using the two descriptor byte sets
//! this project actually has confirmed evidence for --
//! [`kb_core::usb_device::RAW_DEVICE_DESCRIPTOR`] (candidate-image +
//! live `ioreg` cross-confirmed, see that module's doc comment) and
//! [`kb_core::descriptor::RAW_REPORT_DESCRIPTOR`] (live-captured HID
//! report descriptor, see that module's doc comment) -- driven
//! through [`kb_core::usb_control::ControlEndpoint`], the
//! board-independent EP0 state machine.
//!
//! The one piece this project does **not** have a confirmed capture
//! of is the full USB *configuration* descriptor (interface/endpoint
//! layout, exact `wTotalLength`): `docs/PROTOCOL.md`'s Round 266-278
//! entries reconstruct a *candidate-static-only* interface/endpoint
//! layout from disassembly, explicitly caveated as not a live
//! capture. Rather than treat that candidate reconstruction as
//! confirmed, this test uses a synthetic, structurally-valid
//! configuration descriptor fixture -- same convention as
//! `tests/usb_configuration.rs`'s existing `SYNTHETIC_CONFIG`
//! constant -- so this test demonstrates the state machine's real
//! behavior without overclaiming device-specific config descriptor
//! content as confirmed.

use kb_core::descriptor::RAW_REPORT_DESCRIPTOR;
use kb_core::usb_control::{ControlEndpoint, ControlResult, DeviceState, HidProtocol, SetupPacket};
use kb_core::usb_device::RAW_DEVICE_DESCRIPTOR;

// Synthetic, not attributed to any real CPro capture (see module doc).
const SYNTHETIC_CONFIGURATION_DESCRIPTOR: [u8; 41] = [
    9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
    0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
];

fn setup(bm: u8, req: u8, value: u16, index: u16, len: u16) -> SetupPacket {
    SetupPacket {
        bm_request_type: bm,
        b_request: req,
        w_value: value,
        w_index: index,
        w_length: len,
    }
}

#[test]
fn offline_enumeration_against_the_real_confirmed_device_and_report_descriptors() {
    let mut ep = ControlEndpoint::new(
        &RAW_DEVICE_DESCRIPTOR,
        &SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        &RAW_REPORT_DESCRIPTOR,
    );
    assert_eq!(ep.state(), DeviceState::Default);

    // GET_DESCRIPTOR(DEVICE, 8) -- typical first read to learn
    // bMaxPacketSize0 before the host even knows the full length.
    assert_eq!(
        ep.handle_setup(setup(0x80, 0x06, 0x0100, 0, 8)),
        ControlResult::DataIn(&RAW_DEVICE_DESCRIPTOR[..8])
    );
    assert_eq!(RAW_DEVICE_DESCRIPTOR[7], 64, "bMaxPacketSize0 must be 64");

    // SET_ADDRESS.
    assert_eq!(
        ep.handle_setup(setup(0x00, 0x05, 17, 0, 0)),
        ControlResult::StatusOnly
    );
    assert_eq!(ep.state(), DeviceState::Addressed(17));

    // Full GET_DESCRIPTOR(DEVICE) -- must match the live-confirmed
    // identity fields byte for byte.
    let ControlResult::DataIn(device_bytes) = ep.handle_setup(setup(0x80, 0x06, 0x0100, 0, 18))
    else {
        panic!("expected a data stage");
    };
    assert_eq!(device_bytes, &RAW_DEVICE_DESCRIPTOR);
    assert_eq!(&device_bytes[8..10], &[0x1D, 0x36], "idVendor 0x361D");
    assert_eq!(&device_bytes[10..12], &[0x00, 0x02], "idProduct 0x0200");

    // GET_DESCRIPTOR(CONFIGURATION) -- header-only probe, then full.
    assert_eq!(
        ep.handle_setup(setup(0x80, 0x06, 0x0200, 0, 9)),
        ControlResult::DataIn(&SYNTHETIC_CONFIGURATION_DESCRIPTOR[..9])
    );
    assert_eq!(
        ep.handle_setup(setup(0x80, 0x06, 0x0200, 0, 41)),
        ControlResult::DataIn(&SYNTHETIC_CONFIGURATION_DESCRIPTOR)
    );

    // SET_CONFIGURATION(1).
    assert_eq!(
        ep.handle_setup(setup(0x00, 0x09, 1, 0, 0)),
        ControlResult::StatusOnly
    );
    assert_eq!(ep.state(), DeviceState::Configured(17));

    // Class GET_DESCRIPTOR(HID_REPORT) on interface 0 -- must return
    // the exact live-captured 152-byte report descriptor.
    let ControlResult::DataIn(report_bytes) = ep.handle_setup(setup(0x81, 0x06, 0x2200, 0, 255))
    else {
        panic!("expected a data stage");
    };
    assert_eq!(report_bytes, &RAW_REPORT_DESCRIPTOR);
    assert_eq!(report_bytes.len(), 152);

    // Boot-protocol-aware host sequence: SET_PROTOCOL(Boot), then
    // SET_IDLE(0) (infinite -- only report on change), matching what
    // a real BIOS/boot-protocol host commonly does right after
    // configuring a HID boot keyboard.
    assert_eq!(ep.protocol(), HidProtocol::Report, "powers on in Report protocol");
    assert_eq!(
        ep.handle_setup(setup(0x21, 0x0B, 0, 0, 0)), // SET_PROTOCOL(Boot)
        ControlResult::StatusOnly
    );
    assert_eq!(ep.protocol(), HidProtocol::Boot);
    assert_eq!(
        ep.handle_setup(setup(0x21, 0x0A, 0, 0, 0)), // SET_IDLE(0)
        ControlResult::StatusOnly
    );
    assert_eq!(ep.idle_rate(), 0);
    assert_eq!(
        ep.handle_setup(setup(0xA1, 0x03, 0, 0, 1)), // GET_PROTOCOL
        ControlResult::DataIn(&[0])
    );
}

#[test]
fn a_host_that_skips_set_address_cannot_configure() {
    // SET_CONFIGURATION before any SET_ADDRESS must stall -- a
    // device still in the Default state has no business accepting a
    // configuration value (USB 2.0 §9.4.7).
    let mut ep = ControlEndpoint::new(
        &RAW_DEVICE_DESCRIPTOR,
        &SYNTHETIC_CONFIGURATION_DESCRIPTOR,
        &RAW_REPORT_DESCRIPTOR,
    );
    assert_eq!(
        ep.handle_setup(setup(0x00, 0x09, 1, 0, 0)),
        ControlResult::Stall
    );
    assert_eq!(ep.state(), DeviceState::Default);
}
