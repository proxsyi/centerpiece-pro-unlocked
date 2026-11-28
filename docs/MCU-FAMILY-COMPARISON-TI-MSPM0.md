# Candidate firmware MMIO fingerprint: TI MSPM0G lead

**Status:** offline static comparison only. The keyboard has not been queried, reset, recovered, or updated. The public candidate is the user's asserted installed image, but no unit-specific readback confirms that assertion.

## Evidence identity and method

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Assumed address model: raw image linked at 0, Thumb mode, as in prior static reports.
- An offline Thumb-16-bit `LDR (literal)` sweep found candidate references to several addresses that coincide with TI MSPM0G3529-Q1 peripheral bases. This is a lead, not a full instruction/data classification or an MCU identification. Representative sites were then checked with bounded Thumb disassembly.

## Candidate-to-datasheet matches

| Candidate address | Candidate-side static evidence | TI MSPM0G3529-Q1 Table 8-6 entry |
|---|---|---|
| `0x40082000` | Literal loaded at `0x31ee`; instructions at `0x31f2–0x31fa` read `+0x20`, set bit 1, and write it back. | `WWDT1`, base `0x40082000`.[1] |
| `0x40084000` | Literal loaded at `0x10b20` and stored as a peripheral pointer in a runtime object; subsequent code uses that pointer for register accesses. | `TIMG0`, base `0x40084000`.[1] |
| `0x40094000` | Literal loaded at `0x10abc` and stored as a hardware pointer in the candidate's initialization path. | `RTC_B`, base `0x40094000`.[1] |
| `0x400A0000` | Literal loaded at `0x1fa6`; the routine reads from base `+0xe0` and `+0x300` in its polling/configuration path. | `GPIOA`, base `0x400A0000`.[1] |
| `0x40100000` | Literal loaded at `0x10ab2` and stored into an object field at `+0x2d0`; this step does not resolve that field's later use. | `UART1`, base `0x40100000`.[1] |

The candidate's first vector word is `0x2000e858`, which falls within the TI G3529-Q1 SRAM Bank 0 range `0x20000000–0x2000FFFF`; the 153,296-byte candidate image is also smaller than one 256-KiB flash bank in that datasheet. Both are size/address compatibility checks only, not proof of device identity or installed-image readback.[1]

The repeated exact base-address coincidences, together with the compatible vector address, make the MSPM0G352x peripheral map a **stronger family-level research lead** than the LPC55S6x comparison.[1] This is a static cross-artifact inference; it does not prove the target silicon is TI, establish that the candidate is installed, or identify a particular MSPM0 variant.

## Conflicting / unresolved evidence

- Candidate command 6 accesses `0x40020084` (the path is mapped in `docs/BOOTLOADER-ENTRY-TRACE.md`). The reviewed MSPM0G3529-Q1 Table 8-6 does not list a block based at `0x40020000`; it therefore gives no register meaning for `0x40020084`. This is not proof the access faults, but it prevents using this datasheet to explain the command-6 write.[1]
- The candidate has separate literal loads of `0x40034000` at `0xdeb8` and `0xf510`; the corresponding code accesses offsets including `0xfe0`, `0xfe8`, and `0x80`. The reviewed table instead lists VREF at `0x40030000` with size `0x2000` and does not list a peripheral at `0x40034000`. This mismatch weakens an exact MSPM0G3529-Q1 identification. It may indicate another device/variant, a different address interpretation, or a candidate-analysis issue; this trace does not decide among them.[1]
- The candidate includes other peripheral-like literals not explained by this datasheet comparison. No single-base or partial address-map match should be treated as proof of the chip.

## Another exact-address lookalike: ADuCM355

The ADuCM355 hardware manual assigns `0x40020084` to `GP2OEN`; the documented output-enable field is bits `[15:0]`.[2] Candidate command 6 instead clears bits 16–19 and sets the pattern `0xA0000` at that address. If this were the ADuCM355 register, that operation would not modify the documented OEN field, so the address coincidence does not explain the candidate's behavior as a GPIO/bootloader action.[2]

The broader candidate is also incompatible with the documented ADuCM355 map under the current raw-image-at-zero assumption: the manual's digital-die range ends at `0x40044FFF`, while candidate routines use peripheral-like bases `0x40082000`, `0x40084000`, `0x40094000`, `0x400A0000`, and `0x40100000`; the ADuCM355 has 128-KiB flash and a 32-KiB SRAM window at `0x20000000–0x20007FFF`, while the candidate is 153,296 bytes and its initial stack value is `0x2000E858`.[2][3] These conflicts make ADuCM355 a poor whole-image fit despite the exact register address. This demonstrates why a register-address match alone cannot identify the keyboard MCU.

## What this means for update research

The command-6 register remains unidentified even under the new TI-family lead. Do **not** assume a TI ROM bootloader, MSPM0 boot configuration, or a safe entry/recovery method from these matches. The LPC55 normal-mode/ROM-bootloader hypothesis is now less supported by the candidate's register map, but the MCU remains unknown. No updater should be sent until exact silicon, the command-6 register semantics, reset destination, bootloader protocol, image requirements, protection state, and recoverability are established.

## Reproduction and source

- Bounded candidate Thumb output is preserved in `research/source-captures/candidate-mmio-thumb-disassembly-2026-11-28.txt`; the capture records the candidate hash, Xcode disassembler invocation, and the code ranges around each cited site. It is reproducible by creating an `.incbin` wrapper for the pinned raw image and running `xcrun llvm-objdump --triple=thumbv7m-none-eabi` over those ranges.
- TI reference text is preserved at `research/source-captures/ti-mspm0g3529-q1-peripheral-map-2026-11-28.txt` and includes Table 8-6 plus its continuation.
- Candidate disassembly establishes candidate-side code only; the TI datasheet establishes the comparison map only. Neither is unit-specific readback or live device evidence.

## Sources

[1] https://www.ti.com/lit/ds/symlink/mspm0g3529-q1.pdf — TI MSPM0G352x-Q1 datasheet, Rev. B (SLASF02B)
[2] https://www.analog.com/media/en/technical-documentation/user-guides/ug-1262.pdf — Analog Devices UG-1262 Rev. C: ADuCM355 Hardware Reference Manual
[3] https://www.analog.com/en/products/aducm355.html — Analog Devices ADuCM355 product page
