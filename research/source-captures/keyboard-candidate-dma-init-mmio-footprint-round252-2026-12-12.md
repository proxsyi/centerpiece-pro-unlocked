# Round 252 — correct candidate DMA_Init register trace

**Evidence class:** offline candidate-static raw Thumb/dataflow analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. This corrects a previous table-pointer misread and bounds one DMA initialization path only. No firmware executed, no device was connected, and no reset, USB/HID, write, erase, or flash operation occurred.

## Correction

Earlier notes treated the 32-bit literal value `0x22a20` at candidate address `0x100bc` as though it were the selected table halfword. Raw disassembly shows it is a pointer loaded by `LDR r3,[pc,#52]` at `0x10086`. `DMA_Init` then executes `LDRH r3,[r3,r0,lsl #1]` at `0x1008a`. For the DMA0 instance index `r0=0`, that reads the halfword at table address `0x22a20`, which is `0x0014`. Therefore the previously reported `0x2a20` field, zero write to `0x400002c8`, and FCCLKSEL6 interpretation were incorrect for this function.

## Bounded candidate instruction and table facts

- `configure_dma_ping_pong_transfer_with_callback` at `0x1a50` loads candidate DMA0 base `0x40082000` from literal `0x1b28` and passes it in `r0` to `DMA_Init` at `0x1a72`.
- `DMA_GetInstance` at `0x10060` compares its argument with the literal `0x40082000` at `0x10078` and returns index 0 on equality. The exact-part header defines that value as `DMA0_BASE_NS`.
- `DMA_Init` occupies the cataloged 64-byte interval `[0x1007c,0x100bc)`. Its two direct `BL` instructions call `0x10060` and `0x1a77a`; the bounded body has no `BLX` instruction.
- The pointer literal at `0x100bc` is `0x22a20`. The first two halfwords in that table are `0x0014` and `0x0201` (DMA0 and DMA1 entries, respectively).
- The pointer literal at `0x100c0` is `0x22610`; its DMA0 reset word is `0x14`.
- The pointer literal at `0x100c4` is `0x22608`; its DMA0 descriptor-base word is `0x20001c00`.

For DMA0 index 0, the first table halfword `0x14` is split by raw instructions into high byte `0` and low-byte shift count `20`. `DMA_Init` sets its register index to `0x88 + 0 = 0x88`, uses base `0x40000000`, and stores `1 << 20` at `0x40000000 + 4*0x88 = 0x40000220`. This matches exact-part `SYSCON.AHBCLKCTRLSET[0]` and `SYSCON_AHBCLKCTRL0_DMA0_MASK = 0x100000`.

The reset word `0x14` is passed to `RESET_PeripheralReset` at `0x1a77a`. Its bounded set/clear helpers write and poll SYSCON PRESETCTRL registers; the exact-part `SYSCON_PRESETCTRL0_DMA0_RST_MASK` is also `0x100000` (bit 20). `DMA_Init` then writes `0x20001c00` to `DMA0` base `+8` (`SRAMBASE`) and sets bit 0 in `DMA0` base `+0` (`CTRL.ENABLE`). The exact-part CMSIS headers identify `CTRL` at offset 0 and `SRAMBASE` at offset 8.

## Scope and remaining uncertainty

This trace replaces the prior claim that the `DMA_Init` path stores zero to FCCLKSEL6. The bounded DMA0 initialization calls and writes above do not access INPUTMUX and do not configure `INPUTMUX.DMA0_REQ_ENA_SET`. This is not a census of other firmware writers, nor proof that the candidate startup or ADC/DMA path executes. The ADC0 FIFO0 DMA request-enable route, runtime route records, physical sensor/channel mapping, and hardware behavior remain unresolved. Do not infer the effective route from selector 21 alone or copy unverified settings into Rust.

## Regression

`tests/test_dma_init_request_boundary_round252.py` pins the candidate hash and SHA-256 of the full 64-byte function span `[0x1007c,0x100bc)`, plus the literal-to-table dereference, DMA0 index, direct-call set, clock/reset bit calculations, descriptor base, enable store, and exact-part register definitions. The full-span pin prevents an unexamined instruction change from silently invalidating this bounded MMIO-footprint conclusion.
