# Round 116 — endpoint-adjacent USB callback entries

## Recovered entries

All extents below are code bytes, excluding the following literal pools and padding.

| Entry | Code extent | Size | Narrow behavior | Entry reference / caller evidence |
|---|---:|---:|---|---|
| `0xb074` `set_byte_minus_7_on_usb_endpoint_lookup_result` | `[0xb074,0xb088)` | 20 | Calls `usb_get_dev_data_by_ep` with literal `0x2000755c` in `r0` and incoming `r0` forwarded in `r1`; if the lookup returns nonzero, stores byte 1 at result-7; returns the lookup result. | Thumb pointer `0xb075` at `0x248d0`; reference only. No direct BL caller found. |
| `0xb08c` `set_context_byte_75_and_submit_work_if_ready` | `[0xb08c,0xb0a8)` | 28 | Sets byte `+75` in the object at `context+16`. If its word `+0` and byte `+73` are nonzero, tail-branches to `k_work_submit_to_queue(queue, object+8)`; otherwise returns incoming `r0`. | Thumb pointer `0xb08d` at `0x2227c`; reference only. No direct BL caller found. |
| `0xb0ac` `set_context_byte_74_and_submit_work_if_ready` | `[0xb0ac,0xb0c8)` | 28 | Sets byte `+74` in the object at `context+16`. If its word `+0` and byte `+72` are nonzero, tail-branches to `k_work_submit_to_queue(queue, object+8)`; otherwise returns incoming `r0`. | Thumb pointer `0xb0ad` at `0x22270`; reference only. No direct BL caller found. |
| `0xb0cc` `clear_context_byte_72_put_forwarded_bytes_and_schedule_work` | `[0xb0cc,0xb100)` | 52 | If state byte `+606` is nonzero and byte `+607` is zero, clears byte `+72`, calls `ring_buf_put(buffer, incoming r1, incoming r2)`, schedules work at `object+24` with zero delay/flags, and returns the put result; gated paths return zero. | Thumb pointer `0xb0cd` at `0x22268`; reference only. No direct BL caller found. |
| `0xb104` `buffer_context_byte_and_schedule_work_if_needed` | `[0xb104,0xb162)` | 94 | With state bytes `+606 != 0` and `+607 == 0`, clears byte `+72`, writes the incoming byte to the ring buffer, and schedules work with delay 10 when the observed put/get/retry conditions require it. Gated paths preserve incoming `r0`; other paths return zero or scheduler status. | Thumb pointer `0xb105` at `0x22258`; reference only. No direct BL caller found. |
| `0xb168` `claim_context_ring_buffer_and_submit_transfer` | `[0xb168,0xb1c4)` | 92 | Checks the endpoint slot; claims up to `0x400` bytes from the context ring buffer, reduces the transfer length by one when its low 9 bits are zero, calls `usb_transfer(endpoint, buffer, length, 2, 0xb269, context-24)`, then returns `ring_buf_get_finish` status. A failed slot check returns its result; an empty claim returns zero. | The word `0xb169` at `0xb2f0` is loaded at `0xb2d6` and passed to `k_work_init_delayable`; raw helper code stores `r1` at work-item `+4`. This supports handler-pointer retention, not runtime dispatch. No direct BL caller found. |

## Boundary and literal audit

The preceding `usb_transfer_init` uses literal words at `0xb06c` and `0xb070`; `0xb06a` is padding, not a new entry. Pools follow the first five recovered entries at `[0xb088,0xb08c)`, `[0xb0a8,0xb0ac)`, `[0xb0c8,0xb0cc)`, `[0xb100,0xb104)`, and `[0xb164,0xb168)`. The `0xb104` code ends at `0xb162`; `0xb162` is an alignment NOP before its pool. At `0xb1c4`, the word is `0x0000b269`; it is loaded and passed as a stack argument to `usb_transfer`, not executed as code. The existing `cdc_acm_class_handle_req` entry begins at `0xb1c8`.

Literal values at `0xb088`, `0xb0a8`, `0xb0c8`, `0xb100`, and `0xb164` were resolved from their individual PC-relative loads. Values at the latter four locations are `0x200048c0`; `0xb088` contains `0x2000755c`. The `0xb1c4` word is `0x0000b269`.

## ABI correction and limitations

The raw `usb_get_dev_data_by_ep` entry at `0x17cac` consumes `r0` and `r1`, returns zero on exhaustion, and returns the current list node minus four on a match. Raw callers at `0xb07a`, `0xce0c`, and `0xce38` establish the two input registers; the latter two test and dereference returned `r0`. Its source model now returns `int *` and matches the raw pointer result.

The first five entries have no direct BL callers in the scanned image. Their observed input registers are listed above, but call-site setup and any table dispatcher remain unverified; the odd words support entry references only. The `0xb168` work-handler pointer is demonstrably stored by `k_work_init_delayable`, but execution/dispatch through the work queue was not traced here. The `0xb1c4` callback-valued argument is likewise not treated as proof of `0xb268` dispatch.

## Scope

The firmware hash matched `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Analysis is static/offline. No device interaction, firmware build, flash, reset, commit, or push occurred. The function census denominator remains provisional.
