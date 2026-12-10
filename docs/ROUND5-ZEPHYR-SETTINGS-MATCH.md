# Round 5: Zephyr settings subsystem matches

## Result

Six previously unnamed functions in the firmware's file-backed settings path were matched to Zephyr
settings routines and renamed. The work is static reverse engineering only; it does not establish
the exact Zephyr release, a live settings path, or observed device behavior.

| Address | Name | Main evidence |
|---|---|---|
| `0x00017e32` | `settings_name_steq` | Bounded name/key compare, end markers (`NUL`/`=`), separator handling, optional remainder pointer. The scorer also found a same-score false candidate at `0x17e24`; inspection of that function's mutex/handler-iteration body rejected it. |
| `0x00017e7a` | `settings_call_set_handler` | Subtree test first, then optional load callback or handler lookup and set callback. |
| `0x00017f04` | `settings_next_line_ctx` | Advances by prior entry length, reads a 16-bit length, stores it and reports `-ESPIPE` on a short nonempty field. |
| `0x00017f44` | `settings_line_read_cb` | Reads the value through callback context and offset; returns bytes-read on success or `-1` on read error. |
| `0x00017f62` | `settings_line_name_read` | Thin wrapper for a line read from offset zero terminated at `=`; used by record iteration to extract names. |
| `0x00017f82` | `settings_line_dup_check_cb` | Name and value-length checks, 16-byte-bounded value comparison, then duplicate-flag update. |

All six were HIGH under the unchanged v1 matcher and were also checked against the firmware's own
decompiled control flow. The detailed evidence, rejected tied match, exact score parameters, build
configuration and limitations are archived at
`research/round5-zephyr-settings-20261202/report/FINDINGS_ROUND5.md`; scorer output, build log and
reproduction scripts are beside it. The six proposed names are in
`research/round5-zephyr-settings-20261202/RENAMES_ROUND5.csv`.

## Reference and build provenance

- Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
  `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Zephyr source checkout: `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e` (the existing local reference;
  documented elsewhere as v4.5.99, newer than the firmware's Zephyr).
- `settings.c` SHA-256: `033f2f4f6d031c00f676b71a104148b589b865fc5ac04c818827591f49074c68`.
- `settings_line.c` SHA-256: `76147f07641e1c10e56536c6298a90fc3bd5a46f619c25e0092c24c671642d03`.
- Six settings translation units compiled for Cortex-M33/Thumb at four optimization settings: 24/24
  succeeded. The Kconfig-generated header was augmented in the sandbox only; upstream defaults used
  for compilation are not evidence of the firmware's config. The worker's scorer covered all 915
  manifest rows; project progress uses its own definition count (914 total functions).

The task-provided `/storage/settings.dat` string/path was not independently revalidated during this
pass. The compile-only `CONFIG_SETTINGS_FILE_PATH` value is not claimed as the firmware's runtime
path. No device access or write-class commands were used.
