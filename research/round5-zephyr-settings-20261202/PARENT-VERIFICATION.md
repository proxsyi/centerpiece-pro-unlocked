# Exploratory candidate review: file-backend callbacks

This note preserves an offline candidate investigation only. These two firmware functions remain
`FUN_*` and are excluded from the named-function count: the local evidence does not close the
callback-field semantics and caller-argument mapping strongly enough to justify Zephyr-specific
identities. The archived `settings_file.c` is a comparison snapshot, not proof that the firmware
uses this exact Zephyr revision.

## Candidate observations

| Firmware address | Similarity observed | Local evidence and unresolved points |
|---|---|---|
| `0x000167fe` | The function receives four arguments, takes the word at context offset `+0`, dispatches a seek-like operation with `(handle, 0, 2)`, and on success dispatches a write-like operation with `(handle, arg2, arg3)`. Its sign-mask expression maps nonnegative counts to zero while retaining negative errors. | Firmware VFS wrapper `0x1817c` dispatches through the object operation table at `+0x1c`, slot `+0x0c`; `0x18164` uses slot `+0x08`. The function pointer `0x167ff` is stored as the second word of a three-pointer structure initialized by `0x73ec`. The actual consumer and semantic name of that structure field, including proof of the callback's caller argument mapping, remain unresolved. |
| `0x00016822` | The function receives four arguments, uses context words at `+0`, `+4`, and `+8`, bounds requested length, seeks using `(handle, arg1 + context[1], 0)`, reads into `arg2`, updates `*arg3`, and propagates negative errors. | Firmware VFS wrapper `0x1817c` uses operation-table slot `+0x0c`; `0x1814c` uses slot `+0x04`. Function pointer `0x16823` is stored as the first word of the same three-pointer structure initialized by `0x73ec`. The actual consumer and semantic name of that structure field, including proof of the callback's caller argument mapping, remain unresolved. |

The initializer at `0x73ec` stores words `0x16823`, `0x167ff`, and `0x1671b` at successive offsets of `DAT_0000b98c`, then sets a byte flag at `+0x0c`. That adjacency is supporting context but is not, by itself, proof that the first two fields are read/write handlers or that they receive the apparent four-argument callback ABI. REA cross-reference analysis was unavailable in this environment; do not treat the missing cross-reference as a negative result.

## Reference comparison (exploratory only)

The archived `references/zephyr-settings/settings_file.c` has similarly shaped static functions at
lines 449 (`read_handler`) and 492 (`write_handler`). Its SHA-256 is
`234efb65fab9e8a73a37338f324aa5d183597d0e1a03949f9be2253c45203867`. The checkout is
`b28c9f8c57d9915f66b4430d73e4bf6a61d3116e`; the exact firmware Zephyr revision is not established.
This source-level resemblance is not used as sufficient identification evidence.

Firmware image SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.
No device operation occurred. These candidates do not alter active documentation or progress metrics.
