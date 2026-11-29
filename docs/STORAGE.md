# Centerpiece Pro MCU — Settings Storage, Registry, and Block I/O

> **What this document is.** Describes the **public CDN firmware candidate** for the Centerpiece Pro MCU,
> firmware `0.6.2-362dfdd`, SHA-256
> `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43` — the same image downloaded live
> from the public CDN URL referenced by XPanel 2.8.3
> (`https://firmware.freethinkerportal.com/cp-pro-zmk/cp-pro-zmk_cp_pro_mcu_0.6.2-362dfdd_release.bin`,
> `evidence/README.md`), whose hash matches every static-analysis report cited below (**live CDN
> hash match confirmed 2026-11-27**). This establishes byte identity with the CDN response on that
> date, not that it remains the latest release or is installed on the user's keyboard. The user reports
> it is installed; no unit-specific raw readback or authenticated attestation confirms the exact build.
> Everything below is **reverse-engineered through static analysis** (Ghidra 12.1.4, read-only),
> **not vendor documentation**. No flash, mount, or filesystem operation occurred. Elsewhere in the
> research project, one separately authorized normal-mode GET was attempted; its response was explicitly
> unverified (`research/cpro-live-get-20261127.md`). All addresses and behaviors are conditional on an assumed zero-linked
> Thumb address model and on initialization/order assumptions that the source reports explicitly flag
> as unproven. Uncertainty language is preserved from each source.

## 1. Startup copy and the settings registry

- Reset vector `0xbe8c` eventually calls `0xc040 → 0x149d8`, which copies **image offset `0x23c3c`**
  into **RAM `0x20000000`** for **0x1900 bytes**, "subject to normal startup reaching and completing
  this copy" (`research/firmware-storage-static-20261127/README.md`). This single copy is the
  precondition for almost everything else in this document.
- The settings-record **registry table pointer** lives at RAM `0x20000c50`; under the startup copy it
  is initialized from image offset `0x2488c` (= `0x23c3c + 0xc50`) to word `0x22224`. The **registry
  count** at image `0x22220` is `3`. Each entry is **16 bytes**: `{id, +4 base, +8 length, +0xc device
  pointer}` (`research/cpro-registry2-20261127/README.md`, `research/firmware-block-io-static-20261127/README.md`).

  | Entry (image addr) | ID | base | length | device pointer |
  |---|---:|---|---|---|
  | 0x22224 | 0 | 0 | 0x38000 | 0x1e5a8 |
  | 0x22234 | 1 | 0x38000 | 0x7000 | 0x1e5a8 |
  | 0x22244 | 2 | 0x3f000 | 0x1000 | 0x1e5a8 |

  Lookup (`0xa1f4..0xa234`) walks this table by ID, additionally requires a nonzero `+0xc` device
  pointer and a successful call to `0x1d220`, before returning the entry. "Both table pointer and
  data can differ at runtime; initialization order, all writers, successful lookup, device state, and
  installed-image identity are not proven" (`research/cpro-registry2-20261127/README.md`). The three
  entries are **adjacent device-relative regions**, consistent with a partition table, "not proof of
  the medium or physical mapping."

## 2. Registry ID 2 — the structured settings record

- ID-2's entry (`base=0x3f000, length=0x1000, device=0x1e5a8`) is read/written through callback
  dispatch at `0x17baa`/`0x17bd4`/`0x17bfe` (checked signed/unsigned bounds, then `device+8`'s
  callback table slots `+0,+4,+8`).
- **Record layout** (`research/cpro-registry2-20261127/README.md`): a `0x558`-byte record consisting
  of:
  - 4-byte marker at offset 0, required to equal `0xc411b00c` (little-endian bytes `0c b0 11 c4`).
  - **68 elements of 20 bytes each**, offsets `0x4 .. 0x553` inclusive — "consistent with a saved
    configuration-like or snapshot record containing 68 20-byte elements."
  - **Resolved checksum trailer:** function `0x12fdc` computes the candidate's raw reflected CRC-32 state using the 16-entry nibble table at image offset `0x22678` (polynomial `0xedb88320`), with no final XOR. The registry-ID-2 reader starts from state zero, updates over record bytes `0..0x553`, and compares the result with the 4-byte value at offset `0x554`. The word at `0x13010` is the table pointer `0x00022678`, not the table itself. See [CHECKSUM.md](CHECKSUM.md) for instruction and vector verification.
  - "The payload's actual semantics, origin..., and whether it is firmware, settings, or another data type cannot be conclusively named from these observations." No unit-specific record was read back, so this describes the public candidate's static path only.
- **Read path** (`0x39b8`): looks up registry ID 2, reads offset-0 marker via `0x17baa`, verifies it,
  then streams offsets `0..0x553` in ≤0x200-byte chunks through the checksum accumulator, verifies the
  trailer, and only on full success stores `entry+4` (the base pointer) into global **`0x20005e88`**
  — the same global that dispatcher case 12 reads (see `docs/PROTOCOL.md` §3).
- **Write path** (separate listing at `0x3a60`): writes marker + computed checksum into a local
  `0x558`-byte buffer, confirms `entry+8 >= 0x558`, then (`0x3b00..0x3b64`) calls the erase-like
  wrapper `0x17bfe` over the **entire declared partition length**, programs the buffer via `0x17bd4`
  in `0x200`-byte chunks (zero-filling the last chunk's tail), reads it back and compares
  (`0x3b6a..0x3b90`); only on byte-exact match does it store the base into `0x20005e88`
  (`0x3b98..0x3b9c`). A separate path (`0x3bcc..0x3c04`) can **clear** that global after a failed
  erase-like call. "These are static call paths, not proof of execution, successful physical
  erase/program, persistence, or benign side effects."
- Case 12 (0xf0 dispatcher) reads this global and, for index `i<=67`, returns 20 bytes from
  `base+4+20*i` — i.e. exactly one of the 68 record elements per request
  (`research/cpro-registry2-20261127/README.md` §"Case 12 output range"; see `docs/PROTOCOL.md`).

## 3. Filesystem: `/storage` mount, `settings.dat`, and the littlefs-shaped backend

- The reset/startup data-copy path initializes RAM storage object base `0x20000bbc`: `FUN_000149d8` copies `0x1900` bytes from image `[0x23c3c,0x2553c)` to RAM `[0x20000000,0x20001900)`. The word at image offset `0x24800` therefore lands at RAM `0x20000bc4` (object `+8`, the path field) and points to `0x23694`, the ASCII string **`/storage/settings.dat`**. A separate mount object `0x20000a3c` is initialized with filesystem type `1` and path pointer `0x22efe` → **`/storage`**.
- Mount registration (`0xcad4 → 0xca6c`) looks up filesystem type `1` in the two-slot registry rooted at `0x200075c0`; the registration record carries operation-table pointer `0x222ec`. Its mount callback is the Thumb pointer `0x0000cc91` at table offset `+0x2c`, selecting `FUN_0000cc90` at `0xcc90`. This call/registration is static evidence, not proof the initializer or mount ran.
- Under the startup-copy model, image object data at `0x24678` maps to RAM mount object `0x20000a3c`; its mount-type field at `+0x08` is `1`, path pointer at `+0x0c` is `0x22efe` (`/storage`), config pointer at `+0x10` is `0x20000a60`, and the mount callback's registry selector at `+0x14` is also `1`. The mount operation table's `+0x08` slot contains Thumb pointer `0x0001849b` → write-dispatch wrapper `FUN_0001849a`. The initial copied flags byte at mount-object `+0x20` is zero (image offset `0x24698` → RAM `0x20000a5c`). Bounded callback disassembly reads this field at `0xccb2` and `0xcd92` but contains no direct store to it; writes by callees, aliases, or other code before/during the callback remain unresolved, so its callback-time value is not established. See `research/source-captures/candidate-storage-mount-thumb-2026-11-28.txt`.
- Mount-time geometry: `FUN_0000cc90` installs per-mount callbacks `0x1840e` (read), `0x183f2` (program-like), `0x183de` (erase-like), and no-op `0x183ae`. The candidate uses geometry fields including `+0x18=0x200`; when config field `+0x1c` is zero, it queries geometry through the configured callback and derives the block count. For registry ID 1 (`base=0x38000`, `length=0x7000`), the result is 56 logical 512-byte blocks over device-relative range `[0x38000,0x3f000)`—not an absolute MCU address or identified physical region.
- VFS resolver `FUN_0000c7ac` scans the registered mount list rooted at `*DAT_0000c838`. Each mount entry supplies a prefix pointer at `+0x0c` and prefix length at `+0x18`; the resolver requires a matching prefix followed by `/` or NUL and retains the longest valid match. Thus `/storage/settings.dat` selects `/storage` and type 1 only if that mount has been registered.
- During candidate mount callback `FUN_0000cc90`, raw Thumb at `0xcc90..0xcdd2` confirms the branch polarity (preserved in `research/source-captures/candidate-storage-mount-thumb-2026-11-28.txt`): after the first `FUN_000128e8`, a nonnegative result goes through `FUN_0000cb08` unchanged and then cleanup. For a negative result, `LSLS #31`/`BMI` tests flag bit 0; when set, fallback is suppressed and the error path is taken. When bit 0 is clear, `LSLS #30`/`BMI` tests bit 1; when set, the callback returns `-0x1e`. When both are clear, it calls `FUN_00012820`; only a nonnegative helper result triggers a retry of `FUN_000128e8`. A negative helper or retry result goes through `FUN_0000cb08`, which translates selected negative codes through a table and maps out-of-range codes to `-5`. The decompiler shows `FUN_00012820` calling `FUN_0001cc02` twice and `FUN_0001bfdc`; their complete effects remain unresolved, so describe this only as a conditional fallback-helper path—not as proven formatting. The caller `FUN_0000c9ac` links the mount into the registered list only after a nonnegative callback result. All of this is static candidate control flow, not proof the initializer or mount ran. **Do not infer that mount, read, or settings operations are side-effect-free.**
- Filesystem identity remains conditional: the candidate has `:littlefs` and `%FLASH_0` strings, consistent with a littlefs-shaped, flash-labeled backend; those strings and type ID 1 do not identify the mounted filesystem or physical medium. See §4 for the unresolved device/driver boundary.

## 4. Block I/O and driver layer (per-mount callback table)

Installed candidates at mount time (`research/firmware-block-io-static-20261127/README.md`,
`0xcd5c..0xcd88`): read `0x1840e`, program-like `0x183f2`, erase-like `0x183de`, and a no-op
`0x183ae` (`movs r0,#0; bx lr` — "this callback itself has no explicit flush"). Each of the three real
callbacks computes `block * config+0x1c + offset` and dispatches through `0x17baa / 0x17bd4 / 0x17bfe`
to the device table's callback slots `+0, +4, +8`. For the initialized ID-1 device object those slots
are `0x18f0d`, `0x18fad`, `0xdf09`, whose implementations:

- **Read** (`0x18f0c`): obtains a runtime base from `[[device+0x10]+0x54]`, calls `0xdeb4` with
  operation 6 (an MMIO-style wait/clear sequence against base `0x40034000`), then copies from the
  resulting pointer.
- **Program** (`0x18fac`) / **erase** (`0xdf08`): acquire a lock, add the runtime base, and call
  `0x10880` / `0x1084c`. Their selector `FUN_0001080c` is now resolved statically: it loads the byte at
  `0x130010f6` and returns true only when that byte equals `3`. If true, the wrappers load the
  flash-driver interface pointer from `0x13001100` (the value at `0x13001000 + 0x100`) and call slot
  `+0x0c` for program or `+0x08` for erase. NXP AN12949 Figure 2 places the `flashDriver` pointer at
  `0x13001100` and documents `flash_erase`/`flash_program` at those interface offsets. If false, the
  candidate calls direct literal pointers `0x1300419d` (program) / `0x1300413b` (erase), both outside
  the loaded image. This is a candidate-to-document layout match, not proof of exact MCU/ROM identity;
  the live selector value, ROM table contents, fallback implementations, runtime base
  `0x20007798+0x54`, address translation, and actual medium remain unknown. See
  `research/source-captures/candidate-rom-flash-api-version-dispatch-2026-11-28.txt` and
  `research/source-captures/nxp-an12949-lpc5500-rom-api-layout-2026-11-28.txt`.

**Net effect:** the last hop of every real flash operation on this candidate resolves to code or data
**not present in the 153,296-byte image** — i.e. an out-of-image ROM driver, boot ROM, or runtime
table this research cannot see. No physical flash read or write was observed or can be claimed.

## 5. The per-key actuation profile store (separate from the ID-2 record)

Command-10 SET actuation (see `docs/PROTOCOL.md` §3) unconditionally calls `0x508c(2)`, which — if
`0xeb88` is clear — reaches `0x4b10(profile_byte)`, formats path `profiles/%d/actuation`, and calls
`0xb42c(path, 0x200094fc + profile*0xfb + 0x20, 0x48)`
(`research/firmware-command10-static-20261127/README.md`). Following install
(`research/firmware-command10-static-20261127/BACKEND-FOLLOWUP.md`):

- A conditional chain (`0x5254 → 0xb6d0 → 0x7406 → 0x73d0 → 0xb490`) installs a key/value store object
  at RAM `0x20007564`; "an init failure can leave the pointer unavailable."
- Its `+8` target `0x70e8` tests duplicate values, then performs append/compaction through `0x16722`
  with callback `0x17f83`; file close/remove/rename-like operations run through `0x7418 → 0x73ec` and
  `0xb97c..0xb988`, which install three callbacks at RAM `0x20007578` (`+0 = 0x16823` open-like, `+4 =
  0x167ff` emit key/value, `+8 = 0x1671a` **unresolved**). A `.cmp` filename literal sits at image
  `0x2368f`.
- "Name/path and operations strongly indicate a file-backed settings implementation; they do not
  establish the file's filesystem, media, flash programming, power-loss durability, atomicity, or
  success." `0x4b10` and `0xb42c`'s callers **ignore their return values**.

This is a **second, independent settings-persistence mechanism** alongside the ID-2 registry record —
the two have not been shown to be unified or mutually consistent.

## 6. What this does and does not show

- No evidence of a general-purpose firmware/flash export primitive was found in the registry,
  filesystem, or block-I/O paths traced here. Equally, "no credible evidence here establishes
  arbitrary firmware export... [but this] does not prove arbitrary reading impossible"
  (`research/cpro-registry2-20261127/README.md`).
- Every write path described above is a **static call-graph observation**, not a demonstrated
  successful program/erase, and durability across power loss is explicitly unverified throughout the
  source reports.
- See `docs/KNOWN-UNKNOWNS.md` for the checksum algorithm, out-of-image driver pointers, mount/startup
  ordering, and other open items.
