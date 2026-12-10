# Round 39: local accessors and mechanical helpers

**Date:** 2026-12-05  
**Scope:** Static analysis of the pinned firmware image only. No device access,
firmware build, flash, reset, commit, or push.

## Result

Thirty-one functions received descriptive local behavior names. The verified
source counter is now **459/917 named (50.05%)**. These labels describe the
observed machine-code operation; they do not assert an exact Zephyr, MCUX-SDK,
LittleFS, USB-middleware, or other upstream symbol match.

Firmware image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

## Names and body evidence

### State and fixed-address helpers

- `0x00003c28` — `read_u32_at_0x20005e88`: loads and returns the word at the
  fixed address.
- `0x00003c34` — `write_u8_to_0x200094b4`: stores the incoming byte at the
  fixed address; the verified direct caller passes `1`.
- `0x00003c40` — `check_u8_0x200094b4_nonzero_and_u8_0x200094b6_zero`: returns
  true exactly when the first byte is nonzero and the second is zero.
- `0x00005360` — `read_u8_at_0x200094fb`: loads and returns that byte.
- `0x000055a8` — `read_u8_at_0x20001213`: loads and returns that byte.
- `0x000056dc` — `clear_bit0_in_u32_at_0x40009004`: clears bit 0 of the word
  at the fixed address; no higher-level peripheral meaning is inferred.
- `0x00006cc8` — `write_u8_to_0x20001216`: stores the input byte; its observed
  direct caller supplies a boolean-like value.
- `0x000070a8` — `read_u8_at_0x20001217`: loads and returns that byte.
- `0x00007520` — `store_u32_0x20006428_to_output_return_0x44`: writes the
  fixed-address word through its pointer argument and returns `0x44`.
- `0x00008530` — `zero_15_bytes_at_0x20001229`: calls the verified fill
  routine with destination `0x20001229`, zero, and length 15.
- `0x000085d0` — `return_address_0x20001228`: returns that literal address.
- `0x000085d8` — `return_address_0x2000121b`: returns that literal address.
- `0x00009084` — `read_u8_at_0x20009bff_plus_index_or_0xff`: for indices
  through 3, loads the indexed byte; otherwise returns `0xff`.
- `0x00009688` — `read_u8_at_0x2000123a`: loads and returns that byte.
- `0x00009bf4` — `read_u8_at_0x2000123b`: loads and returns that byte.
- `0x00009f24` — `store_u32_0x00022210_to_output_return_1`: stores literal
  `0x00022210` through its output pointer and returns 1.
- `0x0000a34c` — `clear_two_u32_words_at_0x2000742b`: stores zero to two
  successive words starting at the literal address.
- `0x0000c170` — `write_u32_0x10_to_0xe000ed10`: writes the literal word
  `0x10` to the fixed address; no peripheral/API attribution is made.
- `0x0000eb08` — `read_u32_at_0x2000781c`: loads and returns the word at the
  fixed address.
- `0x00010768` — `read_u32_at_0x200079ec`: loads and returns the word at the
  fixed address. The raw body does not consume the register arguments prepared
  by some callsites; their source expressions were not used to infer semantics.
- `0x00013dbc` — `return_constant_0x03050000`: returns the literal constant;
  no version or structure meaning is assigned.
- `0x00014ee4` — `store_0x200014e8_at_param_offset_0x80`: stores the literal
  pointer at byte offset `0x80` through its pointer argument.
- `0x00015e24` — `zero_two_u32s_at_param`: stores zero to two successive
  words through its pointer argument.
- `0x00017c2a` — `read_u32_at_param_offset_0x0c`: loads and returns the word
  at argument offset `0x0c`. Its three observed raw callers load the pointer
  into `r0`; their source calls were corrected to pass `puVar6[0x3b]`.
- `0x00017ffc` — `zero_first_8_bytes_at_param`: clears the first eight bytes
  through its pointer argument.

### Register-setup wrappers and no-op

- `0x0000b420` — `tailcall_to_0x1401c_with_0x20001538`: tail-branches to
  `0x0001401c` with literal `0x20001538` in `r0`; the target's higher-level
  meaning is not inferred here.
- `0x0000c7a0` — `tailcall_to_0x1401c_with_0x200075d0`: tail-branches to
  `0x0001401c` with literal `0x200075d0` in `r0`; same attribution limit.
- `0x00016050` — `tailcall_0x6c3c_with_first_arg_1`: tail-branches to
  `0x00006c3c` with `(1, incoming_r0, zero_extend(incoming_r1_byte))`.
- `0x000162ca` — `tailcall_0x6c3c_with_args_8_0_0`: sets `(r0,r1,r2)` to
  `(8,0,0)` then branches to `0x00006c3c`. The decompiled call was corrected
  to include the third zero argument.
- `0x00017484` — `no_op_return_0x17484`: the body is only `bx lr`; it makes no
  register or memory changes before returning.
- `0x00017e2a` — `tailcall_storage_kv_write_dispatch_with_r1_r2_zero`: preserves
  incoming `r0`, sets `r1` and `r2` to zero, and tail-branches to
  `storage_kv_write_dispatch`. The source call was corrected to pass all three
  observed arguments.

## Mapping limits and validation

Function definitions and manifest rows were renamed by exact address; call
references were updated where caller mapping was supported. Caller mapping is
Caller mapping is not complete for every short helper. Confirmed source/raw
call-count discrepancies include `0x00003c40` (a source call at `0x00005eea`
has unresolved function ownership), `0x000070a8` (six source expressions vs.
five direct raw calls), `0x00007520` (three vs. two), and `0x0000a34c` (two
direct raw callers but no source call expression). These names rely on the
function body and literal operands, not an assumed owner or semantic role. In
particular, the raw call at `0x00005eea` remains of unresolved function
ownership; the extra source reference to `0x000056dc` was left as
`FUN_000056dc` where its raw call ownership was not established. No inference
is made about what fixed RAM bytes represent.

The progress generator reports **459/917 (50.05%)**. All 917 source function
headers reconcile with all 917 manifest rows (zero address/name mismatches),
and all 31 Round 39 names match in both. The progress unit test passed:
`python3 -m unittest discover -s tests -p 'test_progress_lib.py'` (1 test).
`git diff --check` passed.
The firmware image SHA-256 remains
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. No build
or hardware operation was performed.
