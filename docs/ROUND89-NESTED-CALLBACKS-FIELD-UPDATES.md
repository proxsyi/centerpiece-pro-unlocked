# Round 89: nested callback routing and field updates

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added `0x1d02e`: `dispatch_nested_callbacks_and_update_fields`

Span `[0x1d02e,0x1d0c4)` (150 bytes). The entry saves `{r3,r4,r5,lr}`; the null-`r1` path returns the incoming `r0`. Otherwise it keeps the original descriptor in `r5`, loads `owner = [r1+4]`, and initially uses `context = [owner]`.

Observed conditional flow:

- If the nested table slot `+0x44` exists, call it with `r0=context`, incoming `r1/r2`. A zero result returns; nonzero continues. Then call the `+0x40` helper on `context`, forwarding `r1/r2`; a zero result returns.
- If table slot `+0x34` exists, call it with `context` and the then-current `r1/r2`. A zero result skips the timer call and proceeds to slot `+0x24`; nonzero continues to `0x1cf0a`. If `+0x34` is absent, it also calls `0x1cf0a(owner)`. That call's result is discarded before reloading `context` and checking slot `+0x24`.
- If slot `+0x24` exists, call it with `context` and residual `r1/r2`; a zero result returns, while nonzero continues. If absent, continue directly.
- Reload `owner` from the saved descriptor. If its halfword at `+0x50` is nonzero, optionally call table slot `+0x14` with `(context, owner[+0x0c], count)`; if absent, use `-88`. Subtract the result from the halfword (store truncated to 16 bits), add it to the word at `owner+0x0c` with 32-bit wrap, and return the result in `r0`.
- If the halfword is zero, set `r2=0` and optionally call slot `+0x30` with `(context, residual r1, 0)`. A zero callback result returns; absent/nonzero continues. Set `owner[+0x0c] = owner+0x52`, call `0x1cf8e(owner, residual r1/r2)`, discard its `r0`, reload `owner`, restore saved registers, and tail-branch to `0x1cfb0` with the then-current `r1/r2`.

The initial `r1/r2` are tracked as explicit inputs. Indirect calls may alter them; after such calls their values are represented as unresolved extra outputs rather than guessed. No higher-level meaning is assigned to the table slots or callback results.

## Entry and boundary evidence

A Thumb-tagged pointer `0x1d02f` is present at literal address `0x132bc`; the raw caller at `0x13240` loads it into `r1` and calls helper `0x1cf62` with `r0=[r4]`, `r2=r5`. That helper only tailcalls a nested table `+0x48` target if present, so this is a conditional pointer route, not proof that `0x1d02e` executes at runtime. The candidate itself begins with a register-save prologue, its ordinary returns converge on `0x1d08a`, the final loop branch at `0x1d0c2` returns within the span, and the independently cataloged wrapper begins at `0x1d0c4`.
