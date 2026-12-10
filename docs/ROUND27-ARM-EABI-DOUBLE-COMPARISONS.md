# Round 27 — ARM EABI double-comparison helpers

## Result

Renamed four existing Ghidra entries and added one manually reconstructed function boundary in `src/module_00000000_00001fff.c`:

| Firmware address | Symbol | Bytes | Direct BL call sites |
|---|---|---:|---|
| 0x0978 | __aeabi_dcmpeq | 18 | 0x10ce |
| 0x098c | __aeabi_dcmplt | 18 | 0x1150, 0x115e |
| 0x09a0 | __aeabi_dcmple | 18 | 0x1014, 0x1038 |
| 0x09b4 | __aeabi_dcmpge | 18 |  |
| 0x09c8 | __aeabi_dcmpgt | 18 | 0xf8c, 0xff6 |

## Evidence

- Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Comparison baseline: `/Users/cashm/.hermes/cache/scratch/zmk-work/build-flash/zephyr/zephyr.elf`, SHA-256 `cd568c9841646edf4eac8b1210d9544610a8e178265728608c888070f2da6460`. Its local Zephyr checkout was at `c13d467369c26026c75e5070e0e1c63fb94c0047`; linked toolchain reports `arm-none-eabi-gcc (GCC) 16.2.0`. This is a comparison build, not a pinned firmware provenance claim.
- For each listed symbol, the complete 18-byte function body at the firmware address is byte-identical to the same-address, same-size symbol in the comparison ELF. Its symbol table identifies each of the five names shown above.
- Raw Thumb disassembly confirms the wrapper control flow: the equality, less-than and less-or-equal wrappers call the shared compare helper at `0x968`; the greater-than and greater-or-equal wrappers call the operand-reversing helper at `0x958`. Their condition-setting instructions materialize a 0/1 result in `r0` consistent with the ELF symbol names.
- All seven discovered direct BL call sites were inspected in raw Thumb. Each sets the four argument words in `r0`–`r3` before the call: `0x10ce`; `0x1150`, `0x115e`; `0x1014`, `0x1038`; and `0x0f8c`, `0x0ff6`. Ghidra's decompiled wrapper prototypes omit these register arguments; they remain in decompiler style rather than asserting a high-level C prototype.
- `0x000009b4` was a complete 18-byte Thumb routine omitted from the 916-row Ghidra manifest. It has the standard wrapper prologue, calls `0x958`, returns through the condition-code result, and matches the comparison ELF's `__aeabi_dcmpge` symbol exactly. No direct branch/BL target or literal 32-bit pointer to `0x9b4`/Thumb address `0x9b5` was found in the image; it may be an unreferenced linked helper. The source block is explicitly labeled as a raw Thumb reconstruction.

## Limits and validation boundary

The comparison ELF's Zephyr checkout and GCC runtime are a local baseline, not proof of the firmware's exact Zephyr, compiler, or libgcc revision. Exact byte equality plus the same-address symbol table, raw function boundaries/conditions, and caller ABI supports these names, but no upstream firmware revision is inferred. The shared helper at `0x968` remains unnamed because the comparison ELF exposes multiple symbol aliases there; no unique symbol attribution was made. Analysis was static/offline: no device access, build, flash, reset, commit, or push occurred.
