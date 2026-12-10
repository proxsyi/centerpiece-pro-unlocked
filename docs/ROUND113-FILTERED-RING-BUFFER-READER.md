# Round 113 — filtered ring-buffer reader

## Reconstructed entry

- Address: `0x97ac`
- Extent: `[0x97ac, 0x982a)`, 126 bytes, as listed in the manifest; the following literal pool occupies `0x982c–0x9837`, and the next catalog entry begins at `0x9838`.
- Name: `copy_accepted_ring_buffer_bytes_waiting_for_input`

## Raw behavior and ABI

The raw entry saves registers and uses `r0` as a context pointer, `r1` as the output buffer, and `r2` as the requested output length; the incoming `r3` is not used. It repeatedly claims bytes from the ring buffer at the literal-derived global, calls `FUN_0001743c` for each claimed byte, and copies only bytes for which that helper returns nonzero. It finishes each claim using the claimed count and repeats until enough accepted bytes are copied or the state byte at the literal-derived global equals `4`. If no bytes are claimed, it calls `z_impl_k_sem_take` with the semaphore literal and timeout words `0xffffffff` in `r2:r3`; the call retries after returning. When state is `4`, it clears the word at context offset `+8` and returns zero. Otherwise, reaching the requested accepted-byte count returns one.

Raw `ring_buf_get_claim` at `0x179c8` reads the ring-buffer object in `r0`, output pointer in `r1`, and requested count in `r2`; it writes the claimed data pointer and returns the claimed count in `r0`. It does not construct a 64-bit result. In the `0x97ac` caller, `r1` remains the local output-pointer address after that helper call. The semaphore helper at `0x140e4` ignores `r1` and reads its 64-bit timeout from `r2:r3`, so the previous decompiler's high-half-of-`uVar7` expression did not represent a computed return value. The source now makes the preserved pointer/padding register explicit at that call.

The `ring_buf_get` wrapper at `0x17a2a` was also corrected to use the raw three-argument claim ABI and claimed-count return. The `ring_buf_get_claim` source model now returns that count.

## Boundary and reachability caveats

The manifest extent ends at `0x982a`; raw instructions return within that range, followed by a bounded literal pool and the next catalog entry at `0x9838`. A whole-image objdump text scan did not find a direct `BL`/branch operand to `0x97ac`; this does not exclude an indirect reference or runtime invocation, which has not been established here. No hardware or runtime behavior was exercised.

## Scope

Static/offline source reconstruction only. No device interaction, firmware build, flash, reset, commit, or push.
