# Round 75: recover indexed context-slot setup extent

Date: 2026-12-06

Static/offline reconstruction only. No firmware execution or device interaction, build, flash, reset, commit, or push.

## Change

Corrected the truncated catalog/source entry at `0x00013080` to `configure_indexed_context_slot`, size 236 bytes (`[0x13080,0x1316c)`). The former 74-byte extent ended at `0x130ca`, in the middle of the live control flow. The next address, `0x1316c`, begins a separate direct-call target with its own register-save prologue. Literal words at `0x13164` and `0x13168` belong to the preceding function's final pool; they resolve to `0x20000d00` and Thumb pointer `0x0001ce2d`.

## Raw behavior supported

The function truncates its first argument to a byte and accepts indices 0 or 1. It computes a slot at base `0x20000d00` plus `index * 0x280`, uses LDAEX/STLEX retry loops to set and later clear bit 0 at slot offset `0x18`, and calls helpers at `0x1d3f4`, `0x1d402`, `0x1d508`, and `0x1d212`. The `0x1d508` call receives the slot address plus `0x48` and pointer `0x0001ce2d`. The function clears words at offsets `0x274` and `0x278`, clears byte `0x0d`, and on success stores a byte at offset `0x27c` and a word at `0x14`.

The second argument is tested against 0, 1, and 2: values 0–1 invoke the direct callee at `0x1316c`; 2 skips that call; larger unsigned values return `-134`. Other observed failure returns are `-22`; the success path returns zero. Helper semantics and the identity behind pointer `0x0001ce2d` are not inferred.

## Caller/ABI correction

Raw caller instructions at `0x5ef4`–`0x5f0c` set `r0` to the index, load `r1`–`r3` from the table whose base literal is at `0x5f2c`, place two more words at the outgoing stack pointer, and call `0x13080`. Thus the source call has six arguments; its prior seventh `param_3` argument was not supplied by the raw caller and was removed. Only this call site was found in `src/`.

## Remaining boundary work

The direct callee at `0x1316c` and the large dispatching function beginning at `0x132cc` remain uncataloged and unnamed pending their own body/name reconciliation. `0x13386` is an internal branch target, not a separate entry. These omissions mean the raw census remains provisional.
