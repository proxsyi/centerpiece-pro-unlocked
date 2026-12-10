# Round 117 — CDC context initializer and USB work callbacks

## Scope and result

Static/offline audit of the adjacent firmware region `[0xb22c,0xb2f4)`, plus the raw callers and callback plumbing needed to verify its entries. Added three manifest/source entries:

| Address | Name | Size | Verified code extent |
|---|---|---:|---|
| `0xb22c` | `initialize_cdc_context_fields_and_clear_512_bytes` | 56 | `[0xb22c,0xb264)` |
| `0xb268` | `set_context_byte_72_and_submit_or_schedule_work` | 64 | `[0xb268,0xb2a8)` |
| `0xb2ac` | `initialize_context_work_items_and_link_state` | 60 | `[0xb2ac,0xb2e8)` |

The literal pools are separate: `0xb264`–`0xb268` for the first entry; `0xb2a8`–`0xb2ac` for the second; `0xb2e8`–`0xb2f4` for the third. Adjacent manifest entries begin at `0xb268` and `0xb2f4`. No pool bytes were counted as code.

## `0xb22c`: context initialization

Raw Thumb code clears a halfword at context offset `+0x48`, copies a word/halfword/byte from the object addressed by literal `0x1e6f0` into offsets `+0x254`, `+0x258`, and `+0x25a`, clears bytes/halfwords at `+0x25b`, `+0x25c`, `+0x25e`, and `+0x260`, then tail-branches to `0x1ded6` with destination `context+0x4c`, fill byte zero, and length `0x200`. The helper's raw loop writes the requested byte over that range and preserves the destination in `r0`; the reconstructed function returns that destination pointer.

The branch at `0xb3cc` is a verified tail-transfer caller: `0xb3c6` moves the context held in `r4` into `r0`, `0xb3c8` restores the saved registers, and `0xb3cc` branches to `0xb22c`. The corresponding case in `cdc_acm_do_cb` now calls the named initializer with the same context base (`piVar3 - 0x264`). The callback-level use of the returned register value is not established.

## `0xb268`: transfer completion callback

The entry sets context byte `+0x48` to one. If the word at context offset zero and byte `+0x4a` are nonzero, it submits work at `context+8` to the queue literal `0x200048c0`. It then compares words at offsets `+8` and `+0x10` in the ring-buffer object at context `+0x250`; when unequal, it tail-branches to `k_work_schedule_for_queue` with that queue, `context+0x18`, delay zero, and options zero. Otherwise it returns the current `r0` value (the endpoint argument, or the earlier submit result). The callback's second argument is passed in `r1` but unused here.

This callback has a raw-proven invocation path, not merely a pointer-table reference:

1. At `0xb1a6`/`0xb1aa`, the literal at `0xb1c4` is loaded and placed in the fifth-argument stack slot for `usb_transfer`; its word is `0x0000b269`, the Thumb pointer to `0xb268`.
2. `usb_transfer` loads that fifth argument from its stack frame and stores it at transfer-slot offset `+0x14` (`0xaf4e`–`0xaf52`). It stores the sixth argument/context at offset `+0x18` (`0xaf54`–`0xaf58`).
3. `usb_transfer_work` loads the callback and context from those slots. Its raw sequence at `0xae6e`–`0xae74` sets `r2` to context, `r1` to the transferred-byte count, `r0` to endpoint, then executes `blx r5`.

Thus the callback ABI is three arguments in `r0`–`r2` (endpoint, transferred count, context). This establishes a static call path; no runtime device execution is claimed.

## `0xb2ac`: work-item and list setup

The function takes an instance pointer in `r0`, loads its state pointer from `[r0+0x10]`, stores the instance at state `+0x264`, and initializes the node at state `+0x268`. It links that node into the list whose head/tail storage is at `0x2000755c`, initializes work at state `+8` with the function-pointer literal `0x00017d03`, initializes delayable work at state `+0x18` with Thumb pointer `0x0000b169`, and returns zero. The raw boundaries include a short loop back to the work initialization and finish at `0xb2e8` before the literal pool.

The aligned word at `0x1e030` is `0x0000b2ad`, an entry reference to this function. The handler pointer passed to `k_work_init_delayable` is stored by that initializer, but the later runtime invocation of the `0xb168` handler is not established here. The table word and handler initialization are not treated as proof of dispatch.

## Validation status

After adding the three rows, progress reports **680/967 named (70.32%)**. All 967 manifest rows reconcile with 967 source headers, with no duplicates, missing/extra addresses, name/size mismatches, or ordering discrepancies. The unit test suite passed (1/1), `git diff --check` is clean, and the 21-module dashboard regenerated. The function census denominator remains provisional: this local pass does not prove that every firmware function or boundary has been found. No device interaction, firmware build, flash/reset, commit, or push was performed.
