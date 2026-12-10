# Round 32 — Report Queue Submission Wrapper

## Result

Renamed firmware function `0x00004324` from `FUN_00004324` to the local behavioral label `report_queue_submit`.
This is **not** an attribution of the function to Zephyr's `z_impl_k_msgq_put`; the firmware wrapper performs application-specific routing and tail-calls the already identified Zephyr queue routine.

## Pinned firmware evidence

- Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Assumed mapping: zero-linked Thumb, as used elsewhere in this project.
- Function interval: `[0x4324, 0x433c)`, 24 bytes.
- Function-byte SHA-256: `39a8bd2cb2871848278c25dc2195f7476e9b7ac6558016f2e2bda5e0482e7c2b`
- Raw bytes: `83780146032b4ff000024ff0000394bf014802480ff044bd`

Independent `arm-none-eabi-objdump` disassembly:

```text
00004324:	7883      	ldrb	r3, [r0, #2]
00004326:	4601      	mov	r1, r0
00004328:	2b03      	cmp	r3, #3
0000432a:	f04f 0200 	mov.w	r2, #0
0000432e:	f04f 0300 	mov.w	r3, #0
00004332:	bf94      	ite	ls
00004334:	4801      	ldrls	r0, [pc, #4]   ; literal at 0x433c
00004336:	4802      	ldrhi	r0, [pc, #8]   ; literal at 0x4340
00004338:	f00f bd44 	b.w	0x13dc4
```

The literal values are `0x20001560` and `0x20001590`. Thus the wrapper passes the original message pointer in `r1`, zero timeout in `r2`, zero flags in `r3`, and chooses one of two queue objects according to whether message byte 2 is at most 3. It tail-branches to `0x00013dc4`, the already named `z_impl_k_msgq_put` routine. The wrapper has no independent Zephyr queue implementation body.

## Caller evidence

All four call sites pass pointers to stack-built report/message buffers:

- `0x00015c5c` builds an HID output-report envelope with report ID 4 and marker `0xf1`.
- `0x00015c90` builds a short report with report ID 4 and a caller-selected message byte at offset 2.
- `0x00015d2c` builds a report containing `0x0604` and caller-supplied fields.
- `dispatch_command9` at `0x00004370` builds another report with ID 4 and marker `0xf1`.

Together, the call sites establish the local purpose as report/message queue submission. `report_queue_submit` is intentionally a descriptive project label, not a recovered vendor symbol. No claim is made about runtime queue behavior beyond the statically observed enqueue call.

## Validation

- Updated the function header, definition, all four source call sites, and `MANIFEST.csv`.
- Source/manifest reconciliation: 917 rows; the manifest entry at `0x00004324` is `report_queue_submit`.
- Progress after the rename: 411/917 named functions (44.82%).
- Static/offline analysis only; no device interaction, firmware build, flash, reset, commit, or push.
