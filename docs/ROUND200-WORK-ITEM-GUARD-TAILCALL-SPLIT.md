# Round 200 — split the work-item guard wrapper and handler

## Scope and identity

Offline candidate-static analysis of
`firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
No hardware write, reset, erase, flash, or HID report was performed.

## `0x17b88` guard wrapper

Raw Thumb disassembly bounds the wrapper to `[0x17b88,0x17ba8)` (32 bytes):

1. Save `r3,lr`, preserve input `r0` in `r3`, and load the pointer at
   `[r0+0x14]`.
2. If null, return zero.
3. Otherwise test bit 8 at pointer `+0x64` using `0x17ae8`; if clear, return
   zero.
4. On the passing arm, restore the original `r0` and `r3,lr`, then tail-branch
   to `0xa15c` with `r1=8` preserved. The tail target's `r0` result propagates
   to the wrapper caller.

The supported direct caller is the candidate block at `0x139cc`, which sets
`r0` to the record pointer and calls `0x17b88`. This is candidate-static call
site evidence, not proof of runtime reachability or invocation.

## `0xa15c` tail-call target

The independent entry at `0xa15c` has a prologue, multiple return paths, and a
call to `0x17ad8` at `0xa166`. Its reachable instruction span ends at
`0xa1ec`; the literal words at `0xa1ec` and `0xa1f0` extend the catalog span to
the next independently cataloged entry at `0xa1f4`, for 152 bytes total.

The raw body establishes these effects:

- Load a context pointer from `[r0+0x14]`; return `-0x86` if null.
- Call `0x17ad8` with incoming `r0/r1`; return `-1` when its low-word bit-6
  result is nonzero. That helper writes the flag to `r0` and leaves `r1`
  untouched. For this tail-call, `r1=8` remains live, while the later
  semaphore-timeout words are separately set in `r2/r3` to `-1/-1`.
- Read the literal pointer `0x20009c91` from the word at `0xa1ec`; its role is
  left unnamed. When its byte is nonzero, call semaphore take/give around the
  remaining path.
- Test bit 5 at context `+0x64`. If already set, return zero after optional
  semaphore give.
- If context word 0 is zero, store the incoming `r0` there and initialize a
  48-byte work record at context `+0x30` with the Thumb pointer `0x00017b2f`
  from the literal at `0xa1f0` (entry `0x17b2e`).
- If the byte at context `+0x68` is nonzero, clear context `+0x28` and atomically
  set bit 5. Otherwise call the indirect function pointer at context `+0x6c`
  with context word 0. A nonnegative result sets the byte at `+0x68`, clears
  `+0x28`, and atomically sets bit 5; a negative result is returned without
  those state changes.

The `0xa1ba`–`0xa1c8` loop is raw `LDAEX` / `ORR #0x20` / `STLEX` with retry
on nonzero store-exclusive status. The source reconstruction expresses that
retry explicitly rather than retaining Ghidra's fabricated `halt_baddata()`.
The exact ownership of the literal words is supported by their PC-relative
loads and the next entry at `0xa1f4`; this remains analysis of the candidate
image, not confirmation of live state or board behavior.

## Review-driven register-flow clarification

A bounded raw recheck resolved the `0x17ad8` / semaphore-call ABI concern:

- `0x17ad8` is a 16-byte helper that reads the flag word with `LDA`, extracts
  bit 6 into `r0`, and returns. It does not write `r1` and does not call the
  adjacent `0x17ae8` helper; the load/bit extraction is inline.
- The helper's former `undefined8` source model incorrectly packaged the
  preserved incoming `r1` as a high return word. The corrected reconstruction
  returns only the one-word flag. Callers retain their own `param_2` local.
- In the `0xa15c` path, `r1` remains live across the helper call, but the
  semaphore timeout is set separately in `r2/r3` to `0xffffffff/0xffffffff`.
  The raw `z_impl_k_sem_take` body at `0x140e4` tests and forwards `r2/r3`; its
  incoming `r1` is not the timeout. In the other known caller at `0x9f30`, the
  preserved source-level `param_2` is used as an index.
- The hash-pinned regression test checks these bounded raw instruction
  patterns and the corresponding source/manifest text. It does not execute the
  C reconstruction or prove runtime reachability.

## Catalog/source changes

- `0x17b88` is now `guard_work_item_on_flag8_then_tailcall_handler`, 32 bytes,
  `raw-reconstructed`.
- `0xa15c` is now cataloged as `run_pending_work_item_under_semaphore_guard`,
  152 bytes, `raw-reconstructed`.
- Moved the handler reconstruction into its address-range source file, replaced
  the former merged body with the wrapper, and corrected the dispatcher source
  call at `0x139a4`.
- Added hash-pinned raw/source/manifest regression tests in
  `tests/test_work_item_guard_split_round200.py`.

## Verification and limits

The focused tests passed 2/2 after a demonstrated RED state caused by the stale
160-byte manifest row and missing `0xa15c` catalog entry. The full Python suite
passed 263/263; `kb-core` passed 120/120; clippy passed; and the Cortex-M33
release ELF was verified as ARM EABI5 / `armv8-m.main` (7,868 text / 4 data /
8 BSS). The progress generator reports 1,028/1,028 named source definitions;
that catalog metric is not proof of a complete raw census or hardware parity.
`git diff --check` is rerun after final tracking edits.

A read-only macOS IORegistry query found no currently enumerated device matching
VID `0x361d` / PID `0x0200`; only USB host controllers were present in the
sanitized tree output. Therefore the passive configuration-descriptor capture
could not proceed. No USB report, device reset, or mutating operation was
attempted. Actual CPro USB configuration descriptors, physical sensor mapping,
firmware execution, and hardware parity remain unverified.
