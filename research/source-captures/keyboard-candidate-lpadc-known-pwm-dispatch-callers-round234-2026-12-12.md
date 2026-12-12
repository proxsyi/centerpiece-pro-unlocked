# Round 234 — known direct dispatcher callers under the PWM manager object

Date: 2026-12-12\
Evidence class: candidate-static raw-image words and bounded forced-Thumb disassembly.\
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`\
SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`

## Scope and safety

Offline inspection only. No HID access, keyboard I/O, reset, write, erase, flash, parity operation, or runtime observation occurred.

## Manager and method-table data

Candidate object `0x1e608` begins with words `(0x23b49, 0x22494, 0x224ac, 0x20001472)`: descriptor pointer `0x22494` at `+4`, method-table pointer `0x224ac` at `+8`. The descriptor at `0x22494` is `(count=1, child-array=0x2249c)`, and its one candidate child pointer is `0x1e5d8`. The table at `0x224ac` contains Thumb-tagged method pointers including `0x19239` (entry `0x19238`, period/pulse operation) and `0x1927d` (entry `0x1927c`, duty-cycle operation), which contain the two previously identified direct calls to dispatcher `0x1858`.

Candidate child object `0x1e5d8` has table pointer `0x22518` at `+8`. This differs from the ADC registry row `0x1e590`, whose table pointer is `0x223b0` at `+8`; both candidate objects and their table pointers are separate values.

## Conditional register/dataflow at the two callers

At `0x19238`, raw code loads the descriptor from `[r0+4]`, reads its count, compares that count against incoming index `r1`, and branches to the error return when `count <= index` (`BLS` at `0x19240`). On a valid path it loads the child-array pointer from descriptor `+4`, computes `index*16`, loads `r0` from that indexed array position at `0x19272`, then calls dispatcher `0x1858` at `0x19274`.

At `0x1927c`, raw code similarly loads descriptor `[r0+4]`, compares its count to incoming index `r1`, and rejects `count <= index` (`BLS` at `0x19288`). It loads the array pointer from descriptor `+4`, computes `index*16`, loads `r0` from the indexed array at `0x192b0`, and calls `0x1858` at `0x192b4`.

Therefore, **if** either method is entered with `r0=0x1e608`, its one-element descriptor permits only index 0; both bounded method paths then load the sole child pointer `0x1e5d8` into `r0` for `0x1858`. That child has operation-table pointer `0x22518`, not the ADC row's table `0x223b0`. This narrows the two known direct-call paths under that specific manager-object argument; it does not establish actual method invocation or the callers' runtime `r0` values.

## Limits

The trace does not prove that every indirect or computed route to `0x1858` uses manager object `0x1e608`, nor does it exclude other objects, indexes, or runtime-mutated arrays. No whole-image indirect-caller census, runtime dispatch, live LPADC values, complete writer set, physical channel mapping, or hardware parity is established. Do not generalize this bounded PWM-manager path to all possible dispatcher inputs.

## Regression

`tests/test_lpadc_known_pwm_dispatch_callers_round234.py` pins the candidate hash, manager/descriptor/child/table words, both bounded caller instruction sequences, and the conditional index-zero child selection. Focused test: **1 passed**.
