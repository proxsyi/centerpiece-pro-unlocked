/* kb-mcu's own FFI glue for SCTimer bring-up -- NOT vendor SPDX content.
 * Calls the vendored NXP SCTimer driver (vendor/nxp-lpc5526-sdk/drivers/
 * fsl_sctimer.c, see vendor/README.md for provenance/license) exactly
 * the way its own header documents: SCTIMER_GetDefaultConfig() to fill
 * reasonable defaults, then SCTIMER_Init() to ungate the clock and
 * apply them. No board-specific field is overridden -- the defaults
 * are NXP's own (unified 32-bit counter, system clock mode, no
 * bidirectional counting, prescale 0, INSYNC 0xF). Returns the SDK's
 * own status_t (kStatus_Success == 0 on success).
 *
 * This file exists only so Rust's FFI boundary stays as simple as
 * kb-mcu/src/nxp_clock.rs's existing pattern (a plain scalar in, plain
 * scalar out) instead of needing to replicate sctimer_config_t's C
 * struct layout (bool/enum/uint8_t field order and padding) in Rust,
 * which would be an ABI-fragile way to get the same result.
 */
#include "fsl_sctimer.h"

int32_t kb_mcu_sct0_bringup(void)
{
    sctimer_config_t config;
    SCTIMER_GetDefaultConfig(&config);
    return (int32_t)SCTIMER_Init(SCT0, &config);
}
