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
- **Live confirmation on the user's unit (2026-12-01, passive macOS `ioreg` enumeration only — no HID report sent):** the connected device reports `idVendor=0x361D`, `idProduct=0x0200`, `bcdDevice=0x0305`, `bDeviceClass/SubClass/Protocol=0xEF/2/1`, `bMaxPacketSize0=64` — a byte-for-byte match of every field in the candidate image's embedded device descriptor above. Product string `"Centerpiece-Pro-MCU"`, vendor string `"Finalmouse"`, serial `"7F8689969E752ABE"`. A sibling node `"Centerpiece-Pro-GPU"` (`idProduct=0x0202`, same `kUSBContainerID`) matches the companion app's `display` device filter. Full capture: `research/source-captures/keyboard-live-usb-hid-enumeration-2026-12-01.txt`. This is the project's first confirmed static-image-to-live-device descriptor correlation. A separate live `CMD_VERSION` exchange is documented below; its reply is a self-reported build string, not full code readback or binary authentication. Other `docs/UPDATE-READINESS.md` gates remain open.
- **Descriptor-level report IDs** (previously passively captured registry; **now independently reconfirmed live, 2026-12-01**, by decoding the 152-byte raw HID report descriptor): the source-capture heading's “126 bytes” label is incorrect—the hex payload parses to 152 bytes—and the raw ID-1 fields encode a 104-bit NKRO bitmap, not the older decoded-text six-key claim (see the pinned byte parser in `keyboard-firmware/crates/kb-core/src/descriptor.rs`). **output IDs 3 and 5**, **input IDs 4 and 6**, each with a 63-byte payload; ordinary keyboard (ID 1) and consumer-control (ID 2) input reports are separate, standard, non-vendor collections. Raw descriptor and full decode in the source-capture file above.
- **Live command exchange, 2026-12-01 (Rita/Windows; blocked on macOS by a kernel-level keyboard-class HID protection, see `research/source-captures/keyboard-live-cmd-ping-version-probe-2026-12-01.txt` for why):** sent `CMD_PING` (command 0) and `CMD_VERSION` (command 0x14/20) on report ID 3, both named directly from the captured XPanel client's own enum and both flagged in the dispatcher table above as the two lowest-risk cases ("opaque response", "none" for direct non-response calls). Device replied on **report ID 4** with marker byte **`0xF1`** in both cases — live-confirming the previously static-only reconstructed response prefix noted as unverified in `docs/REVIEW.md`. `CMD_VERSION`'s reply payload decodes to ASCII `"0.6.2-362dfdd"`, an exact match to the candidate CDN firmware's own build tag analyzed throughout this document. The two captured 64-byte Ping/Version responses have the same absolute suffix at bytes 17–63. Little-endian words at report offsets 36, 40 and 44 are `0x200094b7`, `0x00000002` and `0x20007d38`, respectively. These are observed values, not established sources. `0x200094b7` matches a candidate-static event-1 callback buffer address derived by disassembly, but the match alone does not establish that this callback buffer supplied the response bytes. The two frames cannot distinguish reused or uninitialized local bytes from deterministic or downstream-generated padding. The complete captured Keycal frame has 39 undeclared bytes at report offsets 25–63 that differ from Ping/Version bytes at those same offsets; the complete Keylut frame uses all 60 declared payload bytes and has no undeclared tail. The checked-in profile response examples are abbreviated, so their full tails are not independently verifiable. See `research/source-captures/keyboard-candidate-response-builder-tail-audit-round264-2026-12-13.md` for the pinned candidate-static builder analysis. No write/erase/reset/bootloader command was sent; the device continued operating normally throughout. The candidate binary independently contains a 152-byte HID report-descriptor sequence at `[0x23701,0x23799)`; `FUN_00007e7c` passes its pointer/length to `FUN_0000d044` under the candidate registry name `HID_0`. The event-1 callback at `0x4ad0` copies selected endpoint data into candidate buffer `0x200094b7` and length `0x20005ea4`; on the zero-return copy path it submits work item `0x20000a2c` through `FUN_000141e8` to queue object `0x20005208`. The candidate task-frame builder and PSP context-switch path trace task base `0x20005208` through the saved frame and scheduler-selected context; the `0x9ef0` trampoline moves that first argument into `r0` before calling worker entry `0x18f8`. If this task-setup path is invoked, the task selected, and the context path executes, its initial worker argument is `0x20005208`. Invocation of the setup site remains unresolved: no direct immediate `BL`/`BLX` target to `0x14ef0` was found, and the word `0x14ef1` at image `0x1e150` has no identified consumer. This remains candidate-static evidence, not proof of physical scheduling or execution. Worker `0x18f8` uses `+0xd8/+0xdc` queue fields and, on its nonempty-queue path, calls `[item+4]`. The item is initialized with handler pointer `0x4a6d` (Thumb entry `0x4a6c`), which checks length 64, prefix byte `3`, byte 1 in `2..62`, then routes marker `0x10` to the RPC consumer or `0xf0` to dispatcher `0x4370`. This remains a conditional candidate static path: queue insertion depends on task/item state, buffer stability until dispatch is unverified, and runtime execution is unobserved. It does **not** map the runtime selector to descriptor report IDs 3–6 or prove host-visible delivery. The initial template fields at `0x25368` and `0x25371..0x25372` are zero; Round 290 now traces a conditional candidate phase-4 callback writing `iInterface=1` and `wDescriptorLength=152` after the `usb_enable` call. This still does not establish the final descriptor bytes or host-visible contract; see `research/source-captures/keyboard-candidate-hid-descriptor-length-registration-round290-2026-12-14.md` and `tests/test_usb_hid_descriptor_length_registration_round290.py`. The candidate image is not authenticated readback from the keyboard. Only output 3 / input 4 are used by the captured RPC and settings client; output 5 / input 6 remain unmapped and must not be probed. See `research/source-captures/keyboard-candidate-normal-mode-hid-descriptor-2026-11-28.txt`, `research/source-captures/keyboard-candidate-hid0-registration-to-receive-callback-2026-11-28.txt`, and `research/source-captures/keyboard-candidate-hid0-worker-dispatch-report3-2026-11-28.txt`.
- **Candidate endpoint-record selector trace (candidate only):** callback `0x4ad0` loads one byte from the nested callback record at `[object+0x20]+0x0c` and passes it to `FUN_0000d7e0`. The helper computes a table row as `((selector >> 7) + 2*selector) & 0xff`, rejects bit 7 and indices above 11, and therefore accepts only selector bytes `0..5`, mapping them to even-numbered rows `0,2,4,6,8,10` in a 12-entry table. Each row supplies a source pointer/length from which up to 64 bytes are copied. A separate producer/dispatcher trace (`research/source-captures/keyboard-candidate-endpoint-event-row-production-2026-11-29.txt`) shows internal row `k` encoded as `(k >> 1) | ((k & 1) << 7)` and decoded back to `k`; these even rows are the direction-bit-zero half of the internal endpoint-number pairs. This remains an internal candidate mapping only; it does not establish actual USB direction, host-visible endpoint, report-ID mapping, or runtime behavior. See `research/source-captures/keyboard-candidate-hid-selector-to-endpoint-record-2026-11-28.txt`.
- **Candidate response USB-context trace (Round 265; static only):** `report_queue_submit` routes marker `0xf1` to candidate queue `0x20001590`; its candidate template gives 64-byte items and capacity 64. Consumer `0x42b0` tries queue `0x20001560` first, then `0x20001590`, and passes a 64-byte buffer to gated worker `0x7ed4`. Separately, `usb_dc_attach` conditionally passes root `0x200049b8+8` as the mode-6 initializer's output pointer; the candidate initializer stores context pointer `0x20007ba0` there. Candidate endpoint dispatcher `0xd77c` later reads the same root `+8` context and invokes a method through the operation table at root `+0x0c`. Queue initialization, enqueue success, consumer execution, worker gates, and transfer remain conditional; the queue template's size/capacity only apply if copied and unchanged. This does not establish USB configuration descriptors or host receipt, and it does not map the internal selector to report ID 4. See `research/source-captures/keyboard-candidate-response-usb-context-trace-round265-2026-12-13.md` for exact spans, hashes, and limits.
- **Candidate descriptor-walker/interface-callback reconstruction (Round 266; static only):** candidate walker `0xab78` has a conditional indirect callback at `0xac1c`, passing the interface descriptor and zero-based alt-zero ordinal. Its two pinned callback rows target `0x17cee` (CDC fields) and `0x18780` (HID interface number and endpoint count). Under the modeled walk of the candidate template, the interface numbers become 0/1/2, `wTotalLength` is computed as 107, and endpoint allocation yields `0x81`, `0x82`, `0x01`, `0x83`, `0x02`. These are conditional candidate-static effects only: startup copy, callback execution, emitted descriptors, actual enumeration, and host-visible endpoint/report-ID mapping remain unproved. The initial template fields are not a live configuration capture; this reconstruction is not a runtime descriptor capture. See `research/source-captures/keyboard-candidate-usb-descriptor-callback-rebuild-round266-2026-12-13.md` and `tests/test_usb_descriptor_callback_rebuild_round266.py`.
- **Candidate USB phase-order and shared descriptor/endpoint dataflow (Round 267; static only):** candidate thread entry `0x13a08` calls the phase-3 dispatcher, helper `0x1dcbe`, then the phase-4 dispatcher. Phase-3 row `0x1e1a0` points to `0xa9a4`/`0xab78`; phase 4 later reaches `0x9670` → `usb_enable` `0xa9cc`, followed by the conditional `HID_0` descriptor-registration callback `0x7e7c`/`0xd044`. On the candidate's successful walker path, `0xab78` returns descriptor base `0x200016c8`; `0xa9a4` forwards it to `0xa978`, which stores it at `0x20007370+0x24`; `usb_enable` loads that field and reads descriptor bytes `+1` and `+7` for its type/EP0-MPS check. Separately, the walker and `usb_enable` use the same candidate RAM interface-row range `[0x200017ac,0x200017f4)`: the walker writes allocated endpoint-address bytes to each pair record at `+4`; `usb_enable` later iterates rows of stride `0x24`, loads the pair callback/address, and calls `usb_dc_ep_set_callback` `0xd918`, whose bounded body conditionally writes the callback pointer into an indexed endpoint slot. This is candidate-static producer/consumer dataflow and call ordering only. Startup-copy execution, conditional path success, actual configuration-descriptor delivery/enumeration, host-visible endpoint/report mapping, and host traffic remain unproved. See `research/source-captures/keyboard-candidate-usb-phase-order-round267-2026-12-13.md` and `tests/test_usb_phase_order_candidate_round267.py`.
- **Candidate EP0 configuration-descriptor response chain (Round 278; static only):** on the successful Round 267 walker path, `0xa978` stores Thumb handler `0xa541` at context `0x20007370+0x28` and hook `0xa285` at `+0x18`. For a modeled device-recipient setup (`bmRequestType=0x80`), dispatcher `0xa394` selects `+0x28`; standard handler `0xa540` can resolve `GET_DESCRIPTOR(Configuration,index=0)` through the registered descriptor chain, publish the descriptor pointer/`wTotalLength`, and return to callback `0xa884`. Under the conditional Round 266 row model, the interface hook has no matching callback for `wIndex=0`; the callback clamps to setup `wLength` and calls EP0-IN writer `0xa824` → `0x17c4c` → `0xd77c` → operation-table slot `0x22348` / Thumb entry `0x1b336`. Candidate template walking calculates configuration length 107 only if the conditional walker runs. This is a bounded candidate-static path, not a captured setup packet, runtime invocation, accepted controller transfer, host-visible descriptor, enumeration, or host receipt. Exact spans and limits: `research/source-captures/keyboard-candidate-usb-ep0-configuration-response-round278-2026-12-13.md`; regression: `tests/test_usb_ep0_configuration_response_round278.py`.


- **Candidate endpoint prime/completion downstream path (Round 279; static only):** selected method `0x1b336` stores buffer/length into the endpoint-state record and branches to transaction `0x1b240`; EP0-IN internal row 1 takes the control arm to `0x1b15c`, which range-tests `actualBuffer` against `DATABUFSTART` (read via `[[context+0x160]+12]`) and calls endpoint-prime `0x1afc0`. `0x1afc0` writes an ACTIVE (`0x80000000`) command word into the list at `[[context+0x164] | index<<3 | odd<<2]`, with length shifted `<<11` (HS form) or `<<16` (FS form) by the speed byte at `context+0x16b`; completion `0x1b37c` clears those entries to `0x40000000` and writes `INTSTAT` (`[base+0x20]`) through the same `+0x160/+0x164` pointers. The mode-6 initializer stores `0x40094000` at global context `+0x2cc` (speed byte 1 at `+0x2d7`), which exact-part LPC5526 headers identify as `USBHSD_BASE_NS` (USB1 high-speed device controller, IRQ 47); the NXP LPC55S2x/LPC552x data sheet lists USB1's high-speed host/device interface and device controller (§7.23.2.1). The mode-4 arm stores `0x40084000` (`USB0_BASE_NS`, full-speed USB0 device, IRQ 28) at `+0x160`. Both are device-controller paths, not a host/device identity conflict. Their register offsets coincide, but field definitions differ: USB0 `DATABUFSTART` mask `0xFFC00000` vs USBHSD `0xFFFFFFFF`; USB0 `EPLISTSTART` has the combined `0xFFFFFF00` mask, while USBHSD splits that same mask into programmable/fixed portions `0x000FFF00`/`0xFFF00000`. The candidate's 4 MiB buffer-window check is software behavior and does not alone prove a field mismatch. Startup execution and exact register-level compatibility remain unproved. This is candidate-static scheduling evidence only, not controller acceptance, completion, bus delivery, or host receipt. Exact spans and limits: `research/source-captures/keyboard-candidate-usbhsd-endpoint-prime-completion-round279-2026-12-13.md`; regression: `tests/test_usbhsd_endpoint_prime_completion_round279.py`.
- **Candidate USBHSD `DATABUFSTART` initialization boundary (Round 280; static only):** mode-6 initializer `0x10aa0` selects `USBHSD_BASE_NS=0x40094000`, sets speed byte `context+0x16b` to 1, and calls default-state routine `0x1b0da`. The routine writes `[controllerBase+0x0c]` only on its zero-speed branch (`0x1b158`). On the mode-6 nonzero-speed path, `0x1b122` loads `[controllerBase+0x0c]` into `r3`; `movs r3,#0` at `0x1b124` replaces that value before common stores. Its second decoded direct callsite is `0x1b922`; a later buffer selector reads base `+0x0c` at `0x1b1ae`. The effective USBHSD register value and other direct/computed/indirect writers remain unresolved. This is not startup or runtime proof, and no controller/bus/host behavior was observed. Exact spans, hashes, and caveats: `research/source-captures/keyboard-candidate-usbhsd-databufstart-default-state-round280-2026-12-13.md`; regression: `tests/test_usbhsd_databufstart_default_state_round280.py`.
- **Candidate USBHSD `DATABUFSTART` control-dispatch follow-up (Round 281; static only):** in the manifest-declared span `[0x1b590,0x1b92c)` (which ends inside the 32-bit `BEQ.W` at `0x1b92a` and is not a complete-function boundary), selector `r1=14` is in range and its Thumb `TBH` entry uniquely targets `0x1b902`. With a non-null context, the path first reads context `+0x15c` into `r3` and leaves selector `r1` unchanged. That block passes `0x80+i` and `i` for six iterations to helper `0x1b522`, then calls `SetDefaultState` at `0x1b0da` with the same context at `0x1b922`; the shared epilogue sets `r0=0` before this case returns. Null context returns status 3. The unsigned selector `>20` guard and in-range table selectors 9, 11, 12, 13, 16, 17, and 18 share status-1 exit `0x1b5e8`; selector 15 conditionally branches there when `r2==0`. Table slot `0x22354` contains Thumb pointer `0x1b591`, but method-table selection/invocation and upstream `r0`/`r1` provenance are unresolved. A bounded forced-Thumb/manifest screen found one same-register immediate-form pair from context `+0x160` to a word store at `+0x0c` (`0x1b11c` → `0x1b158`); exact address-word scans found no `0x4009400c` or `0x4008400c` literal. These screens are not exhaustive: computed, aliased, helper/callback, and indirect paths remain open. The context identity and speed byte `+0x16b` at the second call are not established, so the effective `DATABUFSTART` value remains unknown. No runtime/controller/bus/host evidence. See `research/source-captures/keyboard-candidate-usbhsd-control-dispatch-round281-2026-12-13.md` and `tests/test_usbhsd_control_dispatch_round281.py`.

- **Candidate USBHSD method consumer and tag-`0x10` queue producer (Round 282; static only):** bounded attach code at `0xd488` conditionally calls table slot `0x22354` with `r0` from global `+8` (the initialized state pointer), `r1=0`, and `r2=0`; the worker at `0xd2d6` conditionally calls the same slot for queued byte `0x10` with `r0` from context `+8`, `r1=14`, and `r2=0`. A candidate function locally named `USB_DeviceLpc3511IpIsrFunction` has a gated path that writes eight zero bytes and halfword tag `0x10` at record byte 8, then passes the stack record to notification wrapper `0xd984`. Its queue literal matches the worker's `0x20001620`; the wrapper passes zero timeout words and returns zero regardless of the queue-put status. The queue helper copies 12-byte items when space is available, while its full-queue branch can immediately error; two trailing source-record bytes are not established by the producer stores. This traces one candidate producer and two bounded table consumers, not a whole-image census, NXP ISR identity, IRQ routing/firing, successful enqueue, thread execution, method invocation, controller acceptance, or USB delivery. Full spans/hashes/limits: `research/source-captures/keyboard-candidate-usbhsd-control-method-consumer-round282-2026-12-13.md`; regression: `tests/test_usbhsd_control_method_consumer_round282.py`.
- **Candidate HID report-length registration into the configuration template (Rounds 290–292; static only):** the bounded `HID_0` path at `0x7e7c` resolves the name pointer through the device table, enqueues candidate report descriptor `[0x23701,0x23799)` with length 152, then conditionally writes `bInterfaceProtocol=1` at interface-descriptor `+7`; `iInterface` is at interface `+8` and is not written by this helper. The writes at interface-base `+16/+17` set the HID class descriptor's `wDescriptorLength` at HID-relative `+7/+8` to 152. USB-IF HID 1.11 identifies protocol value 1 as keyboard for subclass 1. Bounded pointer dataflow maps the target to candidate template bytes at `0x25361` under the previously recorded startup-copy assumption. Phase-4 rows place `usb_enable` before the `HID_0` callback. Separately, the candidate-static EP0 configuration-response handler can return the walked configuration descriptor and its `wTotalLength`, so the later stores fall within the modeled response buffer if all prior conditions hold. This creates an unresolved timing question about setup handling before the callback finishes, not a proven race. The report-descriptor bytes match the 152-byte raw IOKit capture; the live configuration descriptor, final SRAM bytes, other writers, request delivery, and enumeration remain unverified. See `research/source-captures/keyboard-candidate-usb-config-template-phase-order-round292-2026-12-14.md` and the Round 290/292 regressions.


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

### Limited Rust behavior (Round 263)

`kb_core::companion::dispatch_observed_command` is a pure, host-testable handler for only two
observed request shapes: normal command `0x00` (Ping) and `0x14` (Version), each with an empty
request payload. The outgoing request shape is supported by captured-client construction and
candidate-static analysis; no raw outgoing request frame was captured. The handler returns report
ID 4, marker `0xF1`, the echoed command, and either no Ping payload or a caller-supplied replacement
build identifier for Version. Tests compare the declared response prefix (4 bytes for Ping, 17 for
the captured Version build identifier) against the exact recorded live frames. Undeclared bytes are
zero-filled deliberately; this does not reproduce the observed shared suffix or establish its
mechanism. RPC and all other commands are rejected. This is not a stock firmware dispatcher, USB
transport, or general interoperability claim; no candidate side-effect behavior is implemented.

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
  `0x15c5c` with command 9. The 68-byte map has 68 unique values in `0..71`, omitting `16, 34, 43, 61`; this identifies a 68-request-index to 72-number settings-slot mapping in the candidate, **not** a verified physical matrix layout or orientation. The read loop does **not** validate `start+count` against the logical map length, so the index/count checks alone do not prove the map read stays within 68 bytes. No executed over-read or physical vulnerability is established. See `research/source-captures/keyboard-candidate-logical-key-slot-map-2026-11-29.txt`.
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
- **Additional per-key paths (switch cases `0x0d`, `0x0e`, `0x10`, `0x11`)** reuse the same
  68-entry map. Candidate setters write a Boolean to slot-record offset `+0x0f` or clamp a second
  per-key value to `2..10`; their paired getters read those values back. Setters also mirror to
  profile-relative offsets `+0x68` and `+0xb0`, respectively. Their user-facing meaning, profile
  selection semantics, runtime execution, and physical matrix positions remain unknown. The exact
  static trace and literal hashes are in
  `research/source-captures/keyboard-candidate-logical-key-map-setting-get-set-2026-11-29.txt`.
- **Candidate per-key sensor-to-event path (static only):** `FUN_0000e9dc` uses the active index at
  `0x20009c76` to read a 40-entry signed-halfword threshold table at `0x04000000 + index*0x50`, a
  per-key settings record at `0x20005574 + index*16`, and an event-ID byte at `0x22cbe + index`.
  The adjacent 72-entry event table and prior 68-entry request-to-slot map form an exact inverse
  crosswalk: the four slots containing `0x44` (16, 34, 43, 61) are excluded, and composition yields
  request/event identifiers 1 through 68 in order. The event builder creates an internal 10-byte
  category-3 message and attempts to enqueue it to `0x20001560`. A whole-image candidate Thumb-2 scan
  found one direct `BL` to `0xe9dc`, at `0x6eea` inside `FUN_00006d88`; that loop requires
  `is_pending_slot_transition_armed()!=0`, a modulo-10 counter of zero, and `FUN_00004344()!=0` before the call. This
  narrows the candidate-static caller/cadence but does not establish runtime execution. A separate
  candidate setup chain assigns entry `0x13a08` (which calls `0x6d88`) task object `0x20005110` and
  stack region `[0x2000e058,0x2000e858)`; its initializer prepares PSP `0x2000e848` but clears only
  eight bytes at the stack top plus specific initial-frame words. Reset code sets PSP and
  `CONTROL.SPSEL`; `0xc128` later loads the task PSP and clears CONTROL bit 2, not SPSEL bit 1. The
  startup BSS clear ends at `0x20009c94`, below the task stack base, so it does not initialize this
  stack. The candidate path is consistent with PSP-backed task entry, absent an intervening change;
  runtime execution and other writes remain unverified. See
  `research/source-captures/keyboard-candidate-key-event-task-stack-binding-2026-11-29.txt` and
  `research/source-captures/keyboard-candidate-startup-zeroing-vs-event-stack-2026-11-29.txt`.
  Candidate task `0x42b0` has a conditional path that pops that queue and passes a 64-byte
  buffer/length through `0x7ed4 → 0x187ec → 0x17c4c → 0xd77c`.
  The candidate startup copy initializes queue `0x20001560` with item size `0x40`, capacity 4, and
  256-byte storage; adjacent queue `0x20001590` has the same item size and capacity 64. Helpers `0x13dc4`
  and `0x13e74` use the configured item size when copying into and out of the queues. The category-3
  producer explicitly writes only bytes 0–9 of its `0x44`-byte stack allocation; an accepted insertion
  copies bytes 0–63. Under the traced call path, stack arithmetic places that local at
  `[0x2000e7a0,0x2000e7e4)` and the copied, unwritten 54-byte tail at `[0x2000e7aa,0x2000e7e0)`.
  This stays within the allocated local region (not an out-of-bounds read). The prior stack-vector overlap remains
  relevant, but a previously reported four-byte *later overwrite* is not established: every path reaching
  `0x15c32` first calls `0xeb14` at `0x6e8c`; its possible `0x6154` zero store precedes the vector writer,
  which then writes all 68 halfwords. The later `0xeb14` call at `0x6ec6` would take the heavy initialization
  path only if state byte `0x20007810` had been cleared in between. A candidate clear helper exists at `0xebac`,
  but direct-call scans do not connect it to this loop; indirect/concurrent entry remains possible. Therefore
  whether any later `0x6154` frame overwrites `[0x2000e7c0,0x2000e7c4)` is unresolved, as are all final
  last writers/runtime values; see `research/source-captures/keyboard-candidate-event-producer-stack-layout-2026-11-29.txt`.
  Later runtime queue mutation is not ruled out. Candidate initializer `0xd444` conditionally installs
  operation table `0x22340` at the root's `+0x0c`; its slot `+8` points to `0x1b336`. That method selects an internal transfer record, stores the supplied buffer pointer and length, and can continue through `0x1b240 → 0x1b15c → 0x1afc0` to a controller-state update using `[object+0x164]`. This is a candidate-static, conditionally reachable transfer-scheduling path—not proof of task execution, successful queueing, live USB traffic, or physical peripheral identity. The candidate descriptor declares vendor-page Report ID 4 as Input
  with 63 data bytes (64 including the ID prefix); the event's first byte is `4` and forwarded length
  is `0x40`, an exact shape match only. No mapping from this internal transfer record/selector to that
  report ID or a host-visible endpoint is established. A separate conditional setup trace resolves part of the internal table population: `0xd444` assigns 12-row table `0x20007674` to root `0x200049b8+0xb4`; when the root state permits initialization, operation table `0x22340` is installed at `+0x0c`. `0xa9cc` iterates two copied template records containing five `(callback, selector)` pairs. `0xd918` maps selector `0` to internal row 0 and `0x80` to row 1, writing each callback at row `+0x10`; on the complete candidate initialization path, later entries leave Thumb pointers `0xce05` (`FUN_0000ce04`) and `0xce31` (`FUN_0000ce30`) in those rows. This remains internal callback-table evidence, not a USB endpoint or report-ID mapping. See `research/source-captures/keyboard-candidate-transfer-callback-registration-2026-11-30.txt` for copied-template bytes, exact callback lists, hashes, and limits. A follow-up traces candidate registration phases: phase 3 passes the `HID_0` row to `0x18788`, a two-instruction zero-return callback, then calls separate helper `0x17b88`; phase 4 later invokes `0x7e7c` to register the descriptor. The row's `+4` context `0x200017d0` points at `0x20000cd4`, the same two-pair startup list consumed by `0xa9cc`: `(0xce31,0x80)` then `(0xce05,0)`. Callback `0x4ad0` reads the second pair's selector byte `0`, which `0xd7e0` maps to internal row 0; the other pair maps selector `0x80` to row 1. The separate lifecycle/status object at row `+0x0c` is `0x20001460`. This is a candidate-static internal cross-reference only. The phase helper is now decoded: `0x17b88` gates on bit 8 in the separate `row+0x14` record; `0x0a15c` checks bits 6/5 and atomically sets bit 5 after a nonnegative indirect-callback result. Inspected direct accesses do not reach the selector context, but the callback and other writers remain unresolved. USB endpoint/report mapping, runtime state, and physical execution are unverified. See `research/source-captures/keyboard-candidate-hid0-state-phase-gate-2026-11-30.txt`. The potential 54-byte stack-tail propagation is
  not an observed leak or device vulnerability; scheduling, callback/table persistence, report mapping,
  and runtime behavior remain unknown. A separate candidate action-data chain `[0x1ecf8,0x1ed58)` groups
  `start`, `resume`, `pause`, and `force_stop` labels with callbacks; `force_stop` points to
  `0x15b9a → 0xebac`, which clears candidate state byte `0x20007810`. This is a possible route to the
  conditional second initialization call, not proof that the action table is consumed or invoked, nor
  evidence of a late stack overwrite. The `force_stop` callback's candidate cleanup chain at
  `0xebac → 0x6120 → 0x3324 → 0x1e54 → 0x3280` clears candidate state, adjusts register state at
  addresses matching the LPC55S6x IOCON, SCTimer/PWM, HS GPIO, and ADC0 map, and waits on an ADC-base
  condition. This strengthens candidate-family compatibility only; action-table consumption, execution,
  physical MCU identity, and pin/matrix mapping remain unknown. See
  `research/source-captures/keyboard-candidate-kscan-adc-action-table-2026-11-30.txt` and
  `research/source-captures/keyboard-candidate-kscan-adc-force-stop-cleanup-2026-11-30.txt`.
  A lifecycle follow-up traces `start` through a nonzero-pointer gate at `0x2000542c`; when accepted,
  its wrapper calls `0xeb14` but returns zero regardless of that routine's result. Candidate state bytes
  `0x20007810`/`0x20007811` gate the `pause`/`resume` helpers, which clear or restore two indexed words
  under base `0x40085000`. The initializer is noncontiguous: entry `0xeb14` tail-branches to `0x6154`;
  this static path does not establish table consumption or runtime execution. See
  `research/source-captures/keyboard-candidate-kscan-adc-action-lifecycle-2026-11-30.txt`.
  A further candidate-static scan trace shows the initializer configuring peripheral/event records through
  `0x32a8`, `0x6154`, `0x104c4`, `0x15f56`, and `0x5f70`. Separately, guarded event-loop code calls
  `0xe9dc`, which reads active index `0x20009c76` and signed discriminator `0x20007814`, binary-searches
  40 signed halfword thresholds at `0x04000000 + index*0x50`, maps the threshold bucket through the
  candidate index-to-event table at `0x22cbe`, and passes fields from record `0x20005574 + index*0x10`
  to event builder `0x15d0c`. A newly traced candidate-static dataflow reads signed elements from the RAM buffer `0x20005430` (four-byte stride), interpolates against the table rooted at `0x04000000`, updates per-key records rooted at `0x200059f4`, and computes classifier field `0x20007814` from the active record's `+0` and `+4` values. A phase-3 registry entry named `kscan` calls `0xe088`, which candidate-statically zero-fills two adjacent 0x480-byte scanner-state regions, `[0x20005574,0x200059f4)` and `[0x200059f4,0x20005e74)`; it does not clear the active discriminator at `0x20007814`. Its follow-up record gate is clear in the startup template; if unchanged when the helper runs, the generic `+0x6c` callback is skipped, but the live field value is not established. A bounded writer census found generic `+0x64` stores in `0x1c2ba` and `0x1dc80` but no argument/pointer path tying them to this kscan object; computed aliases remain possible. No direct call to `0xe07c` was found, but indirect invocation is not excluded. See `research/source-captures/keyboard-candidate-kscan-helper-gate-writer-census-2026-11-30.txt`. This initialization does not prove task execution or physical key mapping; see `research/source-captures/keyboard-candidate-kscan-phase3-buffer-initialization-2026-11-30.txt`. A follow-up descriptor trace shows `0x1fa4` passes this buffer to a linked DMA chain with fixed source `0x400a0300` (candidate ADC0 base `0x400a0000` plus `0x300`) and an incrementing RAM destination. Under the compatible LPC55 address map and NXP DMA descriptor layout, this is strong candidate-static evidence for ADC-result DMA into the scanner buffer; it does not prove the unit's exact MCU/register identity or that the DMA path executes at runtime. The eight candidate calls to `0x1ed0` also use index bits 0..2 to select GPIO masks at port-field 0 bit 19 and port-field 1 bits 31 and 4, with polarity controlled by RAM words `0x200077fc` and `0x200077f0`; port-field 1 bit 24 is controlled by another state bit. A new initialization trace shows `FUN_00003458 → FUN_00003324` configuring candidate IOCON/GPIO outputs for port-field 0 pins 19 and 4 and port-field 1 pins 4, 15, 16, 24, 27, and 31. `FUN_00006d88` calls this setup before its `FUN_00001d04`/`FUN_00001d70` output sequence on the normal branch; runtime execution remains unverified.  The pin list and control flow strengthen an eight-state GPIO-selection/scanning hypothesis but do not prove external-mux topology, exact physical package pads, board routing, ADC-channel correspondence, or key mapping. A further candidate-static crosswalk traces `FUN_00003798 → FUN_00002368(...,9,8)`: the 68-entry consumer indexes the acquisition output as `selector_group*9 + within-group-slot`; its group/slot arrays exactly match the 68-byte map at `0x22d06`, while the 72-byte table at `0x22cbe` is the inverse on valid entries and uses sentinel `0x44` for holes at flattened offsets 16, 34, 43, and 61. This establishes the candidate software's eight-group/nine-slot buffer layout, not physical rows/columns or key locations. The path is mode-gated: task `FUN_00006d88` calls `FUN_00003900` at `0x6f16`, which reaches `FUN_00003798` only when `0x200094b6` is nonzero and neither 1 nor 8; the live mode and task execution remain unverified. In that gated branch, `FUN_00015d2c` constructs an eight-byte record `[04,06,04,id,u16,u16]`; the byte-2 router sends it to candidate queue `0x20001590`. The candidate's q1 descriptor uses 64-byte items, and `FUN_000042b0` can pop q1 (after q0 is empty) into the mode-gated `FUN_00007ed4` path and downstream transfer scheduler. The producer writes only the first 8 bytes of its local frame while the queue helper requests 64; the remaining 56 bytes' values are unresolved. Candidate Report ID 4/64-byte shape correspondence is not proof of on-wire host delivery. See `research/source-captures/keyboard-candidate-scan-event-record-q1-queue-bridge-2026-11-30.txt` for hashes and boundaries. See `research/source-captures/keyboard-candidate-eight-by-nine-sample-layout-2026-11-30.txt`. Conversion units, physical table mapping/content, task execution, and internal-ID-to-HID semantics remain unknown. See `research/source-captures/keyboard-candidate-sample-buffer-to-classifier-discriminator-2026-11-30.txt`, `research/source-captures/keyboard-candidate-adc-dma-buffer-writer-2026-11-30.txt`, `research/source-captures/keyboard-candidate-scan-index-gpio-control-2026-11-30.txt`, and `research/source-captures/keyboard-candidate-kscan-adc-scanner-threshold-event-path-2026-11-30.txt`.
  `research/source-captures/keyboard-candidate-key-slot-event-id-bridge-2026-11-29.txt` and
  `research/source-captures/keyboard-candidate-key-event-queue-consumer-2026-11-29.txt`,
  `research/source-captures/keyboard-candidate-key-event-queue-initial-config-2026-11-29.txt`, and
  `research/source-captures/keyboard-candidate-key-event-stack-tail-and-queue-writer-scan-2026-11-29.txt`,
  and `research/source-captures/keyboard-candidate-event-producer-stack-layout-2026-11-29.txt` for
  hashes, bounded disassembly ranges, exact stack arithmetic, queue descriptors, and limitations.
- **Case 7 (`0x4476`) and case 12 (`0x44b2`)** both take a byte index `i <= 0x43` (67) and copy an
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
`z_impl_k_msgq_put` (`0x13dc4`) with zero wait parameters — this itself mutates queue/scheduler RAM
state and can invoke further Zephyr kernel helpers (`register_events`, `0x1d64a`, `0x14678`,
`signal_poll_event`, and deeper). `0x13dc4` is confirmed Zephyr's `k_msgq_put`, not FreeRTOS as an
earlier pass concluded; see `docs/ZEPHYR-RTOS-MATCH.md` for the corrected evidence
(`docs/FREERTOS-QUEUE-MATCH.md` is superseded). After any dispatch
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

`0x17d02` is a trampoline: for item `context+8`, it loads the callback from `context`, the second argument from `context+4`, the first argument from `context+0x264`, then branches through the callback pointer. `FUN_0000b2f4` conditionally submits `context+8` to task-like destination object `0x200048c0` through `FUN_0001d542`/`FUN_00014134`; which task services that object remains unknown. A broader trace now finds a separate candidate path for `context+0x18`: if `0xb0cc` is entered, its state checks pass, and the item flags permit queuing, it calls `FUN_0001798a` with ring `[context+0x250]`, then calls `FUN_00014264(0x200048c0,context+0x18,0,0)`. For zero delay/flags, `0x14264` raises BASEPRI, calls `0x14134`, then restores BASEPRI. On the accepted insertion path, `0x14134` links the item into the supplied task-like object's `+0xd8/+0xdc` list; its empty- and nonempty-tail branches both converge on a call to `0x1d456` with that object. `0x1d456` passes the object's `+0xe0` list head to `0x1d7ea`; when a waiter is present, that helper removes the first waiter, clears its wait fields, calls `0x1d878` on waiter `+0x18`, and passes it to `0x14488`, which conditionally inserts it into a scheduler list. This is a candidate-static waiter-notification path, not direct callback execution. The identity of any waiter that could drain `+0xd8/+0xdc` remains unresolved. If the `0xb0cc` context is the same instance initialized by `0xb2ac`, the `context+0x18` item has callback `0xb168` and flags `0x100`; `0xb168` reads ring `[item+0x238]` (parent `context+0x250`) and owner `[item+0x24c]` (parent `context+0x264`). This is a matching candidate-static producer/enqueue/consumer layout, but shared runtime context identity is unproven. Thus candidate code contains a conditional path, not evidence that the callback executes: there is no direct code reference to `0xb0cc`, and no proof that queue `0x200048c0` is drained. The separately traced `0x18f8` worker uses task object `0x20005208`; do not equate it with `0x200048c0`. Raw Thumb confirms `0x200048c0` is the explicit destination argument at `0xb0f4`, while `context+0x18` is the submitted node; it is not itself the list head. The row relation `0x200048c0 == 0x200047e8+0xd8` remains arithmetic only, not object identity. Function `0xb104` is a distinct one-byte producer path that submits with delay argument `0x0a`, taking `0x14264`'s deferred/timer branch rather than its immediate queue branch; see `research/source-captures/keyboard-candidate-14264-target-object-2026-11-29.txt`. A separate raw-Thumb trace shows that, if `0xb168` is entered, it calls `0x0aed8` with fifth argument `0xb269` and sixth argument `r5-0x18`; `0x0aed8` stores these at record `+0x14/+0x18` and, with `param_4=2`, conditionally submits node `record+0x34` to `0x200048c0`. The earlier producer-only trace established only the argument/field path, not a call-through; the later `0xad78` handler trace establishes a separate conditional candidate-static `BLX` edge to the stored value under setup, dispatch, status, and thread-mode conditions (see `research/source-captures/keyboard-candidate-q0-callback-chain-2026-11-29.txt`). It does not prove execution or identify the destination's consumer. Code at `0xb268` also contains conditional submissions to `0x200048c0`. See the earlier producer-only capture `research/source-captures/keyboard-candidate-q0-producer-callback-followup-2026-11-29.txt`. Full pinned traces: `research/source-captures/keyboard-candidate-ring-context-plus18-enqueue-2026-11-29.txt` and `research/source-captures/keyboard-candidate-queue-waiter-wakeup-2026-11-29.txt`; scripts: `research/scripts/TraceCandidateQueueTaskObject.java` and `research/scripts/TraceCandidateQueueWakeup.java`.

**Candidate q0 callback follow-up (static only).** The later hash-pinned trace connects the `0xb168 → 0x0aed8` producer to the `0xad78` node handler: `0xb040` conditionally initializes pool-node handlers as Thumb pointer `0xad79`; if an item reaches that handler with status no longer `-0x10`, the thread-mode path can `BLX` the callback loaded from record `+0x14`, while exception context attempts to requeue the node to `0x200048c0`. Thus stored value `0xb269` reaches a candidate indirect-call site if all setup, producer, dispatch, and branch conditions hold. The called body at `0xb268` also contains conditional submissions. This is candidate-static reachability only: runtime invocation, queue acceptance/service, context identity, installed-image identity, and physical effects remain unverified. See `research/source-captures/keyboard-candidate-q0-callback-chain-2026-11-29.txt`.

**Task-binding follow-up (candidate only).** A read-only trace found two rows in the candidate task table `[0x1e620,0x1e680)`, plus direct setup paths for objects `0x200039c0`, `0x20004e78`, and the known `0x20005208` worker. The table row at `0x200047e8` uses entry `0x98dc`; notably `0x200048c0 == 0x200047e8+0xd8`. This is an address relation only: it does not establish that these are the same object or that row 1 services the queue. The known `0x18f8` worker is set up with argument `0x20005208`, so that setup is not a binding to `0x200048c0`. A forced Thumb disassembly of row-0 entry `0xe2a0` in a disposable project copy found four calls to wrapper `0x141e8`; the wrapper passes target `0x20005208` to `0x1d542`, matching the separate worker object. This is a candidate producer path for the known worker, not evidence that row 0 services `0x200048c0`. The forced function body and Ghidra references contain no recorded reference to `0x200048c0`, but computed/indirect paths remain possible. The table initializer has no direct code xref, task invocation is unproven, and no consumer of `0x200048c0` was identified. See `research/source-captures/keyboard-candidate-task-bindings-queue-service-2026-11-28.txt` and `research/source-captures/keyboard-candidate-row0-task-entry-worker-queue-2026-11-29.txt`.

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
