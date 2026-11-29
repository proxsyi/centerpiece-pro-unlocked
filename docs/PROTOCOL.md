# Centerpiece Pro MCU — Normal-Mode Protocol (HID + RPC)

> **What this document is.** This describes the **public CDN firmware candidate** for the Centerpiece
> Pro MCU, version `0.6.2-362dfdd`, SHA-256
> `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, 153,296 bytes. The image was
> downloaded directly from the public CDN URL referenced by the XPanel 2.8.3 web client
> (`https://firmware.freethinkerportal.com/cp-pro-zmk/cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin`,
> `evidence/README.md` in the companion `Cpro` research tree) and the SHA-256 recomputed from that
> live fetch is the same hash cited throughout every static-analysis report referenced below — a
> **live CDN hash match confirmed 2026-11-27**. This establishes byte identity with that CDN response
> on that date, not that it remains the latest release, not a vendor signature, and not proof that
> this exact image is installed on the user's keyboard. The user reports that it is installed, but no
> unit-specific raw readback or authenticated attestation confirms the exact build (see
> `research/cpro-public-readback-followup-20261127.md` and
> `docs/KNOWN-UNKNOWNS.md`).
>
> Everything below is **reverse-engineered through static analysis** (Ghidra 12.1.4, full auto-analysis
> followed by manual function/table seeding, on a zero-linked Cortex-M Thumb address model) of that
> candidate image. It
> is **not vendor-published documentation**. The analysis itself is static; firmware was not executed
> and no update, reset, recovery or flash occurred. Elsewhere in the research project, one separately
> authorized normal-mode GET was attempted; its candidate response is explicitly unverified and does
> not validate the protocol (see `research/cpro-live-get-20261127.md` and
> `docs/KNOWN-UNKNOWNS.md`). The candidate image was fetched from the public CDN for hash comparison;
> that was not device access. Every row below
> keeps the uncertainty language of its source report; where a source says "candidate", "opaque",
> "unresolved" or "not established", this document says the same. Addresses are image offsets under
> the assumed zero-linked model, not independently confirmed physical flash addresses.

## 1. Transport and HID report layout

- **Interface:** USB HID vendor collection, VID `0x361d` PID `0x0200` (normal/application mode),
  usage page `0xff00`, usage `1` (`research/xpanel-cpro-settings-transport-spec.md`,
  `evidence/rita-identification.md`). Windows PnP enumeration independently shows this collection as
  `Col03`, class HIDClass (vendor-defined) (`evidence/rita-identification.md`).
- **Interface identity cross-check:** the candidate firmware's USB device descriptor at image bytes `[0x25304,0x25316)` contains `12 01 00 02 ef 02 01 40 1d 36 00 02 05 03 01 02 03 01`, declaring VID `0x361d`, PID `0x0200`, and `bcdDevice 0x0305`. Its VID/PID match the previously recorded USB enumeration for the keyboard MCU. This corroborates product/interface identity only; descriptor bytes are candidate-image evidence and do not prove that exact image is installed or that the reported device version matches `0x0305`.
- **Descriptor-level report IDs** (passively captured registry, not firmware-confirmed): **output IDs 3 and 5**, **input IDs 4 and 6**, each with a 63-byte payload; ordinary keyboard/consumer input reports use IDs 1/2 separately. The candidate binary independently contains a 152-byte HID report-descriptor sequence at `[0x23701,0x23799)`; `FUN_00007e7c` passes its pointer/length to `FUN_0000d044` under the candidate registry name `HID_0`. The event-1 callback at `0x4ad0` copies selected endpoint data into candidate buffer `0x200094b7` and length `0x20005ea4`; on the zero-return copy path it submits work item `0x20000a2c` through `FUN_000141e8` to queue object `0x20005208`. The candidate task-frame builder and PSP context-switch path trace task base `0x20005208` through the saved frame and scheduler-selected context; the `0x9ef0` trampoline moves that first argument into `r0` before calling worker entry `0x18f8`. If this task-setup path is invoked, the task selected, and the context path executes, its initial worker argument is `0x20005208`. Invocation of the setup site remains unresolved: no direct immediate `BL`/`BLX` target to `0x14ef0` was found, and the word `0x14ef1` at image `0x1e150` has no identified consumer. This remains candidate-static evidence, not proof of physical scheduling or execution. Worker `0x18f8` uses `+0xd8/+0xdc` queue fields and, on its nonempty-queue path, calls `[item+4]`. The item is initialized with handler pointer `0x4a6d` (Thumb entry `0x4a6c`), which checks length 64, prefix byte `3`, byte 1 in `2..62`, then routes marker `0x10` to the RPC consumer or `0xf0` to dispatcher `0x4370`. This remains a conditional candidate static path: queue insertion depends on task/item state, buffer stability until dispatch is unverified, and runtime execution is unobserved. It does **not** map the runtime selector to descriptor report IDs 3–6 or prove host-visible delivery. The static configuration/HID length fields remain zero, so the host-visible descriptor contract is unresolved. The candidate image is not authenticated readback from the keyboard. Only output 3 / input 4 are used by the captured RPC and settings client; output 5 / input 6 remain unmapped and must not be probed. See `research/source-captures/keyboard-candidate-normal-mode-hid-descriptor-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-registration-to-receive-callback-2026-11-28.txt`, and `research/source-captures/keyboard-candidate-hid0-worker-dispatch-report3-2026-11-28.txt`.
- **Candidate endpoint-record selector trace (candidate only):** callback `0x4ad0` loads one byte from the nested callback record at `[object+0x20]+0x0c` and passes it to `FUN_0000d7e0`. The helper computes a table row as `((selector >> 7) + 2*selector) & 0xff`, rejects bit 7 and indices above 11, and therefore accepts only selector bytes `0..5`, mapping them to even-numbered rows `0,2,4,6,8,10` in a 12-entry table. Each row supplies a source pointer/length from which up to 64 bytes are copied. This is an endpoint-record selector/index path, not a demonstrated HID report-ID lookup; the selector field's exact runtime meaning, live row, copied byte layout, and mapping to report IDs 3–6 remain unresolved. See `research/source-captures/keyboard-candidate-hid-selector-to-endpoint-record-2026-11-28.txt`.
- **Outgoing report shape** (report ID 3, 63 data bytes, supplied separately from the ID by WebHID):

  ```
  byte 0        = 2 + payload_length        (header length field)
  byte 1        = marker (0xf0 normal-mode command | 0x10 RPC)
  byte 2        = command (0xf0 path only)
  bytes 3..     = payload (max 60 bytes)
  remaining     = zero padding to 63 bytes
  ```

  (`research/xpanel-cpro-settings-transport-spec.md`, `research/cpro-settings-validation-independent-20261127.md`).
  For the RPC marker the client instead sets data byte 0 to `M+3`, byte 1 to `0x10`, and copies `M`
  payload bytes from byte 2 (`research/cpro-rpc-export-candidates-20261127/README.md`, quoting the
  captured `Czy_Db5i.js` stream wrapper). Both forms are **host-construction evidence from a captured
  client**, not a confirmed wire capture.
- **Candidate firmware response prefix**: a bounded static trace shows a constructed buffer beginning
  `[04, payload_length+2, f1, command, payload...]` (`research/firmware-command9-static-20261127/README.md`,
  `research/cpro-pointer-provenance-20261127/README.md`). The first `04` is not independently
  established as a host-visible HID report ID; padding, delivery, and actual on-wire framing remain
  unverified. Separately, the captured client resolves its pending command on the relevant input
  buffer byte == `0xf1` **without matching command ID or sequence number** — a
  stale or unrelated reply can resolve the wrong pending request (`evidence/firmware-updater-static-analysis.md`
  §"HID framing and parser limitations", `research/xpanel-cpro-settings-transport-spec.md` §"Queue safety").

## 2. Firmware-side receive validation and marker switch

Direct instruction trace (`research/cpro-normal-branch10-20261127/README.md`,
`research/firmware-command9-static-20261127/README.md`, address range `0x4a6e..0x4a9e`):

1. `0x4a6e..0x4a84`: require `*(u32*)0x20005ea4 == 0x40` (64), require receive-buffer byte zero equal to `3`,
   and require unsigned `(length byte - 2) <= 0x3c`, i.e. the length byte must be **2..62
   inclusive**.
2. `0x4a86..0x4a8a`: marker byte 2 equal to `0x10` branches to the RPC ring append at `0x4aa2` (`B+3`, count = length byte minus 3); if the append returns nonzero, `0x9bb4` signals the consumer. Marker byte 2 equal to `0xf0` branches via `0x4ab8..0x4abc` to normal-mode dispatcher `0x4370` with byte 3 as command, payload `B+4`, and length = length byte minus 2. Both recognized branches converge at `0x4a90` after their consumer calls; any other marker enters that common path directly. At `0x4a90..0x4a9e`, code dereferences an object rooted at `0x2000654c` and tail-calls endpoint-event dispatcher `0xd8a4` with a byte — an unresolved path with an indirect `blx r6` callback at `0xd8ea` whose target and side-effect closure are not established.
3. **RPC-length underflow with an unresolved producer-alias condition:** when marker byte 2 is `0x10`, the candidate handler computes a 32-bit count = length byte minus 3 and calls the ring writer with source `B+3`. Its prior unsigned guard accepts length byte `2`, producing `0xffffffff`. The `0x20000c30` ring starts with a candidate-initialized `+0x1c` capacity of 30 bytes. `0x1798a` publishes its aggregate producer cursor at `+0x08` only after its loop; reader helper `0x179c8` consumes only through that committed cursor, so reader interleaving alone cannot defeat the 30-byte per-invocation bound under valid single-producer ring invariants. A separate candidate async endpoint-transfer completion path calls the same writer with a runtime ring pointer at context `+0x24c`; other direct callsites use a dynamic pointer at `+0x250`. Whether any of those pointers alias `0x20000c30`, or can write concurrently, remains unresolved. Thus the underflow is candidate-static, but a source over-read or physical vulnerability is not established. The copied receive-buffer layout and physical reachability also remain unverified. No malformed-report probe is recommended. See `research/source-captures/keyboard-candidate-rpc-ring-length-underflow-2026-11-28.txt`.

4. None of this is proof of how USB actually delivers bytes into this buffer, nor that the zero-linked
   addressing model reflects physical flash mapping (`research/firmware-command9-static-20261127/README.md`
   §"Address model").

## 3. The `0xf0` normal-mode command dispatcher (0x4370)

`0x437a..0x4380`: bounds `command <= 0x25` (37 decimal, 38 values 0x00–0x25), then `TBH [pc,r0]`
(Thumb table-branch-halfword). Table base `0x4384`; target formula
`target = 0x4384 + 2 * little_endian_u16(image[0x4384 + 2*case])`. Out-of-range command branches to
return. **All 38 target addresses were independently computed from pinned image bytes** and checked
against an explicit target list (`research/cpro-dispatch-map-20261127/README.md` — `verify.py`). This
establishes the *jump-table arithmetic*, not device reachability or complete semantic understanding
of every case; the per-case "state-change potential" and "direct calls" columns below describe
**direct dispatcher evidence only** — callees not separately traced remain opaque. No row is certified
read-only or side-effect-free: the bounded listing contains syntactic paths/callsites to the shared
response path `0x15c5c`, which itself mutates queue/scheduler state; feasible runtime reachability and
delivery are not established (see §4).

| Case | Target | Direct read/source | State-change potential | Direct non-response calls (opaque unless noted) |
|---:|---|---|---|---|
| 0 / 0x00 | 0x43d0 | inherited input pointer | opaque response | none |
| 1 / 0x01 | 0x43dc | no direct arbitrary-address source | opaque calls | 0x3184 |
| 2 / 0x02 | 0x43e8 | no direct arbitrary-address source | opaque calls | 0x3670 |
| 3 / 0x03 | 0x43f4 | no direct arbitrary-address source | opaque calls | 0x3c0c, 0xeb14, 0x14f54 |
| 4 / 0x04 | 0x440e | payload byte | opaque calls | 0xeb58, 0xeb38 |
| 5 / 0x05 | 0x442a | no direct arbitrary-address source | **system-control write; loop** | 0x15c58 |
| 6 / 0x06 | 0x4458 | no direct arbitrary-address source | **IRQ/register changes; loop** | 0x15c58, 0x69b4, 0x148b0, 0x576c |
| 7 / 0x07 | 0x4476 | runtime base + index (see below) | opaque response | none |
| 8 / 0x08 | 0x44e8 | fixed tables + index | opaque calls | 0x1ded6, 0x1de88 |
| 9 / 0x09 | 0x4534 | fixed map + indexed RAM (GET actuation — see below) | opaque response | none |
| 10 / 0x0a | 0x456e | payload/map; callees opaque (SET actuation — see below) | setter calls | 0x508c, 0x14f24, 0x3510 |
| 11 / 0x0b | 0x45d2 | payload; callee opaque | opaque calls | 0x3c88 |
| 12 / 0x0c | 0x44b2 | callee-returned base + index (see below) | opaque calls | 0x3c28 |
| 13 / 0x0d | 0x45f4 | payload/map; callees opaque (SET RT enabled) | setter calls | 0x5154, 0x508c |
| 14 / 0x0e | 0x4634 | payload/map; callees opaque (SET RT sensitivity) | setter calls | 0x5194, 0x508c |
| 15 / 0x0f | 0x466e | payload; callees opaque | optional setter/input-buffer write | 0x6d38, 0x6d54 |
| 16 / 0x10 | 0x468c | fixed map; callee opaque (GET RT enabled) | opaque calls | 0x5140 |
| 17 / 0x11 | 0x46c6 | fixed map; callee opaque (GET RT sensitivity) | opaque calls | 0x5184 |
| 18 / 0x12 | 0x4720 | input pointer; callee opaque (SAVE ALL SETTINGS — client-side label) | opaque calls | 0x15dc4 |
| 19 / 0x13 | 0x472c | payload; callees opaque | conditional control calls | 0x69b4, 0x15c58, 0x698c (repeated) |
| 20 / 0x14 | 0x4776 | fixed pointer | opaque response | none |
| 21 / 0x15 | 0x477e | constant | opaque response | none |
| 22 / 0x16 | 0x478c | callee-produced stack data | opaque calls | 0x5360, 0x5518, 0xdb6 |
| 23 / 0x17 | 0x47b0 | payload; callee opaque | opaque calls | 0x536c |
| 24 / 0x18 | 0x47d0 | callee-produced stack data | opaque calls | 0x5518, 0xdb6 |
| 25 / 0x19 | 0x47fc | payload; callee opaque | setter-like call | 0x1de88, 0x5544 |
| 26 / 0x1a | 0x4844 | payload; callee opaque | state-changing potential | 0x538c |
| 27 / 0x1b | 0x4870 | payload; callee opaque | state-changing potential | 0x5454 |
| 28 / 0x1c | 0x4890 | payload; callees opaque | optional setter | 0x6590, 0x6560 |
| 29 / 0x1d | 0x48bc | fixed literal pointer store | **global 64-bit store** | 0x1d8ac, 0xa6c |
| 30 / 0x1e | 0x48e0 | callee opaque | opaque calls | 0x55d4 |
| 31 / 0x1f | 0x48f0 | payload; callee opaque | setter-like call | 0x55e0 |
| 32 / 0x20 | 0x490a | fixed table; callee opaque | opaque calls | 0x5608 |
| 33 / 0x21 | 0x4942 | fixed map; callee opaque | state-changing potential | 0x5624 |
| 34 / 0x22 | 0x498e | callee opaque | opaque calls | 0x70a8 |
| 35 / 0x23 | 0x49ae | payload; callees opaque | optional setter | 0x65dc, 0x65c0 |
| 36 / 0x24 | 0x499e | callee opaque | opaque calls | 0x64d8 |
| 37 / 0x25 | 0x49d8 | callee-produced stack data | opaque calls | 0x40cc |

Source: `research/cpro-dispatch-map-20261127/README.md` (full table, `dispatch.json` instruction-level
evidence). That report explicitly cautions: this is "calculation under the assumed address model, not
reachability on a device or semantic correctness"; the CFG walk is "an overapproximation... not a
feasible-path proof"; and **"export status: unresolved" — this does not prove no firmware export/read
mechanism exists**, only that none has been demonstrated from the dispatcher table alone. Case 5's
direct system-control write and case 6's interrupt/register path are flagged as making "speculative
enumeration... dangerous."

### Cases with deeper, corroborated analysis

- **Case 9 (GET actuation, `0x4534`)** — matches the captured client's command 9
  `[start,count]` → reply payload `[start+1? ...]` pattern used for actuation and the
  closely-related RT-enabled/sensitivity GETs. Reads `first payload byte` (start, rejected if `>0x43`=67),
  `second payload byte` (count, clamped to `0x3b`=59), then for `count` iterations reads
  `*(0x22d06 + start + i)` (an image-embedded logical-key map) and `*(0x20005574 + map_value*16 + 0xe)`
  (an indexed RAM settings table), writing to a stack buffer, then calls the shared response builder
  `0x15c5c` with command 9. It does **not** validate `start+count` against the logical map length.
  No settings write occurs in this case; however the shared response/queue machinery it calls is not
  proven side-effect-free (`research/firmware-command9-static-20261127/README.md` and `FOLLOWUP.md`).
- **Case 10 (SET actuation, `0x456e`)** — reads `first payload byte` (start) **before** checking length;
  `start > 0x43` or `length == 0` returns without a reply. For each accepted entry it clamps the raw
  value to `1..39` then calls `0x3510(mapped_id, clamped, derived)`, which rejects `mapped_id > 71` or
  value args `> 41`, raises the practical minimum to `2` for ordinary IDs (so raw `0`/`1` become `2`,
  **not rejected**), and performs four direct RAM stores per accepted entry (settings byte at
  `0x20005574 + mapped*16 + 0xe`, a 16-bit-lookup-derived word at the same base, a per-profile byte at
  `0x200094fc + profile*0xfb + mapped + 0x20`, and a word at `0x200059f4 + mapped*16 + 8`). It then
  **unconditionally** calls `0x508c(2)` once per accepted request (even for a zero-effect single
  iteration), which can reach `0x4b10 -> b42c -> [indirect method]` attempting a
  `profiles/%d/actuation` storage write (see `docs/STORAGE.md`). The constructed reply reuses
  **command 9** (not 10) with the original unmodified payload — this is an **echo, not a status or
  persistence result**, and is wire-indistinguishable from a GET-9 reply with the same fields
  (`research/firmware-command10-static-20261127/README.md`,
  `research/cpro-settings-validation-independent-20261127.md`).
- **Case 7 (`0x4476`) and case 12 (`0x44b2`)** both take a byte index `i <= 0x43` (67) and copy a
  fixed 20 bytes per index from a *runtime* base — **neither is a demonstrated host-supplied absolute
  address**. Case 7's base is loaded from RAM literal `0x2000542c`, which is set only by a *conditional*
  initializer (`0x6de2..0x6e06`) that copies `0x558` bytes from a registry-derived pointer to fixed
  address `0x040044a0`; if that initialization ran and nothing overwrote it, case 7 reads
  `0x040044a4..0x040049f3`. Case 12's base comes from a different runtime word, `[0x20005e88]`, which
  is written by the settings-registry writer described in `docs/STORAGE.md`; if that succeeded, case
  12 reads `base+4 .. base+0x553` (68 × 20-byte elements). Both cases "fit within" ranges established
  elsewhere by storage-registry logic, but "other writers, corruptions, remapping, callbacks, runtime
  contents and reachability remain unresolved," and this "does not prove arbitrary firmware reading
  impossible or either path safe" (`research/cpro-pointer-provenance-20261127/README.md`).
- **Case 18 (`0x4720`)**, labelled only by client-side correspondence to "SAVE ALL SETTINGS" (command
  18, empty payload, `research/xpanel-cpro-settings-transport-spec.md`), selects the original input
  pointer with a one-byte response; the outer framing constrains but does not make this pointer an
  arbitrary memory address (`research/cpro-dispatch-map-20261127/README.md` §56).

### Shared response path (used by every case that replies)

`0x15c5c..0x15c8c`: clamp payload to 60 bytes, build `[04, payload_length+2, f1, command, payload]`,
copy to a stack frame via `0x1de88`, then `0x4324` selects a queue object by marker and calls
`0x13dc4` with zero wait parameters — this itself mutates queue/scheduler RAM state and can invoke
further RTOS-like helpers (`0x1d714`, `0x1d64a`, `0x14678`, `0x1dbc6`, and deeper). After any dispatch
(response or not), `0x4a90..0x4a9e` always runs and tail-calls `0xd8a4`, which performs endpoint-flag
writes and an **unresolved indirect callback** `blx r6` at `0xd8ea`
(`research/firmware-command9-static-20261127/README.md` §"Response and side effects",
`research/firmware-command9-static-20261127/FOLLOWUP.md`). **Therefore no case, including the
read-only-looking ones, can be called side-effect-free or certified safe to send to a device** on
this evidence.

## 4. The `0x10` marker — RPC layer over the HID stream

### 4.1 Framing and ring buffer

At `0x4aa2` (reached only for `B byte 2==0x10`): call `0x9bac`, which returns the fixed literal object
address `0x20000c30` (**the object address itself, not a dereference**); then call `0x1798a(object,
B+3, L-3)` where `L=B byte 1`. `L=2` passes `0xffffffff` as the requested copy length due to unsigned wraparound. `0x1798a` copies bytes from the receive buffer
into a ring-like structure rooted at `0x20000c30` (fields read/written at offsets `0,4,0xc,0x10,0x14,0x18,0x1c`),
then conditionally signals a second object via `0x14098` (BASEPRI masking, scheduler-style wake). The
writer re-queries free space per chunk; reader helper `0x179c8` reserves progress at `+0x10` and
`0x17a00` commits progress at `+0x14`, which the writer uses in its free-space calculation. The writer
publishes the producer cursor at `+0x08` once, after the append loop, while the reader consumes only
through that committed cursor. Under valid ring invariants and a single non-reentrant producer,
reader interleaving can free only pre-existing committed bytes and the invocation remains bounded by
the 30-byte capacity. The candidate async completion path at `0xb364` looks up a context through RAM
list head `0x2000755c` using `0x17c7c`, subtracts `0x264` from the returned node pointer, and passes
that context to `0xb2f4`; the callback path reads its dynamic ring pointer at `context+0x24c`. A separate
pointer-word scan found Thumb-pointer-shaped `0xb2ad` at `0x1e030` (target `0xb2ac`) and `0xb105`/`0xb0cd`
at `0x22258`/`0x22268` (targets `0xb104`/`0xb0cc`, which read dynamic `+0x250` fields). The paired word
at `0x1e034` points to `0x1e260`, whose word at `0x1e268` points to `0x22254`; at `0xb2d6`, code loads
`0xb169` from literal `0xb2f0` and passes it to `0x1d584`. Ghidra found no direct code references to the
pointer slots or these handler entries, so this is compatible with indirect registration but does not
establish a table schema, consumer, or execution. The pointer origins are narrowed, but field values,
initialization, runtime aliasing with `0x20000c30`, and physical reachability remain unknown; see
`research/source-captures/keyboard-candidate-ring-context-origin-2026-11-29.txt`.
The handler-pointer trace can now distinguish the two callback-bearing records built by the instruction block at `0xb2ac`. Literal `0xb2ec` is `0x17d03` (Thumb entry `0x17d02`), while `0xb2f0` is `0xb169` (Thumb entry `0xb168`). If entered with an owner pointer in `r0`, the block loads `context = [r0+0x10]`, stores that owner at `context+0x264`, links a node at `context+0x268` under list head `0x2000755c`, then initializes `context+8` with `FUN_0001d508` and `context+0x18` with `FUN_0001d584`. The former clears 0x10 bytes and stores callback `0x17d03` at +4; the latter clears 0x30 bytes, stores callback `0xb169` at +4, and sets +0xc to `0x100`. These are candidate-static effects if the block is entered. Ghidra found no direct code reference to `0xb2ac`; a pointer-shaped word at `0x1e030` is a lead, but its consumer and execution are unknown.

`0x17d02` is a trampoline: for item `context+8`, it loads the callback from `context`, the second argument from `context+4`, the first argument from `context+0x264`, then branches through the callback pointer. `FUN_0000b2f4` conditionally submits `context+8` to queue-control object `0x200048c0` through `FUN_0001d542`/`FUN_00014134`; which task services that object remains unknown. A broader trace now finds a separate candidate path for `context+0x18`: if `0xb0cc` is entered, its state checks pass, and the item flags permit queuing, it calls `FUN_0001798a` with ring `[context+0x250]`, then calls `FUN_00014264(0x200048c0,context+0x18,0,0)`. For zero delay/flags, `0x14264` raises BASEPRI, calls `0x14134`, then restores BASEPRI. On the accepted insertion path, `0x14134` links the item into the supplied task-like object's `+0xd8/+0xdc` list; its empty- and nonempty-tail branches both converge on a call to `0x1d456` with that object. `0x1d456` passes the object's `+0xe0` list head to `0x1d7ea`; when a waiter is present, that helper removes the first waiter, clears its wait fields, calls `0x1d878` on waiter `+0x18`, and passes it to `0x14488`, which conditionally inserts it into a scheduler list. This is a candidate-static waiter-notification path, not direct callback execution. The identity of any waiter that could drain `+0xd8/+0xdc` remains unresolved. If the `0xb0cc` context is the same instance initialized by `0xb2ac`, the `context+0x18` item has callback `0xb168` and flags `0x100`; `0xb168` reads ring `[item+0x238]` (parent `context+0x250`) and owner `[item+0x24c]` (parent `context+0x264`). This is a matching candidate-static producer/enqueue/consumer layout, but shared runtime context identity is unproven. Thus candidate code contains a conditional path, not evidence that the callback executes: there is no direct code reference to `0xb0cc`, and no proof that queue `0x200048c0` is drained. The separately traced `0x18f8` worker uses task object `0x20005208`; do not equate it with `0x200048c0`. Function `0xb104` is a distinct one-byte producer path that submits with delay argument `0x0a`, taking `0x14264`'s deferred/timer branch rather than its immediate queue branch. Full pinned traces: `research/source-captures/keyboard-candidate-ring-context-plus18-enqueue-2026-11-29.txt` and `research/source-captures/keyboard-candidate-queue-waiter-wakeup-2026-11-29.txt`; scripts: `research/scripts/TraceCandidateQueueTaskObject.java` and `research/scripts/TraceCandidateQueueWakeup.java`.

**Task-binding follow-up (candidate only).** A read-only trace found two rows in the candidate task table `[0x1e620,0x1e680)`, plus direct setup paths for objects `0x200039c0`, `0x20004e78`, and the known `0x20005208` worker. The table row at `0x200047e8` uses entry `0x98dc`; notably `0x200048c0 == 0x200047e8+0xd8`. This is an address relation only: it does not establish that these are the same object or that row 1 services the queue. The known `0x18f8` worker is set up with argument `0x20005208`, so that setup is not a binding to `0x200048c0`. No service task is identified; the candidate table initializer itself has no direct code xref in the current Ghidra database. See `research/source-captures/keyboard-candidate-task-bindings-queue-service-2026-11-28.txt`.

Therefore this is not a confirmed source over-read or physical vulnerability. This is "a direct path [that] copies bytes *from the receive buffer into a RAM-object-selected destination*... it does not directly interpret the incoming bytes as an address" — **not evidenced as an arbitrary firmware read/export primitive**, but a downstream consumer was not ruled out at this stage of the research (`research/cpro-normal-branch10-20261127/README.md`).

### 4.2 Consumer, byte-stream framing, and decode

The consumer side (`research/cpro-rpc-consumer-20261127/README.md`) reads the same ring object
(`0x20000c30`, cross-referenced again at `0x97b8`/`0x9830`). A state machine at `0x1743c` recognizes
start byte `0xab`, escape byte `0xac`, and end byte `0xad` — "consistent with framing used by the
captured host RPC client, but... not proof of wire delivery." On a decoded message, a function-pointer
table entry at image `0x1e6dc` (Thumb target `0x97ad`) is invoked via
`0x98e2 → 0x990a → 0x1a6bc → 0x1a4ac → 0x1a19c → 0x1a0c6 → 0x1a0a8`, each step a static,
conditional path with possible failures, "not proof the worker runs or every decode invokes it." A
separate response path (`0x98dc → 0x996e`) calls an encoder `0x1a068` using object `0x20000c10`.

### 4.3 Two-level group/method dispatch and the 17-entry registry

After decode, `0x991e..0x9924` scans a 12-byte-record RAM table (`0x200018dc..0x20001900`) for a
matching **group byte**. **Conditional on the startup copy** of image offset `0x23c3c` into
`0x20000000` (length `0x1900`) having completed and RAM being unchanged, three records are initialized
from image offsets `0x25518`, `0x25524`, `0x25530` to `(0x17487,0,4)`, `(0x174e3,0,3)`, `(0x168ed,0,5)`
(Thumb entries `0x17486`, `0x174e2`, `0x168ec`). Each wrapper dispatches by decoded method byte to
`0x9b30`. A second table (8-byte entries, literal pool `0x2562c..0x256b4`) derives per-group first/last
record indices by matching group byte+4 to RAM group byte+8; under those table values this yields
group 4 → records 0–1, group 3 → records 2–4, group 5 → records 5–16. **"Before this initializer the
copied bounds are zero"** — initializer invocation/order was not established
(`research/cpro-rpc-consumer-20261127/README.md`). `0x9b38..0x9b5e` then scans the matched record
range, matching method byte against entry base `0x2562c`, flag byte `+6`, and calling the handler
pointer at match.

**All 17 raw registered methods** (`research/cpro-rpc-consumer-20261127/README.md` §"All 17 raw
registered method pointers"). The group/field names are **cross-artifact field-number
correspondences to the captured XPanel client's generated RPC schema** (root fields `core=3,
behaviors=4, keymap=5`, per `research/cpro-rpc-export-candidates-20261127/README.md`), **not
authenticated firmware symbols**. `flag` is the raw registry byte, not an established security
property.

| Group / client field name | Method # | Entry | Flag |
|---|---:|---:|---:|
| behaviors / getBehaviorDetails | 2 | 0x9d8c | 0 |
| behaviors / listAllBehaviors | 1 | 0x9c18 | 1 |
| core / getDeviceInfo | 1 | 0x9e34 | 1 |
| core / getLockState | 2 | 0x174f0 | 1 |
| core / resetSettings | 4 | 0x9e78 | 0 |
| keymap / addLayer | 9 | 0x7994 | 0 |
| keymap / checkUnsavedChanges | 3 | 0x16954 | 0 |
| keymap / discardChanges | 5 | 0x7b40 | 0 |
| keymap / getKeymap | 1 | 0x7d2c | 0 |
| keymap / getPhysicalLayouts | 6 | 0x7900 | 0 |
| keymap / moveLayer | 8 | 0x7c20 | 0 |
| keymap / removeLayer | 10 | 0x7a48 | 0 |
| keymap / restoreLayer | 11 | 0x7aa0 | 0 |
| keymap / saveChanges | 4 | 0x78d4 | 0 |
| keymap / setActivePhysicalLayout | 7 | 0x7ca0 | 0 |
| keymap / setLayerBinding | 2 | 0x7804 | 0 |
| keymap / setLayerProps | 12 | 0x7ba4 | 0 |

The captured client also defines `core.lock` (field 3), but **this bounded registry contains no
group-3/method-3 row** — "a table fact, not proof the server lacks every alternative implementation"
(`research/cpro-rpc-consumer-20261127/README.md`). None of the 17 matched names denotes a generic
firmware/filesystem export; this is not a claim about complete call trees for any of them, and the
names "suggest mutations/reset and must not be tested."

### 4.4 Application-level RPC schema (client side, for correlation only)

From the captured XPanel keymap UI (`research/cpro-rpc-export-candidates-20261127/README.md`):
request root fields `requestId`, `core`, `behaviors`, `keymap`; the client calls `core.getDeviceInfo`
then `core.getLockState` and gates further loading on an "unlocked" result. Encoding uses
`Ki.encode`/`Pi.decode` with a delimiter/escape transform (`Qa`, consistent with the `0xab/0xac/0xad`
state machine above) piped over the HID stream described in §4.1; response correlation (`fr`) compares
response and request IDs **at the application layer**, not inside the 17-entry registry mechanism
itself. This is schema evidence from one captured client build, "not proof that every server
implements them," and includes mutation/reset operations that were not exercised.

## 5. What is *not* established here

- No case or RPC method above has been shown to read or export arbitrary firmware/flash bytes; several
  reports explicitly say the opposite claim ("no export exists") is equally unproven.
- The response path (`0x15c5c`), the RPC decode/dispatch chain, and the fallthrough endpoint path
  (`0xd8a4`) all touch unresolved indirect calls or scheduler/queue state; **no path in this document
  is certified side-effect-free**.
- See `docs/KNOWN-UNKNOWNS.md` for the full list of unresolved callees, installed-identity caveats, and
  event-producer gaps.
