//! Board-independent USB control-endpoint (EP0) state machine and
//! HID class-request handling: standard enumeration requests (`GET_
//! DESCRIPTOR`, `SET_ADDRESS`, `SET_CONFIGURATION`, ...) and HID 1.11
//! class requests (`GET_REPORT`, `SET_IDLE`, `GET_PROTOCOL`, ...),
//! per USB 2.0 §9.4 and HID 1.11 §7.2.
//!
//! Generic request/response *logic* only -- no USB peripheral
//! register access, no real endpoint. [`ControlEndpoint`] is
//! constructed with the descriptor bytes it should serve; this
//! module does not embed any device-specific descriptor itself. The
//! offline enumeration test driving this (`tests/usb_enumeration.rs`)
//! plugs in [`crate::usb_device::RAW_DEVICE_DESCRIPTOR`] and
//! [`crate::descriptor::RAW_REPORT_DESCRIPTOR`] -- both live/
//! candidate-confirmed, see their own module docs -- alongside a
//! synthetic configuration-descriptor fixture for the one piece this
//! project does not yet have a confirmed capture of (see that test
//! file's own doc comment).

/// A decoded 8-byte USB SETUP packet (USB 2.0 §9.3).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SetupPacket {
    pub bm_request_type: u8,
    pub b_request: u8,
    pub w_value: u16,
    pub w_index: u16,
    pub w_length: u16,
}

impl SetupPacket {
    pub const fn is_device_to_host(self) -> bool {
        self.bm_request_type & 0x80 != 0
    }

    /// Request-type bits `[6:5]`: `0` standard, `1` class, `2` vendor.
    const fn request_class(self) -> u8 {
        (self.bm_request_type >> 5) & 0x03
    }

    /// Recipient bits `[4:0]`: `0` device, `1` interface, `2` endpoint.
    const fn recipient(self) -> u8 {
        self.bm_request_type & 0x1f
    }
}

/// Standard request codes this state machine understands (USB 2.0
/// Table 9-4). Requests outside this set, or any request this module
/// does not implement handling for, are [`ControlResult::Stall`].
pub mod standard_request {
    pub const GET_STATUS: u8 = 0x00;
    pub const SET_ADDRESS: u8 = 0x05;
    pub const GET_DESCRIPTOR: u8 = 0x06;
    pub const GET_CONFIGURATION: u8 = 0x08;
    pub const SET_CONFIGURATION: u8 = 0x09;
}

/// HID class request codes (HID 1.11 §7.2).
mod hid_request {
    pub const GET_REPORT: u8 = 0x01;
    pub const GET_IDLE: u8 = 0x02;
    pub const GET_PROTOCOL: u8 = 0x03;
    pub const SET_REPORT: u8 = 0x09;
    pub const SET_IDLE: u8 = 0x0A;
    pub const SET_PROTOCOL: u8 = 0x0B;
}

/// `wValue` high byte for `GET_DESCRIPTOR` (USB 2.0 Table 9-5 /
/// HID 1.11 §7.1.1).
mod descriptor_type {
    pub const DEVICE: u8 = 0x01;
    pub const CONFIGURATION: u8 = 0x02;
    pub const HID_REPORT: u8 = 0x22;
}

/// Device enumeration state (USB 2.0 §9.1.1): `Default` until a
/// successful `SET_ADDRESS`, `Addressed` until a successful
/// `SET_CONFIGURATION` with a nonzero value, `Configured` after.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DeviceState {
    Default,
    Addressed(u8),
    Configured(u8),
}

/// HID boot-vs-report protocol selection (HID 1.11 §7.2.5/7.2.6).
/// Devices power on in Report protocol.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum HidProtocol {
    Boot,
    Report,
}

/// The outcome of [`ControlEndpoint::handle_setup`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ControlResult<'a> {
    /// A data stage carrying `bytes`, already clamped to the host's
    /// requested `wLength` (USB hosts request an upper bound, not an
    /// exact length; a device may reply with fewer bytes than asked).
    DataIn(&'a [u8]),
    /// A status-only stage (no data): acknowledges a host-to-device
    /// request with no response payload (`SET_ADDRESS`,
    /// `SET_CONFIGURATION`, `SET_IDLE`, `SET_PROTOCOL`).
    StatusOnly,
    /// The request is unsupported, malformed, or references a state
    /// this device cannot currently satisfy (e.g. `SET_CONFIGURATION`
    /// to an unknown configuration value). A real endpoint responds
    /// with a protocol STALL.
    Stall,
}

/// The board-independent EP0 control-request state machine. Holds no
/// register access and performs no I/O; `kb-mcu` is responsible for
/// feeding real SETUP packets in and real transfers out.
pub struct ControlEndpoint<'a> {
    device_descriptor: &'a [u8],
    configuration_descriptor: &'a [u8],
    hid_report_descriptor: &'a [u8],
    state: DeviceState,
    idle_rate: u8,
    protocol: HidProtocol,
    /// One-byte scratch space for responses that must report dynamic
    /// instance state (`GET_IDLE`, `GET_PROTOCOL`, `GET_CONFIGURATION`)
    /// rather than a fixed descriptor byte slice -- avoids needing a
    /// `'static` buffer or any interior mutability for a single byte.
    single_byte_scratch: [u8; 1],
}

impl<'a> ControlEndpoint<'a> {
    pub const fn new(
        device_descriptor: &'a [u8],
        configuration_descriptor: &'a [u8],
        hid_report_descriptor: &'a [u8],
    ) -> Self {
        Self {
            device_descriptor,
            configuration_descriptor,
            hid_report_descriptor,
            state: DeviceState::Default,
            idle_rate: 0,
            protocol: HidProtocol::Report,
            single_byte_scratch: [0],
        }
    }

    pub const fn state(&self) -> DeviceState {
        self.state
    }

    pub const fn protocol(&self) -> HidProtocol {
        self.protocol
    }

    pub const fn idle_rate(&self) -> u8 {
        self.idle_rate
    }

    /// Models a USB bus reset (host-driven SE0 signaling), as
    /// distinct from any SETUP request: returns every piece of
    /// enumeration state to its post-power-on default --
    /// [`DeviceState::Default`], Report protocol, idle rate 0 --
    /// per USB 2.0 §9.1.1.4 and HID 1.11 §7.2.6 ("devices default to
    /// report protocol"). A device must re-enumerate (`SET_ADDRESS`,
    /// `SET_CONFIGURATION`, ...) from scratch afterward. This models
    /// the hardware-level reset signal itself, not a request this
    /// state machine receives through [`ControlEndpoint::handle_setup`].
    pub fn reset(&mut self) {
        self.state = DeviceState::Default;
        self.idle_rate = 0;
        self.protocol = HidProtocol::Report;
    }

    /// Clamp `bytes` to at most `w_length`, per USB 2.0 §9.3.5: the
    /// host's `wLength` is an upper bound, never a required exact
    /// length.
    fn clamp(bytes: &[u8], w_length: u16) -> &[u8] {
        let limit = usize::from(w_length).min(bytes.len());
        &bytes[..limit]
    }

    /// Writes `value` into this endpoint's one-byte scratch buffer
    /// and returns it as a clamped `DataIn` -- the one place a
    /// response needs to report dynamic instance state (idle rate,
    /// protocol selection, active configuration value) rather than a
    /// fixed descriptor slice.
    fn single_byte(&mut self, value: u8, w_length: u16) -> ControlResult<'_> {
        self.single_byte_scratch[0] = value;
        ControlResult::DataIn(Self::clamp(&self.single_byte_scratch, w_length))
    }

    /// Processes one SETUP packet and returns the resulting data/
    /// status/stall outcome, advancing [`DeviceState`]/idle-rate/
    /// protocol state as a side effect where the request calls for
    /// it (`SET_ADDRESS`, `SET_CONFIGURATION`, `SET_IDLE`,
    /// `SET_PROTOCOL`).
    pub fn handle_setup(&mut self, setup: SetupPacket) -> ControlResult<'_> {
        match setup.request_class() {
            0 => self.handle_standard(setup),
            1 => self.handle_hid_class(setup),
            _ => ControlResult::Stall,
        }
    }

    fn handle_standard(&mut self, setup: SetupPacket) -> ControlResult<'_> {
        match setup.b_request {
            standard_request::SET_ADDRESS => {
                // USB 2.0 §9.4.6: address takes effect after the
                // status stage, which this module does not model
                // separately; recording it here is the one-step
                // equivalent for a pure request/response model.
                // Address 0 means "back to Default" (rare, but legal).
                let address = setup.w_value as u8;
                self.state = if address == 0 {
                    DeviceState::Default
                } else {
                    DeviceState::Addressed(address)
                };
                ControlResult::StatusOnly
            }
            standard_request::GET_DESCRIPTOR => self.handle_get_descriptor(setup),
            standard_request::GET_CONFIGURATION => {
                // `DeviceState::Configured` carries the device
                // *address*, not the configuration value -- this
                // descriptor set only ever has one valid nonzero
                // configuration value (1), enforced in
                // `SET_CONFIGURATION` below.
                let value = match self.state {
                    DeviceState::Configured(_) => 1,
                    _ => 0,
                };
                self.single_byte(value, setup.w_length)
            }
            standard_request::SET_CONFIGURATION => {
                let value = setup.w_value as u8;
                if value == 0 {
                    self.state = match self.state {
                        DeviceState::Default => DeviceState::Default,
                        DeviceState::Addressed(a) | DeviceState::Configured(a) => {
                            DeviceState::Addressed(a)
                        }
                    };
                    return ControlResult::StatusOnly;
                }
                // Only configuration value 1 is ever valid: this
                // descriptor set declares exactly one configuration
                // (`bNumConfigurations` in the confirmed device
                // descriptor, and this endpoint is only ever
                // constructed with one configuration descriptor).
                match self.state {
                    DeviceState::Default => ControlResult::Stall, // must be addressed first
                    DeviceState::Addressed(a) | DeviceState::Configured(a) if value == 1 => {
                        self.state = DeviceState::Configured(a);
                        ControlResult::StatusOnly
                    }
                    _ => ControlResult::Stall,
                }
            }
            standard_request::GET_STATUS => {
                // USB 2.0 §9.4.5: 2-byte status, self-powered/remote-
                // wakeup bits both 0 (neither confirmed by any
                // evidence this project has) -- this device-recipient
                // default is the only status value this module claims.
                static STATUS: [u8; 2] = [0, 0];
                ControlResult::DataIn(Self::clamp(&STATUS, setup.w_length))
            }
            _ => ControlResult::Stall,
        }
    }

    fn handle_get_descriptor(&self, setup: SetupPacket) -> ControlResult<'_> {
        if !setup.is_device_to_host() {
            return ControlResult::Stall;
        }
        let descriptor_type = (setup.w_value >> 8) as u8;
        let index = setup.w_value as u8;
        match (descriptor_type, setup.recipient()) {
            (descriptor_type::DEVICE, 0) if index == 0 => {
                ControlResult::DataIn(Self::clamp(self.device_descriptor, setup.w_length))
            }
            (descriptor_type::CONFIGURATION, 0) if index == 0 => {
                ControlResult::DataIn(Self::clamp(self.configuration_descriptor, setup.w_length))
            }
            // HID report descriptor is a class-specific GET_DESCRIPTOR
            // sent to the interface recipient per HID 1.11 §7.1.1, but
            // several real hosts/drivers issue it with the standard
            // bmRequestType bits set; this module accepts the
            // interface recipient regardless of the class bits here
            // the same way `handle_setup`'s class dispatch would.
            (descriptor_type::HID_REPORT, 1) => {
                ControlResult::DataIn(Self::clamp(self.hid_report_descriptor, setup.w_length))
            }
            _ => ControlResult::Stall,
        }
    }

    fn handle_hid_class(&mut self, setup: SetupPacket) -> ControlResult<'_> {
        if setup.recipient() != 1 {
            return ControlResult::Stall; // HID class requests target an interface.
        }
        match setup.b_request {
            hid_request::GET_IDLE => self.single_byte(self.idle_rate, setup.w_length),
            hid_request::SET_IDLE => {
                self.idle_rate = (setup.w_value >> 8) as u8;
                ControlResult::StatusOnly
            }
            hid_request::GET_PROTOCOL => {
                let value = match self.protocol {
                    HidProtocol::Boot => 0,
                    HidProtocol::Report => 1,
                };
                self.single_byte(value, setup.w_length)
            }
            hid_request::SET_PROTOCOL => {
                self.protocol = if setup.w_value == 0 {
                    HidProtocol::Boot
                } else {
                    HidProtocol::Report
                };
                ControlResult::StatusOnly
            }
            // GET_REPORT/SET_REPORT need a live report buffer this
            // board-independent module does not hold (that is
            // `kb_core::pipeline::Matrix`'s job, wired by the real
            // USB endpoint layer, not this EP0 state machine) --
            // explicitly unsupported here rather than fabricating a
            // report.
            hid_request::GET_REPORT | hid_request::SET_REPORT => ControlResult::Stall,
            _ => ControlResult::Stall,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const DEVICE_DESCRIPTOR: [u8; 18] = [
        0x12, 0x01, 0x00, 0x02, 0xEF, 0x02, 0x01, 0x40, 0x1D, 0x36, 0x00, 0x02, 0x05, 0x03, 0x01,
        0x02, 0x03, 0x01,
    ];
    // A synthetic, structurally-valid configuration descriptor --
    // deliberately not attributed to any real CPro capture, same
    // convention as `usb_configuration.rs`'s existing test fixture.
    const CONFIGURATION_DESCRIPTOR: [u8; 41] = [
        9, 0x02, 41, 0, 1, 1, 0, 0x80, 50, 9, 0x04, 0, 0, 2, 3, 0, 0, 0, 9, 0x21, 0x11, 0x01, 0, 1,
        0x22, 126, 0, 7, 0x05, 0x01, 0x03, 64, 0, 10, 7, 0x05, 0x81, 0x03, 64, 0, 10,
    ];
    const HID_REPORT_DESCRIPTOR: [u8; 4] = [0x05, 0x01, 0x09, 0x06]; // stand-in, content irrelevant to these tests

    fn endpoint() -> ControlEndpoint<'static> {
        ControlEndpoint::new(
            &DEVICE_DESCRIPTOR,
            &CONFIGURATION_DESCRIPTOR,
            &HID_REPORT_DESCRIPTOR,
        )
    }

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
    fn starts_in_default_state_report_protocol_zero_idle() {
        let ep = endpoint();
        assert_eq!(ep.state(), DeviceState::Default);
        assert_eq!(ep.protocol(), HidProtocol::Report);
        assert_eq!(ep.idle_rate(), 0);
    }

    #[test]
    fn get_device_descriptor_is_clamped_to_requested_length() {
        let mut ep = endpoint();
        let result = ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0100, 0, 8));
        assert_eq!(result, ControlResult::DataIn(&DEVICE_DESCRIPTOR[..8]));

        let result = ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0100, 0, 64));
        assert_eq!(result, ControlResult::DataIn(&DEVICE_DESCRIPTOR));
    }

    #[test]
    fn set_address_transitions_default_to_addressed() {
        let mut ep = endpoint();
        let result = ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 5, 0, 0));
        assert_eq!(result, ControlResult::StatusOnly);
        assert_eq!(ep.state(), DeviceState::Addressed(5));
    }

    #[test]
    fn set_configuration_before_addressed_stalls() {
        let mut ep = endpoint();
        let result = ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        assert_eq!(result, ControlResult::Stall);
        assert_eq!(ep.state(), DeviceState::Default);
    }

    #[test]
    fn set_configuration_one_after_addressed_reaches_configured() {
        let mut ep = endpoint();
        ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 7, 0, 0));
        let result = ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        assert_eq!(result, ControlResult::StatusOnly);
        assert_eq!(ep.state(), DeviceState::Configured(7));
    }

    #[test]
    fn set_configuration_to_an_unknown_value_stalls_and_keeps_prior_state() {
        let mut ep = endpoint();
        ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 7, 0, 0));
        let result = ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 2, 0, 0));
        assert_eq!(result, ControlResult::Stall);
        assert_eq!(ep.state(), DeviceState::Addressed(7));
    }

    #[test]
    fn set_configuration_zero_returns_to_addressed_from_configured() {
        let mut ep = endpoint();
        ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 7, 0, 0));
        ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        assert_eq!(ep.state(), DeviceState::Configured(7));

        let result = ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 0, 0, 0));
        assert_eq!(result, ControlResult::StatusOnly);
        assert_eq!(ep.state(), DeviceState::Addressed(7));
    }

    #[test]
    fn full_enumeration_sequence_reaches_configured_with_correct_descriptors() {
        let mut ep = endpoint();

        // 1. Early partial GET_DESCRIPTOR(DEVICE), 8 bytes -- real
        //    hosts often do this first to learn bMaxPacketSize0.
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0100, 0, 8)),
            ControlResult::DataIn(&DEVICE_DESCRIPTOR[..8])
        );

        // 2. SET_ADDRESS.
        assert_eq!(
            ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 9, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.state(), DeviceState::Addressed(9));

        // 3. Full GET_DESCRIPTOR(DEVICE).
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0100, 0, 18)),
            ControlResult::DataIn(&DEVICE_DESCRIPTOR)
        );

        // 4. GET_DESCRIPTOR(CONFIGURATION) header-only read (9 bytes,
        //    to learn wTotalLength), then the full descriptor.
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0200, 0, 9)),
            ControlResult::DataIn(&CONFIGURATION_DESCRIPTOR[..9])
        );
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_DESCRIPTOR, 0x0200, 0, 41)),
            ControlResult::DataIn(&CONFIGURATION_DESCRIPTOR)
        );

        // 5. SET_CONFIGURATION(1).
        assert_eq!(
            ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.state(), DeviceState::Configured(9));

        // 6. Class-specific GET_DESCRIPTOR(HID_REPORT) on interface 0.
        assert_eq!(
            ep.handle_setup(setup(0x81, standard_request::GET_DESCRIPTOR, 0x2200, 0, 64)),
            ControlResult::DataIn(&HID_REPORT_DESCRIPTOR)
        );

        // 7. GET_CONFIGURATION now that it's set.
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_CONFIGURATION, 0, 0, 1)),
            ControlResult::DataIn(&[1])
        );
    }

    #[test]
    fn hid_idle_and_protocol_round_trip() {
        let mut ep = endpoint();
        assert_eq!(
            ep.handle_setup(setup(0x21, hid_request::SET_IDLE, 0x7D00, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.idle_rate(), 0x7D);
        assert_eq!(
            ep.handle_setup(setup(0xA1, hid_request::GET_IDLE, 0, 0, 1)),
            ControlResult::DataIn(&[0x7D])
        );

        assert_eq!(ep.protocol(), HidProtocol::Report);
        assert_eq!(
            ep.handle_setup(setup(0x21, hid_request::SET_PROTOCOL, 0, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.protocol(), HidProtocol::Boot);
        assert_eq!(
            ep.handle_setup(setup(0xA1, hid_request::GET_PROTOCOL, 0, 0, 1)),
            ControlResult::DataIn(&[0])
        );

        assert_eq!(
            ep.handle_setup(setup(0x21, hid_request::SET_PROTOCOL, 1, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.protocol(), HidProtocol::Report);
    }

    #[test]
    fn get_report_and_set_report_are_explicitly_unsupported_not_fabricated() {
        let mut ep = endpoint();
        assert_eq!(
            ep.handle_setup(setup(0xA1, hid_request::GET_REPORT, 0x0100, 0, 15)),
            ControlResult::Stall
        );
        assert_eq!(
            ep.handle_setup(setup(0x21, hid_request::SET_REPORT, 0x0300, 0, 1)),
            ControlResult::Stall
        );
    }

    #[test]
    fn vendor_request_class_is_rejected() {
        let mut ep = endpoint();
        assert_eq!(
            ep.handle_setup(setup(0xC0, 0x01, 0, 0, 1)),
            ControlResult::Stall
        );
    }

    #[test]
    fn unknown_standard_request_stalls() {
        let mut ep = endpoint();
        assert_eq!(ep.handle_setup(setup(0x00, 0xFF, 0, 0, 0)), ControlResult::Stall);
    }

    #[test]
    fn hid_class_request_to_the_device_recipient_stalls() {
        // HID class requests target an interface, not the device.
        let mut ep = endpoint();
        assert_eq!(
            ep.handle_setup(setup(0x20, hid_request::SET_IDLE, 0, 0, 0)),
            ControlResult::Stall
        );
    }

    #[test]
    fn get_status_returns_two_zero_bytes_clamped() {
        let mut ep = endpoint();
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_STATUS, 0, 0, 2)),
            ControlResult::DataIn(&[0, 0])
        );
        assert_eq!(
            ep.handle_setup(setup(0x80, standard_request::GET_STATUS, 0, 0, 1)),
            ControlResult::DataIn(&[0])
        );
    }

    #[test]
    fn bus_reset_returns_to_default_state_report_protocol_and_zero_idle() {
        let mut ep = endpoint();
        ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 9, 0, 0));
        ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        assert_eq!(ep.state(), DeviceState::Configured(9));
        ep.handle_setup(setup(0x21, hid_request::SET_PROTOCOL, 0, 0, 0)); // Boot
        ep.handle_setup(setup(0x21, hid_request::SET_IDLE, 0x6400, 0, 0)); // 100

        ep.reset();

        assert_eq!(ep.state(), DeviceState::Default);
        assert_eq!(ep.protocol(), HidProtocol::Report);
        assert_eq!(ep.idle_rate(), 0);
    }

    #[test]
    fn after_a_bus_reset_the_device_must_re_enumerate_from_scratch() {
        let mut ep = endpoint();
        ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 9, 0, 0));
        ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0));
        ep.reset();

        // The old address is gone -- SET_CONFIGURATION must stall again
        // until a fresh SET_ADDRESS, exactly like a never-enumerated
        // device (USB 2.0 §9.4.7).
        assert_eq!(
            ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0)),
            ControlResult::Stall
        );
        assert_eq!(
            ep.handle_setup(setup(0x00, standard_request::SET_ADDRESS, 3, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(
            ep.handle_setup(setup(0x00, standard_request::SET_CONFIGURATION, 1, 0, 0)),
            ControlResult::StatusOnly
        );
        assert_eq!(ep.state(), DeviceState::Configured(3));
    }
}
