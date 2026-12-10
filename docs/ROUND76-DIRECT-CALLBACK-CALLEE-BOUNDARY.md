# Round 76: bound direct callback/configuration callee at 0x1316c

Date: 2026-12-06

Static/offline raw-instruction audit only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Boundary and caller

The pinned image hash is `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. The bounded span is `[0x1316c,0x132cc)`, 352 bytes. `0x1316c` begins with a separate stack-frame prologue; the code path reaches its error/return block at `0x131a8`, and literal loads near the tail reference the pool at `0x132bc`–`0x132cb`. The next entry at `0x132cc` begins another register-save prologue. Raw disassembly of the full image finds one direct BL into `0x1316c`, at `0x1313a`; no manifest row or source header exists there.

The caller at `0x1313a` supplies `r0` as the indexed slot pointer, `r1`–`r3` from the saved inputs, and two stack words copied from the caller's incoming stack arguments. The callee snapshots `r1`–`r3`, reads the two stack words, and forwards values into an indirect callback frame. A six-argument C-style call is consistent with the observed caller setup, but parameter types/meanings are not established.

## Behavior directly visible

The body stores the low byte of the first saved register argument at context offset `0x0c`, rejects values above 1 with `-134`, calls `0x1d220` on two words reached through the object at context offset `+4`, and uses nested loaded pointers to invoke an indirect callback via `blx r3` with `sp` as its argument. Missing/failed callback paths return `-21`; failed preliminary helper checks return `-19`. Additional raw paths use a `0x9600` threshold, unsigned division, the constant `1002`, and helper calls to `0x1cf62`, `0x1d93a`, `0x1cfb0`, and `0x1ced6`, while updating fields at offsets including `+8`, `+12`, `+0x4c`, and `+0x50`.

## Naming decision and limits

This round does not add a function name or source body: the six-argument setup and callback/update behavior are bounded, but the complete branch/data interpretation is not yet reconciled enough for a local behavior label. Keep `0x1316c` as an uncataloged census target for now rather than using the candidate name `context_callback_and_update` without fuller body review. The separate large function at `0x132cc` remains uncataloged as well. No vendor, RTOS, or domain attribution is made.
