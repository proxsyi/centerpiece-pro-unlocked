# Round 122 — KSCAN- and calibration-gated LPADC reader

Static/offline reconstruction only. Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`; SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Reconstructed entry and boundary

The new entry at `0x314c` is 56 bytes, `[0x314c,0x3184)`. Its prologue saves `{r3,r4,r5,lr}` and copies incoming `r0`/`r1` to `r4`/`r5`. The final normal path restores those arguments, restores the caller's link register, and tail-branches to the already cataloged `read_nine_scaled_lpadc_samples` at `0x2ee4`. The next cataloged entry starts at `0x3184` with `push {r4,lr}`. The words at `0x317c` and `0x3180` are literal-pool data, not instructions; the raw function does not cross the next entry.

The preceding 46-byte interval `[0x311e,0x314c)` does not establish another function entry. `0x311e` is a NOP halfword, followed by an 11-word literal pool at `0x3120`–`0x3148`. Every pool word is independently referenced by a PC-relative `LDR` from the preceding `FUN_00003064` code at `0x3066`, `0x308a`, `0x308c`, `0x309c`, `0x30ae`, `0x30b2`, `0x30de`, `0x30f0`, `0x3102`, `0x3112`, and `0x311a`. The pool ends exactly at the separately supported `0x314c` prologue.

## Conditions, messages, and return paths

At `0x3152`, the function calls the boolean helper at `0xeb88`; a nonzero result branches to the first message path. At `0x3158`, it calls `is_global_state_byte_nonzero` at `0x3c6c`; a nonzero result branches to the second message path. Each path passes one string pointer to `write_c_string_and_lf_via_callback` at `0x14f54`, ignores that helper's return, and returns `-22` (`mvn.w r0,#21` produces `0xffffffea`). The first check's condition name remains unresolved; the branch's message is the direct evidence for the KSCAN label. The second check is likewise described by its branch message, not by an inferred global-variable identity.

| LDR instruction | Thumb literal PC base | Displacement | Pool address / file offset | Little-endian word | Raw C string |
|---|---:|---:|---:|---:|---|
| `0x316a: ldr r0,[pc,#16]` | `0x316c` | `+0x10` | `0x317c` | `0x0001ea40` | `[!] KSCAN is running, please stop it first` |
| `0x3176: ldr r0,[pc,#8]` | `0x3178` | `+0x8` | `0x3180` | `0x0001ea6c` | `[!] CALIBRATION is ongoing, please stop it first` |

The string bytes were read from the corresponding firmware offsets through their NUL terminators. When both checks return zero, the original `r0` and `r1` are restored and forwarded to `0x2ee4`; its return value is returned to the original caller. The callee consumes those two inputs: the first is forwarded to `0x1ed0`, and the second is the output base. Its raw body writes nine 32-bit scaled values at offsets `0` through `32` and returns zero. Incoming `r2`/`r3` are not used as target inputs. The first argument's higher-level meaning is not established here.

## Direct-caller evidence

There are 12 distinct raw direct `BL` sites to `0x314c`; each checks or retains the returned status:

| Call site | `r0` at call | `r1` at call |
|---|---|---|
| `0x58f0` | `0` | `sp+4` |
| `0x592a` | `2` | `sp+4` |
| `0x5948` | `3` | `sp+4` |
| `0x5966` | `4` | `sp+4` |
| `0x5984` | `5` | `sp+4` |
| `0x59a2` | `6` | `sp+4` |
| `0x59c0` | `7` | `sp+4` |
| `0x59ec` | `8` | `sp+4` |
| `0x5a22` | `r4` loop counter, initialized to `0` and iterated through `8` | `sp+4` |
| `0x5b5e` | word loaded from an indexed table | `sp+36` |
| `0x5d5a` | `2` | `sp+36` |
| `0x5eaa` | `2` | `sp+36` |

The target writes nine words (36 bytes); the observed stack-buffer offsets leave at least that much space in the three call patterns. These raw callers lie in uncataloged gaps, so this round catalogs the callee only and does not invent caller-function boundaries or names.

## Validation snapshot

- Coverage: 686/971 (70.65%), with 285 unnamed entries. The current 75% threshold is 729 names, 43 additional names from this snapshot.
- Adjacent-extent sweep: 545 positive gaps and 29 overlaps; raw census completeness remains provisional.
- All 971 manifest rows reconcile to unique source headers with matching names and sizes; manifest and per-file source-header ordering checks pass.
- `python3 tools/progress.py` and `python3 tools/treemap.py` completed; the treemap contains 21 modules.
- `python3 -m unittest discover -s tests`: 1 test passed. `git diff --check`: clean.

No device interaction, firmware build, flash, reset, commit, or push was performed.