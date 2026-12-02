# Candidate task/queue layer: FreeRTOS-shaped, not Zephyr-shaped

**Scope:** static analysis of the public CDN candidate firmware `0.6.2-362dfdd`,
SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
Reference: FreeRTOS-Kernel (github.com/FreeRTOS/FreeRTOS-Kernel), `queue.c`
(cloned read-only for comparison; not vendored into this repository). No
device access occurred.

## Why this matters

Prior documentation (`docs/PROTOCOL.md`, `docs/HARDWARE-SOFTWARE-MAP.md`,
`docs/BUILD-PROCESS.md`) deliberately used the generic, unattributed phrase
"RTOS-like" for the task/queue layer in `src/queue_scheduler.c` — no RTOS
family had been identified. This narrows that: the candidate's generic
queue-send function is a **FreeRTOS-shaped** implementation, not a
Zephyr `k_queue`/`k_fifo` (which uses an `sys_sfnode`-based singly-linked
list, not a byte-ring buffer) and not obviously any other RTOS this
analysis checked.

## Match evidence

`FUN_00013dc4` (`src/queue_scheduler.c`) was compared against FreeRTOS's
`xQueueGenericSend`/`prvCopyDataToQueue` (`queue.c`):

- **Struct-offset-exact ring-buffer logic.** The candidate does:
  `if (*(param_1+0x20) < *(param_1+0xc))` — matches
  `pxQueue->uxMessagesWaiting < pxQueue->uxLength` exactly (count vs.
  capacity gate before any send). On the accepted path it copies into
  `*(param_1+0x1c)` (write pointer), advances by `*(param_1+8)` (item size),
  and resets to `*(param_1+0x10)` (head) when it reaches `*(param_1+0x14)`
  (tail) — this is FreeRTOS's `pcWriteTo`/`uxItemSize`/`pcHead`/`pcTail`
  wraparound logic in `prvCopyDataToQueue`, field for field, not a generic
  ring buffer coincidence (the specific combination of "reset write pointer
  to head when it reaches tail, measured in item-size steps" is a FreeRTOS
  queue idiom).
- **Critical-section mechanism matches FreeRTOS's ARMv8-M port, not a
  generic disable-IRQ.** The candidate saves/raises/restores `BASEPRI` via
  `isCurrentModePrivileged`/`getBasePriority`/`setBasePriority` around the
  queue mutation, exactly mirroring `taskENTER_CRITICAL()`/
  `taskEXIT_CRITICAL()` as implemented by FreeRTOS's Cortex-M33 (`ARM_CM33`)
  port (`vPortRaiseBASEPRI`/pattern), not a blanket `cpsid`/`cpsie`.
- **Success/failure return values and blocking branch match.** On the
  accepted path the candidate returns `0`, matching `pdPASS` (`0`). On the
  full-queue path, if both timeout arguments are zero it returns
  `0xffffffdd` (immediate-failure code); otherwise it calls a blocking
  helper (`FUN_000145b0`) — matching `xQueueGenericSend`'s
  "full and `xTicksToWait == 0`" vs. "full and block" branch structure.

## What this does and does not establish

- **Establishes:** the task/queue layer is FreeRTOS-shaped at the data
  structure and control-flow level for generic queue-send. This is useful,
  evidenced context for every other "queue"/"task" reference already in
  `docs/HARDWARE-SOFTWARE-MAP.md` and `docs/PROTOCOL.md`.
- **Does not establish:** the exact FreeRTOS-Kernel version or vendor fork
  (the cloned mainline `queue.c` does not contain an exact byte-for-byte
  match for the candidate's `FUN_0001d714` "direct-to-waiting-receiver"
  branch taken before the ring-buffer copy; this may be a different
  FreeRTOS version, a vendor port-layer variant, or a related but distinct
  optimization — it is **not** claimed to be `xQueueGenericSend` verbatim).
  Accordingly `FUN_00013dc4` is **not renamed** pending a version/variant
  match for that branch; this document records the evidence without
  inflating the named-function count on an unconfirmed symbol identity.
- **Does not establish:** that ZMK Studio protocol compatibility (confirmed
  separately via the `keymap/saveChanges` RPC shape) implies Zephyr at the
  RTOS level — the two are independent: a ZMK-Studio-*compatible* keymap
  protocol can be implemented over any RTOS, and this candidate's queue
  layer is evidence it is not Zephyr's.

## Reproduction

```sh
git clone --depth 1 https://github.com/FreeRTOS/FreeRTOS-Kernel.git
grep -n "uxMessagesWaiting < pxQueue->uxLength" FreeRTOS-Kernel/queue.c
grep -n "pxQueue->pcWriteTo += pxQueue->uxItemSize" FreeRTOS-Kernel/queue.c
```
Compare against `src/queue_scheduler.c` at `0x13dc4`.
