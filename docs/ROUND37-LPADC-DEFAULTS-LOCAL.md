# Round 37 — LPADC Config Defaults (Local Label)

## Result

Renamed `FUN_0001a83e` to `lpadc_config_set_defaults`. This is a local behavior label, not an exact MCUX-SDK symbol attribution.

## Firmware evidence

The 28-byte Thumb function at `0x0001a83e` clears bytes 3 through 23 of a caller-provided buffer, writes a 16-bit value of `1` at offset 0, writes zero at offset 2, and writes `0x80` at offset 4. The body is consistent with establishing defaults in a 24-byte configuration buffer.

A raw firmware caller at `0x0001892e` passes a stack buffer to this function, overrides several bytes, then passes the buffer to `LPADC_Init` at `0x0001a78a`. The existing source for `LPADC_Init` confirms it interprets the buffer as LPADC configuration data. The raw caller was not present as a corresponding source function/call expression in the current tree, so no call-site source edit was made.

## Why this is not an upstream match

The pinned LPC55S69 MCUX-SDK header enables `FSL_FEATURE_LPADC_HAS_CTRL_CAL_AVGS` and conditionally inserts the 32-bit `conversionAverageMode` field before `enableAnalogPreliminary` and `powerUpDelay`. That changes the literal structure layout at offset 4, while the firmware initializer writes `0x80` there. Therefore the pinned source's `LPADC_GetDefaultConfig` is not an exact layout match. The label here describes the verified local purpose only; the firmware's exact SDK revision and structure definition remain unresolved.

Static/offline analysis only; no build or device action.
