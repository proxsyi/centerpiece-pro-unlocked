# Candidate `getKeymap` Response Construction (Static Analysis)

**Scope:** offline analysis of the public candidate image only; no device access or firmware execution. Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Existing raw-image-at-0 / Thumb assumptions apply. Candidate behavior below is static disassembly/decompilation, not observed on the keyboard.

## Schema cross-check

The pinned companion client's `keymap.proto` defines the `Keymap` response as repeated `Layer` entries plus `available_layers` and `max_layer_name_length`; `Layer` contains an ID, name, and repeated `BehaviorBinding`; each binding has behavior ID, `param1`, and `param2`.[3] The candidate's `getKeymap` handler and callbacks construct a response with the same apparent hierarchy and bounds, but this is not proof of the physical unit's accepted or emitted wire bytes.

## Candidate path

- Registry entry `keymap/getKeymap` points to `0x7d2c`. Its Thumb code at `0x7d2c–0x7d64` constructs a fixed response envelope, clears its response payload area, and calls `0x16992` with a callback descriptor whose function pointer is `0x76c1` (Thumb address for `0x76c0`).
- `initialize_keymap_root_callback_metadata` at `0x16992` writes zero to metadata word `+8` and 20 to word `+12`, then calls `read_u8_at_0x20009bff_plus_index_or_0xff` for indices 0–3. On the first `0xff`, it stores `4 - index` at `+8` and returns that byte; if all four slots are non-`0xff`, `+8` remains zero and it returns the index-3 byte. All three raw callers (`0x7c4c`, `0x7cc8`, `0x7d3c`) pass stack metadata and overwrite/discard the helper's `r0` result. Interpreting the `+8` field as free capacity is consistent with the schema label but remains an inference about intended semantics.
- The root callback `0x76c0` walks up to four layer-order entries, stops at `0xff`, and invokes the message writer for each layer. Its callback descriptor references `0x168fa` for the layer-name field and `0x779c` for the repeated binding field; the candidate descriptor data for these message types is near `0x21e08` and `0x21ddc`.
- `FUN_000168fa` obtains the per-layer record through `FUN_000090d8(layer_id)`. That helper returns a 20-byte record at base `0x20009baf + layer_id * 0x14` for IDs below four. The callback passes that record and its string length to the generic writer when the record is present.
- `FUN_0000779c` visits positions `0..67` for a layer. For each, `FUN_000090f0(layer_id, position)` bounds both indices to `<4` and `<68`, uses the active 68-entry position map from `FUN_00007520`, verifies the mapped position is `<68`, and returns the corresponding 12-byte binding slot. The callback initializes three fields to zero; if a slot exists and its first word is nonzero, it maps that internal behavior value through `FUN_00008038` and copies the slot's next two words. It submits the resulting 3-field record to the generic message writer.
- `FUN_00008038` searches the candidate's behavior registry for the internal value and returns the associated 16-bit ID; it returns `0xffff` when no mapping is found. The candidate therefore does not simply serialize the first binding word unchanged.

## Evidence limits

The function/callback chain supports a candidate-side model of a four-slot ordered layer list, per-layer name records, and 68 mapped binding positions containing a behavior ID plus two parameters. The captured client schema's apparent structure agrees at the message-shape level. The generic writer descriptors and all branch/runtime behavior have not been fully reconstructed here, so this report does not claim exact protobuf output bytes, a byte-for-byte schema match, actual device response behavior, or that the public candidate is the exact image installed on the unit. No request was sent and no firmware was run.

## Reproduction points

- `src/rpc_registry.c`: `getKeymap` registry entry at `0x7d2c`.
- Raw Thumb disassembly: `0x7d2c–0x7d64` handler; `0x76c0–0x77fc` layer/binding callbacks; `0x16992–0x169b7` root metadata initializer; bounded instruction details for decisive calls and branches are recorded in this report.
- Decompiled candidate: `src/module_00008000_00009fff.c` (`0x9084`, `0x90d8`, `0x90f0`, `0x8038`), `src/module_00006000_00007fff.c` (`0x772c`, `0x779c`), `src/module_00016000_00017fff.c` (`0x168fa`), and `src/module_00018000_00019fff.c` (`0x19da6`, `0x19dfa`).
- Pinned client schema: `research/external/centerpiece-companion-5562237430ee0b8acac226252b47da3dd79d4bd0/src/proto/keymap.proto`.

This analysis is read-only and does not implement or issue HID commands, settings writes, or firmware updates.

## Sources

[3] https://github.com/lilwoii/centerpiece-companion/blob/5562237430ee0b8acac226252b47da3dd79d4bd0/src/proto/keymap.proto — Centerpiece Companion keymap schema (pinned commit)
