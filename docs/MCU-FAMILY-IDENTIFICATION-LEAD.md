# MCU Family Identification Lead: NXP LPC55 ROM Bootloader

**Recorded:** 2026-11-27 (EST)  
**Scope:** offline source and documentation comparison only. No bootloader entry, device enumeration, report, reset, update, or firmware execution was attempted.

## Evidence

- The pinned captured XPanel route (`36.CKG0EQKT.js.reference`, SHA-256 `97d97c1839265478bbfe308a9c5817ea3d39b5768550451338f02b7023c08770`) recognizes bootloader chooser candidates `0x361d:0x0201` and `0x1fc9:0x0021`. This is a static host-client filter, not evidence that this keyboard entered or enumerated in either mode.
- An NXP TechSupport response on the LPC55 bootloader forum identifies `VID 0x1FC9 / PID 0x0021` as the default USB identifiers for the ROM-based LPC55-series bootloader and says the VID/PID/strings can be customized through CMPA flash configuration.
- NXP's AN13183 describes LPC55(S)1x ROM ISP firmware update over USB HID and lists entry through the ISP pin, a ROM `runBootloader()` call, or a CRC-failure path for applicable configurations. The app note demonstrates a development-board workflow; it does not identify this keyboard's MCU or establish a safe procedure for it.
- A local byte-string scan of the public MCU update candidate (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`) found no literal `LPC55`, `LPC55S`, `CMPA`, `NXP`, `1FC9`, or `0021` strings. Its first little-endian words are `0x2000e858` (initial stack value) and `0x0000be8d` (reset vector). These generic ARM-shaped values do not identify an exact part; absence of family-name strings does not disprove the LPC55 hypothesis.

## Assessment

**Inference, not identification:** XPanel's recognition of `0x1fc9:0x0021` is consistent with support for an LPC55-family ROM bootloader. It makes LPC55 a useful family-level hypothesis for offline analysis, but it does **not** establish that this keyboard's MCU is LPC55, that its bootloader uses the default IDs, or that the client would actually reach that branch on this unit. The ID can be customized, and the current capture is client code rather than a device observation.

The exact MCU/silicon revision, board revision, ROM configuration, security/protection state, flash geometry, and unit-specific memory map remain unknown. The update candidate is not a unit-specific readback; the user identifies it as the installed image, but that has not been independently verified.

## Consequence for further work

Treat LPC55 as a **research lead only**. Do not infer memory layout, signing policy, readback coverage, or recovery safety from the family match. The specific NXP app note's erase/write commands are destructive and are intentionally not reproduced as an operation plan. No bootloader entry, unlock, erase, or write is authorized by this analysis.

## References

- NXP TechSupport, “Custom VID/PID in MCU bootloader? (LPC55xx),” NXP Community (2022): https://community.nxp.com/t5/LPC-Microcontrollers/Custom-VID-PID-in-MCU-bootloader-LPC55xx/m-p/1399727
- NXP AN13183, “Use blhost to Update LPC55(S)1x Firmware through HighSpeed USB Port” (2021): https://www.nxp.com/docs/en/application-note/AN13183.pdf
- XPanel route source: `Cpro-xpanel-source-reference-QUARANTINE/capture/_app/immutable/nodes/36.CKG0EQKT.js.reference` (local quarantined capture; see source pin above).
