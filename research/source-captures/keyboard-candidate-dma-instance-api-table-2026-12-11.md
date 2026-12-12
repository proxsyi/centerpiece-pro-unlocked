# Candidate DMA instance and indirect-dispatch table cross-check (2026-12-11)

## Scope and method

This is offline candidate-static analysis of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, loaded at address zero with Thumb decoding. Raw little-endian words and bounded `arm-none-eabi-objdump` output were checked against a read-only Ghidra 12.2 analysis. Round 208 corrected the local C-like IRQ callback argument model; Round 209 reconciles adjacent callback/source spans and preserves the observed `r0` return flow. No Rust production behavior or candidate bytes changed, and no claim below is based on a runtime observation.

## Instance and table evidence

The phase-1 record `[0x1e008,0x1e010)` contains callback pointer `0x0000d999` and argument `0x0001e218`. At `0x1e218`, raw words are:

| Address | Word | Bounded observation |
| --- | ---: | --- |
| `0x1e218` | `0x00023aff` | Thumb-tagged pointer-shaped value |
| `0x1e21c` | `0x000223d8` | points to a candidate data record |
| `0x1e220` | `0x000223ec` | table pointer at object offset `+8` |
| `0x1e224` | `0x20001468` | RAM pointer-shaped field |
| `0x1e228` | `0x20000ce4` | RAM pointer-shaped field |

The first two words at table `0x223ec` are `0x0000dae5` and `0x0000da4d`, Thumb-tagged entries for code addresses `0xdae4` and `0xda4c`. The bounded function at `0x1858` loads a function pointer from object offset `+8`, calls table slot `+4`, and later calls slot `+0`; its raw indirect calls are at `0x186c` and `0x18d4`. This establishes a candidate table layout and a generic indirect-dispatch mechanism, not that `0x1858` receives object `0x1e218` or that either table entry executes.

## Caller boundary checked

The two Ghidra-recognized direct call instructions to `0x1858` are at candidate addresses `0x19274` and `0x192b4`. The `0x19238`/`0x1927c` methods belong to the table at `0x224ac`, which is pointed to by the candidate object at `0x1e608`. That object's `+4` points to descriptor `0x22494`: count `1`, array pointer `0x2249c`, whose first child pointer is `0x1e5d8`. The child object's `+8` points to `0x22518`, not `0x223ec`. Thus this specific statically reconstructed manager path selects `0x1e5d8`; it does not supply `0x1e218` to the observed `0x1858` call sites. This bounded check is not a complete call-graph, alias, or runtime-reachability proof and does not exclude other dispatch paths.

## Separate callback/base path

Candidate data at `0x24e88` contains pointer-shaped word `0x1e218`, followed by `0x18dcf`. The bounded Thumb stub beginning at `0x18dce` loads `[arg+4]`, dereferences its first word, and tail-branches to `0x10220`. If given `0x1e218`, those static fields resolve through `0x223d8` to candidate base `0x40082000`. This supports only the conditional dataflow of the stub; table ownership, callback registration, invocation, and any relationship to `0xdae4` remain unproven. The phase-1 callback itself also calls `DMA_Init` with `0x40082000`; neither observation proves the ADC request route or runtime configuration.

## Conditional IRQ callback argument propagation — Round 207

The same conditional stub has a second candidate-static effect. If its input is
object `0x1e218`, the object's `+4` word is `0x223d8`; the first word at
`0x223d8` is `0x40082000`. At `[0x18dce,0x18dd6)`, the stub loads `r3` from
`[r0+4]`, loads `r0` from `[r3]`, and tail-branches to `0x10220`. The second
load changes `r0` but leaves `r3` equal to `0x223d8`.

At handler `0x10220`, the entry `STMDB sp!, {r3,r4,r5,r6,r7,r8,r9,lr}` saves
incoming `r3` at the new stack pointer. Before the callback dispatch at
`0x10288`, the handler does not adjust `sp`; it sets callback register
arguments and conditionally `BLX`es `r5` only when the callback pointer loaded
from the event record is nonzero. Under AAPCS32, the saved word at `[sp]` is
therefore the fifth callback argument. If this conditional object/stub path
executes and reaches that dispatch, the callback receives `r0=0x40082000` and
fifth argument `0x223d8` (a pointer to the word containing that base).

This is an additional bounded dataflow link, not proof that the record at
`0x24e88` is registered or invoked, that `0x1e218` is passed to the stub, that
the handler dispatches a callback at runtime, or that the path reaches
`dma_mcux_lpc_configure` (`0xdae4`). It does not resolve the ADC request route.
Raw halfwords and the conditional call path are pinned by
`tests/test_dma_irq_stub_context_round207.py`; no device operation occurred.

## Candidate-static callback registration sites and shared handle table — Round 208

Bounded raw disassembly of `DMA_CreateHandle` (`0x100f8`) and `DMA_IRQHandle`
(`0x10220`) uses the same candidate table base `0x20007900`. Handle creation
computes a 23-pointer row for an instance; IRQ lookup scans the corresponding
row using four-byte pointers (92 bytes per instance). This is a static table
relationship, not proof of ownership, initialization, or live dispatch.

`DMA_SetCallback` at `0x1ab50` stores its callback and user-data words together
at the start of the supplied handle (`STRD r1,r2,[r0]`). Two bounded direct
registration call sites were identified: `0x1af4` within candidate routine
`0x1a50`, and `0xdbba` within candidate `dma_mcux_lpc_configure` at `0xdae4`.
The latter follows a `DMA_CreateHandle` call at `0xdbb0` and supplies callback
pointer `0x18d47` (Thumb entry `0x18d46`) plus a context value in the user-data
argument. The former follows handle creation for channel 21 at `0x1ae0`, with
handle pointer `0x20005560`; its callback pointer is conditionally `0x1cf5`
(Thumb entry `0x1cf4`) or null, and its user-data argument is zero. A
whole-image forced-Thumb scan found these two decoded `DMA_SetCallback` BL
sites; this is not a complete caller or runtime-reachability proof.

The Round 208 first-pass note treated the target's 10-byte instruction block as
straddling the then-current `0x1b40` manifest extent. That preliminary span
interpretation is superseded by the Round 209 reconciliation below; it did not
establish invocation or live callback behavior.

## Round 209 — callback entry and neighboring extent reconciliation

Rechecked the same candidate image and SHA-256 using bounded Thumb disassembly,
literal-pool resolution, pointer-word scanning, and the existing address-pinned
regression tests. The raw diagnostic path at `0x1b40` returns at `0x1cd2`; its
last relevant PC-relative literal load resolves to `0x1cf0`, whose little-endian
word is `0x0001e9a8`. The diagnostic extent therefore ends after that word at
`0x1cf4`: `[0x1b40,0x1cf4)`, 436 bytes. This does not assign ownership to the
bytes solely because they decode plausibly; the preceding return/pool and the
independent callback-target reference support the split.

At `0x1cf4`, raw bytes are `CBNZ r2` to `0x1cf8`, `BX LR` at `0x1cf6`, then a
PC-relative load at `0x1cf8` from literal `0x1d00` (`0x20001650`) and a tail
branch to `z_impl_k_sem_give` at `0x14098`. The nonzero-`r2` path has no local
return; the zero path returns with incoming `r0` unchanged. A NOP at `0x1cfe`
and the referenced literal through `0x1d04` make the candidate catalog span
`[0x1cf4,0x1d04)`, 16 bytes, abutting the next independently cataloged entry
at `0x1d04`. The manifest and source header now record
`dma_callback_give_semaphore_when_r2_nonzero` as `raw-reconstructed`; its source
model preserves incoming `r0` on the zero-`r2` path and represents the
nonzero tail target's residual as `extraout_r0`, because the existing
`z_impl_k_sem_give` source declaration is `void`. All three reconstructed
`DMA_IRQHandle` call sites discard callback `r0`.

The separate `0x1a50` setup saves entry `r3` to `r8`, compares `r8` against
zero, and selects callback pointer `0x1cf5` or null before calling
`DMA_SetCallback` at `0x1af4`. The callback pointer's exact little-endian word
occurs once in the candidate image, at `0x1b38`. This is candidate-static
registration code only: execution of `0x1a50`, registration on the live unit,
IRQ dispatch, callback invocation, and hardware effect are not established.
The prior `0x1cf4` overlap note is resolved as a catalog-boundary correction;
it does not upgrade any runtime evidence level.

At all three conditional indirect callback sites in `DMA_IRQHandle`
(`0x10288`, `0x102b6`, `0x102e4`), the handler's incoming `r3` is saved at
`[sp]` on entry and `sp` is not adjusted before the calls. Under AAPCS32, that
saved word occupies callback argument five. The local C-like source model now
passes `in_r3` at all three call expressions; the earlier reconstruction
omitted it at two sites. This is a candidate-static ABI-slot correction, not
proof that any callback is registered or dispatched at runtime.

Characterization is pinned by `tests/test_dma_callback_registration_round208.py`
and `tests/test_dma_irq_callback_branches_round208.py`. Round 209 reconciled
the diagnostic/callback boundary. Round 210 then checked all six full-image
forced-Thumb `BL` decodings to helper `0x1ac06` against raw bytes and cataloged
extents: `0x3210` in `[0x31e0,0x3260)`, `0x61a2`/`0x61ac` in
`[0x6154,0x63cc)`, `0xd198` in `[0xd140,0xd1ba)`, and `0xdd52`/`0xdd64` in
`[0xdae4,0xde9c)`. The literal at `0x3270` for `0x3210` is `0x0e000013`,
which selects `DMA0_ITRIG_INMUX[1]=19` (`SCT0 DMA request 0`); the earlier
`0x000e1300`/`SCT0_INMUX[1]` interpretation is superseded. These are
candidate-static callsite facts, not proof of invocation, and the direct-call
scan is not a complete census of computed/indirect MMIO writers. Continue by
auditing other paths that might write `INPUTMUX+0x748` or request-enable bit 21;
keep table ownership, registration, callback entry boundaries, runtime
dispatch, physical mapping, and ADC request routing as separate open questions.
Do not copy candidate semantics into Rust or perform device writes, reset,
erase, or flash based on this analysis.

## Result and next evidence needed

The `0x223ec` table now has a statically identified containing-object field and candidate function entries, improving on the earlier pointer-only description. The object-to-`0x1858` invocation path is still unresolved, and no new evidence proves `dma_mcux_lpc_configure` (`0xdae4`) executes. The direct `0x1ac06` callsite list is now bounded within cataloged extents; continue auditing alternate direct, computed, and indirect writers for `INPUTMUX+0x748`/bit 21, then trace producer/consumer paths for the `0x24e84` data region and indirect targets reached from `0x10220`. Keep pointer membership, registration, dispatch, and runtime invocation as separate claims. Do not copy candidate semantics into Rust or attempt hardware writes, reset, erase, or flash based on this analysis.

Characterization coverage is in `tests/test_dma_api_dispatch_table_round201.py` and `tests/test_dma_irq_stub_context_round207.py`. The image hash and exact words are pinned there; assertions are candidate-static only.
