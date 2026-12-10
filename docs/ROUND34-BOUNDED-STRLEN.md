# Round 34 — Bounded String Length Helper

## Result

Renamed firmware function `0x0001dee6` from `FUN_0001dee6` to the local behavioral label `bounded_strlen`.
This is deliberately not an upstream-symbol or exact `strnlen` attribution; the name records only the verified bounded NUL-scan behavior.

## Pinned firmware evidence

- Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Assumed mapping: zero-linked Thumb.
- Function interval: `[0x1dee6, 0x1defe)`, 24 bytes.
- Function-byte SHA-256: `def0e93efd3d43434873e627a2e2667e9f9d3ecb8a0d3f243f843a9f44522998`
- Raw bytes: `0246014410b58a42134603d01c780132002cf8d1181a10bd`

Independent `arm-none-eabi-objdump` disassembly:

```text
0001dee6:	4602      	mov	r2, r0
0001dee8:	4401      	add	r1, r0
0001deea:	b510      	push	{r4, lr}
0001deec:	428a      	cmp	r2, r1
0001deee:	4613      	mov	r3, r2
0001def0:	d003      	beq.n	0x1defa
0001def2:	781c      	ldrb	r4, [r3, #0]
0001def4:	3201      	adds	r2, #1
0001def6:	2c00      	cmp	r4, #0
0001def8:	d1f8      	bne.n	0x1deec
0001defa:	1a18      	subs	r0, r3, r0
0001defc:	bd10      	pop	{r4, pc}
```

The function takes a string pointer in `r0` and a byte limit in `r1`, scans until NUL or `pointer + limit`, and returns the pointer difference. The compare occurs before each load, so the limit is not exceeded; a zero limit returns zero.

## Caller evidence

A whole-`src/` search found one call site: `FUN_00015144` (entry `0x00015144`), a formatter. In its `%s` conversion path it passes the string pointer and either the parsed precision bound or `0xffffffff` when no bound is set. The returned length is then used for width padding and copying the string bytes. Raw caller disassembly confirms the two arguments are placed in `r0` and `r1` before the call to `0x1dee6`.

## Validation

- Updated the function header, definition, sole caller, and `MANIFEST.csv`.
- The image and function-byte hashes were independently recomputed before documenting.
- Static/offline analysis only; no firmware build, device interaction, flash, or reset.
