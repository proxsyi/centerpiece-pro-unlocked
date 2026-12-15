//! Thin, explicitly fail-closed USB HID transport adapter stub.
//!
//! This is the one piece the milestone's "where register and
//! endpoint facts are actually confirmed, prepare the thin USB
//! adapter behind a fail-closed boundary" instruction asks for.
//! What's actually confirmed, from the vendored NXP CMSIS headers
//! (`vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h`, not candidate
//! disassembly): this part has two device-capable USB controllers,
//! `USB0_NS` at [`USB0_BASE_NS`] (full-speed, IRQ 28) and `USBHSD_NS`
//! at [`USBHSD_BASE_NS`] (high-speed). What is **not** confirmed:
//! which controller this board actually uses, its endpoint-buffer
//! layout, its `DATABUFSTART`/`EPLISTSTART` effective values, or any
//! other fact needed to safely prime a real endpoint or send a real
//! transfer -- `BUILD-LOG.md` Rounds 279-283 traced candidate
//! disassembly toward these facts and explicitly could not pin them
//! (`research/source-captures/keyboard-candidate-usbhsd-control-
//! method-consumer-round282-2026-12-13.md` and the Round 279-283
//! `BUILD-LOG.md` entries).
//!
//! [`UsbEndpointAdapter`] therefore implements
//! [`kb_core::hid::NkroSink`] and [`kb_core::consumer::ConsumerSink`]
//! -- the exact seam `kb_core::device::Device`/`kb_core::pipeline::
//! Matrix` already call through -- but every `submit` call
//! unconditionally returns `false` and touches no register at all.
//! This is a deliberate, permanent gate, the same pattern as
//! `adc_scan::Lpadc0Reader::read_channel`'s `ChannelConfigNotImplemented`:
//! a real caller sees an always-busy transport, not a silently
//! fabricated "sent" acknowledgement, and not a panic. No `unsafe`
//! code exists in this module because it performs no MMIO at all --
//! there is nothing here yet that is safe to write without the
//! missing facts above.

use kb_core::consumer::{ConsumerSink, CONSUMER_FRAME_LEN};
use kb_core::hid::{NkroSink, NKRO_FRAME_LEN};

/// `USB0_NS` base address (full-speed USB0 device controller),
/// confirmed from the vendored NXP CMSIS device header for this
/// exact part (`LPC5526_COMMON.h`). Not itself touched by this
/// module -- kept here only so the confirmed fact this adapter is
/// "prepared behind" is visible and traceable at the call site,
/// without implying any access to it occurs.
pub const USB0_BASE_NS: u32 = 0x4008_4000;

/// `USBHSD_NS` base address (high-speed USB device controller),
/// confirmed the same way as [`USB0_BASE_NS`]. See this module's doc
/// comment for why neither base address is read or written here.
pub const USBHSD_BASE_NS: u32 = 0x4009_4000;

/// Why [`UsbEndpointAdapter`] never actually delivers a frame.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum UsbEndpointGap {
    /// Which of [`USB0_BASE_NS`]/[`USBHSD_BASE_NS`] this board
    /// actually uses, and that controller's endpoint-buffer/transfer
    /// setup, remain unconfirmed -- see this module's doc comment.
    EndpointFactsNotConfirmed,
}

/// A real-hardware-shaped USB HID transport adapter that has not
/// been given any endpoint to drive yet. Constructing it and calling
/// [`UsbEndpointAdapter::last_gap`] are both real, useful today
/// (proves the adapter type-checks against the exact traits
/// `kb_core::device::Device` expects); every `submit` call is a
/// deliberate, documented no-op.
#[derive(Debug, Default, Clone, Copy)]
pub struct UsbEndpointAdapter {
    last_gap: Option<UsbEndpointGap>,
}

impl UsbEndpointAdapter {
    pub const fn new() -> Self {
        Self { last_gap: None }
    }

    /// The reason the most recent `submit` call (if any) did not
    /// deliver, for diagnostics -- never `None` after any call, since
    /// every call currently fails the same, documented way.
    pub const fn last_gap(&self) -> Option<UsbEndpointGap> {
        self.last_gap
    }
}

impl NkroSink for UsbEndpointAdapter {
    fn submit(&mut self, _frame: &[u8; NKRO_FRAME_LEN]) -> bool {
        self.last_gap = Some(UsbEndpointGap::EndpointFactsNotConfirmed);
        false
    }
}

impl ConsumerSink for UsbEndpointAdapter {
    fn submit(&mut self, _frame: &[u8; CONSUMER_FRAME_LEN]) -> bool {
        self.last_gap = Some(UsbEndpointGap::EndpointFactsNotConfirmed);
        false
    }
}
