# Candidate Keymap Persistence Path (Static Analysis)

**Scope:** offline analysis of the public candidate image only; no device access or firmware execution. The 153,296-byte candidate is `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Addresses below use the existing raw-image-at-0 / Thumb analysis. Ghidra pseudocode is checked against the listed Thumb instructions where noted.

## What is established in the candidate

- The candidate RPC-registry crosswalk in `docs/PROTOCOL.md` §4.3 maps Studio `keymap/saveChanges` method 4 to handler `0x78d4`; `src/rpc_registry.c` contains the handler pseudocode. That handler calls `FUN_000141e8` with `DAT_000078fc`; its literal is `0x20000bd4`. The wrapper supplies task/queue pointer `0x20005208`, and `FUN_0001d542` forwards the work item into the scheduler queue path (`0x14134`). This is asynchronous scheduling, not a synchronous persistence acknowledgment.
- Candidate routine `FUN_00007d6c` calls `FUN_0000935c` directly at `0x7d82` (confirmed in Thumb disassembly). The direct caller relationship is established; a complete runtime/event-queue edge proving that the particular `saveChanges` work item invokes `0x7d6c` has **not** been reconstructed. Do not treat the two observations alone as proof of the end-to-end RPC-to-storage path.
- `FUN_0000935c` walks four layers and 68 positions per layer. Its bitmaps and data pointers resolve to `0x20009b8b` and `0x2000658c`; each binding occupies three 32-bit words in the in-memory table, while the path key is formatted from `keymap/l/%d/%d` (literal at `0x238df`). For each dirty binding it serializes 2, 6, or 10 bytes depending on the stored fields, then calls `FUN_0000b42c` with the formatted key, value pointer, and length.
- Thumb instructions at `0x93ba–0x93c6` show the binding-store result compared with zero; a negative result returns without clearing that binding's dirty bit. A nonnegative result falls through to clear the bit. Thus earlier entries can already have been stored/cleared when a later entry fails; this routine is not an all-or-nothing transaction.
- After the per-key loop, the same routine calls `FUN_0000b42c` for `keymap/layer_order` with a 4-byte value, then writes dirty layer names under `keymap/l_n/%d`. It clears the name-dirty word only after all those writes return nonnegative; an error returns early. The relevant format strings are at `0x238ee` and `0x23901`.
- `FUN_0000b42c` at `0xb42c` obtains a backend object through `*DAT_0000b46c`, returns `-2` if that object is null, otherwise performs a lock/wrapper call and dispatches indirectly through the backend vtable at `0xb44a–0xb458`, passing `(backend, key, value, length)`, then releases the wrapper. This is a storage-backend API call, but the concrete vtable implementation and physical medium are not identified here. “Storage write requested” is supported; “durably committed to flash” and power-loss atomicity are not.

## Evidence limits and next dependency

This narrows the candidate analysis: it contains a dirty-tracked keymap-to-storage path, including per-key records and layer metadata. The candidate-only call graph also contains a `saveChanges` handler that queues work and a separate routine that invokes the flush helper, but the queue consumer/event-to-callback edge remains unresolved. The storage backend target, acknowledgment semantics, error propagation back to the RPC, atomicity, and persistence across power loss remain unknown. No conclusion here establishes that the public candidate is the exact image installed on the user's unit.

A static pointer `0x00007d6d` occurs at file offset `0x24814` near the string `/storage/settings.dat` at `0x23694`; its containing structure's role is unresolved and is not used as proof of the missing queue edge.

## Reproduction points

- `docs/PROTOCOL.md` §4.3: candidate registry method-to-handler crosswalk (`keymap/saveChanges` method 4 → `0x78d4`); `src/rpc_registry.c`: handler pseudocode for `0x78d4`, `0x16954`, and `0x7b40`.
- `src/module_00014000_00015fff.c`: wrapper `FUN_000141e8` and queue/scheduler helpers.
- `src/module_00008000_00009fff.c`: `FUN_0000935c` pseudocode; `0x935c–0x9448` raw Thumb disassembly verifies loop bounds, write calls, error branches, and dirty-bit clearing.
- `src/module_0000a000_0000bfff.c`: `FUN_0000b42c` pseudocode; `0xb42c–0xb46c` raw Thumb disassembly verifies backend null check, indirect vtable call, and return path.
- String/pointer values at `0x9450–0x9470` resolve to the RAM table/bitmap pointers and the three format strings named above.

This report does not implement or issue storage writes, transport commands, or firmware updates.
