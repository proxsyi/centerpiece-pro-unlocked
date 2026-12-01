# Hardware Specifications

Dedicated spec sheet for the Finalmouse Centerpiece Pro keyboard MCU. Full
narrative, protocol detail, and citations live in
[`docs/HARDWARE-SOFTWARE-MAP.md`](docs/HARDWARE-SOFTWARE-MAP.md) — this file
is the quick-reference table.

| Field | Value | Confirmed how |
|---|---|---|
| Product | Finalmouse Centerpiece Pro, keyboard MCU | — |
| USB VID | `0x361D` | Live, descriptor read |
| USB PID (application mode) | `0x0200` | Live |
| USB PID (bootloader mode) | `0x0201` | Live, by actually entering it |
| Sibling device PID (same enclosure) | `0x0202` ("Centerpiece-Pro-GPU") | Live |
| bcdDevice | `0x0305` | Live; matches candidate firmware image bytes exactly |
| USB device class | `0xEF`/2/1 (Miscellaneous composite, IAD) | Live |
| bMaxPacketSize0 | 64 | Live |
| USB strings (app mode) | Vendor "Finalmouse", Product "Centerpiece-Pro-MCU" | Live |
| Serial number | `7F8689969E752ABE` | Live |
| Bootloader USB manufacturer string | "NXP SEMICONDUCTOR INC." | Live |
| MCU vendor/family | NXP, LPC55-family | Static register-address match + live USB string |
| Exact MCU part number / silicon rev | **Unknown** | — |
| Bootloader version (raw) | `0x00004B03` | Live `GetProperty(1)` |
| Flash start address | `0x00000000` | Live `GetProperty(3)` |
| Flash size (declared) | `0x00040000` = 262,144 bytes (256 KiB) | Live `GetProperty(4)` |
| Flash sector size | `0x00008000` = 32,768 bytes (32 KiB) | Live `GetProperty(5)` |
| Flash readable range (confirmed) | `[0x00000000, 0x0003f600)` = 259,584 bytes | Live, 512-byte boundary probe |
| Protected flash region | `[0x0003f600, 0x00040000)`, 2,560 bytes — likely CMPA/CFPA factory config | Live; consistent non-success status, not a crash |
| Flash security state | `0x5AA55AA5` — NXP "unsecure" magic; readout protection OFF | Live `GetProperty(0x11)` |
| Available commands bitmask | `0x00110dcf` | Live `GetProperty(7)` |
| Max packet size (bootloader data channel) | `0x38` = 56 bytes | Live `GetProperty(0x0b)` |
| Installed firmware build | `0.6.2-362dfdd` | Live `CMD_VERSION` self-report |
| Firmware hash match | SHA-256 `9f36ad17ed9013...896b43` — exact match to public candidate CDN image for the first 153,296 bytes | Live flash backup + hash comparison |
| Likely firmware base | Zephyr RTOS + ZMK (`cp-pro-zmk_...` build tag) | Inferred from build tag; unconfirmed |
| Image format | NXP AN13183 LPC55(S)1x/LPC551x type-0 image header | Static header-field match |

## USB/HID report map

| Report ID | Usage page | Direction | Role |
|---|---|---|---|
| 1 | Generic Desktop / Keyboard | In | Standard boot-protocol keyboard report |
| 2 | Consumer | In | Standard consumer-control report |
| 3 | Vendor (`0xFF00`) | Out | Vendor command channel |
| 4 | Vendor (`0xFF00`) | In | Vendor command response (marker `0xF1`) |
| 5 | Vendor (`0xFF00`) | Out | Vendor data channel |
| 6 | Vendor (`0xFF00`) | In | Vendor data response |

## Board revision, debug protection, exact silicon ID

Not established. See
[`docs/KNOWN-UNKNOWNS.md`](docs/KNOWN-UNKNOWNS.md) for the full list of open
questions and [`docs/UPDATE-READINESS.md`](docs/UPDATE-READINESS.md) for the
safety-gate framework these unknowns block.
