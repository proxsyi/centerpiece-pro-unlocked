# Round 87: nested table offset-0x48 helper and callback dispatcher

Date: 2026-12-06

Static/offline only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Added `0x1cf62`: `tailcall_nested_table_offset48_or_return_input`

Span `[0x1cf62,0x1cf6e)` (12 bytes). It loads the target through input `+8` and table offset `+0x48`. A null table or slot returns the original `r0`; otherwise `bx r3` tail-branches while preserving `r0/r1/r2`. The direct callers are `0x13240` and `0x132aa`. At `0x13240`, `r0` is loaded from `[r4]`, `r1` receives the Thumb pointer `0x1d02f` from literal `0x132bc`, and `r2` receives `r5`. At `0x132aa`, `r0` is copied from `r3`, `r1` receives Thumb pointer `0x1cff5` from literal `0x132c8`, and `r2` again receives `r5`. The target remains conditional on the runtime table slot.

## Added `0x1cff4`: `dispatch_table44_then_table40_table34_or_1cf0a`

Span `[0x1cff4,0x1d02e)` (58 bytes). Entry saves `{r3,r4,r5,lr}`; the null-`r1` path returns incoming `r0`. Otherwise it loads `owner = [r1+4]` and `context = [owner+4]`. It optionally calls the target at `context->table+0x44` with `(context,r1,r2)` and returns if that result is zero. It then calls the offset-`0x40` helper on `context`, forwarding `r1/r2`, and returns if the result is zero. Next it optionally calls `context->table+0x34` with `(context,r1,r2)` and returns on zero. Remaining paths restore saved registers and tail-branch to `0x1cf0a` with `owner` in `r0` and incoming `r1/r2` preserved. Round 88 reconstructs that target separately; see `docs/ROUND88-TIMER-TABLE18-RESULT-UPDATE.md`. The next independent prologue starts at `0x1d02e`.

A Thumb pointer to `0x1cff4` is present at literal address `0x132c8` and is passed in `r1` at `0x132aa` to the helper at `0x1cf62`. This establishes a pointer reference, not unconditional runtime invocation; the actual target depends on the nested table's `+0x48` slot. The referenced entry's behavior is now documented separately in Round 88.

## ABI correction carried forward

The Round 85 helper at `0x1cebc` leaves `r1/r2` unchanged before `bx r3`. Its source signature now explicitly forwards these values to the offset-`0x40` target; their higher-level meanings remain unresolved.
