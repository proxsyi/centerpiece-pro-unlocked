# Round 125 — Byte getter at `0x65dc`

## Finding

Cataloged the 12-byte entry at `0x65dc` as `read_byte_from_0x200098e9`. The raw body loads a pointer from a PC-relative literal, reads one unsigned byte through it with `ldrb`, and returns the zero-extended result in `r0`. The literal resolution is exact:

| Instruction | Thumb PC base | Displacement | Pool address | Pool bytes | Decoded value |
|---|---:|---:|---:|---|---:|
| `ldr r3, [pc, #4]` at `0x65dc` | `0x65e0` | `+4` | `0x65e4` | `e9 98 00 20` | `0x200098e9` |

The raw body is `ldr r3,[pc,#4]` at `0x65dc`, `ldrb r0,[r3]` at `0x65de`, and `bx lr` at `0x65e0`. `0x65e2` is a NOP alignment pad; the four-byte literal at `0x65e4` ends exactly at the next entry `0x65e8`. The source model returns the byte as a zero-extended `uint`:

```c
uint read_byte_from_0x200098e9(void)
{
    return (uint)*(undefined1 *)0x200098e9;
}
```

## Neighboring data and boundaries

The preceding 20-byte instruction body at `0x65c0`, `set_gpio_pin_23_and_cache_state`, ends with `pop {r4,pc}` at `0x65d2`. Its literal loads resolve as follows:

| Instruction | Aligned PC | Pool address | Pool bytes | Decoded value/use |
|---|---:|---:|---|---|
| `ldr r0,[pc,#8]` at `0x65c8` | `0x65cc` | `0x65d4` | `30 e2 01 00` | `0x0001e230`, passed to `gpio_pin_set` |
| `ldr r3,[pc,#8]` at `0x65ce` | `0x65d0` | `0x65d8` | `e9 98 00 20` | `0x200098e9`, used by the setter's byte store |

Thus `[0x65d4,0x65dc)` is the preceding setter's literal pool, not a separate entry. The candidate extent is `[0x65dc,0x65e8)` (12 bytes), followed by the next entry's stack prologue at `0x65e8`.

## Direct callers

| Call site | Raw caller use of returned byte |
|---|---|
| `0x49b0` | Inside cataloged `dispatch_command9`; stores `r0` into its response-byte local. The source reference was updated to the new name. |
| `0x5c40` | Caller lies outside current cataloged extents; the result is stored as a halfword at `[r5]` after the branch to `0x5bce`. |
| `0x16572` | Caller lies outside current cataloged extents; XORs bit 0, zero-extends, and passes the result to `set_gpio_pin_23_and_cache_state` at `0x65c0`. |

All three are raw direct `bl` instructions. No function-pointer registration or runtime-dispatch claim is made. The name describes the resolved byte read only; it does not assign a semantic label to the RAM field.

## Census and safety

- Exact extent: `[0x65dc,0x65e8)` (12 bytes, including alignment and its referenced literal).
- No direct-call arguments are consumed; the routine reads the fixed literal-derived address and returns its byte.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push.
- The overall raw function census remains provisional.
