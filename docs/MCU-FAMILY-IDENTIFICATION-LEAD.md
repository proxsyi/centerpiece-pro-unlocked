# MCU Family Identification Lead: NXP LPC55 ROM Bootloader

**Status update (2026-11-28):** Candidate-side MMIO analysis found several literal addresses matching the TI MSPM0G352x-Q1 peripheral map. An exact `0x40020084` lookalike in ADuCM355 is contradicted by its OEN field width, memory map, and candidate geometry. The TI comparison also has unexplained addresses, so neither family is identified; see `docs/MCU-FAMILY-COMPARISON-TI-MSPM0.md`.

**Recorded:** 2026-11-27 (EST)  
**Scope:** offline source and documentation comparison only. No bootloader entry, device enumeration, report, reset, update, or firmware execution was attempted.

## Evidence

- The pinned captured XPanel route (`36.CKG0EQKT.js.reference`, SHA-256 `97d97c1839265478bbfe308a9c5817ea3d39b5768550451338f02b7023c08770`) recognizes bootloader chooser candidates `0x361d:0x0201` and `0x1fc9:0x0021`. This is a static host-client filter, not evidence that this keyboard entered or enumerated in either mode.
- An NXP TechSupport response on the LPC55 bootloader forum identifies `VID 0x1FC9 / PID 0x0021` as the default USB identifiers for the ROM-based LPC55-series bootloader and says the VID/PID/strings can be customized through CMPA flash configuration.
- NXP's AN13183 describes LPC55(S)1x ROM ISP firmware update over USB HID and lists entry through the ISP pin, a ROM `runBootloader()` call, or a CRC-failure path for applicable configurations. The app note demonstrates a development-board workflow; it does not identify this keyboard's MCU or establish a safe procedure for it.
- A local byte-string scan of the public MCU update candidate (153,296 bytes; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`) found no literal `LPC55`, `LPC55S`, `CMPA`, `NXP`, `1FC9`, or `0021` strings. Its first little-endian words are `0x2000e858` (initial stack value) and `0x0000be8d` (reset vector). These generic ARM-shaped values do not identify an exact part; absence of family-name strings does not disprove the LPC55 hypothesis.
- **Conditional LPC55S6x address-map comparison:** NXP places `0x4002 0000`–`0x4003 FFFF` in the AHB-to-APB bridge-1 aperture. Its listed bridge-1 peripheral bases include `0x4002 3000`, `0x4002 8000`, `0x4002 9000`, and others, but not `0x4002 0000`; the reviewed table assigns no peripheral function to `0x40020084`. Therefore the candidate write has **no identified LPC55S6x register meaning** in this map. The table's omission does not prove the access faults or that the chip is not LPC55; it weakens this specific family match and must not be used to identify the register.[1]
- **Boot-source comparison, conditional on LPC55:** NXP's AN13033 states boot-source selection depends on CMPA bits, the ISP pin, and image-header type; it identifies PIO0_5 at reset as the relevant pin for LPC55S6x-family devices, with LOW selecting ISP boot. The candidate's write to `0x40020084` has not been linked to PIO0_5, CMPA, or the image header, so the reset trace does not establish standard LPC55 ISP entry.[2]

## Assessment

**Inference, not identification:** XPanel's recognition of `0x1fc9:0x0021` is consistent with support for an LPC55-family ROM bootloader. It makes LPC55 a useful family-level hypothesis for offline analysis, but it does **not** establish that this keyboard's MCU is LPC55, that its bootloader uses the default IDs, or that the client would actually reach that branch on this unit. The ID can be customized, and the current capture is client code rather than a device observation.

The candidate's `0x40020084` address falls inside the LPC55S6x bridge-1 aperture but has no identified register function in the reviewed map; this weakens the specific LPC55S6x hypothesis, without disproving the broader LPC55-family lead or identifying an alternative MCU.[1] NXP's documented LPC55S6x boot-source mechanism depends on CMPA, ISP-pin state, and image-header type; no current evidence links the candidate write to those inputs or to that MCU family.[2] Therefore LPC55 remains only a research lead; the exact MCU/silicon revision, board revision, ROM configuration, security/protection state, flash geometry, and unit-specific memory map remain unknown. The update candidate is not a unit-specific readback; the user identifies it as the installed image, but that has not been independently verified.

## Consequence for further work

Treat LPC55 as a **research lead only**. Do not infer memory layout, signing policy, readback coverage, or recovery safety from the family match. The specific NXP app note's erase/write commands are destructive and are intentionally not reproduced as an operation plan. No bootloader entry, unlock, erase, or write is authorized by this analysis.

## References

- NXP TechSupport, “Custom VID/PID in MCU bootloader? (LPC55xx),” NXP Community (2022): https://community.nxp.com/t5/LPC-Microcontrollers/Custom-VID-PID-in-MCU-bootloader-LPC55xx/m-p/1399727
- NXP AN13183, “Use blhost to Update LPC55(S)1x Firmware through HighSpeed USB Port” (2021): https://www.nxp.com/docs/en/application-note/AN13183.pdf
- XPanel route source: `Cpro-xpanel-source-reference-QUARANTINE/capture/_app/immutable/nodes/36.CKG0EQKT.js.reference` (local quarantined capture; see source pin above).

## Sources

[1] https://www.nxp.com/docs/en/data-sheet/LPC55S6x.pdf — NXP LPC55S6x Product Data Sheet, Rev. 2.5
[2] https://www.nxp.com/docs/en/application-note/AN13033.pdf — NXP AN13033 Hardware Design Guidelines for LPC55(S)xx, Rev. 2.2
