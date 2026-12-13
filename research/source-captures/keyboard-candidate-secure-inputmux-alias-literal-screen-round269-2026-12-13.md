# Candidate secure INPUTMUX alias constant screen — Round 269

**Scope:** bounded read-only candidate-static screening. No USB/HID access, reset, device write, erase, flash, or runtime observation occurred.

## Pinned artifact and exact-part mapping

- Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Length: 153,296 bytes
- SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Exact LPC5526 header: `keyboard-firmware/crates/kb-mcu/vendor/nxp-lpc5526-sdk/cmsis/LPC5526_COMMON.h`
- TrustZone aliases: `INPUTMUX_BASE=0x50006000`; `INPUTMUX_BASE_NS=0x40006000`.
- Exact-part `PERI_INPUTMUX.h` places `DMA0_REQ_ENA_SET` at offset `0x748`, so the addresses are `0x50006748` and `0x40006748` respectively.
- The adjacent secure-alias words screened were `0x50006000`, `0x50006740`, `0x50006744`, and `0x50006748`.

## Bounded whole-image screen

An all-byte-offset scan of the pinned image found no exact little-endian word for any of those four secure-alias addresses. A full `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0` listing contained 58,345 decoded instruction lines, 158 `MOVW` decodings, and zero `MOVT` decodings. None of the decoded PC-relative literal loads resolved to a word in `0x50000000..0x5000ffff`; none of the decoded `MOVW` immediate values matched the screened address components `0x5000`, `0x6000`, `0x6740`, `0x6744`, or `0x6748`.

The image-hash-pinned regression is `tests/test_inputmux_secure_alias_screen_round269.py`. It checks the exact-part alias definitions and register offset, exact-word absence, PC-relative literal-load values, and the bounded forced-Thumb `MOVW`/`MOVT` screen. Focused result: 3/3 passed.

## Interpretation and limits

This narrows only the searched constant forms. It is not a whole-image MMIO-writer census and does not exclude addresses formed through register arithmetic, OR/ADD sequences with other constants, split or aliased values, dynamic pointers, indirect stores/calls, instruction-boundary ambiguity in a forced-Thumb whole-image listing, or runtime-generated configuration. It does not prove that the secure alias is unused or establish whether the candidate writes `INPUTMUX.DMA0_REQ_ENA_SET` bit 21. The effective ADC0 FIFO0 request route, runtime DMA/conversion, physical key mapping, and hardware parity remain unresolved.
