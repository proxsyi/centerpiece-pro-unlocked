# Round 22 — USB descriptor helpers, CDC-ACM, MCUX Flexcomm USART, SysTick timer, littlefs lfs_alloc

**Progress after this round: 389 / 916 named (42.47%).** Prior checkpoint: 366/916 (39.96%). Largest single-round gain so far (+23).

## Applied: 5 Zephyr USB functions (module_00016000_00017fff.c)

Confirmed against `subsys/usb/usb_descriptor.c` (v2.7.0) and
`subsys/usb/device/class/cdc_acm.c` (v3.2.0):

| Addr | Name |
|---|---|
| 0x00017c7c | `usb_get_dev_data_by_cfg` |
| 0x00017c92 | `usb_get_dev_data_by_iface` |
| 0x00017cac | `usb_get_dev_data_by_ep` |
| 0x00017d64 | `cdc_acm_config_get` |
| 0x00017dbc | `cdc_acm_fifo_read` |

## Applied: 12 Zephyr MCUX Flexcomm USART driver functions (module_00018000_00019fff.c)

Confirmed against `drivers/serial/uart_mcux_flexcomm.c` (v3.2.0) and
`drivers/flexcomm/usart/fsl_usart.h` (mcux-sdk, bit-exact register masks):

`USART_GetStatusFlags`, `mcux_flexcomm_poll_in`, `mcux_flexcomm_poll_out`,
`mcux_flexcomm_err_check`, `mcux_flexcomm_fifo_fill`, `mcux_flexcomm_fifo_read`,
`mcux_flexcomm_irq_tx_ready`, `mcux_flexcomm_irq_rx_full`,
`mcux_flexcomm_irq_callback_set`, `mcux_flexcomm_irq_rx_enable`,
`mcux_flexcomm_irq_is_pending`, `mcux_flexcomm_init`.

## Applied: 4 Zephyr SysTick timer driver functions (module_0000e000_0000ffff.c)

Confirmed against `drivers/timer/cortex_m_systick.c` (v2.7.0/v3.2.0,
identical for this logic):

- `0x0000ec80` → `elapsed` (static)
- `0x0000ed04` → `sys_clock_isr`
- `0x0000ed58` → `sys_clock_set_timeout` — `0x45d` constant confirmed as
  `MAX_TICKS = (0xffffff/15000)-1` for this board's tick rate.
- `0x0000fcd0` → `SDK_DelayAtLeastUs` (NXP `drivers/common/fsl_common_arm.c`).
  Declared with 4 params but both real call sites pass only 2
  (`delayTime_us`, `coreClock_Hz`) — the extra params are register-leftover
  forwards into an internal divide helper, not real arguments.

## Applied: 2 NXP MCUX-SDK / littlefs functions (module_00010000_00011fff.c)

- `0x00010774` → `FLEXCOMM_GetInstance` (`drivers/flexcomm/fsl_flexcomm.c`, pinned MCUX-SDK commit `8a289764d763ad06e0c3a05c885644ed98b970af`): the raw function compares the base argument against nine table entries and returns the matching index. The firmware table at `0x00022654` contains the LPC55S69 non-secure `FLEXCOMM_BASE_ADDRS` values (`0x40086000` through `0x4009f000`, exact nine-entry sequence); the pinned header defines the same nine-entry array and feature count. At the real caller `0x00010790`, R0 carries the base into the call and the returned R0 is used as the index for the clock/IRQ tables. The earlier Ghidra pseudocode had lost the return and caller argument; corrected the definition to a 32-bit return and one base parameter, and corrected the caller. The MCUX assert-on-miss is absent in firmware; with assertions compiled out, both return the loop index (9 on no match).
- `0x00011944` → `lfs_alloc` (littlefs `lfs.c` v2.5.0): lookahead-bitmap scan,
  field-for-field match on `free.i/+0x5c`, `free.size/+0x58`,
  `free.ack/+0x60`, `free.buffer/+0x64`, `free.off/+0x54`,
  `cfg->block_count/+0x20`, `cfg->lookahead_size/+0x2c`. Declared with 4
  params; all 6 real call sites across 2 files pass only 2 args (`lfs`,
  `&block`) — extra params are register-leftover artifacts, confirmed not a
  contradiction.

## Verification

```
python3 tools/progress.py   # 389 / 916 (42.47%)
python3 -m unittest discover -s tests -v   # 1 passed
git diff --check   # clean
```

MANIFEST.csv/source reconciliation: 916/916 entries match exactly, 0 missing,
0 extra, 0 name mismatches.

No device interaction, firmware build, flash, or network access performed
against the target firmware.
