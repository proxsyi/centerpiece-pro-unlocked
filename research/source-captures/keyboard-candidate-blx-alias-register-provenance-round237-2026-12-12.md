# Candidate BLX alias-register provenance follow-up — Round 237 (2026-12-12)

## Scope

This is a bounded continuation of the Round 236 forced-Thumb `BLX` audit. It
examines only the four alias-register operands previously left outside the
numbered-register provenance pass: `sl` twice, `fp` once, and `sp` once. All
claims are candidate-static and use zero-linked Thumb disassembly. The image is
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Exact alias decodings

Forced-Thumb `objdump` gives these site bytes and operands:

| Offset | Raw bytes | Forced-Thumb decode | Manifest ownership |
| --- | --- | --- | --- |
| `0x978e` | `d8 47` | `BLX fp` | `write_escaped_bytes_to_ring_buffer_and_call_chunk_handler`, `[0x9704,0x97a4)` |
| `0x1c1dc` | `d0 47` | `BLX sl` | `lfs_ctz_traverse`, `[0x1c1b2,0x1c224)` |
| `0x1c20c` | `d0 47` | `BLX sl` | `lfs_ctz_traverse`, `[0x1c1b2,0x1c224)` |
| `0x1e650` | `e8 47` | `BLX sp` | No manifest owner; remains an unowned forced-Thumb decoding |

The manifest crosswalk does not make the three owned spans proof of runtime
reachability, and does not make the `0x1e650` decoding proof of a valid code
boundary. At `0x1e648` the raw bytes begin with eight zero bytes, then
`e8 47 00 20 98 9e 00 20 00 10`; nearby values are preserved as raw evidence,
not assigned a data-structure role.

## Bounded register provenance

### `fp` at `0x978e`

In `[0x9704,0x97a4)`, `sl` is loaded from the literal at `0x97a8`, whose
little-endian word is `0x20007360`. The later sequence is:

```text
0x9778  ldr.w r3, [sl]
0x9784  ldr.w fp, [r3, #8]
0x978e  blx fp
```

Thus this call uses a target loaded from RAM through the pointer at
`0x20007360`, with a further `+8` field read. The runtime pointer, target
value, object meaning, and all writers/registration paths were not traced.
This does not exclude or establish a target equal to any INPUTMUX helper.

### `sl` at `0x1c1dc` and `0x1c20c`

`lfs_ctz_traverse` begins with a 36-byte register save and subtracts another
36 bytes from SP. At `0x1c1ba`, `LDRD r0, sl, [sp, #72]` therefore reads the
fifth and sixth AAPCS32 incoming stack arguments, respectively. `sl` is the
sixth argument (`param_6` in the cataloged C-like source), a callback passed
into this function rather than a target resolved locally.

Three direct candidate `BL 0x1c1b2` sites occur in `lfs_fs_traverse_`
`[0x117f8,0x11936)`: `0x118aa`, `0x1190a`, and `0x11926`. The caller saves its
incoming `r1` in `r5` at `0x11800`; at each call, `STRD r5,r6,[sp,#4]`
places `r5` in the callee's sixth-argument stack slot. The bounded path thus
forwards the outer callback argument to both `BLX sl` sites. This traces the
local argument source, not the ultimate callback value or its caller set.

### `sp` at `0x1e650`

This `BLX sp` is in a manifest gap. The four-byte decode alone is not accepted
as evidence of a valid executable instruction, callsite, or target. No code
ownership or target provenance is assigned.

## Limits and regression

The follow-up characterizes the four alias sites and local provenance only. It
does not complete the 226-site call/target census, enumerate every writer of
the callback storage at `0x20007360`, trace all callers of
`lfs_fs_traverse_`, prove whether a callback can target `0x1abf8`, `0x1ac06`,
or `0x1ac14`, or establish execution/hardware behavior. Round 236's exact
stored-word scan remains only a stored-word screen; it does not exclude SRAM
mutation or an indirect target.

`tests/test_blx_alias_provenance_round237.py` pins the candidate hash, raw
bytes, bounded disassembly, the three function-owner spans, the callback
argument forwarding, and the unowned status of `0x1e650`.

No Rust implementation was changed. No device/HID access, reset, write, erase,
flash, or parity operation occurred. No staging, commit, or push occurred.
