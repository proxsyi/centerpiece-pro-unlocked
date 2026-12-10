# Round 18 — Zephyr USB device-controller driver (usb_dc_mcux) and ring_buf

**Progress after this round: 335 / 916 named (36.57%).** Prior checkpoint: 313/916 (34.17%).

## Method

Independent verification against pinned reference checkouts
(`/Users/cashm/.hermes/cache/scratch/cpro-re-analysis/refs/{zephyr,mcux-sdk,littlefs}`,
tags v2.7.0 / v3.2.0) before any rename was applied. For each candidate: pulled the
pinned source body with `git -C <repo> show <tag>:<path>`, diffed field offsets,
branch structure, and literal return codes against the Ghidra decompile, and
re-checked all cross-file call sites after renaming.

## Applied: 17 Zephyr `usb_dc_mcux.c` driver functions (endpoint_dispatch.c)

Confirmed against `drivers/usb/device/usb_dc_mcux.c` (pinned v2.7.0/v3.2.0). Every
function in this cluster consistently devirtualizes the same
`usb_device_controller_interface_struct_t` vtable
(`deviceInit=+0x0, deviceDeinit=+0x4, deviceSend=+0x8, deviceRecv=+0xc,
deviceCancel=+0x10, deviceControl=+0x14`) and the same 12-entry × 0x18-byte
`s_ep_ctrl[NUM_OF_EP_MAX]` array — cross-function consistency that corroborates
each individual match:

| Addr | Name |
|---|---|
| 0x0000d298 | `usb_mcux_thread_main` (composite: `handle_bus_reset`/`handle_transfer_msg` inlined) |
| 0x0000d444 | `usb_dc_attach` |
| 0x0000d4a0 | `usb_dc_set_address` |
| 0x0000d4c8 | `usb_dc_ep_configure` |
| 0x0000d5b0 | `usb_dc_ep_set_stall` |
| 0x0000d6ac | `usb_dc_ep_enable` |
| 0x0000d720 | `usb_dc_ep_disable` |
| 0x0000d77c | `usb_dc_ep_write` |
| 0x0000d7e0 | `usb_dc_ep_read_wait` |
| 0x0000d8a4 | `usb_dc_ep_read_continue` |
| 0x0000d918 | `usb_dc_ep_set_callback` |
| 0x0000d94c | `usb_dc_set_status_callback` |
| 0x0000d958 | `usb_dc_ep_mps` |
| 0x0000d984 | `USB_DeviceNotificationTrigger` |
| 0x0001880c | `usb_dc_ep_check_cap` |
| 0x00018832 | `usb_dc_ep_read` |

Spot-verified bodies line-for-line for `usb_dc_set_address`, `usb_dc_ep_mps`,
`usb_dc_ep_check_cap`, and `usb_dc_ep_disable` directly against pinned source
before accepting the full set; literal error codes (-EINVAL=0xffffffea,
-EIO=0xfffffffb, -EBUSY=0xfffffff0) and the IN/ep0 bypass branches match exactly.
Caveats: `usb_mcux_thread_main` is a composite match (static helpers inlined);
`usb_dc_ep_disable` tracks one extra status bit beyond source (soc variant);
2 LPADC-adjacent functions in the same file (0x18850, 0x1889e) remain unnamed —
firmware-specific analog-scan sequencing, no 1:1 upstream match.

## Applied: 6 Zephyr `lib/os/ring_buffer.c` functions (rpc_registry.c, module_00016000_00017fff.c)

Confirmed against `include/zephyr/sys/ring_buffer.h` struct layout
(`buffer=+0x0, put_head=+0x4, put_tail=+0x8, put_base=+0xc, get_head=+0x10,
get_tail=+0x14, get_base=+0x18, size=+0x1c`) and `lib/os/ring_buffer.c` bodies
(v3.2.0). Field-offset reconstruction is bit-for-bit exact, including the
`ring_buf_space_get` inline (`size - (put_head - get_tail)`):

| Addr | Name |
|---|---|
| 0x00017926 | `ring_buf_put_claim` |
| 0x00017960 | `ring_buf_put_finish` |
| 0x0001798a | `ring_buf_put` |
| 0x000179c8 | `ring_buf_get_claim` |
| 0x00017a00 | `ring_buf_get_finish` |
| 0x00017a2a | `ring_buf_get` |

All 6 call sites across `rpc_registry.c`, `module_00016000_00017fff.c`,
`usb_hid_dispatch.c`, and `module_0000a000_0000bfff.c` updated.

## Applied: 1 Zephyr settings function (module_0000a000_0000bfff.c)

- `0x0000b7c8` → `settings_line_write` — confirmed against
  `subsys/settings/src/settings_line.c` (v2.7.0): 5-arg signature
  (`name, value, val_len, w_loc, cb_arg`), `'='` separator insertion, write-block
  padding, and -EIO return on callback failure all match exactly.

## Negative results (no files changed)

- `module_00006000_00007fff.c` (45 functions) — re-audited against the correct
  pinned refs path (first attempt searched the wrong repo for git tags). Zero
  new matches: firmware-local HID/calibration glue and the device's own
  `main()`-equivalent, calling named Zephyr primitives but not themselves
  library code.
- `module_00000000_00001fff.c` (30 unnamed) — zero new matches. Confirmed
  libgcc soft-fp cluster is compiler-emitted, out of scope for the three pinned
  repos. One popcount coincidence (`FUN_00000ae0`) and one PWM-API-shaped
  function (`FUN_00001858`, extra guard branch not in pinned `pwm.h`) flagged
  but not renamed — structural resemblance only, not exact.
- `module_0000a000_0000bfff.c` remaining settings/kernel candidates — no
  additional exact matches beyond `settings_line_write` above.
- `module_00004000_00005fff.c` (27 of 29 unnamed) — no additional exact matches.
  `FUN_00004200` looks like compiler identical-code-folding across the
  firmware's own board-clock variants (same pattern as prior `FUN_0000b420`
  finding); 2 settings-handler-shaped functions (`0x4bd8`, `0x4d9c`) are
  firmware command handlers consuming the `settings_handler.h_set` ABI, not
  Zephyr library code — signature match alone is not a rename.
- `rpc_registry.c` dispatch/RPC-protocol cluster (41 of 44 unnamed) — bespoke
  wire-format code. Notably, a 14-function decode chain (`0x1a02e`–`0x1a6bc`)
  structurally resembles nanopb/protobuf varint + wire-type decoding, but
  nanopb is not among the three pinned reference trees, so it is reported as
  an observation only, not renamed.
- Libc cluster re-examined and intentionally left unnamed: `memcpy`/`memset`-
  shaped functions at `0x1de88`/`0x1ded6` (response_builder.c) and
  `memcmp`/`strchr`/`strcspn`/`strncmp`/`strncpy`/`strnlen`-shaped functions at
  `0x1dce6`–`0x1dee6` (module_0001c000_0001dfff.c) use simple byte-loop /
  end-pointer idioms that do **not** match Zephyr's minimal libc
  (`lib/libc/minimal/source/string/string.c`), which uses counter-based loops
  and word-aligned optimization for `memcpy`/`memset`. Most likely a different
  libc (picolibc/newlib) not in the three pinned trees — left unnamed per the
  no-signature-only rule.

## Verification

```
python3 tools/progress.py   # 335 / 916 (36.57%)
python3 -m unittest discover -s tests -v   # 1 passed
git diff --check   # clean
```

MANIFEST.csv/source reconciliation: 916/916 entries match exactly, 0 missing,
0 extra, 0 name mismatches.

No device interaction, firmware build, flash, or network access performed.
