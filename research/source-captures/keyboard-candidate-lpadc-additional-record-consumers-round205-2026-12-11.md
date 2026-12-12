# Additional LPADC record consumers — Round 205

Date: 2026-12-11

## Evidence boundary

Candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, pinned to SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Raw ranges below are manual/manifest bounds, not proof of runtime invocation. No physical channel values, record producers, board pins, or parity are inferred. No device operation occurred.

## Additional consumers of the command records

### Sample reader at `0x2ee4`

The code span `[0x2ee4,0x2fcc)` is 232 bytes; SHA-256 `87e61b316e03f7b16ff397ad9dc9cdc339b90ad2e3be82ef9fd0daeb23d7ed5a`.

- At `0x2f04`, a literal load resolves to `0x400a0000` (literal word at `0x2fcc`). The code sets `r1=1` at `0x2f06` and moves the base into `r0` at `0x2f08`.
- At `0x2f0a`, `r2` is loaded from the literal at `0x2fd0`, whose little-endian word is `0x200009fc`.
- `0x2f0c` calls `LPADC_SetConvCommandConfig` at `0x1a8ce`.
- A separate containing routine at `0x2fdc` has a direct call to `0x2ee4` at `0x2ffc`, after conditional checks. This is candidate-static caller evidence only.

This adds a direct consumer of record `0x200009fc` beyond the non-`param_2 == 9` branch already characterized in `0x2368`. It does not establish the record contents or the runtime path's mode/physical purpose.

### Scanner setup at `0x32a8`

The code span `[0x32a8,0x3318)` is 112 bytes; SHA-256 `512fb062cea5d8363ed712d54abd1c45f5810cb7ec91611b1e312f0357f8f10e`.

- `0x32aa` loads `r4` from literal address `0x3318`; the word is `0x400a0000`.
- `0x32ac` loads `r5` from literal address `0x331c`; the word is `0x20000990`.
- The call at `0x32b4` uses command slot 1 and `r5` as the config pointer.
- `0x32ba` computes `r5+36`; the call at `0x32c0` uses slot 2 and that pointer.
- `0x32c4` computes `r5+72`; the call at `0x32cc` uses slot 3 and that pointer.
- The final transfer at `0x3314` is a tail branch to `0x15e2c`; this remains distinct from evidence about the command-record values.

The same values match the three record pointers independently observed at `0x1fa4` and `0x245c`: base `0x20000990`, then offsets 36 and 72. This records pointer arithmetic only, not structure size or record-field values.

The raw caller `kscan_adc_init` at `0xeb14` calls `0x32a8` at `0xeb28` only on its zero-state-byte branch, after a call to `0x31e0`. This bounded branch/call evidence does not prove reset-time or live-device execution.

## Tests and limits

`tests/test_lpadc_additional_record_consumers_round205.py` pins the candidate image hash, exact call-site instructions, literal-pool words, pointer offsets, source representation, and the two direct caller transfers. These are static candidate byte/source checks; they do not execute reconstructed C or target firmware.

The LPADC setter at `0x1a8ce` reads a word at config offset `+4`, matching the exact-part LPC5526 SDK `channelNumber` field offset. The actual SRAM values and every direct/computed writer to these records' fields remain under audit. Do not map command slots, these pointer offsets, or SDK examples onto physical sensor pins. No hardware access/reset/write/erase/flash/parity test; no commit or push.
