# Resolved: the backup's "unexplained" 106,288 bytes are a legacy ZMK/Zephyr build's string table

**Scope:** offline static analysis of `backups/cpro-pro-mcu-flash-backup-2026-12-01.bin`, a
259,584-byte full-chip flash readback. Its first 153,296 bytes hash-match the public CDN candidate
image exactly (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`,
build tag `0.6.2-362dfdd`); `docs/KNOWN-UNKNOWNS.md` flagged the remaining 106,288 bytes
(`[0x25690, 0x3f600)` in the backup file) as unexplained. **This resolves that item.** No device
access occurred — this is pure analysis of data already captured and committed to this repository.

## What the tail actually is

73% of the tail's non-zero/non-`0xFF` bytes (35,208 of 48,258) are recovered as printable ASCII
strings ≥4 characters — i.e. the tail is overwhelmingly a leftover **`.rodata` string table**, not
executable code or a second complete firmware image. A full extraction (1,487 strings, absolute
offsets) is committed at
[`research/legacy-build-backup-tail-strings-20261202.json`](../research/legacy-build-backup-tail-strings-20261202.json).

The tail contains **one build-version string: `0.5.3-5c94586`** (absolute offset `0x29609`) — a
different, older build than the `0.6.2-362dfdd` candidate decompiled into `src/`. This is leftover
`.rodata` from a **previous firmware generation** that was never fully erased by the later flash
write, consistent with the "retained debug strings stripped from the public release build"
candidate explanation `docs/KNOWN-UNKNOWNS.md` already listed.

## This older build (0.5.3) is confirmed ZMK + Zephyr — unambiguously

Unlike the `0.6.2` candidate (whose RTOS core shows FreeRTOS-shaped primitives — see
`docs/FREERTOS-QUEUE-MATCH.md`), this older build's string table contains **literal ZMK framework
internal symbol names**, which do not occur by coincidence:

```
zmk_studio_rpc_notification
zmk_studio_core_lock_state_changed
zmk_keymap_apply_position_state / zmk_keymap_add_layer / zmk_keymap_remove_layer
zmk_keymap_set_layer_binding_at_idx / zmk_layer_state_changed
zmk_hid_register_mod / zmk_hid_unregister_mod / zmk_hid_implicit_modifiers_press
zmk_hid_implicit_modifiers_release / zmk_hid_masked_modifiers_set/_clear
zmk_event_manager_handle_from / zmk_position_state_changed / zmk_keycode_state_changed
zmk_usb_conn_state_changed / zmk_usb_get_conn_state / zmk_endpoint_changed / zmk_endpoints_send_report
zmk_physical_layouts_kscan_process_msgq / zmk_physical_layout_selection_changed
zmk_modifiers_state_changed
```

Plus a literal `ZEPHYR` string, a `CONFIG_` Kconfig-style string, and Zephyr-idiomatic subsystem
log strings: `fs_opendir`/`fs_readdir`-style directory listing (`"Listing dir %s ..."`,
`"[DIR ] %s"`, `"[FILE] %s (size = %zu)"`), `flash_area` API messages (`"FAIL: unable to find flash
area %u: %d"`, `"Area %u at 0x%x on %s for %u bytes"`), and a Zephyr `settings` subsystem key
migration log (`"Found legacy monolithic 'profiles/data' key - migrating to granular format"`,
with keys `profiles/%d/actuation`, `profiles/%d/rapid_trigger`, `profiles/%d/socd`,
`profiles/%d/name`, `profiles/active`, `profiles/data`).

**This confirms the ROADMAP.md/HARDWARE-SOFTWARE-MAP.md "Zephyr RTOS + ZMK" hypothesis was correct
— for this older `0.5.3-5c94586` build specifically.** It does not by itself prove the current
`0.6.2-362dfdd` candidate is also Zephyr/ZMK at the RTOS-kernel level — that candidate's own
decompiled code shows FreeRTOS-shaped primitives instead (see `docs/FREERTOS-QUEUE-MATCH.md`,
`docs/KNOWN-UNKNOWNS.md`). Two readings are both consistent with the evidence and not yet
distinguished: (a) the product migrated away from Zephyr/ZMK's kernel between `0.5.3` and `0.6.2`
while keeping ZMK-Studio-protocol compatibility, or (b) `0.6.2` is still Zephyr/ZMK-based overall
but the specific context-switch/queue primitives this project happened to decompile and compare
are a sub-component that looks FreeRTOS-shaped for some other reason (e.g. a compatibility shim).
Not resolved by this finding alone.

## New product/feature information (first time documented from direct evidence)

The `0.5.3` build's shell command tree and debug strings reveal real product internals not
previously documented in this project:

- **A separate MCU↔SOM "commander" protocol**, distinct from the main vendor HID command
  dispatcher already mapped in `docs/PROTOCOL.md`: `commander_parse`, `CRC mismatch: received
  0x%04x, computed 0x%04x`, `rx cmd_id: %d`, `%s: rx keepalive`, `cmd: max length exceeded`. Likely
  UART-based (`"Failed to read UART FIFO"`, `"Serial RX message queue full, dropping byte"`) and
  consistent with the `"SOM"` (System-on-Module) references and the sibling
  `"Centerpiece-Pro-GPU"` USB device already noted in `docs/PROTOCOL.md` — i.e. the keyboard MCU
  talks to a second, separate controller (likely driving the per-key LCD displays) over a serial
  link, not just over USB.
- **ZMK custom behaviors specific to this product's per-key LCD feature**: alongside standard ZMK
  behaviors (`grave_escape`, `momentary_layer`, `to_layer`, `transparent`, `key_press`,
  `profile_select`), this build defines `skin_previous`/`skin_next`/`skin_select`,
  `legend_toggle`, `overlay_previous`/`overlay_next`/`overlay_select`, `mask_toggle`,
  `plugin_toggle`/`plugin_next`/`plugin_previous`/`plugin_enter`/`plugin_back` — naming that
  strongly implies configurable per-key "skins"/"legends"/"overlays"/"plugins" on the keyboard's
  LCD keys, not previously documented.
- **An automatic backlight-brightness discovery/capping algorithm** tied to measured power-supply
  state, with four named states (`CRITICAL`, `INADEQUATE`, `MARGINAL`, `GOOD`) and explicit
  behavior at each (e.g. `"Power supply CRITICAL (<20%% brightness) - disabling SOM and LCD"`),
  including a boot-time discovery routine (`backlight_discover_max_brightness`,
  `"Brightness discovery complete: max brightness cap = %d%%"`). This is new, concrete context for
  the already-confirmed-live `CMD_GET_POWER_SUPPLY_STATE` (returned raw enum `0x03`) and
  `CMD_GET_POWER_SUPPLY` (returned `0x64`/100%) — `0x03` plausibly corresponds to `GOOD` in a
  0-indexed `CRITICAL=0,INADEQUATE=1,MARGINAL=2,GOOD=3` enum, though this is not yet confirmed
  against decompiled code and is flagged here as a hypothesis, not a finding.
- **A calibration-data flash partition** separate from the main settings store, with its own
  header/checksum format and an explicit two-key-confirmation erase sequence (`"Erase: First key
  accepted"`/`"Erase: Second key accepted...erasing calibration"`), read via `flash_area` APIs.
- **A debug shell** (`cpp_hid`, `cpp_settings`, "LPC commands", "Application commands" command
  groups) exposing `mount`/`erase` storage operations, `reboot`/`vidpid`/`sysclk` LPC commands, and
  kscan_adc start/resume/pause/force_stop controls — none of this is reachable over the normal
  vendor HID protocol surface already mapped; it is Zephyr shell infrastructure, almost certainly
  disabled/unreachable in the shipped `0.6.2` release (no shell framing has been observed in any
  live probe), preserved only as inert leftover string data.

## What this does and does not establish

- **Establishes:** the "unexplained" backup tail is explained — it is a legacy build's leftover
  `.rodata` string table, not a second firmware image, encrypted data, or anything requiring
  device access to understand. Resolves the open item in `docs/KNOWN-UNKNOWNS.md`.
- **Establishes:** an older firmware generation (`0.5.3-5c94586`) was built on real, unmodified ZMK
  + Zephyr, with ZMK Studio RPC support — settling that specific historical question with strong,
  multi-signal evidence (literal `zmk_*` internal symbol names, `ZEPHYR`/`CONFIG_` strings, Zephyr
  subsystem log-message idioms).
- **Does not establish:** that the current `0.6.2-362dfdd` candidate (the one decompiled into
  `src/`) is also Zephyr/ZMK at the kernel level — see the FreeRTOS-vs-Zephyr discussion above.
- **Does not establish:** the exact commander/SOM protocol framing, the exact power-supply-enum
  numeric mapping, or exact calibration-partition layout — these are documented as open items for
  future static analysis, not resolved by this pass.

## Reproduction

```python
with open("backups/cpro-pro-mcu-flash-backup-2026-12-01.bin", "rb") as f:
    backup = f.read()
with open("firmware/cp-pro-mcu-0.6.2-362dfdd.bin", "rb") as f:
    candidate = f.read()
assert backup[:len(candidate)] == candidate
tail = backup[len(candidate):]
import re
strings = [m.group().decode() for m in re.finditer(rb'[\x20-\x7e]{4,}', tail)]
print(len(strings), "strings found")  # 1487
```
Full offset-annotated extraction:
[`research/legacy-build-backup-tail-strings-20261202.json`](../research/legacy-build-backup-tail-strings-20261202.json).
