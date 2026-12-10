# Round 155 — exact-word pointer selector

## Reconstructed entry

- Address: `0x9be0`
- Extent: `[0x9be0, 0x9bee)` — 14 bytes
- Name: `select_r0_plus_8_if_first_word_is_0x2220c_else_zero`
- Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, analyzed offline as zero-linked Thumb code
- Raw bytes: `02 68 03 4b 9a 42 0c bf 08 30 00 20 70 47`

The instructions load the 32-bit word at `[r0]`, load the comparison value through the PC-relative literal at `0x9bf0`, compare the words, and return `r0 + 8` on equality or zero otherwise. Decoding the pool word at `0x9bf0` as little-endian gives `0x0002220c`. The 14-byte code body ends at `BX LR` at `0x9bec`; the NOP at `0x9bee` and the pool word are outside the entry.

## Caller and ABI

A full-image Thumb-2 `BL` scan found one direct call to `0x9be0`, at `0x1751a`. It is inside the exact cataloged caller extent `[0x17516, 0x17536)`, `FUN_00017516`. The caller first saves incoming `r1` in `r4`; it leaves incoming `r0` unchanged before the call. Thus the target receives the caller's first argument in `r0`, with no argument in `r1` required by the target.

The caller checks the returned pointer. On nonzero, it reads the byte at the returned `r0` address, writes the observed 16-bit values `2` and `1` plus that byte to its output record, and returns zero. On zero, it returns `0xffffff7a`. The source call was corrected to pass `param_1`; the source target already modeled the one-pointer input and `r0 + 8`/null result.

## Verification and limits

- Added `tests/test_pointer_selector_round155.py` before the source/catalog edits. The first focused run failed on the old manifest name and missing caller argument, while the raw instruction/literal check passed (3 tests, 2 expected failures).
- Focused regression suite after the edit: 3/3 passed. It checks the exact extent/bytes and pool value, one raw direct caller and its containing manifest entry, pre-call `r0` preservation, the target signature/name, and source argument forwarding.
- No semantic interpretation beyond the observed exact-word test and pointer return is claimed. The caller remains address-named; this reconstruction does not establish runtime reachability of the caller.
- Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, push, or deployment.
