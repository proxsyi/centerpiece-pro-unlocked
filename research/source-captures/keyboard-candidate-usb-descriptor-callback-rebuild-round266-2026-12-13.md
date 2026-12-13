# Candidate USB descriptor callbacks and rebuild (Round 266)

## Scope and pinned inputs

This is offline candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). No USB/HID access, reset, device write, erase, flash, or parity operation occurred.

Pinned ranges:

| Candidate range | Size | SHA-256 |
|---|---:|---|
| descriptor walker `[0xab78,0xad34)` | 444 | `18bc05be4e713c50e291d9619aceb1a0fc2ce8ebc95ae5d1dc1043c84c004682` |
| walker literal pool `[0xad34,0xad50)` | 28 | `799dfe8bfb817765fb1259fecce30beaadf30c460d909183234a42de979441cd` |
| descriptor template `[0x25304,0x253e7)` | 227 | `8bfba74e9e6faccc17b33e6e5f6c2e8d6218902c0271181ffd0a14d86da790e6` |
| interface rows `[0x253e8,0x25430)` | 72 | `f2a3a3471448f0135fcdd2406078d43b75e6ce160439a58b9383a983ef11dd72` |
| CDC endpoint pairs `[0x248d0,0x248e8)` | 24 | `a98b5841d1af0984f30c503ec69c437fe63411cbe59a7ed11823cddf9ed2387b` |
| HID endpoint pairs `[0x24910,0x24920)` | 16 | `e964f9d550b7e8230bd7747f4cb9ccd28a1e2ca6b3322851b0e05fa4e541c51b` |
| endpoint capability check `[0x1880c,0x18832)` | 38 | `87c369d3a4bc4450d648340b1b71c53f0cc946eca461df71bdd54dffee519e49` |
| CDC interface callback `[0x17cee,0x17d02)` | 20 | `6e982e07cfd751a08effec4a18936e2ca938680db5466a22f39768e8c8e2b8c0` |
| HID interface callback `[0x18780,0x18786)` | 6 | `17fe135bdb4a067088e153f422e4e451e12a59f62bd6f3d2fa922dc72b4df277` |

The callback entries are now represented as `raw-reconstructed` candidate ABI models in `src/module_00016000_00017fff.c` and `src/module_00018000_00019fff.c`, with manifest extents matching the bounded instruction sequences. The raw callback bytes are pinned separately from the data rows that reference them.

## Conditional callback flow and effects

The candidate reset-data copy previously traced from image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` would place the descriptor template and interface rows at the corresponding RAM addresses if that startup path executes and the copied values remain unchanged. The two interface rows contain descriptor pointers `0x200016eb` and `0x20001725`, callback words `0x00017cef` and `0x00018781` (Thumb targets `0x17cee` and `0x18780`), counts 3 and 2, and endpoint-pair pointers `0x20000c94` and `0x20000cd4`.

In the walker, the candidate path for a zero-alternate-setting interface descriptor with `bInterfaceNumber == 0` searches for a row whose descriptor pointer equals that descriptor. At `0xac12–0xac1c` it loads `row+8`, skips a null callback, passes the descriptor pointer in `r0` and the current alt-zero interface ordinal in `r1`, then executes `BLX r3` at `0xac1c`. This is conditional indirect-call evidence, not proof that startup copy, the walker, or either callback executes on hardware.

The two bounded callbacks perform these byte stores:

- `0x17cee`, called with the CDC control-interface descriptor base and ordinal 0 on the candidate template: writes the ordinal at descriptor `+2` and `+26`; writes ordinal+1 at `+27` and `+37`; writes the ordinal at `-6`. On the pinned template these target, respectively, the CDC control `bInterfaceNumber`, CDC Union master interface, CDC Union slave interface, CDC data `bInterfaceNumber`, and IAD `bFirstInterface` fields.
- `0x18780`, called with the HID-interface descriptor base and ordinal 2 on the candidate template: writes ordinal at `+2` (`bInterfaceNumber`) and 2 at `+4` (`bNumEndpoints`).

The walker increments its alt-zero interface ordinal as it traverses the three template interfaces. Conditional on normal traversal and the row callbacks above, the resulting interface numbers are 0 for CDC control, 1 for CDC data, and 2 for HID; the IAD/Union fields are correspondingly 0/0/1. This is a static reconstruction of candidate callback effects, not a live descriptor read.

## Candidate descriptor and endpoint-allocation result

The candidate configuration descriptor starts at `0x25316`; its three-byte `wTotalLength`/`bNumInterfaces` area is initially zero. The first string descriptor begins at `0x25381`, so the walker's bounded length calculation yields 107 bytes (`0x25381 - 0x25316`) and the three alt-zero interface descriptors yield interface count 3, if that path reaches the patch stores. The HID descriptor at `0x2536a` has a zero report-descriptor length in the template; the two interface callbacks above do not change that field, and its runtime value remains unknown.

Five endpoint descriptors appear in template order at `0x25343`, `0x25353`, `0x2535a`, `0x25373`, and `0x2537a`, with initial addresses `0x80`, `0x80`, `0x00`, `0x80`, and `0x00`. Their endpoint-pair records are selected from the CDC/HID arrays by matching the template address. The walker tests candidate endpoint numbers 1 through 15, applies the candidate endpoint-row formula `((address >> 7) + 2*address) & 0xff`, and rejects rows outside 0–11 or already reserved in its bitmap. The bounded capability routine accepts the candidate address ranges `0x00–0x05` and `0x80–0x85`; it rejects nonzero control endpoints but does not validate MPS.

Replaying first-fit allocation against the pinned template, direction bits, and reserved endpoint-zero rows yields descriptor addresses `0x81`, `0x82`, `0x01`, `0x83`, `0x02`. The walker writes each selected address both into the endpoint descriptor and into its callback/selector pair. This result is conditional candidate algorithm output, not evidence that these descriptors were emitted or enumerated by the device. The 512-byte CDC bulk MPS values are present in the template; this capability check does not validate them.

## Limits and next proof

At the Round 266 checkpoint, initialization order and consumption of the endpoint-pair table were still open. Round 267 later traces conditional candidate order and the same-object descriptor/endpoint-pair path through `usb_enable`; see `research/source-captures/keyboard-candidate-usb-phase-order-round267-2026-12-13.md`. This later static trace does not establish startup-copy execution, callback/runtime success, final SRAM state, configuration-descriptor delivery, host-visible endpoint/interface numbers, report-ID mapping, or host receipt. Internal selectors, endpoint addresses, and HID report IDs remain separate evidence layers. The 126-byte captured HID report descriptor and passive device identity do not substitute for a live configuration-descriptor capture. The offline Rust USB controller/enumeration path remains unwired. No hardware operation was performed; a device write or flash still requires separate approval.

Regression: `tests/test_usb_descriptor_callback_rebuild_round266.py` pins the image/spans, callback-row targets and callsite, raw callback extents, candidate descriptor parse and modeled interface/endpoint results, and protocol caveats. The assignment test is a model of the bounded candidate algorithm, not an execution trace.
