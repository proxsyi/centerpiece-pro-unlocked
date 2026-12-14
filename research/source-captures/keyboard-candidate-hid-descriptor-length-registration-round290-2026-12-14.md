# Candidate HID report-length registration into the configuration template — Round 290

**Status: candidate-static dataflow; no configuration descriptor was captured from the device or host.** This analysis pins the bounded `HID_0` lookup, report-descriptor queue record, and nested descriptor stores. It is a conditional model, not proof that startup copy, phase callbacks, USB transfers, or enumeration occur on hardware.

**Round 291 correction:** The Round 290 analysis mislabeled the byte store at interface-descriptor base `+7` as `iInterface`. USB-IF's [HID Class Definition 1.11](https://www.usb.org/sites/default/files/documents/hid1_11.pdf) Appendix E.7 places `bInterfaceProtocol` at interface byte 7 and `iInterface` at byte 8; §4.3 defines protocol value 1 as keyboard for the boot-interface subclass, and §6.2.1 places HID `wDescriptorLength` at HID-descriptor bytes 7–8. The candidate's interface descriptor has subclass 1. Therefore, the bounded helper's `STRB` at base `+7` conditionally sets `bInterfaceProtocol` to 1 and does not write `iInterface`; the separate stores at interface-base `+16/+17` target HID-descriptor-relative `+7/+8`. This is a field-interpretation correction only; later writers and final runtime bytes remain unresolved.

## Pinned inputs

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

| Candidate span | Size | SHA-256 | Role in this trace |
| --- | ---: | --- | --- |
| `[0x13920,0x1396c)` | 76 | `e46f6127aea223c4469e148e4b4c6212b7c78575f1924c3207220350c9718fb9` | `device_get_binding` lookup body |
| `[0x1396c,0x13974)` | 8 | `c3cbb541de349bc950d6042ce62ce054e0495aa8f05f78ee947470171c1e2b1e` | lookup table bounds |
| `[0x7e7c,0x7eac)` | 48 | `9a59993207e8fc5a7f51d441cb4de0a725165f0b62fde3ccdcd837255d85a573` | conditional `HID_0` binding/descriptor setup |
| `[0x7eac,0x7ebc)` | 16 | `2d1932ba3e4e29a30dcaf33b417a315cabc02c4b99b77cbce175e14518a3ad90` | name, context, queue-op and report-descriptor literals |
| `[0xd044,0xd06a)` | 38 | `b2c1eac35cefd6cecc5aac754d23e43ce50395e8f911d3c7a6e886f232c5ad2b` | request-record enqueue helper |
| `[0x187ce,0x187d8)` | 10 | `f8283e72049a46e5583903271b219b8bf2bf1c5ea3ed3081f93df02c6e09b928` | nested byte-field helper |
| `[0x187d8,0x187ec)` | 20 | `a0e834c920366c975b3749c6a65517149f7a97a48705ddfb72354e49e829f02b` | nested 16-bit-field helper |
| `[0x1e578,0x1e590)` | 24 | `8c1df4b57e5518ec05a5519cb990ba7dd063cdc4b232764ac3b1938302490467` | candidate `HID_0` device row |
| `[0x2540c,0x25430)` | 36 | `acc1f2e81e96d5371d8767259bf1eb554a9c3f3f3fab33fa760177fd4b5e963a` | candidate interface-pair row |
| `[0x25361,0x2537c)` | 27 | `6bd1d8730ececada75ddc37b75c3bc228ec2543e335e5d07d2391a098c125bc6` | interface descriptor plus HID class descriptor |
| `[0x23701,0x23799)` | 152 | `b3beed1d550105197072d7e45935657fbd07787c6e7e07258222a2db075f3677` | candidate HID report descriptor |

The image-pinned regression is `tests/test_usb_hid_descriptor_length_registration_round290.py` (5 tests). It checks the spans, Thumb disassembly, literal/table values, pointer mapping, passive-capture raw bytes, and the conditional field model.

## Bounded candidate dataflow

1. `device_get_binding` loads table bounds `0x1e1e8` and `0x1e620`, iterates 24-byte rows, and checks candidate row validity before its pointer-equality pass. The `HID_0` row at `0x1e578` is row 38 of 45 and contains the same name pointer `0x236fb` as the literal used by the caller; the pointed bytes are `HID_0\0`. The function also has a later string-comparison pass, so the pointer match is not its only lookup route.
2. Candidate function `0x7e7c` calls that lookup with `0x236fb`. On the non-null branch, it sets `r1=0x23701`, `r2=152`, and `r3=0x20890`, then calls `0xd044`. The `HID_0` row's data pointer is `0x200075ec`; `0xd044` follows the device's `+16` pointer and stores the report pointer and length as a request record. Queue insertion/runtime consumption remains conditional.
3. The same non-null branch calls `0x187ce` with `r1=1`. The helper follows device `+4`, then row `+4`, and stores that byte at interface-descriptor `+7`, which is `bInterfaceProtocol`; `iInterface` is at interface `+8` and is not targeted by this helper.
4. It then calls `0x187d8`. That helper reads the queued record's `+4` length, follows the same interface-row descriptor pointer, and writes the low/high bytes at interface-base `+16/+17`. The HID class descriptor begins at interface-base `+9`, so those are HID-relative `+7/+8`, its `wDescriptorLength` field.
5. Under the previously captured reset/data-copy mapping (image `[0x23c3c,0x2553c)` to RAM `[0x20000000,0x20001900)`), device-row pointer `0x200017d0` maps to image row `0x2540c`; its nested descriptor pointer `0x20001725` maps to image `0x25361`. This is a static address crosswalk under the copy assumption, not proof the copy executed.

The candidate template bytes at `0x25361` start with interface descriptor `09 04 00 00 01 03 01 00 00` and HID class descriptor `09 21 11 01 00 01 22 00 00`. If this binding path succeeds, its bounded stores change `bInterfaceProtocol` at interface `+7` from 0 to 1 and the HID report-descriptor length at interface-base `+16/+17` (HID-relative `+7/+8`) from `00 00` to `98 00` (152, little-endian). The initial `iInterface` byte at interface `+8` is 0 and is untouched by these two helpers; this does not exclude later writers. The bounded path does not itself establish the complete final configuration descriptor.

The candidate report descriptor at `[0x23701,0x23799)` is byte-for-byte equal to both `kb-core`'s pinned 152-byte `RAW_REPORT_DESCRIPTOR` and the raw hex payload in the passive IOKit capture dated 2026-12-01 (same SHA-256 above). That capture's prose labels the payload “126 bytes,” but its three hex lines parse to 152 bytes. Its older decoded-text claim of a six-key array also conflicts with the raw bytes; `keyboard-firmware/crates/kb-core/src/descriptor.rs` records the byte-level NKRO decode. The raw HID **report** descriptor match does not constitute a captured USB **configuration** descriptor.

Round 267's candidate phase-order trace places `usb_enable` (`0xa9cc`) before the conditional `0x7e7c` phase-4 callback. This pins only candidate call ordering. Whether `usb_enable` attaches the controller at that point, when a host could request configuration bytes, or what bytes are ultimately delivered is not established.

## Limits and next proof

This does not establish table-row validity at runtime, startup-copy success, phase callback execution, queue acceptance/consumption, the final SRAM descriptor bytes, later/indirect overwrites, GET_DESCRIPTOR delivery, host enumeration, current installed-image identity, or hardware parity. The existing EP0 chain remains candidate-static only. The follow-up is to bound other writers/consumers of the same configuration bytes and reconcile phase-4 ordering with the EP0 response path; do not infer what the host saw from the candidate stores. No hardware, USB/HID, reset, write, erase, or flash operation occurred; separate approval is required before any device write or flash.
