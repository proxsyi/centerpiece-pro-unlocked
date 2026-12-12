# Installed-image LPADC/DMA exact-part comparison

Date: 2026-12-11

## Scope and safety boundary

Offline-only comparison of the candidate bytes against the previously acquired, read-only keyboard flash backup and the vendored official NXP `NXP.LPC5526_DFP.26.06.00.pack`. The flash backup was created during the separately documented read-only bootloader session; this analysis made no device connection, reset, mode change, write, erase, update, or flash operation. No board pin/channel mapping is inferred.

## Artifact identity check

Local verification in the repository:

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Read-only backup: `backups/cpro-pro-mcu-flash-backup-2026-12-11.bin`, 259,584 bytes, SHA-256 `74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81`.
- The candidate bytes exactly equal backup range `[0,153296)`.
- The final 2,560 bytes of the declared 262,144-byte flash remain outside the backup and unread; they are not inferred here.

This establishes byte identity for the readable candidate prefix on this unit, not vendor authenticity, runtime execution, silicon revision, configuration, or protected-tail contents.

## Candidate-static LPADC register comparison

A forced-Thumb disassembly of the pinned candidate shows the routine at `0x1fa4` using peripheral base `0x400a0000` (literal at `0x2064`):

```text
0x1faa  ldr r2, [r3, #0xe0]       ; poll loop
0x1fb2  ldr r2, [r3, #0x300]      ; read FIFO result
0x1fba  ldr r2, [r3, #0xe0]       ; poll FIFO count again
...
0x1fe2  ldr r2, [r6, #24]        ; ADC IE
0x1fe8  bic r2, r2, #1
0x1fec  str r2, [r6, #24]
0x1ff4  str r7, [r6, #0xe0]      ; r7 = 0x00020000
0x1ff8  ldr r7, [r6, #28]        ; ADC DE
0x1ffc  orr r7, r7, #1
0x2000  str r7, [r6, #28]
```

For the identified LPC5526, `LPC5526_COMMON.h` defines non-secure `ADC0_BASE=0x400A0000`; `PERI_ADC.h` defines FIFO0 `FCTRL` at `+0xe0`, `FCOUNT` bits `[4:0]`, `FWMARK` bits `[19:16]`, `DE.FWMDE0` bit 0 at `+0x1c`, and `RESFIFO[0]` at `+0x300`. Thus the candidate's observed FCTRL0 polling/read path, watermark value 2, FIFO0 DMA-enable bit, and result FIFO address have direct register/field correspondence to the exact-part headers. This is stronger than address-only resemblance, but remains static analysis of code bytes: it does not prove the routine executes or that the configured ADC commands select any particular board sensor.

## Candidate-static DMA descriptor and request findings

The routine at `0x1fa4` calls `0x1a50` with transfer count 72 and destination `0x20005430`. That helper constructs two linked 16-byte descriptors in SRAM beginning at `0x20001df0`. Its pinned instructions derive transfer configurations `0x00444203` and `0x00024209`; both descriptors use a fixed source `0x400a0300`, 32-bit transfer width, source increment 0, and destination increment 1. Decoding the LPC55-style transfer-count fields gives 69 transfers followed by 3 transfers, totaling 72. The second destination begins after the first 69 words. The exact-part SDK uses the same four-word descriptor shape (`xfercfg`, source end, destination end, next descriptor) and defines width 4 bytes as width code 2.

The candidate uses DMA0 base `0x40082000`, sets DMA common enable bit 21 (`ENABLESET` at `+0x20`), and calls its DMA setup helper with selector 21. The exact-part `fsl_dma.h` defines request source 21 as ADC0 FIFO0 and 22 as ADC0 FIFO1. This is a meaningful numerical and peripheral-path correspondence, not sufficient proof that the candidate helper's request-routing/mux writes implement the LPC5526 route. Do not treat the selector value alone as a verified DMA trigger path.

A bounded trace of helper `0x1007c`, called by the descriptor path at `0x1a50`, narrows the mismatch. With candidate DMA0 base `0x40082000`, helper `0x10060` returns controller index 0; the table halfword is `0x2a20`. The helper uses low byte `0x20` as a register-bit shift and high byte `0x2a` in the word offset, producing a 32-bit zero value and a store to `0x40000000 + 4*(0x88+0x2a) = 0x400002c8`. Exact LPC5526 headers identify `SYSCON_BASE_NS=0x40000000` and `SYSCON.FCCLKSEL6` at offset `0x2c8` (Flexcomm 6 fractional-rate clock source select). Thus this helper's observed store is zero to FCCLKSEL6; it is not, by itself, the LPC5526 DMA request-enable route. The exact-part `INPUTMUX` instead has base `0x40006000`, `DMA0_REQ_ENA` at `+0x740`, and `DMA0_REQ_ENA_SET` at `+0x748`; `kINPUTMUX_Adc0FIFO0ToDmac0Ch21RequestEna` selects request-enable bit 21. This identifies a concrete candidate/helper-versus-target register-semantic discrepancy, but does not prove no other candidate code configures INPUTMUX or establish why the FCCLKSEL6 write exists. Keep the ADC0 FIFO0 request path unresolved; do not copy this candidate write into Rust or execute it on hardware without a separate, fully reviewed safety case.

## Candidate INPUTMUX call-site cross-check

The candidate also contains a generic helper at `0x1ac06` that takes `INPUTMUX` base in `r0`, an indexed register number in `r1`, and an encoded value in `r2`; raw instructions store `r2 & 0x000fffff` at `r0 + 4*r1 + (r2 >> 20)`. This helper is called from multiple candidate paths, so the `0x1007c` FCCLKSEL6 store must not be misreported as a complete census of INPUTMUX effects.

The established `kscan_adc_init` tail target `0x6154` uses `INPUTMUX` base `0x40006000`: after the clock-enable helper, it calls `0x1ac06` with `(index=1, value=16)` and `(index=2, value=13)`, then calls the clock-disable helper. Exact LPC5526 headers place `SCT0_INMUX[]` at offset `0x0` with 4-byte stride; its selector values 16 and 13 mean `USB1_FRAME_TOGGLE` and `ADC_IRQ`, respectively. This is candidate-static register correspondence for SCT inputs, not proof of runtime execution or of any physical sensor/key wiring.

Round 210 corrects the earlier interpretation of the call at `0x3210` in candidate function `[0x31e0,0x3260)`. The raw setup loads INPUTMUX base `0x40006000` from literal `0x326c`, sets index 1, and loads packed value `0x0e000013` from literal `0x3270` (bytes `13 00 00 0e`). Helper `0x1ac06` splits that into byte offset `0xe0` and payload `0x13`, so the calculated destination is `0x400060e4`, `DMA0_ITRIG_INMUX[1]`; exact LPC5526 headers map selector 19 to `SCT0 DMA request 0`. This is distinct from `SCT0_INMUX[1]` and from `DMA0_REQ_ENA_SET` at `INPUTMUX+0x748`; it does not establish ADC0 FIFO0 request-enable bit 21 or runtime execution. The earlier `0x000e1300` / `SCT0_INMUX[1]` interpretation is superseded. The function span and exact literal words are pinned by `tests/test_dma_request_writer_route_round210.py`.

Other call sites include a candidate PINTSEL path and a generic DMA input/output-trigger configuration path whose encoded runtime records have not been fully followed to their source. LPC5526 distinguishes `DMA0_ITRIG_INMUX[]` at `INPUTMUX+0xe0` and `DMA0_REQ_ENA(_SET)` at `INPUTMUX+0x740/+0x748`; these are distinct from SCT inputs and from each other. The presence of generic INPUTMUX code does not yet establish that candidate ADC DMA enables request bit 21. See the exact-part register definitions in `PERI_INPUTMUX.h` and the candidate function boundaries/source crosswalk for `0x6154`, `0x31e0`, and `0xdae4`.

### Bounded trace of the generic DMA configuration path

The cataloged candidate function at `0xdae4` (current source label `dma_mcux_lpc_configure`, manifest extent 952 bytes) contains two calls to helper `0x1ac06`, at `0xdd52` and `0xdd64`. The entry saves the three AAPCS32 inputs as `r6=param1`, `r9=param2`, and `r5=param3`; instruction `0xdb0a` loads `r3=*(u32 *)(param1+4)`. That context pointer is preserved through the stack and, on the `0xdc02` branch to `0xdc7a`, its `+4`/`+8` fields are read before the two call setups. At `0xdd1e` it is saved again and `0xdd56` restores it. Both calls load base `0x40006000` from the literal word at `0xdeb0`. Their raw operand roots are therefore: at `0xdd52`, `index=sl`, `encoded=load32(load32(param1+4)+4)+param2`; at `0xdd64`, `index=(load16(param3+2)>>5)&0x7f`, `encoded=load32(load32(param1+4)+8)+sl`. The final effective offsets and payloads remain runtime-derived and unresolved; `sl`'s runtime value is not established. The test pins these instruction/argument relationships but does not prove call reachability or invocation.

The writer's raw 14-byte body at `[0x1ac06,0x1ac14)` extracts `r2 & 0x000fffff` (`UBFX r3,r2,#0,#20` at `0x1ac06`), computes `base + 4*index + (r2 >> 20)` (`ADD` at `0x1ac0a`, `LSRS` at `0x1ac0e`), then performs a 32-bit store (`STR r3,[r0,r2]` at `0x1ac10`). Therefore these two calls cannot set exact-part ADC0 FIFO0 request-enable bit 21, even if a dynamic effective address were `INPUTMUX+0x748`: the stored payload is limited to bits 0–19. Their effective destination remains unknown, and this helper-specific proof does not exclude a different candidate writer or indirect path setting bit 21.

A full-image forced-Thumb scan produced six candidate `BL` decodings targeting `0x1ac06`: `0x3210`, `0x61a2`, `0x61ac`, `0xd198`, `0xdd52`, and `0xdd64`. Bounded raw checks resolve them to direct `BL` instructions inside cataloged extents: `[0x31e0,0x3260)`, `[0x6154,0x63cc)` (two sites), `[0xd140,0xd1ba)`, and `[0xdae4,0xde9c)` (two sites). The first four sites have fixed or locally decoded register inputs; the two `0xdae4` sites retain runtime-derived indexes/values. These are candidate-static callsite facts, not proof of function invocation or device behavior, and the direct-call scan is not a complete census of indirect calls or other MMIO writers.

A whole-image raw little-endian word scan found five occurrences of `0x40006000`, at offsets `0x326c`, `0x63ac`, `0xd1c4`, `0xd9e4`, and `0xdeb0`. It found no literal `0x40006740` or `0x40006748`; this does not exclude address construction or writes through other paths. The `0xd9e4` literal is loaded at `0xd9be` and passed to helper `0x1abf8` at `0xd9c0`. The helper's raw body overwrites `r3` with `0x40000000`, `r2` with `0x800`, and stores `r2` at `[r3,#0x220]`, ignoring the passed `r0` base. Exact-part `PERI_SYSCON.h` places the `AHBCLKCTRLSET[]` array at offset `0x220`; this call is therefore not an INPUTMUX write. A new host-side disassembly characterization test pins this fixed-store behavior.

A separate forced-Thumb trace of candidate entry `0xd140` shows an unsigned input bound of 64 inclusive and a call to packed writer `0x1ac06` with base `0x40006000`, slot register `r1`, and encoded value `selector + 0x0c000000`. The writer stores the low 20 bits at `base + 4*slot + (encoded >> 20)`. Exact-part `INPUTMUX.PINTSEL[]` begins at `+0xc0`, has eight entries at 4-byte stride, and masks `INTPIN` with `0x7f`; therefore, for slot values 0–7, the calculated operation is `PINTSEL[slot] = selector` for selector values 0–64. The allocation branch scans slots 0–7, but the existing-map branch loads a runtime table byte; other writers and the table's complete range invariant are not established. The generated source label `configure_sctimer_output_channel` is not accepted as a verified semantic name for this PINTSEL path, and no physical pin mapping is inferred. Immediately afterward, helper `0x1ac14` ignores its arguments and stores `0x800` to exact-part `SYSCON.AHBCLKCTRLCLR[0]` at `0x40000240`; this is not an ADC DMA request-enable write. These candidate-static facts do not establish reachability or runtime behavior. The host characterization is in `tests/test_pintsel_inputmux_round199.py`.

### Bounded mapping-table fill/range discrepancy

Candidate raw code bytes at `[0xd0f2,0xd108)` set `r2=64`, `r1=0xff`, load the word at `0xd108` (`0x20009c1a`), and call the verified byte-fill helper `0x1ded6`. Its raw loop stores `r1` over the half-open range `[r0,r0+r2)`, so this call fills `[0x20009c1a,0x20009c5a)` with `0xff`. The enclosing code boundary and runtime reachability are not established.

At `0xd140`, the candidate compares the selector against 64 and rejects only values above it before reading `table[selector]` from the same base (`0xd1bc`). The separate path at `0xd1c8` uses the same inclusive bound and reads through the literal at `0xd1f4`, also `0x20009c1a`. A third indexed path begins at `0xd1fc`: it likewise rejects only values above 64, loads the base through literal `0xd220`, reads `table[selector]`, and checks that byte against `0xff` before using the mapping. Thus each of these three paths can read byte `0x20009c5a` at selector 64, exactly the end of the recorded 64-byte fill range. This is a bounded initialization/range discrepancy, not proof that the byte is uninitialized, that the candidate has a bug, or that any path executes.

A raw little-endian 32-bit word scan found four occurrences of `0x20009c1a`, at `0xd108`, `0xd1bc`, `0xd1f4`, and `0xd220`; these are resolved to the fill or three indexed reads described above. This literal scan is not a complete writer/alias census and does not rule out computed addresses or other initialization. The existing-map slot invariant therefore remains unresolved; trace the complete initialization and alias paths before generalizing the PINTSEL destination range.

The next offline step is to trace the verified owner/caller that supplies
`param1` and `param3`, then follow initialization and later writers of the
nested context fields at `+4` and `+8` and bound the local `sl` on each branch.
Separately audit other computed/indirect writers for `INPUTMUX+0x748` or bit 21.
The pointer-shaped word `0x0000dae5` at file offset `0x223ec` is not yet linked
to a valid table owner or dispatcher; do not treat it as proof this function is
invoked. Do not infer runtime use from these static traces or copy candidate
settings into replacement firmware.

A raw little-endian word scan found one occurrence of Thumb-tagged value `0x0000dae5`, at candidate file offset `0x223ec`. This is a static reference-shaped value only; the enclosing data object's role, caller path, and runtime invocation were not established. The deeper REA procedure/caller query was unavailable in this environment, so this pass used the pinned image's bounded forced-Thumb disassembly and literal decoding only. Keep the route unresolved; do not infer runtime use or copy any candidate setting into replacement firmware.

The candidate source snippets and descriptor arithmetic can be reproduced from the candidate image with:

```sh
arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0 \
  firmware/cp-pro-mcu-0.6.2-362dfdd.bin \
  --start-address 0x1fa4 --stop-address 0x2020
arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0 \
  firmware/cp-pro-mcu-0.6.2-362dfdd.bin \
  --start-address 0x1a50 --stop-address 0x1b28
```

The full descriptor helper at `0x1a9aa` and request/setup helpers are separate candidate-static functions; their control-flow and register side effects still require bounded tracing before assigning target-specific names or claiming complete compatibility.

## Remaining gates

- Trace candidate generic DMA trigger configuration data to determine whether any path enables LPC5526 `INPUTMUX.DMA0_REQ_ENA` bit 21; other observed INPUTMUX writes configure SCT/PINT or dynamic trigger selectors, not yet the ADC request-enable route.
- Trace candidate ADC command/channel selections and identify whether any selector maps to a known physical package pin.
- Obtain board-specific schematic/net evidence or authorized non-invasive continuity mapping before assigning sensor inputs, scan-drive pins, or key order.
- Keep host-testable Rust work separate from physical bring-up. No board-facing scanner, write, erase, or flash action follows from this offline correlation alone.
