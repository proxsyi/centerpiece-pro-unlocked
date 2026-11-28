# Candidate command 6: reset path and unresolved bootloader transition

**Status:** offline static analysis of a hash-pinned candidate image and captured host-client sources. No unit-specific firmware readback, live command, reset, recovery, or update was performed.

## Evidence identity and assumptions

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Address model: raw image linked at base `0`; Thumb instructions. This remains a static-analysis assumption, not a measured memory map.
- Captured host node: `36.CKG0EQKT.js.reference`, 41,438 bytes, SHA-256 `97d97c1839265478bbfe308a9c5817ea3d39b5768550451338f02b7023c08770`.
- Captured enum chunk: `Czy_Db5i.js.reference`, 13,543 bytes, SHA-256 `7bb8a66eade1fbc31eb8a98dc19e877b6c36ca4f07a581770b9a941598b6b0b0`.
- Host excerpts are captured-client behavior, not proof of physical wire behavior or command acceptance. Candidate findings do not independently authenticate or identify the firmware installed on a particular unit.

## Host-side update-start call

In the enum chunk, byte range `[3134,3150)` contains `CMD_BOOTLOADER=6`.

In the captured node, `async function kt()` occupies `[34546,34656)`. Its source calls `Gr(s(), dt.CMD_BOOTLOADER, new Uint8Array(0), zr)` when the device expression `s()` is truthy; otherwise it reports “Device not connected.” Thus the captured source constructs a command-6 request with an empty payload.

`function Be()` occupies `[37330,37420)`. If `u(g)` is truthy, it calls `De()` directly. Otherwise it calls `kt()` **without awaiting it**, then schedules `De()` with `setTimeout(..., 500)`. This establishes only the captured client’s call/timer ordering. It does not establish that the transport send settled, the keyboard received the request, or the keyboard entered a bootloader.

## Candidate normal-mode dispatch to command 6

The candidate dispatcher at `0x4380` uses `TBH [pc, r0, lsl #1]`; the table starts at `0x4384`. The entry for command index 6 is the halfword `0x006a` at `0x4390`, which resolves to `0x4384 + 2*0x006a = 0x4458`. This matches the candidate decompiler's case-6 mapping.

Raw Thumb instructions at `0x4458–0x4476` load `r0 = 6`, call `0x15c5c` with `r1 = r2 = 0`, load `r0 = 1000`, call `0x15c58` with `r1 = 0`, restore the dispatcher frame, and branch to `0x57b4`. The pseudocode labels these callees as response-envelope construction and delay helpers; their calls are not proof of a delivered response or a precise elapsed delay.

## Candidate pre-reset path

At `0x57b4`, raw instructions:

1. Set the BASEPRI ceiling using `0x20`, execute `CPSID i`, and call `0x69b4` with `r0 = 0`.
2. Call `0x148b0` with `r0 = 1000`, `r1 = 0`.
3. Load base `0x40020000` from the literal at `0x5800`, then read and write address `0x40020084`. The write is a read-modify-write: `(old & 0xfff0ffff) | 0x000a0000`—clear bits 16–19 and set the `0xA` pattern there. The peripheral/register meaning is **unidentified**.
4. Increment a software counter and, once it is greater than `0x63` (99), call `0x576c`. The instructions provide an iteration threshold, not a wall-clock duration.

The helper calls at `0x69b4` and `0x148b0` and the target-specific register's semantics remain outside what this trace establishes.

## Terminal action: system-reset request

At `0x576c`, the candidate loads `0xe000ed00` and `0x05fa0004` from literals, reads from `0xe000ed0c`, masks the old value with `0x700`, ORs that with `0x05fa0004`, and writes the result back to `0xe000ed0c`. It then executes a data-synchronization barrier and loops at `0x5782`.

CMSIS identifies SCB `AIRCR` at offset `0x00C` from the System Control Block base.[1] CMSIS describes `NVIC_SystemReset` as requesting system reset by setting `SYSRESETREQ` in `AIRCR`.[2] The candidate instruction sequence therefore **requests a system reset**; it does not, by itself, prove that reset completed or identify what executes afterward.

## Conclusion and evidence boundary

The captured client calls its enum value 6 `CMD_BOOTLOADER` and sends it with a zero-length payload. The candidate's command-6 route performs a target-specific write at `0x40020084`, then requests a core/system reset through AIRCR. That is consistent with a reset-mediated bootloader-entry design, but the transition to a bootloader is **not established** from these artifacts alone.

The exact MCU remains unknown. A conditional LPC55S6x comparison places this address inside the AHB-to-APB bridge-1 window, but does not identify register `0x40020084`; the cited NXP boot-source guidance also does not link this candidate write to PIO0_5 or CMPA. See `docs/MCU-FAMILY-IDENTIFICATION-LEAD.md` for the bounded cross-check. The meaning and reset/persistence behavior of bits 16–19, plus the actual post-reset destination, remain unresolved. Until then, do not label the candidate path a proven bootloader jump, and do not send command 6 to the physical keyboard. No flash, recovery, or custom update has been attempted.

## Reproduction notes

- Candidate input hash: above; assumed base `0`; Thumb mode.
- The raw candidate bytes were placed in an ELF32 little-endian ARM executable section using an `.incbin` wrapper, then disassembled with Apple LLVM `llvm-objdump` 21.0.0, `--triple=thumbv7m-none-eabi`, and bounded ranges around `0x4370`, `0x4458`, `0x57b4`, and `0x576c`.
- The dispatch-table target calculation and the write address were independently recomputed from the listed values. Ghidra 12.1.4 pseudocode is used as a cross-reference, not a substitute for the bounded instruction trace.
- No firmware, upstream bundle, or hardware was executed or contacted.

## Sources

[1] https://arm-software.github.io/CMSIS_6/v6.0.0/Core/structSCB__Type.html — CMSIS 6.0.0 SCB_Type
[2] https://arm-software.github.io/CMSIS_6/v6.0.0/Core/group__NVIC__gr.html — CMSIS 6.0.0 NVIC System Reset
