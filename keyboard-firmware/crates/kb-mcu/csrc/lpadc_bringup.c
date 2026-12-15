/* kb-mcu's own FFI glue for LPADC bring-up -- NOT vendor SPDX content.
 * Calls the vendored NXP LPADC driver (vendor/nxp-lpc5526-sdk/drivers/
 * fsl_lpadc.c, see vendor/README.md for provenance/license) exactly
 * the way its own header documents: LPADC_GetDefaultConfig() to fill
 * reasonable defaults, then LPADC_Init() to ungate the clock, reset
 * the module/FIFO, and apply them. No board-specific field is
 * overridden. Deliberately stops at module-level init: configuring
 * any specific conversion command/channel/trigger (the part that
 * would need the still-unconfirmed ADC input pin-mux) is not done
 * here or anywhere else in this project -- see
 * kb-mcu/src/adc_scan.rs's doc comment.
 *
 * Mirrors kb-mcu/csrc/sct_bringup.c's reasoning for a plain-scalar
 * FFI boundary instead of replicating lpadc_config_t's C struct
 * layout in Rust.
 */
#include "fsl_lpadc.h"

void kb_mcu_lpadc0_bringup(void)
{
    lpadc_config_t config;
    LPADC_GetDefaultConfig(&config);
    LPADC_Init(ADC0, &config);
}
