# Round 206 — candidate LPADC record startup templates

**Evidence class:** candidate-static raw-image and exact-part SDK correlation. This is not a live SRAM capture, a full writer census, or hardware parity evidence.

## Image identity and reset-copy path

All offsets below refer to candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The reset vector word at image offset `0x4` is `0x0000be8d` (Thumb-tagged address for `0xbe8c`). Candidate reset code at `0xbe8c` calls startup at `0xc040`. Startup calls `zero_ram_region` at `0x13a3c` (`0xc082`) and `z_data_copy` at `0x149d8` (`0xc086`). The bounded copy routine loads source `0x00023c3c`, destination start `0x20000000`, and destination end `0x20001900`, then calls thunk `0x1d252`, which branches to `copy_bytes` at `0x1de88`. The helper copies bytes until the requested length is exhausted. Thus, **if this candidate reset/startup path executes**, the first `0x1900` bytes of initialized data are copied from image `[0x23c3c,0x2553c)` into SRAM `[0x20000000,0x20001900)`.

The audited test `tests/test_lpadc_record_initial_values_round206.py` pins the image hash, reset/startup calls, copy literals and helper path, manifest entries, the four source byte ranges, and the exact-part SDK command-config field order.

## Initial 36-byte templates

Each record is nine little-endian 32-bit words with stride `0x24` bytes. The table shows the destination SRAM address, corresponding source image offset, and words copied from that image offset:

| SRAM record | Image source | Words copied (hex, little-endian values) | Word at `+4` |
|---|---:|---|---:|
| `0x20000990` | `0x245cc` | `00000003, 00000000, 00000002, 00000001, 00000001, 00000000, 00000000, 00000000, 00000000` | `0` |
| `0x200009b4` | `0x245f0` | `00000000, 00000002, 00000003, 00000000, 00000000, 00000000, 00000000, 00000000, 00000000` | `2` |
| `0x200009d8` | `0x24614` | `00000003, 00000003, 00000000, 00000001, 00000001, 00000000, 00000000, 00000000, 00000000` | `3` |
| `0x200009fc` | `0x24638` | `00000003, 00000000, 00000000, 00000001, 00000004, 00000000, 00000000, 00000000, 00000000` | `0` |

The exact-part `lpadc_conv_command_config_t` layout in the vendored LPC5526 SDK places `channelNumber` immediately after `sampleChannelMode`, at byte offset `+4`; the candidate setter at `0x1a8ce` reads a word at that record offset. This identifies the field's software/API role in the template, **not** a physical ADC pin, sensor, or key mapping. Command-slot IDs and record values must not be converted into board pins without independent evidence.

The test also sweeps the entire pinned image for the four exact little-endian pointer words and pins their occurrences at `0x2068`/`0x2450`/`0x24f4`/`0x331c`, `0x206c`/`0x2454`/`0x24f8`, `0x2070`/`0x2458`/`0x24fc`, and `0x2444`/`0x2fd0`, respectively. This is an exact-literal occurrence census only; it does not find computed pointers, prove each occurrence is code, or establish a complete writer set.

## Limits and next work

These are reset-copy template bytes only. They do not prove the reset path ran on the physical unit, that the values survive to an LPADC configuration call, what later direct or computed writers modify the records, or what values are present at runtime. The complete writer census, live record contents, LPADC physical input mapping, and runtime setup path remain open. Do not use these templates as authorization or justification to configure or write hardware.

Related evidence: Round 204 command-record selectors, Round 205 additional consumers, and `docs/LPC5526-KSCAN-PERIPHERAL-CORRELATION.md`. No device was accessed, reset, written, erased, or flashed for this round.