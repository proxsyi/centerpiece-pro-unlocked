# Round 20 — Zephyr CRC16/USB-write, CDC-ACM, ARM MPU/CMSE, littlefs lfs_dir_commit

**Progress after this round: 363 / 916 named (39.63%).** Prior checkpoint: 353/916 (38.54%).

## Method

Same as prior rounds: independent verification against pinned reference
checkouts before any rename. This round additionally **fetched the full tag
history for the pinned littlefs checkout** (`git fetch --tags --depth=1
origin` in `refs/littlefs`), which previously only had `v2.11.3` — a single
grafted commit with no older tags. This unlocked verification against
`v2.4.x`–`v2.9.x`, closing an evidence gap flagged in Round 18's audit
(`lfs_fs_deorphan`-shaped code calling pre-v2.6-era internal names).

## Applied: 2 Zephyr functions (module_00016000_00017fff.c)

- `0x00017566` → `crc16_reflect` — exact byte-for-byte match to `lib/os/crc16_sw.c`
  (v3.2.0): same LSB-test/shift-right/poly-xor inner loop, 8 iterations/byte,
  4-arg ABI. Caller passes `poly=0xa001` (reflected Modbus CRC-16 polynomial),
  confirming real usage.
- `0x00017c4c` → `usb_write` — exact match to `subsys/usb/usb_device.c`
  (v2.7.0): retry loop of 11 tries on `-EAGAIN`(-11) calling
  `usb_dc_ep_write`+`z_impl_k_yield()`.

## Applied: 2 ARM MPU/CMSE functions (module_00018000_00019fff.c)

- `0x0001803e` → `arm_cmse_mpu_region_get` — exact match to
  `arch/arm/core/aarch32/cortex_m/cmse/arm_core_cmse.c` (v2.7.0): `cmse_TT()`
  intrinsic, MRVALID bit 16 check, MREGION byte, `-EINVAL` on invalid.
- `0x00018050` → `mpu_configure_region` — exact match to
  `arch/arm/core/aarch32/mpu/arm_mpu.c` (v2.7.0): bitfield-packs
  `rbar:5|mair_idx:3`, `REGION_LIMIT_ADDR` arithmetic, 8-region guard
  (`region_allocate_and_init` inlined), calls already-named `region_init`.

## Applied: 7 Zephyr USB device-stack / CDC-ACM functions (module_0000a000_0000bfff.c)

Confirmed against `subsys/usb/usb_device.c` (both tags) and
`subsys/usb/device/class/cdc_acm.c` (**v3.2.0 only** — doesn't exist at v2.7.0,
version-pinning this firmware's USB stack to the v3.2.0 era):

| Addr | Name |
|---|---|
| 0x0000a284 | `custom_handler` (static) |
| 0x0000a2e4 | `vendor_handler` (static) |
| 0x0000b1c8 | `cdc_acm_class_handle_req` |
| 0x0000b2f4 | `cdc_acm_read_cb` |
| 0x0000b364 | `cdc_acm_do_cb` |

(`usb_data_to_host`/`usb_enable`/`usb_transfer*`/`usb_cancel_transfers`/
`settings_line_*` already applied in Round 19.)

## Applied: 1 littlefs core function (module_0001c000_0001dfff.c), with a caught error

- `0x0001cc02` → `lfs_dir_commit` — confirmed against `lfs.c` v2.5.0/v2.6.0:
  body calls `lfs_dir_orphaningcommit(lfs,dir,attrs,attrcount)`, combines the
  `orphans<0 return orphans` / `orphans==0 return 0` branches into one
  `if (orphans<=0) return`, then inlines `lfs_fs_deorphan`'s orphan-chain
  traversal (`lfs_fs_parent`→`lfs_dir_get`→`lfs_gstate_hasmovehere`→
  `lfs_dir_orphaningcommit` retry loop) directly at this call site instead of
  calling it as a separate symbol. The 4-arg ABI (`lfs, dir, attrs, attrcount`)
  is independently confirmed by all 14 call sites across
  `module_00012000_00013fff.c` and `module_0001c000_0001dfff.c`, which all
  pass exactly 4 arguments.
  - **Self-caught error during this round**: initially misread the body-only
    evidence (ignoring the 1-arg Ghidra-recovered signature vs. the 4-arg
    call-site reality) and proposed `lfs_fs_deorphan` instead. The ABI
    mismatch (1 vs. 4 args) was caught by checking actual call sites before
    finalizing, the rename was reverted, and the correct identity
    (`lfs_dir_commit`, with `lfs_fs_deorphan` inlined) was confirmed and
    applied instead. Lesson: always cross-check a candidate's ABI against its
    real call sites, not just its own decompiled signature, before renaming.

## Verification

```
python3 tools/progress.py   # 363 / 916 (39.63%)
python3 -m unittest discover -s tests -v   # 1 passed
git diff --check   # clean
```

MANIFEST.csv/source reconciliation: 916/916 entries match exactly, 0 missing,
0 extra, 0 name mismatches.

No device interaction, firmware build, flash, or network access performed
against the target firmware (network access was used only to fetch public
littlefs reference tags for comparison).
