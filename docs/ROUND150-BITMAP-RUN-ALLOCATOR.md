# Round 150 — bitmap-backed 64-byte run allocator at `0x109b8`

## Result

Renamed the existing 120-byte function at `0x109b8` to `claim_first_fit_run_of_64_byte_units_for_size`. The exact raw extent is `[0x109b8,0x10a30)`; the entry begins with `ADD.W r3,r0,#63` before saving registers. The bytes have SHA-256 `e4a1e89d37e8d5d3adcfcfc6ec7543c560121f3300a4d3551346dcc82cfbeaf5`.

The function rounds the 32-bit input size upward to 64-byte units, searches the bitmap from slot 0 for the first contiguous free run, marks each selected bit, and returns `0x40100180 + first_slot * 0x40`. It returns zero when its scan reaches slot `0xd0` (208) without finding a run. A zero-size request produces a zero-unit run at the base and marks no bits; the name does not assert that zero-size input fails.

Literal resolution (Thumb PC base aligned to four bytes):

| Load | Pool address | Bytes | Little-endian value | Use |
|---|---:|---|---:|---|
| `0x109d4: LDR r5,[pc,#88]` | `0x10a30` | `77 9c 00 20` | `0x20009c77` | Byte-bitmap base; code tests and sets individual bits |
| `0x109ec: LDR r0,[pc,#68]` | `0x10a34` | `80 01 10 40` | `0x40100180` | Returned address base |
| `0x10a1c: LDR r6,[pc,#16]` | `0x10a30` | `77 9c 00 20` | `0x20009c77` | Same bitmap while marking the selected run |

Both words are outside the function extent. The scan limit `0xd0` supports 208 slots (26 bitmap bytes); no peripheral or physical-memory identity is inferred for either literal.

The critical-section instructions are `MRS r4,BASEPRI; MSR BASEPRI_MAX,r2` with `r2=0x20; ISB`. Both success and failure paths restore the saved `BASEPRI` and execute `ISB` before returning. The source pseudocode now represents these as special-register intrinsic abstractions (`getBasePriority`, `setBasePriorityMax`, `setBasePriority`); these are not claims of additional firmware call targets. Removed the decompiler-inferred privilege-mode tests, which are absent from the raw path.

## Callers and ABI

A full-image direct-`BL` scan found exactly four calls, each supplying the requested size in `r0`:

- `0x10ace`, `0x10ad6`, `0x10ade` in cataloged caller `[0x10aa0,0x10b32)`; each sets `r0=0x40` before the call and stores the returned `r0`.
- `0x1b70e` in cataloged caller `[0x1b590,0x1b92c)`; the caller computes the size in `r0`, calls the function, checks for zero, then stores the returned value. Source passes `(uVar9 + 0x3f & 0xffc0) << 1`.

All four source calls now use the one-argument ABI. No caller function was renamed or added in this round.

## Validation and limits

- Test-first regression: focused Round 150 tests **3/3 passed**; full repository suite **50/50 passed**.
- Official progress generator: **720/979 (73.54%)**, 259 unnamed. The provisional 75% threshold remains 735, 15 more names at the current denominator. Strict tally excluding 14 `thunk_FUN_########` placeholders: **706/979**.
- Treemap: 21 modules. All 979 manifest rows reconcile to 979 source headers with no duplicates, missing/extra entries, address/name/size mismatches, parse failures, or ordering errors. `git diff --check` is clean. Firmware SHA-256 is unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
- The complete raw census remains provisional; known gaps and overlaps mean manifest/source agreement does not establish binary completeness.
- Static/offline only. No device interaction, firmware build, flash, reset, commit, push, deployment, or Photon notification occurred; the 75% notification threshold has not been reached.
