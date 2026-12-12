# LPADC timer-stop caller extent reconciliation — Round 227 (2026-12-12)

## Scope and pinned candidate

Offline, read-only reconstruction of `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Round 226 found the only decoded direct `BL` to `z_impl_k_timer_stop` at `0x18bf4`, beyond the then-cataloged end of `process_lpadc_conversion_result_and_signal_completion` (`0x18bf0`). This round follows the raw branch predecessors and the continuation before changing that boundary.

## Reachable continuation and timer call

The bounded entry starts at `0x18b1e`. Its residual-mask branch at `0x18b7e` returns through `0x18be6` when the mask remains nonzero. If it is zero, the candidate path proceeds through the completion/callback checks. Both the callback-result branch at `0x18b9c` (`beq.n 0x18bea`) and the fallback comparison branch at `0x18ba8` (`bls.n 0x18bea`) reach the later block at `0x18bea`.

Exact bytes and forced-Thumb decodings for the continuation:

| Address | Bytes | Instruction | Effect relevant to boundary |
|---:|---|---|---|
| `0x18bea` | `d4 f8 90 30` | `ldr.w r3,[r4,#144]` | Load the `+0x90` guard |
| `0x18bee` | `1b b1` | `cbz r3,0x18bf8` | Skip timer stop if guard is zero |
| `0x18bf0` | `04 f1 10 00` | `add.w r0,r4,#16` | Pass `r4+0x10` as timer pointer |
| `0x18bf4` | `04 f0 ad fe` | `bl 0x1d952` | Direct call to `z_impl_k_timer_stop` |
| `0x18bf8` | `04 f1 60 00` | `add.w r0,r4,#96` | Pass semaphore at `r4+0x60` |
| `0x18bfc` | `fb f7 4c fa` | `bl 0x14098` | Call semaphore give helper |
| `0x18c00` | `f1 e7` | `b.n 0x18be6` | Unconditional transfer to common epilogue |

At function entry, `0x18b24` loads `r4=[r0+16]`; the source model calls this context `iVar5`. Thus the timer argument passed at `0x18bf4` is `iVar5+0x10`. The timer stop is conditional: the branch to `0x18bea` must be taken and `[r4+0x90]` must be nonzero. This supports a bounded candidate caller path; it does not prove the function or branch executes on hardware.

Because the last instruction in this continuation is the unconditional branch at `0x18c00`, the reconstructed entry span is `[0x18b1e,0x18c02)`, 228 bytes. The next cataloged function starts at `0x18c06`. The four intervening bytes remain unassigned:

- `0x18c02`: `00 20` — `movs r0,#0`
- `0x18c04`: `70 47` — `bx lr`

An unaligned full-image word scan found `0x00018c03` (a Thumb-tagged pointer-shaped value) only at `0x223bc`; `0x00018c07`, targeting the neighboring cataloged entry at `0x18c06`, occurs at `0x223c8`. This is candidate entry-reference evidence only. Table ownership/use and invocation are unresolved, so no function row was added for `0x18c02` and `[0x18c02,0x18c06)` remains a four-byte gap.

## Exclusive-loop correction in the source model

The same bounded entry contains this exact sequence:

| Address | Bytes | Instruction |
|---:|---|---|
| `0x18bd4` | `d0 e8 ef 3f` | `ldaex r3,[r0]` |
| `0x18bd8` | `5a 1e` | `subs r2,r3,#1` |
| `0x18bda` | `c0 e8 e1 2f` | `stlex r1,r2,[r0]` |
| `0x18bde` | `00 29` | `cmp r1,#0` |
| `0x18be0` | `f8 d1` | `bne.n 0x18bd4` |
| `0x18be2` | `01 2b` | `cmp r3,#1` |
| `0x18be4` | `f3 dc` | `bgt.n 0x18bce` |

The source model previously represented this path as `halt_baddata()` and an unconditional trigger-helper call. That was a decompiler misrecognition of the exclusive sequence. The bounded source now uses an explicitly pseudocode-only `exclusive_decrement_word_and_return_previous` abstraction (not a firmware call), then models the signed `BGT` gate as `(int)uVar3 > 1`. The raw `LDAEX`/`STLEX` instructions, retry branch, and comparison are pinned by the regression test; the abstraction is not implemented or wired into the Rust firmware.

## Candidate-static conclusions and limits

- `0x18bf4` is no longer a manifest-gap decoding: it belongs to the bounded `process_lpadc_conversion_result_and_signal_completion` entry `[0x18b1e,0x18c02)` and is reached on the conditional raw CFG described above.
- The pinned forced-Thumb whole-image listing still contains one decoded direct `BL` to `0x1d952`, at `0x18bf4`. This is a decoded static transfer, not runtime execution.
- The callback target loaded by `z_impl_k_timer_stop` from timer offset `+0x24`, any writer/registration of that field, and its runtime value remain unknown.
- The possible entry at `0x18c02` remains a separate lead; its pointer-shaped word does not prove registration or invocation.
- No firmware bytes, Rust behavior, or hardware state changed. No HID/device access, reset, write, erase, flash, parity operation, staging, commit, or push occurred.

## Verification

- TDD regression: the initial test failed because the manifest still ended the entry at `0x18bf0` with status `ok`. A later fixture check caught a reversed byte order in the 32-bit `LDAEX`/`STLEX` encodings; it was corrected against direct image-byte slices before final verification. After the boundary/source correction, the Round 226 and Round 227 focused tests passed **3/3**.
- `python3 tools/progress.py`: **1,030/1,030** named definitions; 15/38 normal-mode commands historically confirmed live; 259,584/262,144 flash bytes backed up; 0/10 write-class operations tested.
- `python3 tools/treemap.py`: **21 modules**.
- Full Python unittest suite: **350 passed, 0 failed**.
- Rust inputs unchanged; Rust tests, clippy, and Cortex-M33 build were not rerun.
- Staged and unstaged `git diff --check` passed at the verification checkpoint. No hardware or parity evidence was produced.
