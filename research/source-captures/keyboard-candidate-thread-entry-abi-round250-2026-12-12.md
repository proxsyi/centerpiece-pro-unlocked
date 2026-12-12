# Round 250 — candidate thread-entry ABI and return-register flow

**Evidence class:** candidate-static raw-image reconstruction. This round closes the initial thread-entry argument path for candidate code at `0x13a08` and bounds its observed return-register flow through the caller. It does not establish startup, thread scheduling, callback invocation, or behavior on hardware.

## Pinned image and code bounds

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Round 247 pins candidate instructions `[0x13a08,0x13a34)` and referenced literal words `[0x13a34,0x13a3c)`. The local code-plus-pool interval `[0x13a08,0x13a3c)` ends at `zero_ram_region` `0x13a3c`; this remains a local candidate bound, not proof of complete symbol ownership. Round 246 pins the surrounding `z_cstart`, setup helper, trampoline and `z_thread_entry` path. Round 249 separately corrected the unrelated fatal-entry span at `0x13974` to `[0x13974,0x139a4)`.

## Candidate entry arguments

The exact Thumb-tagged word at `0x13b94` is `0x13a09`. In the candidate `z_cstart` flow, this pointer is loaded into `r7`, copied to `r3` for `z_setup_new_thread`, and later copied to `r2` at `0x13b7c`; the next instructions set `r1` to the setup helper's returned stack value and `r0` to the thread object before `BL 0xc128` at `0x13b82`. The bounded `z_cstart` disassembly's only `r7` sites are its entry save (`0x13ad0`), literal load (`0x13afa`), and these two copies (`0x13b5a`, `0x13b7c`). Calls between those sites rely on AAPCS32's callee-saved `r7` rule; `z_setup_new_thread` explicitly saves/restores `r7` in its raw prologue/epilogue. This register-preservation premise is ABI-based static reasoning, not a runtime observation.

At the trampoline `0xc128`, raw instructions move incoming `r2` to `r0`, set `r1`, `r2`, and `r3` to zero, then call `z_thread_entry` at `0x9ef0`. `z_thread_entry` saves these four registers into `r5`–`r8`; its two bounded intervening helpers only use `r0`/`r3` and leave `r5`–`r8` unchanged. Immediately before `BLX r5` at `0x9f14`, it copies saved `r8`, `r7`, and `r6` to `r2`, `r1`, and `r0`. Therefore, conditional on the candidate-static path and AAPCS32 register preservation, the function pointer is `0x13a09` and candidate code at `0x13a08` is called with `r0=0`, `r1=0`, and `r2=0`. This does not establish runtime invocation.

At the candidate entry, `r2` is overwritten with `1` and `r0` with `3` before its first `BL 0x139a4`; incoming `r1` remains zero on this setup path. The dispatcher call at `0x13a12` is followed by `BL 0x1dcbe`; that exact two-byte callee is `BX LR`, so the dispatcher's `r0` return passes through. `MOVS r0,#4` at `0x13a1a` then overwrites it before the second dispatcher call at `0x13a1c`. The second dispatch return is passed in `r0` to `z_init_static_threads` at `0x13d24`; the value's semantic use is not resolved here.

## Return-register flow and open boundary

The `z_init_static_threads` return in `r0` is passed directly to `main` at `0x6d88`. The exact candidate entry then calls `main`, and its remaining instructions only read/write `r2`/`r3` before `POP {r3,pc}`. Thus its raw return register is whatever `0x6d88` leaves in `r0`; this round does not assign a recovered C signature or semantic return value. The call at `0x6d88` begins with `BL 0xfd24` before replacing `r0`, so the incoming value may be consumed downstream and remains part of the next ABI trace.

After the indirect entry returns, `z_thread_entry` immediately executes `LDR.W r0,[r4,r9]` at `0x9f16`, overwriting the candidate's return before its following abort call. The return is therefore not consumed by this observed caller, but its raw `r0` propagation is preserved in the evidence model rather than replaced with an inferred `void` result.

No source or manifest row was added: the candidate entry's complete source-level input/return contract and the incoming/result flow through `0x13d24` and `0x6d88` are still incomplete. Next offline step: resolve those `r0` flows across the bounded initializer and `main` paths, then decide whether a faithful source/manifest model is supportable. Continue the LPADC writer/caller audit after this ABI boundary is reconciled.

## Regression and safety

`tests/test_thread_entry_abi_round250.py` pins the image hash, literal-backed target, exact register setup at the trampoline and thread-entry call, the pass-through leaf, the candidate entry's post-`main` bytes, and the caller's immediate `r0` overwrite. The existing Round 246 regression independently pins the thread setup path and the two helper bodies. These assertions are candidate-static only; function ownership, runtime reachability, registered callback execution and hardware parity remain unverified.

No USB/HID access, reset, device write, erase, flash, or parity operation occurred.
