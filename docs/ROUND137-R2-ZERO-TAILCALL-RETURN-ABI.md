# Round 137 — R2-zero tail wrapper and return ABI

## Result

Renamed the existing six-byte entry at `0x1a196` to `tailcall_0x1a0c6_with_r2_zero` and corrected its source return model. Coverage is **702/976 (71.93%)** in the provisional catalog: 274 rows remain unnamed, and 30 additional names reach the provisional 75% threshold of 732. The 100% goal is not complete.

## Raw behavior

The exact Thumb interval is `[0x1a196,0x1a19c)`:

```text
0x1a196  MOVS r2,#0
0x1a198  B.W  0x1a0c6
```

This forwards incoming `r0` and `r1`, replaces `r2` with zero, and tail-branches to `0x1a0c6`. Its `r0` result is the target's result, not `void`. The prior entry returns at `0x1a194`; the next cataloged entry starts at `0x1a19c`.

The raw target at `0x1a0c6` spans 186 bytes, `[0x1a0c6,0x1a180)`. Its entry uses `r0` as the state/context pointer, `r1` as the word-output pointer, and `r2` as an optional byte-output pointer; it returns a zero/nonzero status in `r0`. The wrapper's literal zero disables that optional output. The target does not consume an incoming fourth register or stack argument. Its direct call at `0x1a1ae` sets `r2` from the caller's fourth parameter, checks `r0`, and reads the output word only on the nonzero path.

The byte-fetch helper at `0x1a0a8` receives `r0` and `r1`; it sets `r2=1` itself before its indirect callback. The source model no longer forwards unsupported extra arguments to that helper.

## Callers and source corrections

A full-image Thumb disassembly scan found nine direct `BL` callers of `0x1a196`: `0x1a200`, `0x1a21c`, `0x1a26a`, `0x1a284`, `0x1a302`, `0x1a352`, `0x1a39c`, `0x1a3da`, and `0x1a47e`. Each supplies the context in `r0` and a stack output location in `r1`; each tests or otherwise uses the returned `r0` status. The nine source calls now pass only those two consumed arguments.

Updated `src/rpc_registry.c` and `MANIFEST.csv` together. The wrapper now returns `FUN_0001a0c6(param_1,param_2,0)`. Corrected `FUN_0001a0c6` to its three-register input model and corrected its direct caller at `0x1a19c` to pass the actual `r2` optional-output pointer.

## Boundary caveat

Bytes `[0x1a180,0x1a196)` contain additional code-like instructions not represented as a catalog row. They are not included in the wrapper extent, and this round does not claim their entry boundary or function identity. The raw census and 976-row denominator remain provisional.

## Validation and safety

- `python3 tools/progress.py`: 702/976 (71.93%); 274 unnamed.
- `python3 tools/treemap.py`: generated 21 modules.
- `python3 -m unittest discover -s tests`: 1/1 passed.
- `git diff --check`: clean.
- Source ABI audit: all nine wrapper calls have two arguments; both direct target calls have three; both byte-fetch helper calls have two; the renamed identifier has no remaining source or manifest references.
- Firmware SHA-256 unchanged: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

Static/offline analysis only. No device interaction, firmware build, flash, reset, commit, or push. Hardware metrics are unchanged. The requested 75% Photon notification threshold has not been reached, so no message was sent.