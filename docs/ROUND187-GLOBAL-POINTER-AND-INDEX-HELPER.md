# Round 187 — pointer replacement and indexed-state initializer

## Reconstructed entries

### `0x758c`: `replace_global_pointer_0x20006548_with_0x20878`

The raw instruction extent is 110 bytes, `[0x758c,0x75fa)`. It begins with a register-save prologue and ends with the two status-return paths converging on `pop {r3,r4,r5,pc}`. The NOP at `0x75fa` and literal pool `[0x75fc,0x760c)` are outside the function; the literal words resolve to `0x20006548`, `0x00020878`, `0x20006428`, and `0x000074bd`. The next entry, `0x760c`, has its own prologue.

Observed behavior:

- A null input returns `-19`. If the input already equals the word at `0x20006548`, the function returns zero without replacing it.
- For a different, non-null input, any existing pointer's `+8` object may trigger an indirect hook from the object's table at offset `+4`, then `clear_flag_bit2_and_follow_chain_until_unset_or_check_fails` is called on that object. The hook's `r1`/`r2` inputs are residual caller values and remain explicitly unresolved.
- The function calls the new `0x168ca` helper with `(0, 0 or 0xed, 68, 0x20006428)`. The second value is zero only when the input is exactly `0x20878`; other inputs cause the helper to return `-22` after the old-object cleanup path.
- On success it stores the input at `0x20006548`. If the stored object's `+8` pointer is non-null, it calls `release_reference_chain_recursively_and_run_callback_or_schedule_work` with that pointer. A negative status is returned. Otherwise it invokes the observed indirect callback slots; the first receives `r1=0x74bd`, while residual callback registers are not assigned unsupported meanings.
- Successful completion returns zero.

The name describes the fixed global-pointer update supported by the successful changed-pointer path. The roles of the pointed-to object and indirect hooks are not inferred.

### `0x168ca`: `write_zero_based_index_sequence_at_r3_for_r2_words_if_r0_and_r1_zero_else_minus22`

This is a distinct 26-byte function, `[0x168ca,0x168e4)`, immediately after the 102-byte path routine at `0x16864`. It returns `-22` if `r0 | r1` is nonzero. Otherwise, it stores each loop index `0..r2-1` at `r3[index]` and returns zero. In the verified caller at `0x75c2`, the arguments are `r0=0`, `r1=0` only for input `0x20878` (otherwise `0xed`), `r2=68`, and `r3=0x20006428`; thus the successful path writes the zero-based sequence, not a zero-fill. The adjacent branch at `0x168e4` is outside this extent.

## Caller ledger and remaining leads

- `0x7614` is a `BL` from the cataloged `0x760c` wrapper, which passes `0x20878`; this independently supports the `0x758c` entry and ABI.
- `0x75c2` is the sole raw `BL` to `0x168ca`, now contained in the cataloged `0x758c` body with its four arguments resolved.
- A raw `B.W` at `0x7676` also targets `0x758c`, from a gap wrapper beginning at `0x7674` that loads `0x20878`. Its inbound branches at `0x76ac` and `0x168e4` are in uncatalogued intervals; they remain leads, not verified caller mappings.
- The `0x7cd2` raw call to `0x760c` remains within an uncatalogued caller interval beginning at `0x7ca0`; it is not counted as a verified caller.
- The Round 181 external call to `0xa05c` at `0x75d0` is now inside the bounded `0x758c` function. No registration or runtime-dispatch claim is made for the indirect hook pointers.

## Verification

- Test-first focused tests for Rounds 181, 182, 186, and 187: 15/15 passed.
- Full suite: 202/202 passed.
- Official progress: **789/1008 (78.27%)**, with **219 unnamed**.
- Manifest/source headers reconcile 1008/1008, with no duplicates, mismatches, or extra headers.
- Adjacent-predecessor extent sweep: 555 gaps, 20 overlaps, 31,772 uncovered bytes; census remains provisional.
- Existing order inversions remain untouched: manifest `0x84f8 → 0x833c`; source `module_00008000_00009fff.c` `0x85ac → 0x8324`; source `module_0000e000_0000ffff.c` `0xfc60 → 0xfbd0 → 0xfb30`.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- Hardware metrics unchanged: 15/38 normal-mode commands live; 259,584/262,144 bytes backed up/hash-verified; 0/10 write-class operations tested.
- Static/offline only; no device interaction, build, flash/reset, commit, push, or deployment.
