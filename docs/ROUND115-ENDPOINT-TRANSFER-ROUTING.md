# Round 115 — endpoint transfer routing candidate

## Recovered entry

- Address: `0xae7c`
- Code extent: `[0xae7c, 0xaed4)`, 88 bytes.
- Literal pool: `[0xaed4, 0xaed8)`, containing `0x200048c0` for the work queue.
- Next manifest entry: `usb_transfer` at `0xaed8`.
- Name: `route_endpoint_transfer_or_drain_unmatched_reads`

The entry begins with `subs r3,r1,#1; cmp r3,#1`; it accepts only `r1` values 1 and 2, then saves registers. It passes incoming `r0` to `find_transfer_slot_by_endpoint_nonzero_status` at `0xad4c`. That helper returns a matching nonzero-status slot pointer or null.

If there is no slot, mode 1 repeatedly calls `usb_dc_ep_read_wait` with the endpoint in `r0`, a one-byte stack buffer in `r1`, length 1 in `r2`, and a stack count pointer in `r3`, repeating while the count is nonzero. With no slot and mode 2, the entry returns without that read loop. If a slot exists, it calls `arch_is_in_isr`. A non-ISR path, or mode 1, restores the saved registers and tail-branches to `usb_transfer_work` with both `r0` and `r1` set to `slot + 0x34`. The ISR mode-2 path tail-branches to `k_work_submit_to_queue` with queue `0x200048c0` and work pointer `slot + 0x34`.

## Reference and caller evidence

Words at `0x248d8` and `0x248e0` decode as Thumb pointer `0xae7d`, with adjacent words `0` and `0x80`, respectively. They are pointer references only: the table layout and any runtime dispatch path are not established. No direct branch callers were found for `0xae7c`; entry inputs are supported by its own raw register use, not a reconstructed caller setup.

The bounded raw code ends at `0xaed4`; the queue literal occupies the following four bytes, and `usb_transfer` begins at `0xaed8`. The source records the code extent separately from the literal pool, consistent with the function-size convention in the manifest.

## Read ABI corrections

Raw `usb_dc_ep_read_wait` callers use `r0`–`r3`; no fifth stack argument is set. At `0xae10`, `usb_transfer_work` supplies endpoint, buffer, length, and output-count pointer, so its source call no longer passes the extra `param_1`. The wrapper at `0x18832` preserves incoming `r3` across its call to `0xd7e0`; raw callers at `0xa8a0`, `0xa910`, and `0xa91c` establish the fourth value, including the output-count pointer where used. Its source signature and forwarding call now include that fourth argument.

The raw entry's `r0` value varies on early-return, read, and tail-call paths. No caller establishes which value, if any, is semantically consumed, so the source uses a `void` return and makes no claim about a stable status contract.

## Scope

All evidence is static and offline. No device interaction, firmware build, flash, reset, commit, or push occurred. The function census denominator remains provisional; pointer-table references do not prove completeness or runtime dispatch.
