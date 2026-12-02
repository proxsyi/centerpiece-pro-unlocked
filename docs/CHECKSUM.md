# `lfs_crc` — candidate checksum core at `0x12fdc`

## Evidence boundary

This characterizes bytes in the public candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Addresses below use the project's zero-linked Cortex-M Thumb analysis assumption. It does not establish that this exact candidate is installed, that any physical record was read, or that firmware-update images use this checksum. No firmware was executed and no device was contacted.

> **2026-12-02:** this function is a confirmed byte-exact match for
> open-source littlefs's own `lfs_crc()` (same 16-entry table, same
> two-nibbles-per-byte update). See `docs/LITTLEFS-MATCH.md` for the full
> library-match evidence covering this and eight other functions. The
> settings-registry caller at `0x39b8`/`0x3a60` (§"Direct-caller scope"
> below) borrows this routine with its own seed (`0`); that specific use is
> not part of littlefs's own metadata-CRC call graph (which seeds `0xffffffff`).

## Pointer and table

At `0x12fde`, the instruction is `ldr r5, [pc, #0x30]`. Thumb PC alignment makes the literal address `0x13010`; the little-endian word stored there is `0x00022678`. That word is a pointer, not the table. The 16-word table begins at image offset/address `0x22678`:

```text
00000000 1db71064 3b6e20c8 26d930ac
76dc4190 6b6b51f4 4db26158 5005713c
edb88320 f00f9344 d6d6a3e8 cb61b38c
9b64c2b0 86d3d2d4 a00ae278 bdbdf21c
```

This is the reflected nibble table for CRC-32 polynomial `0xedb88320`.

## Update behavior

Raw instruction disassembly of `[0x12fdc, 0x1300e)` shows a byte loop that performs two 4-bit table updates per input byte. For incoming 32-bit state `c` and byte `b`:

```text
i = (c XOR b) AND 0x0f
c = T[i] XOR (c >> 4)
i = (c XOR (b >> 4)) AND 0x0f
c = T[i] XOR (c >> 4)
```

The function returns the updated raw state in `r0`. It does not initialize the state or apply a final XOR; both are caller responsibilities. The C decompilation in `src/storage.c` incorrectly infers `void` and an empty loop because it misses the register-only accumulator result; use the instruction-level behavior here instead.

The registry-ID-2 reader at `0x39b8` sets its accumulator to zero, updates it over the first `0x554` bytes (record offsets `0x000..0x553`, in chunks), reads the 4-byte value at offset `0x554`, and accepts the record only when the values compare equal. Thus this specific candidate path uses seed `0`, no final XOR, and a 4-byte trailer. The record's 68-element payload semantics remain unidentified.

## Direct-caller scope

A scan of the pinned image for Thumb-2 `BL` instructions targeting `0x12fdc` found nine call sites; the instruction stream and Ghidra function map were cross-checked at each site:

| Call site(s) | Containing function / observed role |
|---|---|
| `0x3a28` | `0x39b8`, registry-ID-2 record read/checksum verification |
| `0x3ac8` | `0x3a60`, constructs a registry-ID-2 record and stores the checksum at `0x554` |
| `0x10eb6`, `0x10f16`, `0x1100c`, `0x11044` | `0x10df4`, a tagged-record parser reached from storage-backed path traversal and metadata scanning; see [`research/source-captures/keyboard-candidate-update-crc-caller-trace-2026-11-29.txt`](../research/source-captures/keyboard-candidate-update-crc-caller-trace-2026-11-29.txt) |
| `0x1c70c` | `0x1c6e0`, stateful storage helper that updates a caller-held checksum |
| `0x1ca26`, `0x1caac` | `0x1c936`, storage/block-record path; one call updates a 4-byte field and the other a 1-byte field per loop iteration |

This caller inventory supports a narrow conclusion: the recovered `0x12fdc` core is used by registry-record and storage/parser paths in the candidate. Raw Thumb further ties `0x10df4` to storage-backed path traversal and tagged metadata scanning, not to a demonstrated updater path. No identified call site validates a firmware-update image. That is not proof that the candidate contains no other image validation, and says nothing about validation performed by the host updater or ROM bootloader.

## Offline verification

`offline-model/src/checksum.rs` implements this update only; it has no transport, device, filesystem, or firmware-write API. Tests check incremental chunking and these raw-state vectors, independently cross-checked with a bit-at-a-time reflected-polynomial recurrence:

| Seed | Input | Raw state |
|---:|---|---:|
| `0x00000000` | ASCII `123456789` | `0x2dfd2d88` |
| `0xffffffff` | ASCII `123456789` | `0x340bc6d9` |
| `0x00000000` | bytes `0x00..0xff` | `0x2493092b` |

The second result equals the conventional CRC-32/IEEE state before its final XOR. The registry-ID-2 record path uses the first seed behavior, not the conventional initial/final complement pair. These synthetic vectors validate the implementation against the recovered core; they are not evidence about a physical record or update image.
