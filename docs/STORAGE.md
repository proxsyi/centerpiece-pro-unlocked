# Centerpiece Pro MCU — Settings Storage, Registry, and Block I/O

**Scope and provenance.** This document describes static analysis of the public CDN
candidate firmware `0.6.2-362dfdd`, SHA-256
`9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`, and
compares it with the user's separate read-only flash backup. The first 153,296
bytes of that backup are byte-identical to the candidate; the full readable
259,584-byte backup has SHA-256
`74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81` and
remains local-only. On 2026-12-02, checks of the existing backup independently
verified the ID-2 record marker and CRC at `0x3f000` and observed
filesystem/profile-related bytes in the statically mapped ID-1 range; details
and hashes are in
`research/source-captures/flash-persistence-structure-verification-2026-12-02.md`.
A separately retained live `CMD_GET_KEYCAL` response has a 20-byte suffix
exactly matching the first 20-byte element at `0x3f004`; the complete request
frame and prefix/index semantics were not captured, so this is byte-level
correspondence rather than a proven runtime source path. These byte-level
readbacks corroborate stored structures, but do not prove runtime mount
behavior, successful writes, atomicity, or durability. Everything below about
code paths is reverse-engineered through static analysis (Ghidra 12.1.4), not
vendor documentation. Addresses and behavior remain conditional on an assumed
zero-linked Thumb model and on initialization/order assumptions explicitly
flagged as unproven. No write or erase was performed.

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

  Lookup `settings_registry_lookup_by_id` (`0xa1f4..0xa234`) walks this table by ID, additionally
  requires a nonzero `+0xc` device pointer and a successful call to `storage_device_pointer_valid`
  (`0x1d220`), before returning the entry. "Both table pointer and
  data can differ at runtime; initialization order, all writers, successful lookup, device state, and
  installed-image identity are not proven" (`research/cpro-registry2-20261127/README.md`). The three
  entries are **adjacent device-relative regions**, consistent with a partition table, "not proof of
  the medium or physical mapping."

## 2. Registry ID 2 — the structured settings record

- ID-2's entry (`base=0x3f000, length=0x1000, device=0x1e5a8`) is read/written through callback
  dispatch at `storage_device_read`/`storage_device_write`/`storage_device_erase`
  (`0x17baa`/`0x17bd4`/`0x17bfe`) (checked signed/unsigned bounds, then `device+8`'s
  callback table slots `+0,+4,+8`).
- **Record layout** (`research/cpro-registry2-20261127/README.md`): a `0x558`-byte record consisting
  of:
  - 4-byte marker at offset 0, required to equal `0xc411b00c` (little-endian bytes `0c b0 11 c4`).
  - **68 elements of 20 bytes each**, offsets `0x4 .. 0x553` inclusive — "consistent with a saved
    configuration-like or snapshot record containing 68 20-byte elements."
  - **Resolved checksum trailer:** function `crc32_reflected_update` (`0x12fdc`) computes the candidate's raw reflected CRC-32 state using the 16-entry nibble table at image offset `0x22678` (polynomial `0xedb88320`), with no final XOR. The registry-ID-2 reader starts from state zero, updates over record bytes `0..0x553`, and compares the result with the 4-byte value at offset `0x554`. The word at `0x13010` is the table pointer `0x00022678`, not the table itself. See [CHECKSUM.md](CHECKSUM.md) for instruction and vector verification.
  - The payload's full semantics and origin remain unresolved. A separate local-only live `ReadMemory` backup now provides a byte-level instance of this record at absolute flash offset `0x3f000`: its marker and stored CRC independently validate against this layout (`research/source-captures/flash-persistence-structure-verification-2026-12-02.md`). The meaning of the 68 elements and the record's update/durability behavior are not thereby established.
- **Read path** `settings_registry_id2_read_verify` (`0x39b8`): looks up registry ID 2, reads
  offset-0 marker via `storage_device_read` (`0x17baa`), verifies it,
  then streams offsets `0..0x553` in ≤0x200-byte chunks through the checksum accumulator, verifies the
  trailer, and only on full success stores `entry+4` (the base pointer) into global **`0x20005e88`**
  — the same global that dispatcher case 12 reads (see `docs/PROTOCOL.md` §3).
- **Write path** (separate listing at `0x3a60`, not yet named): writes marker + computed checksum
  into a local `0x558`-byte buffer, confirms `entry+8 >= 0x558`, then (`0x3b00..0x3b64`) calls the
  erase-like wrapper `storage_device_erase` (`0x17bfe`) over the **entire declared partition length**,
  programs the buffer via `storage_device_write` (`0x17bd4`)
  in `0x200`-byte chunks (zero-filling the last chunk's tail), reads it back and compares
  (`0x3b6a..0x3b90`); only on byte-exact match does it store the base into `0x20005e88`
  (`0x3b98..0x3b9c`). A separate path, `settings_registry_id2_clear_on_erase_fail`
  (`0x3bcc..0x3c04`), can **clear** that global after a failed
  erase-like call. "These are static call paths, not proof of execution, successful physical
  erase/program, persistence, or benign side effects."
- Case 12 (0xf0 dispatcher) reads this global and, for index `i<=67`, returns 20 bytes from
  `base+4+20*i` — i.e. exactly one of the 68 record elements per request
  (`research/cpro-registry2-20261127/README.md` §"Case 12 output range"; see `docs/PROTOCOL.md`).
- The retained live `CMD_GET_KEYCAL` (command 7) response is 21 bytes; its final 20 bytes exactly
  equal element 0 at absolute backup offset `0x3f004` (`research/source-captures/keyboard-live-keycal-keylut-profile-probe-2026-12-01.txt`). The capture does not preserve the complete request frame, and the relationship between this command's runtime base, the leading response byte `0x01`, and the ID-2 record is unresolved. Treat this as a byte-level correspondence, not proof that case 7 reads this record or that the 20-byte structure has known semantics.

## 3. Filesystem: `/storage` mount, `settings.dat`, and the littlefs-shaped backend

> **2026-12-02 update:** nine functions in the block-device/metadata-commit
> call graph (`lfs_bd_read`, `lfs_bd_prog`, `lfs_bd_flush`, `lfs_bd_cmp`,
> `lfs_cache_zero`, `lfs_bd_crc`, `lfs_crc`, `lfs_dir_fetchmatch`,
> `lfs_dir_commitcrc`) are now a **confirmed library match** against the
> open-source littlefs project — byte-exact CRC table, exact `LFS_TYPE_CRC`
> constant, and structural/parameter match against each named upstream
> function. See `docs/LITTLEFS-MATCH.md` for the full evidence and
> reproduction steps. This substantially raises confidence that "littlefs"
> is not just a label string but an actually-linked implementation; it does
> not establish runtime mount success on the physical unit.

- The reset/startup data-copy path initializes RAM storage object base `0x20000bbc`: `FUN_000149d8` copies `0x1900` bytes from image `[0x23c3c,0x2553c)` to RAM `[0x20000000,0x20001900)`. The word at image offset `0x24800` therefore lands at RAM `0x20000bc4` (object `+8`, the path field) and points to `0x23694`, the ASCII string **`/storage/settings.dat`**. A separate mount object `0x20000a3c` is initialized with filesystem type `1` and path pointer `0x22efe` → **`/storage`**.
- Candidate phase-3 registration: static row `0x1e1a8` points to wrapper `0xcad4`, which sets type ID 1, loads operations-table pointer `0x222ec`, and tail-branches to `0xca6c`. The raw Thumb reconstruction `[0xca6c,0xcab6)` calls the lock helper without checking its return, looks up the type through `fs_type_get`, and examines two 8-byte registry slots rooted at `0x200075c0`. If a matching record has a non-null operations pointer, the function returns `-120`; if both slots are occupied, it returns `-28`; otherwise it stores the type ID and operations pointer in an available slot and returns 0, then calls the unlock helper. The table's callback pointer `0x0000cc91` at `+0x2c` selects `lfs_storage_mount_or_format` at `0xcc90`. These are candidate-static instruction/dataflow findings, not proof that the callback ran, the lock succeeded, the SRAM slots held any particular values, registration succeeded, or a mount occurred. See `research/source-captures/keyboard-candidate-filesystem-type-registration-gap-round277-2026-12-13.md`.
- Under the startup-copy model, image object data at `0x24678` maps to RAM mount object `0x20000a3c`; its mount-type field at `+0x08` is `1`, path pointer at `+0x0c` is `0x22efe` (`/storage`), config pointer at `+0x10` is `0x20000a60`, and the mount callback's registry selector at `+0x14` is also `1`. The mount operation table's `+0x08` slot contains Thumb pointer `0x0001849b` → write-dispatch wrapper `FUN_0001849a`. The initial copied flags byte at mount-object `+0x20` is zero (image offset `0x24698` → RAM `0x20000a5c`). Bounded callback disassembly reads this field at `0xccb2` and `0xcd92` but contains no direct store to it; writes by callees, aliases, or other code before/during the callback remain unresolved, so its callback-time value is not established. See `research/source-captures/candidate-storage-mount-thumb-2026-11-28.txt`.
- Mount-time geometry: `FUN_0000cc90` installs per-mount callbacks `0x1840e` (read), `0x183f2` (program-like), `0x183de` (erase-like), and no-op `0x183ae`. The candidate uses geometry fields including `+0x18=0x200`; when config field `+0x1c` is zero, it queries geometry through the configured callback and derives the block count. For registry ID 1 (`base=0x38000`, `length=0x7000`), the result is 56 logical 512-byte blocks over device-relative range `[0x38000,0x3f000)`—not an absolute MCU address or identified physical region.
- VFS resolver `vfs_path_mount_resolve` (`FUN_0000c7ac`) scans the registered mount list rooted at `*DAT_0000c838`. Each mount entry supplies a prefix pointer at `+0x0c` and prefix length at `+0x18`; the resolver requires a matching prefix followed by `/` or NUL and retains the longest valid match. Thus `/storage/settings.dat` selects `/storage` and type 1 only if that mount has been registered.
- During candidate mount callback `FUN_0000cc90`, raw Thumb at `0xcc90..0xcdd2` confirms the branch polarity (preserved in `research/source-captures/candidate-storage-mount-thumb-2026-11-28.txt`): after the first `FUN_000128e8`, a nonnegative result goes through `FUN_0000cb08` unchanged and then cleanup. For a negative result, `LSLS #31`/`BMI` tests flag bit 0; when set, fallback is suppressed and the error path is taken. When bit 0 is clear, `LSLS #30`/`BMI` tests bit 1; when set, the callback returns `-0x1e`. When both are clear, it calls `FUN_00012820`; only a nonnegative helper result triggers a retry of `FUN_000128e8`. A negative helper or retry result goes through `FUN_0000cb08`, which translates selected negative codes through a table and maps out-of-range codes to `-5`. The decompiler shows `FUN_00012820` calling `FUN_0001cc02` twice and `FUN_0001bfdc`; their complete effects remain unresolved, so describe this only as a conditional fallback-helper path—not as proven formatting. The caller `FUN_0000c9ac` links the mount into the registered list only after a nonnegative callback result. All of this is static candidate control flow, not proof the initializer or mount ran. **Do not infer that mount, read, or settings operations are side-effect-free.**
- Filesystem identity remains conditional: the candidate has `:littlefs` and `%FLASH_0` strings, consistent with a littlefs-shaped, flash-labeled backend; those strings and type ID 1 alone do not identify the mounted filesystem or physical medium. In the separate live flash backup, ASCII `littlefs/` and `settings.dat` occur at `0x38008`/`0x38030` and repeat at `0x38208`/`0x38230`, within the statically mapped ID-1 range `[0x38000,0x3f000)`. This is byte-level corroboration of filesystem/settings-related data in that range, not proof that firmware successfully mounted it. See §4 for the unresolved device/driver boundary and `research/source-captures/flash-persistence-structure-verification-2026-12-02.md` for the local verification method.

## 4. Block I/O and driver layer (per-mount callback table)

Installed candidates at mount time (`research/firmware-block-io-static-20261127/README.md`,
`0xcd5c..0xcd88`): read `0x1840e`, program-like `0x183f2`, erase-like `0x183de`, and a no-op
`0x183ae` (`movs r0,#0; bx lr` — "this callback itself has no explicit flush"). Each of the three real
callbacks computes `block * config+0x1c + offset` and dispatches through
`storage_device_read` / `storage_device_write` / `storage_device_erase`
(`0x17baa` / `0x17bd4` / `0x17bfe`)
to the device table's callback slots `+0, +4, +8`. For the initialized ID-1 device object those slots
are `0x18f0d`, `0x18fad`, `0xdf09`, whose implementations:

- **Read** (`0x18f0c`): obtains a runtime base from `[[device+0x10]+0x54]`, calls `0xdeb4` with
  operation 6 (an MMIO-style wait/clear sequence against base `0x40034000`), then copies from the
  resulting pointer.
- **Program** (`0x18fac`) / **erase** (`0xdf08`): acquire a lock, add the runtime base, and call
  `0x10880` / `0x1084c`. Their selector `is_0x130010f6_byte_equal_to_3` is now resolved
  statically: it loads the byte at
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

**Net effect:** the static analysis of the 153,296-byte candidate shows every traced flash program/erase
call ending at code/data outside that candidate — an out-of-image ROM driver, boot ROM, or runtime table
this analysis cannot see. A separately authorized, read-only NXP bootloader `ReadMemory` backup has
since captured 259,584 physical flash bytes; its readable ID-2 record is byte-verified in
`research/source-captures/flash-persistence-structure-verification-2026-12-02.md`. No physical flash
program or erase has been observed.

## 5. The per-key actuation profile store (distinct static path; runtime backing unresolved)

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

This is a second statically distinct settings path, but the available evidence does not establish
whether it is independent of or backed by the ID-2 registry record. The live `CMD_GET_KEYCAL` response
suffix matching ID-2 element 0 raises a concrete possible correspondence; its request/index semantics
and runtime source path remain unresolved, so it is not proof that the two persistence paths are unified.
The existing read-only backup also contains the ASCII key/value string `profiles/0/name=Desktop` at
flash offset `0x3ac07`, consistent with the independently live-read profile name. This confirms that
the string occurs in the captured flash, not that every filesystem log/string is current or that the
record was successfully mounted at read time; see
`research/source-captures/flash-persistence-structure-verification-2026-12-02.md`.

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
