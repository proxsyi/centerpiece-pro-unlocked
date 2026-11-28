# Third-party ZMK Studio keymap path vs. MCU candidate

## Scope and evidence boundary

This is a read-only comparison between a public community client and the pinned public MCU candidate, not vendor documentation or a verified exchange with the user's keyboard. The client repository calls itself an unofficial community preview, says it is not replacement firmware, and limits compatibility claims to its author's tested keyboard.[1] The MCU subject remains the 153,296-byte public candidate `0.6.2-362dfdd`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`; the user's report that this is installed is not a unit-specific readback.

The public client was pinned to upstream commit `5562237430ee0b8acac226252b47da3dd79d4bd0`. A source subset and MIT license are preserved at `research/external/centerpiece-companion-5562237430ee0b8acac226252b47da3dd79d4bd0/`; every preserved file is listed in `SOURCE-MANIFEST.sha256` and checksum-verified. Source was inspected statically; neither the app nor its scripts were run. No device was opened, no HID traffic was sent, and no firmware or settings were changed.

## Client protocol shape

The client defines a Protobuf `zmk.studio.Request` with a request ID and subsystem fields 3/4/5 for core, behaviors, and keymap.[5] Its captured source frames encoded messages with `0xab` start, `0xac` escaping for reserved framing bytes, and `0xad` end; it chunks the frame into 60-byte slices inside a 64-byte HID write buffer with report ID 3 and marker `0x10`. Its input handler accepts report ID 4 with marker `0x10`, unescapes the same framing bytes, decodes a response, and resolves only a pending request whose `requestId` matches.[2] These are source semantics, not verified physical wire behavior.

The root and keymap schemas define keymap methods 1–12, including `getKeymap=1`, `setLayerBinding=2`, `checkUnsavedChanges=3`, and `saveChanges=4`.[3][5] The candidate's bounded 17-entry RPC registry has matching group/method numbers for all 12 keymap methods, both behaviors methods, and core methods 1, 2, and 4; it has no group-3/method-3 (`core.lock`) row in that traced table. This is a cross-artifact field-number correspondence, not authenticated firmware symbols or proof that every method is reachable. See `docs/PROTOCOL.md` §4.3 for the candidate table and its initialization/reachability caveats.

## Candidate-side `setLayerBinding` evidence

The candidate table maps keymap method 2 to handler `0x7804`. Raw Thumb disassembly and the decompiler export show that handler calls `0x9134`; that callee:

- rejects a layer ID `>=4` or key position `>=68`;
- obtains a 68-entry mapping table through `0x7520`, validates the selected position against the returned count, maps it through that table, and rejects a mapped index `>=68`;
- computes a 12-byte binding slot using the layer, mapped index, and base pointer literal `0x2000658c`;
- calls `0x1dce6` before conditionally setting a dirty-bitmap bit and storing three 32-bit words (12 bytes).

The compare is a bytewise lexicographic comparison of the existing 12-byte slot against the proposed 12-byte binding. Zero means the slot already matches, so the dirty-bit update and three-word store are intentionally skipped; a differing binding takes the dirty-bit/store path. `0x9134` then returns zero in either successful case, which `0x7804` treats as success. This is consistent with an idempotent setter, not evidence of a silent write failure. The helper's input fields and runtime reachability remain static-analysis limits. Evidence: `src/rpc_registry.c`, `src/module_00008000_00009fff.c`, and `src/module_0001c000_0001dfff.c` (`0x1dce6`); the raw instructions at `0x9166–0x9190` and `0x1dce6–0x1dd04` confirm the compared buffer, 12-byte length, zero branch, and conditional stores. The instruction-level receive/dispatch assumptions are separately qualified in `docs/PROTOCOL.md` §§2 and 4.

## Candidate-side save/readback boundary

The candidate registry maps keymap method 4 to `0x78d4`. That handler calls `0x141e8(DAT_000078fc)`, then constructs its response structure without checking a returned status from that call; `0x141e8` forwards into `0x1d542`, whose deeper effect is not established here. The static path does not prove that configuration was durably persisted, that a flash write succeeded, or that power loss is safe.

The community client's keymap editor uses a stronger client-side sequence: it reads and snapshots the map, checks pending changes, rereads and compares the map before editing, saves a JSON backup, sends `setLayerBinding`, calls `saveChanges`, and then rereads and compares the keymap.[4] Its readback is a useful protocol discipline, but neither the client source nor the candidate decompilation proves that a matching response came from the physical unit or that data survives restart. The client UI itself limits its editable layers/positions more narrowly than the candidate handler's raw bounds; those UI restrictions are not firmware guarantees.[4]

## What this advances—and what it does not

This identifies a plausible runtime keymap/configuration path in the candidate that is distinct from MCU firmware flashing. It materially narrows how key assignments may be represented and stored without replacing firmware. The follow-up instruction trace resolves the setter's zero-return path as an unchanged-binding comparison and intentional no-op. A separate static trace now shows that candidate routine `0x935c` walks dirty keymap records and calls an indirect storage-backend method for `keymap/l/%d/%d`, layer order, and layer names; error branches preserve the affected dirty state, but the routine can partially store earlier entries. The exact edge from `saveChanges`'s queued work item to this flush routine is still unresolved, as are the concrete storage backend, durable commit semantics, and power-loss behavior. It does **not** establish the installed image identity, the user's keyboard's support for this exact client, the safety of sending any request, or firmware-image validation/bootloader acceptance. See [the candidate keymap persistence trace](KEYMAP-PERSISTENCE.md).

Next static target: resolve whether the `saveChanges` work item queued at `0x20000bd4` reaches the candidate flush routine `0x7d6c`/`0x935c` and identify the indirect storage-backend target. The `getKeymap` serializer crosswalk is now documented in [the serializer trace](GET-KEYMAP-SERIALIZER.md). No live request or device operation is needed. Actual changes remain deferred; this report adds no sender or transport.

## Sources

[1] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/README.md — Centerpiece Companion README (pinned commit)
[2] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/src/studio.cjs — Centerpiece Companion Studio HID transport (pinned commit)
[3] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/src/proto/keymap.proto — Centerpiece Companion keymap schema (pinned commit)
[4] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/src/keymap.cjs — Centerpiece Companion keymap edit path (pinned commit)
[5] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/src/proto/studio.proto — Centerpiece Companion Studio root schema (pinned commit)
