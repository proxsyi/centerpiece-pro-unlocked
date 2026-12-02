# Read-back of persisted flash structures — 2026-12-02

## Evidence and scope

- Source is the existing local-only, read-only bootloader backup `backups/cpro-pro-mcu-flash-backup-2026-12-01.bin` (259,584 bytes; SHA-256 `74024f4ec09708691a6d4e51093609797ac9358a6746627b65bd2f4de9fd2f81`). The file is not included in this repository; these are local byte-level checks of the existing capture, not a new device transaction.
- The first 153,296 bytes equal `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` exactly (candidate SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`). The remaining readable 106,288 bytes have SHA-256 `764b6db0d89231d416e4347eb67f8b16ab0c0cec326072c8a8d2f11a745e1fb5`.
- Full readable backup was separately imported into Ghidra 12.1.4 at base `0x00000000`, `ARM:LE:32:Cortex`, with global Thumb context set as an explicit assumption. Automatic analysis succeeded. In `0x256d0..0x3f5ff`, Ghidra recognized **0 function entries and 0 instruction units**, while defining 1,135 data items including 1,005 strings. This is not proof the entire region contains no executable bytes; it means the pass found no instruction/function roots there.

## Byte-verified findings

1. **A readable record at `0x3f000` matches the statically reconstructed ID-2 record format.** It is exactly `0x558` bytes available in the backup. Its first four bytes are `0c b0 11 c4`, i.e. little-endian marker `0xc411b00c`. Recomputing the reflected CRC-32 state from zero with polynomial `0xedb88320`, processing bytes `[0, 0x554)` of that record with no final XOR, gives `0x4b06aceb`; the stored little-endian trailer at record offset `0x554` is `eb ac 06 4b`, an exact match. This independently validates the record marker/length/checksum interpretation against physical flash bytes. It does not validate how firmware writes the record or prove power-loss durability.
2. **The statically mapped ID-1 region starts at `0x38000` and the raw bytes there contain littlefs/settings-related ASCII records.** The sequences `littlefs/` and `settings.dat` occur at offsets `0x38008`/`0x38030` and again at `0x38208`/`0x38230`. This is consistent with the candidate's littlefs-shaped/file-backed settings path and the registry's ID-1 range `[0x38000, 0x3f000)`, but string bytes alone do not prove a successful filesystem mount or identify the exact on-flash format.
3. **Profile-key/value data is present in the readable flash image.** At `0x3ac07`, the byte string `profiles/0/name=Desktop` occurs. The same profile name was independently returned by the earlier live normal-mode query; the raw flash occurrence corroborates persistence. It does not establish whether every duplicate/string in the rest of the region is current, historical, or a stale filesystem record.
4. **The live `CMD_GET_KEYCAL` response has a byte-exact correspondence with the first stored 20-byte element.** The retained 2026-12-01 capture documents a 21-byte response payload beginning `01 42 04 67 ...`; its final 20 bytes (`42 04 67 0a 69 eb 44 aa 22 cf 8a 40 9a 99 99 99 99 09 84 40`) exactly match the first 20-byte element at backup offset `0x3f004`. This was checked against the existing backup bytes, not inferred from a float decode. The retained capture does not include the complete request frame, so the leading `0x01`, requested index, and causal source of the returned element remain unresolved. This establishes a strong byte-level correspondence, not proof of the command's runtime pointer path or the element's semantic meaning (`research/source-captures/keyboard-live-keycal-keylut-profile-probe-2026-12-01.txt`).
5. **The aligned `0x28000` area also contains calibration/kscan diagnostic text** beginning with `kscan_adc_init` at `0x28064`. Its physical partition role and update history remain unresolved. Do not label this area a calibration partition solely from the strings.

## Interpretation and limits

This result upgrades the storage map from candidate-only static structure to byte-level corroboration in the user's captured flash: the expected ID-2 marker and CRC are present, profile/settings-related records exist at the statically predicted ID-1 address range, and one 20-byte `CMD_GET_KEYCAL` response suffix matches the first stored ID-2 element exactly. The request/index relationship and element semantics remain unresolved. It does not prove mount-time behavior, current values for every profile, filesystem integrity, successful future writes, atomicity, or persistence after power loss. No new device command, mode change, write, or erase was performed. Keep the full backup local-only; retain this bounded report and hashes in the public repository instead of publishing the raw user-specific dump.

## Reproduction

With the local-only backup available at a path you control, run from the repository root:

```sh
python3 tools/verify_flash_evidence.py --backup /path/to/local-flash-backup.bin
```

The verifier checks the candidate and backup hashes/sizes, candidate-prefix equality, ID-2 marker and CRC, the five documented string offsets, and the retained GET_KEYCAL byte match. It reads the backup locally and does not copy or upload it. The request/index semantics described above remain unresolved.
