# Finalmouse Centerpiece Pro — Keyboard MCU: Consolidated Reverse-Engineering Reference

**Status as of 2026-12-02.** This document consolidates ~a month of static reverse engineering
(Ghidra 12.1.4 decompilation of a public candidate firmware) with authorized, read-only, live device
interaction and byte-level checks of the existing flash backup. The candidate image's first 153,296
bytes match the physical unit's flash; the ID-2 record marker and CRC at `0x3f000` have now been
independently verified, and filesystem/profile-related bytes are mapped in the statically predicted
ID-1 region. The map supersedes no individual source document — every claim below is cited back to its
specific file — but it is the single place to read the current state of knowledge end-to-end.

---

## 1. Executive summary

The subject device is the keyboard MCU inside a **Finalmouse "Centerpiece Pro"** keyboard: a USB
composite device, VID `0x361D`, PID `0x0200` in normal application mode and PID `0x0201` when
reset into its bootloader (`docs/BOOTLOADER-ENTRY-TRACE.md`). A sibling USB node, PID `0x0202`
("Centerpiece-Pro-GPU" in macOS's label, actually the unit's display/GPU-adjacent controller),
shares the same physical enclosure (`research/source-captures/keyboard-live-usb-hid-enumeration-2026-12-01.txt`).

Before 2026-12-01, this analysis relied on a 153,296-byte candidate firmware
binary (`cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`)
downloaded from the public CDN used by the vendor's XPanel configuration tool.
At that point, the file had not been compared with a physical flash readback;
the user’s assertion that it was installed was not independent proof. On
2026-12-01, an authorized read-only flash backup established that its first
153,296 bytes match the candidate byte-for-byte. This proves image identity
for that prefix, not runtime execution of every statically inferred path. The
internal command dispatcher, settings persistence, keymap storage, and
ADC-based rapid-trigger pipeline remain primarily static analyses; only the
specific live exchanges and byte-level correlations cited below are
hardware-confirmed.

**On 2026-12-01, with explicit, incremental user authorization for each step, that changed.** A
read-only HID exchange with the user's actual keyboard (performed on a separate Windows PC because
macOS's kernel blocks privileged HID access to keyboard-class devices) confirmed, in order of
increasing significance:

1. The physical device's USB descriptors match the candidate firmware's embedded descriptor
   byte-for-byte, without sending any report at all (`keyboard-live-usb-hid-enumeration-2026-12-01.txt`).
2. A `CMD_VERSION` query returned the device's own self-reported firmware version string,
   `0.6.2-362dfdd` — an exact match to the candidate's build tag
   (`keyboard-live-cmd-ping-version-probe-2026-12-01.txt`).
3. An authorized `CMD_BOOTLOADER` command genuinely reset the device into a real NXP bootloader,
   which identifies itself over USB as **"NXP SEMICONDUCTOR INC."** — confirming the MCU-family
   hypothesis that static analysis had built purely from matching register addresses against NXP
   documentation (`keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt`).
4. A full, hash-verified `ReadMemory` backup of the readable flash range showed that the **first
   153,296 bytes of the physical unit's actual flash are byte-for-byte, SHA-256-identical** to the
   publicly downloaded candidate image — the first cryptographic (not just descriptor- or
   version-string-based) proof that this exact build is what runs on this unit
   (`keyboard-live-flash-backup-2026-12-01.txt`).
5. The device returned to fully normal operation every time, across three separate
   bootloader-entry/exit round trips, with no write, erase, or flash-modifying command ever sent.

What remains hypothesis, not fact: the internal firmware architecture (task/queue scheduling, the
command dispatcher's ~32 still-opaque cases, the ADC/kscan rapid-trigger pipeline, keymap/settings
persistence mechanics) is still known only from static Ghidra decompilation of the candidate image
— now known to be a byte-identical copy of the real installed firmware, but still never traced
live at the instruction level. The exact silicon part number, board revision, debug/boot
protection state, and all write-class bootloader behavior (`WriteMemory`, `FlashEraseRegion`,
`FlashEraseAll`) remain completely unestablished. A newly discovered mystery — debug strings and
the live "Desktop" profile name sitting in flash beyond the exact byte range that hash-matches the
public CDN image — is flagged as open, not explained.

---

## 2. Hardware identity

| Field | Value | Source |
|---|---|---|
| Product | Finalmouse Centerpiece Pro, keyboard MCU | `README.md` |
| USB VID | `0x361D` | live-confirmed, `keyboard-live-usb-hid-enumeration-2026-12-01.txt` |
| USB PID (application mode) | `0x0200` | live-confirmed, same file |
| USB PID (bootloader mode) | `0x0201` | live-confirmed by actually entering it, `keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt` |
| Sibling device PID | `0x0202` ("Centerpiece-Pro-GPU" in OS label; display/second controller, same physical enclosure/`kUSBContainerID`) | `keyboard-live-usb-hid-enumeration-2026-12-01.txt` |
| bcdDevice | `0x0305` | live-confirmed; matches candidate image bytes `[0x25304,0x25316)` exactly, `docs/PROTOCOL.md` §1 |
| bDeviceClass/Sub/Protocol | `0xEF`/2/1 (Miscellaneous composite, IAD) | live-confirmed, same file |
| bMaxPacketSize0 | 64 | live-confirmed, same file |
| USB strings (app mode) | Vendor "Finalmouse", Product "Centerpiece-Pro-MCU" | live, same file |
| Serial number | `7F8689969E752ABE` | live, same file |
| Bootloader manufacturer string | **"NXP SEMICONDUCTOR INC."**, product "USB COMPOSITE DEVICE" | live, `keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt` |
| MCU vendor/family | **NXP, LPC55-family** — register-address/errata/image-header match in static analysis, now **self-confirmed** via the bootloader's own USB string | `docs/NXP-LPC55-CONTROLLER-CORRELATION.md`, `docs/MCU-FAMILY-IDENTIFICATION-LEAD.md`, live confirmation above |
| Exact MCU part number / silicon | **`LPC5526JBD100`** — read directly off the chip package in a user-supplied photo of the physically disassembled board, HLQFP100, next to a `LPC_RST` test point on a board silkscreened `179311-PCB-REV-05 Finalmouse Centerpiece Pro Carrier` | `research/source-captures/keyboard-live-mcu-physical-chip-marking-2026-12-11.txt`; cross-checked against NXP LPC55S2x/LPC552x datasheet: 256 KiB flash matches live `GetProperty(4)` exactly; non-secure variant (no CASPER/PRINCE) matches the live `0x5AA55AA5` unsecure flash-security-state readout |
| Bootloader version (raw GetProperty value) | `0x00004B03` | `keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt`; exact major.minor.bugfix decode not independently re-derived |
| Flash start address | `0x00000000` | `GetProperty(3)`, live, `keyboard-live-flash-backup-2026-12-01.txt` |
| Flash size (declared) | `0x00040000` = 262,144 bytes (256 KiB) | `GetProperty(4)`, live, same file |
| Flash sector size | `0x00008000` = 32,768 bytes (32 KiB) | `GetProperty(5)`, live, same file |
| Readable range (confirmed) | `[0x00000000, 0x0003f600)` = 259,584 bytes | deliberate 512-byte-granularity boundary probe, live, same file |
| Protected region | `[0x0003f600, 0x00040000)` — 2,560 bytes; every read returns a consistent non-success status (10211), not a crash; likely a CMPA/CFPA-style factory config region, independent of overall security state | same file |
| Flash security state | `GetProperty(0x11)` = `0x5AA55AA5` — NXP's standard **"unsecure"** magic value; flash readout protection is OFF | same file |
| Available-commands bitmask | `0x00110dcf` | `GetProperty(7)`, live, same file |
| Max packet size (bootloader data channel) | `0x38` = 56 bytes | `GetProperty(0x0b)`, live, same file; empirically confirmed by observed packet lengths |
| Reserved regions | `GetProperty(0x0c)` = 0 (no reserved-region pairs returned) | same file |
| Installed firmware build | `0.6.2-362dfdd` | live self-report via `CMD_VERSION`, `keyboard-live-cmd-ping-version-probe-2026-12-01.txt`; **cryptographically confirmed** as the exact candidate CDN image for the first 153,296 bytes of flash (SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`), `keyboard-live-flash-backup-2026-12-01.txt` |
| Image format | NXP AN13183 LPC55(S)1x/LPC551x type-0 (non-CRC, normal unsecure-boot) image header; candidate fields at `0x20/0x24/0x28/0x34` all zero, matching that layout | `docs/NXP-LPC55-CONTROLLER-CORRELATION.md`, `docs/MCU-FAMILY-IDENTIFICATION-LEAD.md` |

Board revision, debug-protection state, and write/erase-command acceptance are explicitly **not**
established by anything above except where §2.1 below resolves part of it
(`docs/UPDATE-READINESS.md` gate 1 and gate 4).

### 2.1 Exact MCU part — physical chip-marking confirmation (2026-12-11)

The user physically disassembled the board and supplied photographs
(transcribed in `research/source-captures/
keyboard-live-mcu-physical-chip-marking-2026-12-11.txt`). One shows the
carrier board explicitly silkscreened **"179311-PCB-REV-05 Finalmouse Centerpiece Pro
Carrier"** (sticker `179311FN-R 2548000575`), confirming it is the genuine Centerpiece
Pro board, not a different device. A second photo of the same carrier board shows the
keyboard MCU itself — an HLQFP100 package bearing the NXP logo, positioned directly next
to a `LPC_RST` test-point silkscreen label — with top-marking text read directly off the
package:

```
LPC5526JBD100
TR7C23Q2.000 15
SD25251B
```

Cross-checked against NXP's own LPC55S2x/LPC552x product datasheet: `LPC5526JBD100` is
an HLQFP100 (14×14×0.5mm pitch), Cortex-M33 (r0p3) @ up to 150 MHz, with 256 KiB
on-chip flash, 96 KiB SRAM + 32 KiB SRAMX + 16 KiB USB RAM — the **non-secure** member
of the family (no CASPER crypto co-processor, no PRINCE on-the-fly flash encryption),
distinct from the `LPC55S26`/`LPC55S28` "S"-suffix secure variants that share the same
package code pattern.

This is a direct physical read of the silicon package, not an inference from register
addresses, errata matching, or USB string self-report, and it independently
cross-verifies against two already-confirmed live facts rather than merely asserting a
new one: the datasheet's 256 KiB flash figure matches `GetProperty(4)`'s live readout
(`0x00040000` = 262,144 bytes) from 2026-12-01 exactly, and the non-secure part
explains the already-confirmed `0x5AA55AA5` ("unsecure") `GetProperty(0x11)`
FlashSecurityState readout. The third supplied photo additionally shows a separate
Rockchip RK3566/RK3568-family SOM ("CORE-3566JD4 V1.0 2021.08.31") connected to the same
carrier via ribbon cable through `SOM_RST`/`SOM_RCVR` test points — almost certainly the
hardware behind the "Centerpiece-Pro-GPU" sibling USB device (§2 above, PID `0x0202`)
and the display described in the Hall-effect patent (§2.2 below), not a substitute for
or a second copy of the keyboard MCU.

Still **not** established by this: board revision beyond the carrier's own silkscreened
`179311-PCB-REV-05`/`PCBA-02` identity, debug-protection state, or write/erase-command
acceptance (`docs/UPDATE-READINESS.md` gate 1 remaining items, gate 4).

### 2.2 Key sensing mechanism — patent evidence (2026-12-11)

**US Patent 12,316,314 B1**, "Hall effect keyboard"
(https://patents.google.com/patent/US12316314B1/en), assigned to
**Finalmouse LLC** (reassigned 2024-09-30 to IGOR INSTITUTE,
INCORPORATED), filed 2024-07-19 (application `US18/778,690`), granted
and status Active as of this writing. Inventors: Ashkon Shayani, Daniel
James Blase, Maxime Dirk R. Vincent, Nathan Stanislaw Zuber.

This is a mechanical/sensing-architecture patent, not a firmware or
electrical-schematic spec — it names no chip part numbers, ADC details,
or actuation-point/rapid-trigger algorithm specifics. What it does
independently confirm, from the assignee (Finalmouse) itself:

- Each key has a **magnet positioned within the keycap**, riding on a
  **coil spring** that biases the keycap toward the undepressed
  position (the spring supplies the tactile return force).
- The keyboard's PCB carries **one magnetic field sensor per key**,
  electrically coupled via PCB conductor traces to **a microcontroller**
  that reads each sensor's magnetic-field-strength value and determines
  that key's actuated/unactuated state from it.
- The same disclosure also describes **a display positioned under a
  transparent top case**, visible through/around the keys — plausibly
  what the separate "Centerpiece-Pro-GPU" sibling USB device (§2 above,
  PID `0x0202`) actually drives.

This independently confirms the physical sensing principle this
project's `kb-core` already assumed and built against (an analog
per-key distance/field value sampled and run through a calibration
curve, `KeyLut`, into an actuation state machine) is Hall-effect/
magnetic, not a resistive potentiometer or optical sensor — found
*after* that clean-room design was already written, not used to inform
it.

---

## 3. USB/HID protocol reference

### 3.1 Report descriptor layout

Live-decoded from the device's own 126-byte HID report descriptor (`keyboard-live-usb-hid-enumeration-2026-12-01.txt`), and independently matched against the candidate firmware's static descriptor registration (`docs/PROTOCOL.md` §1):

| Report ID | Collection / usage page | Type | Size | Role |
|---|---|---|---|---|
| 1 | Generic Desktop / Keyboard (0x01/0x06) | Input | modifier + 1 reserved + 6 keycodes | standard boot-protocol keyboard report |
| 2 | Consumer (0x0C/0x01) | Input | 6×16-bit usages | standard consumer-control report |
| 3 | Vendor-defined (0xFF00/0x01) | Output | 63 bytes | vendor **command** channel, OUT |
| 4 | Vendor-defined (0xFF00/0x01) | Input | 63 bytes | vendor **command** channel, IN (response) |
| 5 | Vendor-defined (0xFF00/0x01) | Output | 63 bytes | vendor **data** channel, OUT |
| 6 | Vendor-defined (0xFF00/0x01) | Input | 63 bytes | vendor **data** channel, IN (response) |

This exactly matches the report-ID map already derived purely from static Ghidra disassembly of
the candidate's 152-byte embedded HID descriptor at image offset `[0x23701,0x23799)`
(`docs/PROTOCOL.md` §1), now independently reconfirmed by decoding the real device's own
descriptor without sending a single report.

### 3.2 Outgoing framing (host → device, normal mode, report ID 3)

```
byte 0        = 2 + payload_length        (header length field)
byte 1        = marker (0xF0 normal-mode command | 0x10 RPC)
byte 2        = command                    (0xF0 path only)
bytes 3..     = payload (max 60 bytes)
remaining     = zero padding to 63 bytes
```

(`docs/PROTOCOL.md` §1, host-construction evidence; now live-exercised and confirmed for the
`0xF0` normal-mode path in `keyboard-live-cmd-ping-version-probe-2026-12-01.txt`.) For the RPC
(`0x10`) marker, a captured client instead sets byte 0 to `M+3`, byte 1 to `0x10`, and copies `M`
payload bytes from byte 2 onward (`docs/PROTOCOL.md` §1). This RPC path was never exercised live.

### 3.3 Incoming framing / response marker (device → host, report ID 4)

```
byte 0 = 0x04                   (report ID, confirmed on the wire)
byte 1 = payload_length + 2     (header length field)
byte 2 = 0xF1                   (response marker)
byte 3 = echoed command byte
bytes 4..4+payload_length = declared response payload
bytes after the declared payload = undeclared report bytes; origin unknown
```

This response framing, report ID 4, and marker `0xF1` were live-confirmed by the captured
`CMD_PING`/`CMD_VERSION` exchange (`keyboard-live-cmd-ping-version-probe-2026-12-01.txt`). Offline
analysis of candidate function `build_command9_response_envelope` at `[0x15c5c,0x15c90)` shows it
clamps the declared payload to 60 bytes, writes the four-byte header, conditionally copies the
declared payload into its local stack region, then passes that region to `report_queue_submit`.
The function body contains no fill/clear call or other store initializing its unused local payload
area. This is a bounded builder-local finding only: it does **not** establish the runtime values or
origin of undeclared bytes observed on the wire, whether another layer initializes or transforms
them, or that any pointer-shaped value was sourced from the named buffer. Full image/span hashes,
disassembly, tests, and limitations are recorded in
`research/source-captures/keyboard-candidate-response-builder-tail-audit-round264-2026-12-13.md`.

The two captured 64-byte Ping/Version reports match from absolute report offset 17 onward. The
complete Keycal capture has a 21-byte declared payload and 39 undeclared bytes; its bytes at
absolute report offsets 25–63 differ from Ping/Version bytes at those same offsets. The complete
Keylut capture declares all 60 payload bytes and has no undeclared tail. The checked-in profile-count
and active-profile examples are abbreviated, so their complete tail bytes cannot be independently
recomputed here. The capture set
therefore does not support a claim that all responses have identical leftover tails. The common
Ping/Version suffix contains little-endian words at absolute report offsets 36, 40, and 44:
`0x200094b7`, `0x00000002`, and `0x20007d38`. These values' runtime source and meaning remain
unresolved; `0x200094b7` matching a candidate-static callback-buffer address does not prove that
buffer supplied the response bytes.

---

## 4. Normal-mode command dispatcher (0xF0, `0x4370`, 38 cases)

The dispatcher bounds `command <= 0x25` (37 decimal / 0x25 hex, i.e. 38 values `0x00`–`0x25`) and
uses a Thumb table-branch-halfword (`TBH`) jump table at `0x4384`; all 38 target addresses were
independently recomputed from the pinned image bytes and checked against an explicit target list
(`docs/PROTOCOL.md` §3). That establishes the *jump-table arithmetic only* — it is not proof of
device reachability or complete semantic understanding of every case, and **no case is certified
side-effect-free**: every non-`return` path converges on the shared response builder `0x15c5c` and
then unconditionally tail-calls endpoint dispatcher `0xd8a4`, which contains an unresolved indirect
callback (`blx r6` at `0xd8ea`) whose target depends on runtime RAM pointers.

The table below merges the vendor's own command names (captured from the XPanel client's JavaScript
enum) with the static risk/call-graph classification from `docs/PROTOCOL.md` §3, and flags which
six commands were actually sent live on 2026-12-01.

| # | Name (from captured client enum) | Static risk classification (`docs/PROTOCOL.md` §3) | Live-tested 2026-12-01? |
|---:|---|---|---|
| 0 | `CMD_PING` | opaque response; no direct non-response calls | **Yes** — replied with marker `0xF1`, echoed cmd 0 |
| 1 | `CMD_ADC_STOP` | **decompiled 2026-12-02** (`0x3184`): calls `k_work_cancel` (`0x1d564`), whose BASEPRI wrapper calls the Zephyr-matched `cancel_async_locked` helper (`0x1d464`) on 5 distinct global work-item pointers, then a separate delayable-work-shaped path (`0x1d59c`, exact symbol unresolved) on 2 more and zeroes 2 state flags — consistent with cancelling pending ADC-related scheduled work. The `0x170e4` caller compares the delayable path's returned flags against `-0x77`, an unexplained mismatch; retain `FUN_0001d59c`. Mutates kernel/work-queue state; not side-effect-free, but bounded. Byte/source evidence: `docs/ROUND8-ZEPHYR-WORK-CANCEL.md` | **Yes (2026-12-15)** — zero-length ack, device stayed fully responsive afterward |
| 2 | `CMD_DISTMAPCOMP` | **decompiled 2026-12-02** (`0x3670`): calls the already-known lazy-init check `FUN_00003c0c` (init-if-needed guard used by case 3 too); if initialized, calls `0x141e8`→`0x1d542`→(same Zephyr-work-queue-shaped cluster)→conditionally `0x1d77c`, matching a work-item *submit* shape; returns `0` or `0xffffffea` (**-22**, Zephyr's `-EINVAL`, not an arbitrary magic number). Likely schedules a background distance-map computation, name-consistent; not side-effect-free | **Yes (2026-12-15)** — zero-length ack, no visible side effect |
| 3 | `CMD_APP_START` | opaque calls (`0x3c0c`, `0xeb14`, `0x14f54`) | **Yes (2026-12-15)** — sent as the resume half of an APP_STOP/APP_START pair; device fully responsive before/during/after |
| 4 | `CMD_APP_STOP` | opaque calls (`0xeb58`, `0xeb38`) | **Yes (2026-12-15)** — vendor command channel stayed responsive even while stopped (separate from HID keyboard task); not independently verified whether key-press HID reports continued |
| 5 | `CMD_REBOOT` | **system-control write; loop** | **Yes (2026-12-15)** — device actually dropped off USB and re-enumerated within ~1s; `GET_ACTIVE_PROFILE` immediately after confirmed settings persisted across the reboot |
| 6 | `CMD_BOOTLOADER` | **IRQ/register changes; loop** (writes PMC `AOREG1`, requests system reset — the NXP LPC55 auto-ISP workaround) | **Yes** — genuinely reset the device into bootloader mode (see §5) |
| 7 | `CMD_GET_KEYCAL` | opaque response; reads a conditional runtime-base + index | **Yes** — returned a 21-byte per-key calibration blob |
| 8 | `CMD_GET_KEYLUT` | opaque calls (`0x1ded6`, `0x1de88`); fixed tables + index | **Yes** — returned a monotonically increasing 16-bit lookup table (sensor-distance curve) |
| 9 | `CMD_GET_ACT_POINT` | opaque response; fixed map + indexed RAM (GET actuation) | **Yes** — returned 1 byte `0x00` (no key-index arg supplied; default) |
| 10 | `CMD_SET_ACT_POINT` | setter calls (`0x508c`, `0x14f24`, `0x3510`); replies by **echoing** case-9's format, not a status | **Yes (2026-12-15)** — payload `[key_index, value]` acked with echoed values; `GET_ACT_POINT` re-read unchanged within the same session |
| 11 | `CMD_CAL` | **confirmed stateful calibration state machine** (`dispatch_command11_cal`, `0x3c88` — decompiled 2026-12-02); its own sub-command byte (param 1, values 0–11) drives a multi-stage sequence: arm → start KSCAN pause → two-step magic-value confirmation (`0x5555` then `0xAAAA`) for unpressed/pressed capture → commit, calling the ADC/kscan start-stop helpers at `0xeb14`/`0xeb38`/`0xeb58`/`0xeb88`/`0xead8`/`0xeac0`/`0xeaa8` and a low-level control call `0x148b0(5,0)`. **Not a safe read — this is the most state-changing entry in this table** (even case 0 of its sub-state, "read status", is only safe in isolation; any other sub-value changes device state) | No — **deliberately held**: requires the operator physically pressing/releasing keys in sync with the capture handshake, not safe to run unattended |
| 12 | *(unnamed in captured enum)* | **decompiled 2026-12-02** (`0x3c28`): the entire function body is `return *_DAT_00003c30;` — a single pointer dereference, no writes, no calls, no branches. **Confirmed trivially side-effect-free** (pure read of a fixed global), consistent with the earlier "reads settings-registry base + index" inference, now proven down to the instruction level rather than inferred | **Yes (2026-12-15)** — returned a 21-byte payload, matching the pure-read prediction |
| 13 | `CMD_SET_RT_ENABLE` | setter calls (`0x5154`, `0x508c`) | **Yes (2026-12-15)** — payload `[key_index, value]` acked with echoed values (a bare 1-byte payload got no response at all — the setter needs the key-index byte); `GET_RT_ENABLE` re-read unchanged within the same session |
| 14 | `CMD_SET_RT_SENSITIVITY` | setter calls (`0x5194`, `0x508c`) | **Yes (2026-12-15)** — same `[key_index, value]` shape and same caveat as case 13 |
| 15 | `CMD_WATCHDOG` | optional setter/input-buffer write (`0x6d38`, `0x6d54`) | **Yes (2026-12-15)** — payload `[0]` acked, 1-byte reply `0x00`; device remained fully responsive, no reset observed |
| 16 | `CMD_GET_RT_ENABLE` | opaque calls (`0x5140`) | **Yes** — returned `0x00`: rapid trigger disabled |
| 17 | `CMD_GET_RT_SENSITIVITY` | opaque calls (`0x5184`) | **Yes** — returned `0x00` |
| 18 | `CMD_SAVE_ALL_SETTINGS` | opaque calls (`0x15dc4`) | **Yes (2026-12-15)** — sent after restoring known-good live state (profile 0 active, RT/SOCD off, backlight at max); acked with status `0x00`; settings confirmed still intact after the subsequent live `CMD_REBOOT` |
| 19 | `CMD_SOM_RECOVERY` | conditional control calls (`0x69b4`, `0x15c58`, `0x698c`, repeated) | **Round 2026-12-15 (offline, source-level, no device access):** `src/usb_hid_dispatch.c` case `0x13` resolves this completely. It only executes anything if the payload is exactly 1 byte (`param_3 == 1`); with a shorter/longer payload the whole block is skipped and it just acks. With a 1-byte payload it runs, **blocking in the dispatch thread itself**, a ~26-second GPIO pulse train: `set_gpio_dt_spec_0x20518` low → `k_sleep(1000)` → `set_gpio_dt_spec_0x20510` set to `(payload_byte != 0)` → `k_sleep(5000)` → `set_gpio_dt_spec_0x20518` high → `k_sleep(20000)` → `set_gpio_dt_spec_0x20510` low (`src/module_00006000_00007fff.c` `0x698c`/`0x69b4`, `src/response_builder.c` `0x15c58` = a Zephyr `k_sleep` tailcall). This is a textbook reset-then-strap pulse sequence on **two separate GPIO lines, not any keyboard-MCU-internal state** — strongly consistent with the physically-confirmed `SOM_RST`/`SOM_RCVR` test points on the separate Rockchip display SOM (§2.1): payload `0` looks like a normal SOM reboot, any nonzero payload looks like forcing the SOM into USB recovery/reflash mode. **Still held, not sent live** — this is now a characterized, not a guessed, risk: a real payload would keep the keyboard's vendor channel busy for ~26s and could leave the *display* subsystem (a different chip, no confirmed recovery procedure of our own) in recovery mode rather than normal boot. The one remaining safe-to-try action, if ever done live, is a **zero-length payload**, which the length guard proves is a complete no-op (dispatch-confirm only, no GPIO touched) | No — deliberately held; see characterization above. A zero-length-payload probe is now known-safe if attempted later |
| 20 | `CMD_VERSION` | opaque response; fixed pointer; no direct non-response calls | **Yes** — returned ASCII `"0.6.2-362dfdd"`, exact match to candidate build tag |
| 21 | `CMD_GET_PROFILE_COUNT` | opaque response; constant | **Yes** — returned `4` (4 onboard profiles) |
| 22 | `CMD_GET_ACTIVE_PROFILE` | opaque calls (`0x5360`, `0x5518`, `0xdb6`) | **Yes** — returned index `0`, name `"Desktop"` |
| 23 | `CMD_SET_ACTIVE_PROFILE` | opaque calls (`0x536c`) | **Yes (2026-12-15)** — switched live to profile 1 (confirmed named "Fortnite" via `GET_ACTIVE_PROFILE`), then switched back to 0 ("Desktop"), confirmed restored |
| 24 | `CMD_GET_PROFILE_NAME` | opaque calls (`0x5518`, `0xdb6`) | **Yes** — index `0` returned ASCII `"Desktop"`, matching `CMD_GET_ACTIVE_PROFILE` exactly; requires an explicit index-byte argument |
| 25 | `CMD_SET_PROFILE_NAME` | setter-like call (`0x1de88`, `0x5544`) | **Yes (2026-12-15)** — wrote profile 3's existing name back to itself ("Custom 2"), acked, `GET_PROFILE_NAME` re-read confirmed unchanged |
| 26 | `CMD_COPY_PROFILE` | state-changing potential (`0x538c`) | **Yes (2026-12-15)** — payload `[src=3, dst=3]` self-copy, acked with echoed indices |
| 27 | `CMD_RESET_PROFILE` | state-changing potential (`0x5454`) | **Yes (2026-12-15)** — payload `[3]` (profile 3, "Custom 2"), acked with echoed index; profile's name was unaffected by the reset (name storage is apparently separate from the reset scope); actual binding/actuation data for that slot not independently verified (no GET command for raw bindings in this dispatcher) |
| 28 | `CMD_BACKLIGHT` | optional setter (`0x6590`, `0x6560`) | **Yes (2026-12-15)** — takes a 0-100 percentage, not a boolean; sending `255` clamped to `100` (confirmed by the echoed reply). Caused a real visible brightness fault when first sent with payload `1`/`0` (likely landed near a low internal floor clamp) requiring physical unplug/replug to recover; corrected afterward by sending `255`→clamped `100` |
| 29 | `CMD_KEY_REPORTS` | **global 64-bit store** (`0x1d8ac`, `0xa6c`) | **Yes (2026-12-15)** — sent with an all-zero 8-byte payload; dispatched and acked, but immediately afterward the response stream desynced (an unsolicited frame with marker `0x03`, not the normal `0xF1`, and a mismatched echo byte, appeared in the read queue). Flushed clean after 5 plain `PING`s; baseline device state (active profile, RT, SOCD) confirmed unaffected. This command is **not** side-effect-free in practice, contrary to its "opaque, bounded" static classification — exact cause of the stray frame unresolved |
| 30 | `CMD_GET_SOCD_ENABLED` | opaque calls (`0x55d4`) | **Yes** — returned `0x00`: SOCD disabled |
| 31 | `CMD_SET_SOCD_ENABLED` | setter-like call (`0x55e0`) | **Yes (2026-12-15)** — real write+readback confirmed: toggled on, `GET_SOCD_ENABLED` read back `0x01`, then restored to `0x00` |
| 32 | `CMD_GET_SOCD_PAIR` | opaque calls (`0x5608`) | **Yes** — returned `0xFFFF`: no pair configured (sentinel) |
| 33 | `CMD_SET_SOCD_PAIR` | state-changing potential (`0x5624`) | **Yes (2026-12-15)** — real write+readback confirmed: set to keys `[0,1]`, `GET_SOCD_PAIR` read back `0001`, then restored to the sentinel `0xFFFF`, confirmed restored |
| 34 | `CMD_GET_POWER_SUPPLY_STATE` | opaque calls (`0x70a8`) | **Yes** — returned raw enum `0x03`; exact meaning not yet decoded from source |
| 35 | `CMD_LCD_ENABLE` | optional setter (`0x65dc`, `0x65c0`) | **Yes (2026-12-15)** — payload `1`/`0` both acked with echoed value; sent alongside `CMD_BACKLIGHT` during the brightness-fault incident above, exact individual contribution to that fault not isolated |
| 36 | `CMD_GET_POWER_SUPPLY` (per task description; unconfirmed in static docs beyond case index) | opaque calls (`0x64d8`) | **Yes** — returned `0x64` (100 decimal); consistent with a wired keyboard reporting full/100% power, no battery |
| 37 | *(highest case, unnamed in captured enum beyond "more")* | opaque calls (`0x40cc`); callee-produced stack data | **Yes (2026-12-15)** — sent with no payload; the immediate read returned an anomalous frame (marker `0x03`, echo `0x28` — not matching any command sent), and the real-looking `0xF1`-marker echo of this command (echoed byte `0x25`) only showed up on a *later* read (consumed by the next queued `PING`), indicating this command also produces an async/delayed or multi-report response. Flushed clean on retry (see case 29); not independently proven side-effect-free despite the "opaque calls" static label |

All 38 cases' static trace detail — including the per-key actuation matrix (an inferred
eight-group-by-nine-slot, 68-entry request-to-slot map feeding a 72-entry event table), the
RT-enable/sensitivity getters/setters, and the registry-derived case-12 base pointer — lives in
`docs/PROTOCOL.md` §3 and is **not** reproduced here; this table is the risk/live-status index into
it. Per that document's own explicit caution, these classifications are "calculation under the
assumed address model, not reachability on a device or semantic correctness," and "export status:
unresolved" — no firmware-export or arbitrary-read primitive has been demonstrated, but none has
been ruled out either.

### 4.1 The six commands actually sent, with results

All sent on report ID 3 and answered on report ID 4, marker `0xF1`
(`keyboard-live-cmd-ping-version-probe-2026-12-01.txt`,
`keyboard-live-keycal-keylut-profile-probe-2026-12-01.txt`):

- **`CMD_PING` (0):** zero-length reply, marker `0xF1`, echoed command `0x00`.
- **`CMD_VERSION` (20/0x14):** 13-byte ASCII payload `"0.6.2-362dfdd"` — exact match to the
  candidate CDN build tag.
- **`CMD_GET_KEYCAL` (7):** 21-byte payload, a per-key calibration blob (likely float/fixed-point
  actuation calibration fields); not decoded further.
- **`CMD_GET_KEYLUT` (8):** 60-byte payload decoding to a monotonically increasing table of
  little-endian 16-bit values (1, 1122, 1134, 1146, 1158, …) — consistent with an
  analog-sensor-to-distance lookup curve for Hall-effect/rapid-trigger actuation, corroborating the
  ADC-based kscan pipeline documented purely statically elsewhere.
- **`CMD_GET_PROFILE_COUNT` (21/0x15):** 1-byte payload `0x04` — 4 onboard profiles, matching
  Finalmouse's published marketing claim, now device-confirmed rather than just a vendor assertion.
- **`CMD_GET_ACTIVE_PROFILE` (22/0x16):** 8-byte payload, byte 0 = `0x00` (active profile index 0),
  bytes 1–7 = ASCII `"Desktop"`.
- **`CMD_BOOTLOADER` (6):** see §5 below — this is the one command among the six that actually
  changes device mode rather than just reading state.

---

## 5. Bootloader protocol reference

`CMD_BOOTLOADER`'s static path (dispatcher case 6, `docs/BOOTLOADER-ENTRY-TRACE.md`,
`docs/NXP-LPC55-CONTROLLER-CORRELATION.md`) raises the BASEPRI interrupt-priority ceiling, loads
PMC base `0x40020000`, reads register `+0x84` (`AOREG1`), clears bits 16–19, sets them to pattern
`0xA`, writes the result back, then requests a system reset via SCB `AIRCR`. This is a highly
specific, instruction-level match to NXP's **documented LPC55S6x/LPC55S2x errata workaround**
(`PMC->AOREG1 |= (0x0A << 16); NVIC_SystemReset();`) for invoking ROM auto-ISP mode. On
2026-12-01 this was **live-confirmed**: sending `CMD_BOOTLOADER` caused the device to genuinely
disconnect and re-enumerate as a bootloader
(`keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt`).

### 5.1 Bootloader-mode HID framing (standard NXP, report IDs 1–4)

Used for the live GetProperty/Reset exchange, built from the generic NXP framing documented in
`docs/UPDATE-PROTOCOL.md` (deliberately **not** the captured XPanel client's buggy byte/word-count
conflation):

| Report ID | Direction | Role |
|---|---|---|
| 1 | Out | Commands (3-byte mini-header `[reserved=0, lenLo, lenHi]` + payload) |
| 2 | Out | Data |
| 3 | In | Command responses |
| 4 | In | Data responses |

Command payload shape: `[tag, flags, reserved, paramCount, params... (u32 LE each)]`. Response
shape: `[length, tag, paramCount, params... (u32 LE each)]` (observed live as `03 00 0c 00 a7 00
00 02 ...` for a 12-byte GetProperty response).

### 5.2 Generic NXP tags (`docs/UPDATE-PROTOCOL.md` §3, cross-referenced against live use)

| Tag | Name | Status |
|---:|---|---|
| `0x01` | FlashEraseAll | documented only; never sent |
| `0x02` | FlashEraseRegion | documented only; never sent |
| `0x03` | ReadMemory | **live-used** for the full flash backup (§2/§7); `addr(u32 LE), byteCount(u32 LE), memoryID(u32 LE)` |
| `0x04` | WriteMemory | documented only; **never sent, anywhere in this project** |
| `0x07` | GetProperty | **live-used**, see §5.3 |
| `0x0b` | Reset | **live-used** to return to application mode |
| `0xa0` | response tag for Reset / FlashEraseRegion / FlashEraseAll | live-confirmed for Reset |
| `0xa3` | response tag for ReadMemory | live-confirmed |
| `0xa7` | response tag for GetProperty | live-confirmed |

### 5.3 GetProperty IDs and their live-read values on this device

| Property ID | Name | Live value | Status |
|---:|---|---|---|
| `0x01` | CurrentVersion (bootloader version) | `0x00004B03` | live |
| `0x03` | FlashStartAddress | `0x00000000` | live |
| `0x04` | FlashSizeInBytes | `0x00040000` (256 KiB) | live |
| `0x05` | FlashSectorSize | `0x00008000` (32 KiB) | live |
| `0x07` | AvailableCommandsBitmask | `0x00110dcf` | live |
| `0x0b` | MaxPacketSizeBytes | `0x38` (56 bytes) | live |
| `0x0c` | ReservedRegions | `0` (no pairs) | live |
| `0x11` | FlashSecurityState | `0x5AA55AA5` (unsecure) | live |
| `0x10` | (Kinetis system-device-ID register) | not queried | generic documentation only |
| `0x12` | unique ID (potentially sensitive) | not queried | generic documentation only |

A full round trip — `CMD_BOOTLOADER` → `GetProperty(1)` → `Reset` — completed cleanly three
separate times on 2026-12-01, each time followed by a verified re-enumeration back to normal
`CMD_PING`/`CMD_VERSION`-identical application mode
(`keyboard-live-bootloader-entry-getproperty-reset-2026-12-01.txt`,
`keyboard-live-flash-backup-2026-12-01.txt`). **No WriteMemory, FlashEraseRegion, or
FlashEraseAll command has ever been sent to this device.**

---

## 6. Firmware internal architecture (from static analysis)

This section is deliberately compressed; see the cited documents for full detail.

- **Boot/startup.** Reset vector `0xbe8c` → `0xc040` → chain of startup copies, the most important
  of which moves image offset `0x23c3c` (0x1900 bytes) into RAM `0x20000000`, seeding the settings
  registry table, RPC method registry, and several callback pointers used throughout the rest of
  the firmware (`docs/STORAGE.md` §1, `docs/PROTOCOL.md` §4.3, `docs/KEYMAP-PERSISTENCE.md`).
- **RAM layout — candidate-static addresses, with one matching value in captured reports.**
  `0x200075ec` holds the `HID_0` descriptor object (`docs/KNOWN-UNKNOWNS.md` §6). Candidate
  disassembly of function `0x4ad0` derives `0x200094b7` as an event-1 callback receive-buffer
  address. The same 32-bit value appears in captured Ping/Version bytes at absolute report offset
  36, but the match does not establish that the callback buffer supplied those response bytes or
  that the callback ran during the exchange; see the Round 264 audit note. `0x20005574` and
  `0x200059f4` are two adjacent 72-entry × 16-byte kscan scanner-state regions, zero-filled during
  phase-3 initialization (`docs/KNOWN-UNKNOWNS.md` §1). These scanner-state extents and
  initialization remain candidate-static; the response-value match does not independently
  corroborate them.
- **Task/queue architecture.** A cooperative/preemptive scheduler with multiple task
  objects (`0x20005208`, `0x200039c0`, `0x20004e78`, others), queue insertion/wakeup helpers
  (`0x14134`, `0x1d456`, `0x1d7ea`), and at least one still-unidentified consumer task for queue
  object `0x200048c0` (`docs/KNOWN-UNKNOWNS.md` §3). The generic queue-send primitive at `0x13dc4`
  is a FreeRTOS-shaped match (ring-buffer offsets, BASEPRI critical section, return-code shape),
  not Zephyr-shaped; see `docs/FREERTOS-QUEUE-MATCH.md`. None of this task-level machinery has been
  exercised or observed live; it is Ghidra-decompiled control flow only.
- **ADC-based kscan rapid-trigger pipeline.** A DMA chain (fixed source `0x400a0300` = ADC0 base +
  offset, incrementing RAM destination) feeds a 40-entry signed-halfword threshold table at
  `0x04000000 + index*0x50`, which is binary-searched and mapped through an inferred
  eight-group-by-nine-slot (68-entry) key layout to produce key-down/up events. The live
  `CMD_GET_KEYLUT` response (§4.1) — a monotonically increasing 16-bit curve — independently
  corroborates the existence of this analog-distance mapping, though the live data does not confirm
  the specific DMA/threshold-table mechanics (`docs/PROTOCOL.md` §3 "Case 9", `docs/KNOWN-UNKNOWNS.md` §1).
- **Keymap/profile persistence.** The static analysis exposes two distinct persistence paths, but the
  available evidence does not establish whether they are independent: (1) a 16-byte-entry,
  3-partition **settings registry** (IDs 0/1/2) with a `0x558`-byte structured record protected by a
  reflected CRC-32 (`docs/STORAGE.md` §§1–2, `docs/CHECKSUM.md`), and (2) a distinct **file-backed
  key/value path** mounted at `/storage` (littlefs-shaped) for per-profile actuation settings and the
  ZMK-Studio-compatible keymap (layers, bindings, layer names), with dirty-bit tracking and queued
  flush callbacks (`docs/STORAGE.md` §5, `docs/KEYMAP-PERSISTENCE.md`, `docs/GET-KEYMAP-SERIALIZER.md`,
  `docs/STUDIO-KEYMAP-CORRELATION.md`). Neither path's successful execution, atomicity, or power-loss
  durability was demonstrated statically. The live backup's `"Desktop"` profile-name bytes show that
  profile-related data exists beyond the main image but do not identify which path produced it. The
  retained live `CMD_GET_KEYCAL` response's final 20 bytes match ID-2 element 0 at `0x3f004`; this is
  a possible correspondence, not proof of the command's runtime source path or that the two paths are
  unified (`docs/STORAGE.md` and
  `research/source-captures/flash-persistence-structure-verification-2026-12-02.md`).
- **Last-hop flash driver.** Every static write/erase/program call path in the candidate firmware
  eventually resolves to code **outside the 153,296-byte image** — an out-of-image ROM flash API
  table at `0x13001100`, matching NXP AN12949's documented `flashDriver` layout — meaning no static
  analysis of this image can ever fully characterize flash-write behavior (`docs/STORAGE.md` §4).
- **Legacy ZMK/Zephyr build confirmed; MCU↔SOM "commander" protocol and LCD feature set revealed.**
  The flash backup's previously-unexplained 106,288-byte tail is a leftover `.rodata` string table
  from an **older firmware generation, build `0.5.3-5c94586`**, confirmed via literal `zmk_*`
  internal symbol names (`zmk_studio_rpc_notification`, `zmk_keymap_apply_position_state`,
  `zmk_hid_register_mod`, etc.) and Zephyr subsystem log idioms to have been built on real ZMK +
  Zephyr — settling that specific historical question, though it does not establish the same for
  the current `0.6.2` candidate (whose decompiled RTOS primitives are FreeRTOS-shaped instead).
  This also reveals, for the first time with direct evidence: a **separate MCU↔SOM serial
  "commander" protocol** (`commander_parse`, CRC16-checked, distinct from the vendor HID dispatcher
  in `docs/PROTOCOL.md`) to a second controller likely driving the per-key LCD displays — now
  further detailed in `docs/SOM-COMMANDER-PROTOCOL.md` (SLIP framing, the near-complete
  skin/legend/overlay/plugin command vocabulary, the literal `/storage/settings.dat` persistence
  path and its compaction strategy, and a VBUS-threshold-based power-state mechanism); named
  ZMK behaviors for that LCD feature (`skin_previous/next/select`, `legend_toggle`,
  `overlay_previous/next/select`, `plugin_*`); a four-state (`CRITICAL/INADEQUATE/MARGINAL/GOOD`)
  backlight-brightness-discovery algorithm tied to measured power supply; and a separate
  calibration flash partition with its own checksum and two-key-confirmation erase sequence. Full
  evidence in `docs/LEGACY-BUILD-BACKUP-TAIL.md`.

---

## 7. Confirmed facts vs. open unknowns

### Resolved by live evidence and physical inspection (through 2026-12-11)

- **Installed firmware identity.** The first 153,296 bytes of the physical unit's flash are
  SHA-256-identical to the public CDN candidate image (`keyboard-live-flash-backup-2026-12-01.txt`).
- **Exact MCU part and carrier marking.** The package marking confirms `LPC5526JBD100`; the carrier
  silkscreen reads `179311-PCB-REV-05`. See §2.1. Silicon revision and a complete electrical
  schematic/netlist are not established by those markings.
- **Target peripheral availability and candidate register correspondence.** The exact-part NXP
  `LPC5526_DFP` 26.06.00 headers report one LPADC, two DMA controllers and one SCT; they define
  ADC0 FIFO0 at `0x400A0300`. The installed candidate's static scan path also polls ADC0 FCTRL0 at
  `+0xE0`, reads FIFO0 at `+0x300`, sets watermark 2 and enables FIFO0 DMA at `+0x1C`, matching
  exact-part register fields. Its 72-transfer DMA descriptor chain also matches the target's broad
  four-word descriptor shape. DMA request routing and physical sensor mapping remain unresolved;
  this is static register correspondence, not proof of runtime execution or hardware parity. See
  `LPC5526-KSCAN-PERIPHERAL-CORRELATION.md` and the 2026-12-11 source capture.
- **MCU silicon vendor and bootloader identity.** NXP, self-confirmed by the bootloader USB string
  (`NXP SEMICONDUCTOR INC.`); the keyboard enters bootloader mode and returns to application mode.
- **Flash geometry and readable backup.** Live properties report 256 KiB flash and 32 KiB sectors.
  The readable range `[0,0x3f600)` is 259,584 bytes; the final 2,560 bytes remain protected and
  unreadable. A fresh 2026-12-11 read via NXP `blhost` has SHA-256
  `74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81`, identical to the
  independently retained 2026-12-01 backup; local ignored backup:
  `backups/cpro-pro-mcu-flash-backup-2026-12-11.bin`.
- **Flash security/readout state.** `GetProperty(0x11) = 0x5AA55AA5`, NXP's unsecure magic; this does
  not establish debug-port state, write protection or recovery behavior.
- **Report ID 3/4 vendor-channel framing and the `0xF1` response marker** are live-confirmed.

### Still genuinely open

- Exact silicon revision and full board electrical design: sensor outputs, LPADC channels, scan-drive
  pins, key ordering, clock configuration and actual scan timing.
- Debug/boot protection state, independent recovery path, and write/erase command effects. No
  `WriteMemory`, `FlashEraseRegion`, or `FlashEraseAll` command has been sent.
- Candidate firmware's actual runtime execution/reachability and whether all candidate-side
  peripheral details match the exact `LPC5526JBD100` revision.
- ~32 of the 38 normal-mode dispatcher cases remain "opaque calls" with no deeper static trace,
  let alone live confirmation.
- The RPC (`0x10` marker) layer, its 17-method registry, and the ZMK-Studio-compatible keymap
  protocol have never been exercised live at all -- only the `0xF0` normal-mode path was tested.
- The relationship between the two statically distinct settings paths, the live-observed `"Desktop"`
  string, and the GET_KEYCAL/ID-2 byte match remains unresolved; see `docs/STORAGE.md` §5.
- **Read-only flash readback partly characterizes the extra 106,288 bytes beyond the CDN image.**
  The first 153,296 bytes are an exact hash match to the candidate; the remaining readable bytes
  contain non-erased data, including the `profiles/0/name=Desktop` key/value string (key begins at
  `0x3AC07`, value at `0x3AC17`), littlefs/settings-related ASCII records within the statically
  mapped ID-1 range, and the ID-2 record beginning at `0x3F000`. The ID-2 marker and CRC were
  independently recomputed and matched the captured bytes. A fresh Ghidra pass over the readable
  region beyond the candidate found strings/data but no function entry points or instruction units;
  this is not proof the bytes are all non-executable, but it provides no evidence of an additional
  executable module. The region at `0x28000` contains kscan/calibration diagnostics whose role and
  update history remain unresolved. Full hashes, exact offsets, and limits:
  `research/source-captures/flash-persistence-structure-verification-2026-12-02.md` and
  `research/source-captures/ghidra-firmware-tail-inventory-2026-12-02.md`. A retained live
  `CMD_GET_KEYCAL` response (from the 2026-12-01 read-only session) has a 20-byte suffix matching
  exactly the first ID-2 element at `0x3f004`. The complete request frame is not retained; the
  leading `0x01`, index semantics, and runtime source path remain unresolved. Details and byte
  comparison: `research/source-captures/flash-persistence-structure-verification-2026-12-02.md`
  and `docs/STORAGE.md` §2.

---

## 8. Safety / update-readiness status

`docs/UPDATE-READINESS.md` defines nine gates, of which **gates 1–8 are pre-write gates** (all must
close before any physical write is considered) and **gate 9 is a post-write acceptance gate**
(evaluated only after an operation, not a precondition for starting one). Current status:

| Gate | Description | Status (updated 2026-12-11) |
|---:|---|---|
| 1 | Exact target & compatibility identification | **Part number confirmed; compatibility still open.** Physical marking identifies `LPC5526JBD100`, live bootloader identity/version and flash geometry are recorded, and the exact-part SDK supports the candidate's ADC0 FIFO address. Silicon revision, complete board/net mapping, boot ROM/configuration details and full candidate-to-board compatibility remain unestablished. |
| 2 | Artifact trust & policy (signing, anti-rollback) | **Fully open.** Not addressed by anything in this session. |
| 3 | Known-good recovery baseline | **Substantially advanced, not fully closed.** A hash-verified backup covers 259,584/262,144 flash bytes; the final 2,560 bytes are chip-protected and excluded by design, not by choice. |
| 4 | Protection & operation effects | **Partially informed.** Flash security/readout state is now known (unsecure); debug/boot protection state and all write-class command behavior remain entirely unknown. |
| 5 | Protocol/implementation validation | **Fully open.** The captured XPanel client's framing bugs (byte/word-count conflation, oversized packets vs. generic NXP limits) remain uncharacterized against the real device; the live session deliberately used hand-built, standards-correct framing instead of the buggy client logic. |
| 6 | Write/atomicity/failure model | **Fully open.** |
| 7 | Independent restore/recovery path | **Fully open.** A version query or read is explicitly not recovery validation. |
| 8 | Explicit later authorization & bounded runbook | **Fully open.** This document grants no such authorization. |
| 9 | Post-write evidence | **Not applicable yet** — no write has occurred. |

**Stated plainly: no WriteMemory, FlashEraseRegion, or FlashEraseAll command has ever been sent to
this device, at any point in this project.** Every live action taken on 2026-12-01 was read-only
(enumeration, GetProperty, ReadMemory) with the single exception of `CMD_BOOTLOADER`/`Reset`, which
are mode-transition commands, not data-modifying commands — and both were followed by verified,
clean, byte-for-byte-identical returns to normal operation. All six normal-mode commands sent live
were GET-only, independently flagged in the pre-existing static dispatcher analysis as the
lowest-risk entries in the entire 38-case table before any of them were sent.

---

## 9. 2026-12-02 firmware-tail analysis

A fresh isolated Ghidra 12.1.4 raw-binary analysis imported the 153,296-byte candidate at base
`0x00000000` using `ARM:LE:32:Cortex`, then ran automatic analysis with `TMode=1` set globally.
The tool reported successful analysis in 13 seconds. A targeted inventory of `0x1e000..0x25690`
found **0 defined functions**, **116 instruction units (232 bytes)**, and **576 defined data items,
including 188 strings**. The sparse instruction islands are interspersed with strings/data; they
are not a verified additional code region. Some strings are referenced from recognized functions
below `0x1e000`, and the tail contains command/help strings, calibration and ADC diagnostics,
devicetree labels, and the build version. These strings support feature hypotheses, not runtime
behavior claims. Global Thumb mode and auto-analysis do not establish a complete code/data map.

This pass did not add named functions and does not change the reproducible `tools/progress.py`
count (**34/868**). Full method, scope, caveats, and follow-up leads: `research/source-captures/ghidra-firmware-tail-inventory-2026-12-02.md`. No device command or write was performed for this analysis.