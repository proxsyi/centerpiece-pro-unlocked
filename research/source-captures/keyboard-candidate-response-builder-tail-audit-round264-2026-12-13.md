# Round 264 — candidate response-builder tail audit

Date: 2026-12-13. Offline-only audit of the candidate firmware and checked-in
read-only response captures. No HID/USB access or device operation occurred.

## Pinned candidate evidence

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Manifest entry `build_command9_response_envelope` is `[0x15c5c, 0x15c90)`,
52 bytes. The exact span SHA-256 is
`20af1726da8d63fae52003175669493fb47d13f14a91b6671dc81fb0e1118f10`.
The span was disassembled as Thumb code from the pinned raw image:

```text
15c5c: movs    r3, #4
15c5e: push    {lr}
15c60: cmp     r2, #60
15c62: sub     sp, #68
15c64: it      cs
15c66: movcs   r2, #60
15c68: strb.w  r3, [sp]
15c6c: movs    r3, #241
15c6e: strb.w  r3, [sp, #2]
15c72: adds    r3, r2, #2
15c74: strb.w  r0, [sp, #3]
15c78: strb.w  r3, [sp, #1]
15c7c: cbz     r1, 0x15c84
15c7e: add     r0, sp, #4
15c80: bl      0x1de88
15c84: mov     r0, sp
15c86: bl      0x4324
15c8a: add     sp, #68
15c8c: ldr.w   pc, [sp], #4
```

Under the candidate's AAPCS call shape, this function clamps `r2` to 60,
writes the four-byte response header to its local stack region, and—when `r1`
is non-null—calls the 26-byte `copy_bytes` function at `0x1de88` with a destination at `sp+4` and
the declared length in `r2`. It then passes the local base to `report_queue_submit` at `0x4324`. The bounded function body has
exactly those two direct calls and no fill/clear call or other store that
initializes the unused local payload area. The regression test pins both the
full candidate image and this exact function span, and checks the relevant
instructions and direct-call targets.

This proves only what this candidate function itself does before calling the
queue routine. It does not establish the runtime values or provenance of
bytes later observed on USB, whether another layer initializes or transforms
the buffer, or whether any padding value is exposed to the host. In particular,
a pointer-shaped word in a captured response is not proof that the pointed-to
buffer supplied it or that a memory disclosure occurred.

## Checked-in capture lengths

The 64-byte captured frames use a length field equal to payload length plus two.
Parsing the complete stored hex frames gives:

| Response | Length byte | Declared payload | Bytes after declared payload |
|---|---:|---:|---:|
| Ping (`0x00`) | `0x02` | 0 | 60 |
| Version (`0x14`) | `0x0f` | 13 | 47 |
| Keycal (`0x07`) | `0x17` | 21 | 39 |
| Keylut (`0x08`) | `0x3e` | 60 | 0 |

Ping and Version match from absolute report offset 17 through offset 63. Keycal has a 21-byte
payload and 39 undeclared bytes at offsets 25–63; those bytes differ from Ping/Version bytes at the
same offsets. Keylut declares all 60 payload bytes and has no undeclared tail. The checked-in
profile-count and active-profile examples contain ellipses, so their full report tails cannot
be independently recomputed from those files.

Thus the capture set does not support the consolidated map's former statement
that all listed responses carried identical leftover tails. The exact Ping /
Version suffix remains an observation; its mechanism and origin remain
unresolved. The existing profile-probe text's report of reused tail bytes is
preserved as a historical live-session observation, but its abbreviated
frames do not let this repository independently verify the complete bytes.

## Scope and safety

This audit changes no Rust firmware behavior, USB integration, device state,
flash state, or hardware evidence. It does not establish stock response
padding semantics, response-queue copy length, general command behavior, or
on-device parity. No USB/HID access, reset, write, erase, flash, or parity
operation was performed; separate approval remains required before any device
write or flash.
