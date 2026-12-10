# Round 33 — LPADC Default Trigger Configuration

## Result

Renamed firmware function `0x0001a8be` from `FUN_0001a8be` to `LPADC_GetDefaultConvTriggerConfig`.
This is an SDK-symbol attribution to the pinned MCUX-SDK implementation, supported by the one-pointer ABI, complete zero-initialization behavior, exact LPC55S69 field layout/defaults, and its sole caller's use of the resulting structure.

## Pinned firmware evidence

- Firmware: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Firmware SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Assumed mapping: zero-linked Thumb.
- Function interval: `[0x1a8be, 0x1a8ce)`, 16 bytes.
- Function-byte SHA-256: `c05a1f063d832d633c2b84db2a03972d0bbd469d689360e033f060bad5921b95`
- Raw bytes: `0023c0e90033c3738360838183737047`

`arm-none-eabi-objdump` decodes the body as:

```text
0001a8be:	2300      	movs	r3, #0
0001a8c0:	e9c0 3300 	strd	r3, r3, [r0]
0001a8c4:	73c3      	strb	r3, [r0, #15]
0001a8c6:	6083      	str	r3, [r0, #8]
0001a8c8:	8183      	strh	r3, [r0, #12]
0001a8ca:	7383      	strb	r3, [r0, #14]
0001a8cc:	4770      	bx	lr
```

The stores cover every byte from offset 0 through 15 and write zero. The raw function takes one pointer in `r0`, matching the SDK initializer's single `lpadc_conv_trigger_config_t *` parameter. It has no null check; the pinned source's `assert(config != NULL)` is absent in this firmware body, consistent with an assertion-disabled build, though that build setting is not independently established.

## Pinned MCUX-SDK comparison

- Repository commit: `8a289764d763ad06e0c3a05c885644ed98b970af`.
- Source: `drivers/lpadc/fsl_lpadc.c`, `LPADC_GetDefaultConvTriggerConfig`, lines 472–501.
- Exact source-file SHA-256 at the pinned commit: `4e19ed1c3352f697ff9de05d6669cc5ce967389755e17436ac3c5873568c4e3e`.
- The implementation zeroes the whole structure with `memset(config, 0, sizeof(*config))`, then explicitly assigns zero to each default field.
- LPC55S69 feature header `devices/LPC55S69/LPC55S69_cm33_core0_features.h` defines `FSL_FEATURE_LPADC_FIFO_COUNT (2)`; its SHA-256 at the pinned commit is `3276511611f851f893f1a82eab2d78db7eeb8218455e44b8f1500d94fef5423c`.
- With that feature enabled, `lpadc_conv_trigger_config_t` contains three `uint32_t` fields (offsets 0, 4, 8), two FIFO-select bytes (12, 13), and the hardware-trigger boolean (14), with 4-byte struct alignment giving a 16-byte object. The firmware's zero stores match this complete layout and the SDK's all-zero defaults.
- The adjacent already-named firmware function `LPADC_SetConvTriggerConfig` consumes the same fields and follows the pinned SDK's trigger-configuration role.

## Caller and ABI verification

A whole-`src/` search found one call site, in `FUN_00018850` (entry `0x00018850`). Raw disassembly at that call site shows `mov r0, sp` immediately before `bl 0x1a8be`, so the sole argument is the stack-buffer address. The decompiled caller declares `local_20[5]`, invokes the initializer, writes its computed `targetCommandId` into `local_20[0]`, then calls `LPADC_SetConvTriggerConfig(base, 0, local_20)`. This corroborates that the helper prepares the LPADC trigger-config structure rather than an unrelated 16-byte object.

## Validation

- Updated the function header, definition, sole caller, and `MANIFEST.csv`.
- Firmware image and function-byte hashes were independently recomputed before documenting.
- Analysis was static/offline only; no firmware build, device interaction, flash, or reset occurred.
