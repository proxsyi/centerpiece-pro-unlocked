# MCU↔SOM "commander" protocol and settings-file persistence (from legacy-build strings)

**Scope:** offline static analysis of `backups/cpro-pro-mcu-flash-backup-2026-12-01.bin`'s tail
region, same source as `docs/LEGACY-BUILD-BACKUP-TAIL.md` (a legacy `0.5.3-5c94586` build's
leftover `.rodata` string table). This document goes deeper on two specific findings that doc
only summarized: the MCU↔SOM protocol, and the settings-file persistence mechanism. No device
access occurred. Full offset-annotated string extraction:
`research/legacy-build-backup-tail-strings-20261202.json`.

## The MCU↔SOM link is SLIP-framed serial, named "commander"

Strings confirm the framing and transport, previously only guessed at:

- **Transport:** named UART and USB variants (`serial2som`, `modbus-uart`, `modbus-usb`),
  115200 baud 8N1 per the Modbus-fallback string below. `"Failed to read UART FIFO"` /
  `"Serial RX message queue full, dropping byte"` confirm UART is the primary path.
- **Framing:** **SLIP** (Serial Line Internet Protocol, RFC 1055) — `"slip"` shell command,
  `"SLIP buffer overflow; re-init"`, `"Failed to send SLIP msg"`.
- **Packet validation:** a 16-bit CRC (`"CRC mismatch: received 0x%04x, computed 0x%04x"`), a
  `cmd_id` byte/field (`"invalid cmd_id: 0x%x"`, `"rx cmd_id: %d"`, `"unhandled cmd_id: %d"`), a
  length check (`"insufficient packet len: %d"`, `"cmd: max length exceeded"`), and a keepalive
  message in both directions (`"%s: rx keepalive"` / `"tx keepalive"`).
- **Liveness:** the MCU tracks the SOM's watchdog with timestamps —
  `"SOM watchdog timeout: now: %lldms, last_watchdog_rx_ms: %lldms, diff: %dms"` — and gates
  SOM-dependent features on an explicit ready flag (`"SOM ready: %d"`, `"SOM not ready"`).
- **Fallback/debug mode:** when no calibration data is loaded, the MCU can start a **Modbus
  server** on the same UART instead (`"No calibration - starting Modbus server @ 115200 baud,
  8N1, addr 1..."`, `"Failed to get Modbus context"`) — likely a factory/diagnostic path, not the
  normal runtime protocol.

### Commands sent MCU→SOM (literal `tx *` debug-log strings, in the order found)

| Logged string | Inferred purpose |
|---|---|
| `tx keepalive` | link liveness |
| `tx key 0x%02X: %d` | a key event (code + state) forwarded to the SOM, likely for per-key LCD feedback |
| `tx lcd test %i` | LCD self-test trigger |
| `tx skin select %d` | select one of 5 "skins" (see below) |
| `tx legend toggle` | toggle per-key legend display |
| `tx overlay select %d` | select one of 5 "overlays" |
| `tx mask toggle` | toggle a "mask" display mode |
| `tx plugin next` / `previous` / `select` / `exit` / `toggle` | navigate a "plugin" menu system on the LCD |

### Commands received SOM→MCU / exposed as ZMK behaviors (same feature set, confirmed twice)

The same feature set appears twice — once as the serial commands above, once as ZMK custom
behaviors (`src` decompile and `docs/LEGACY-BUILD-BACKUP-TAIL.md` already listed the behavior
names: `skin_previous/next/select`, `legend_toggle`, `overlay_previous/next/select`,
`mask_toggle`, `plugin_*`). New this pass: the shell/behavior **display names** and valid ranges —
`"Invalid skin index %d, must be between 1 and 5"` → 5 skins (`"Skin 1"`..`"Skin 5"`, shell label
`"Skin Select"`), `"Invalid overlay index %d, must be between 1 and 5"` → 5 overlays similarly
(`"Overlay 1"`..`"Overlay 5"`, `"Overlay Select"`), plus `"Legend Toggle"`, `"LCD Toggle"`
(`lcd_toggle`), `"Mask Toggle"`, `"Plugin Next/Previous/Enter/Back/Toggle"`. A keymap-update push
also exists: `"Sending CMD_KEYMAP update for layer %d to SOM"` — the SOM receives full keymap/layer
data, not just display-mode commands, implying it renders key legends dynamically per layer.

## Settings-file persistence: the exact path and a compression strategy, confirmed

`docs/HARDWARE-SOFTWARE-MAP.md` already described an inferred "file-backed key/value path...
mounted at `/storage`". This pass finds the **literal file path**: `/storage/settings.dat`
(confirmed twice more as a bare string `settings.dat 0` at two ~512-byte-apart offsets in the
backup, consistent with wear-leveled littlefs block copies of the same small file). New structural
detail:

- **A compacting/compressing save path**, logged as `settings_file_safe_save`: tracks a line count
  against a threshold (`"Triggering compression: line threshold exceeded (%d/%d)"`) and free block
  count against a threshold (`"Triggering compression: block threshold exceeded (%lu < %d)"`),
  producing a `.cmp` compressed variant (`"compressing..."`, extension string `".cmp"`) — this is a
  text-log-style store (append-only lines, periodically compacted), not a fixed-record binary
  table like the separate settings-registry (`docs/STORAGE.md`). `"settings_file_safe_save:
  duplicate value for %s"` suggests last-value-wins deduplication on compaction.
- **A physical-layout selector**, independent of the profile/keymap data already documented:
  settings key `physical_layouts/selected`, backed by ZMK's own
  `zmk_physical_layouts_kscan_process_msgq` / `zmk_physical_layout_selection_changed` events — the
  keyboard supports switching between multiple physical key layouts, persisted the same way.

## Power/VBUS monitoring detail

New numeric/unit context for the already-confirmed `CMD_GET_POWER_SUPPLY_STATE` /
`CMD_GET_POWER_SUPPLY` live responses (`docs/HARDWARE-SOFTWARE-MAP.md` §4.1): the underlying
mechanism is VBUS-voltage-threshold based, with an explicit set/report pair —
`"Setting VBUS threshold to %d.%dV (index %u)"` and `"VBUS: %s, threshold: %lu (%d.%dV) PSU
state: %d"` — strongly suggesting the four-state enum (`CRITICAL`/`INADEQUATE`/`MARGINAL`/`GOOD`,
per `docs/LEGACY-BUILD-BACKUP-TAIL.md`) is derived from comparing measured VBUS against a small
table of configurable voltage thresholds, not a single fixed cutoff.

## What this does and does not establish

- **Establishes:** the MCU↔SOM link's transport (UART, SLIP framing, CRC16, cmd_id+keepalive) and
  a near-complete command vocabulary for the LCD feature set, for the **legacy `0.5.3` build**.
  Establishes the literal settings-file path and its compaction strategy, and a previously
  undocumented physical-layout-switching feature.
- **Does not establish:** that the current `0.6.2` candidate uses byte-identical framing,
  cmd_id values, or the same file path — this is all from the older build's leftover strings, not
  from `0.6.2`'s own (still only partially decompiled) code. It is a strong hypothesis for `0.6.2`
  given the shared product/feature set, not a confirmed fact about the currently-installed build.
- **Does not establish:** exact SLIP/CRC parameters (polynomial, escape bytes), exact `cmd_id`
  numeric values, or the settings-file's line format — none of these literal values were found as
  strings; they would require either live protocol capture or further code-level static analysis.
