# Candidate phase-1 DMA driver callback (2026-12-11)

## Scope and identity

This is offline candidate-static evidence for
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
The analysis used bounded forced-Thumb disassembly and little-endian reads
against this exact image. It does not establish that the image or path is
executing on the keyboard.

## Phase-1 callback path

The startup path at `0x13b34` sets `r0=1` and calls the phase dispatcher at
`0x139a4`. The dispatcher's boundary-table pointer is loaded from the word at
`0x13a04`, which contains `0x226bc`. The six words at that table establish
phase 1 as `[0x1dfd0,0x1e038)`. Within it, the 8-byte record at
`[0x1e008,0x1e010)` contains callback pointer `0x0000d999` and argument
pointer `0x0001e218`. The dispatcher loads each `[callback, argument]` pair
and calls a non-null callback with `BLX r3`; this record therefore supplies
candidate callback entry `0xd998` and argument object `0x1e218` if this
candidate startup path executes.

The callback returns zero: at `0xd9b2` it clears `r4`, and at `0xd9c4` it
moves that zero to `r0` before returning. On the zero-result arm, dispatcher
`0x139a4` ORs bit 0 into the byte at `[state_pointer+1]`, where the state
pointer is loaded from `[argument+12]`, then calls the 32-byte guard wrapper at
`0x17b88` with the same argument. For the phase-1 record, `[0x1e218+12]` is
`0x20001468`, so the candidate-static write is at `0x20001469`; the bit's role
remains unknown. Raw analysis now shows that this wrapper
returns zero for a null `[argument+0x14]` context or a clear bit 8 at context
`+0x64`; otherwise it tail-calls the separately bounded `0xa15c` handler with
`r0=argument` and `r1=8`. The handler's callback/semaphore behavior remains
candidate-static and does not resolve the ADC request route. Neither path is
proven to execute on the user's unit.

## Bounded callback reconstruction

The separately bounded code span is `[0xd998,0xd9e2)` (74 bytes); the next
cataloged entry begins at `0xd9e8`. Although one path reaches a return at
`0xd9c6`, conditional branches at `0xd9a6` and `0xd9b0` reach loop blocks through
`0xd9e0`. The final reachable instruction ends at `0xd9e2`. The halfword at
`0xd9e2` is a NOP not reached by these traced local paths; its ownership is
unassigned. The literal word at `0xd9e4` is `0x40006000` and is not part of
the bounded code span. The 74-byte manifest size records this manually bounded
instruction span, not proof of ownership for the following bytes.

At entry, `r0` points to the argument object. The raw loads establish:

- `[object+4]` is a pointer to candidate data at `0x223d8`.
- `[object+16]` is a pointer to RAM data at `0x20001468`.

The function performs two `0xff` fills. It reads the byte at
`[config+13]` and, for each index, writes `0xff` to two bytes at
`[data+4][2*index]` and `[data+4][2*index+1]`. It then reads `[config+12]`
and writes `0xff` to `[data+8][index]` for each index. The byte at
`[data+12]` is set to zero. Before initializing DMA, the callback reloads the
config pointer from `[object+4]` and calls `DMA_Init` with the first word of
that config. The candidate word at `0x223d8` is `0x40082000`, the LPC5526
DMA0 base. This bounded callback does not show an ADC0 FIFO0 request-enable
write or otherwise resolve the effective ADC/DMA route.

It next loads `0x40006000` into `r0` and calls helper `0x1abf8`. The helper
ignores that argument and stores `0x800` to fixed address `0x40000220`
(exact-part `SYSCON.AHBCLKCTRLSET[0]`). The callback then returns zero.
These are candidate instructions and exact-part address correlations, not
observed register values on the live unit.

The candidate argument object also contains pointer-shaped field data around
`0x223ec`, including words `0x0000dae5`, `0x0000da4d`, `0x00018d8f`, and
`0x00018d0f`. This callback's bounded body does not read that field. The words
do not establish a table owner, consumer, registration, or invocation; in
particular, they do not prove a call to `dma_mcux_lpc_configure` at `0xdae4`.
The existing dynamic calls at `0xdd52` and `0xdd64` still have unresolved
runtime values/effective destinations, and other request-enable writers have
not been exhaustively audited.

## Repository changes and verification boundary

`src/endpoint_dispatch.c` now contains a clearly marked raw-reconstructed
entry named `initialize_dma_driver_state_arrays_and_return_zero`, with a
matching 74-byte `MANIFEST.csv` row whose status is `raw-reconstructed` rather
than Ghidra `ok`. `tests/test_dma_phase1_dispatch.py` pins the candidate image
hash, phase bounds and record, callback behavior and loop targets, result
handling, adjacent source-header order, and manifest/source bounded span. The
pointer-shaped words remain characterized as data leads only.

This adds one candidate function to the branch's named-function inventory; it
does not advance completion of the Rust MCU rebuild, implement USB I/O, or
establish hardware parity. This callback characterization used the candidate
image and static repository state only; no device reset, write, erase,
programming, or flash was performed in this step.
