# Round 288 — indexed idle-worker state and mode-6 address crosswalk

## Scope and identity

Offline candidate-static analysis only. Candidate image `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`: 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Forced-Thumb disassembly uses `arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0`.

## Address crosswalk

The Round 287 worker setup span `[0x13a54,0x13ab8)` is 100 bytes, SHA-256 `ee017c3cb6c4b13630312aae1ba8f03b6974ffe0e5d386eee69b7b748c43f54a`. Its literal at `0x13acc` is `0x20007d0c`; instructions `0x13aa6`–`0x13ab2` perform `LDAEX`/increment/`STLEX` with retry on store failure.

The bounded mode-6 initializer span `[0x10aa0,0x10b32)` is 146 bytes, SHA-256 `944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599`. It loads root literal `0x20007a34` from `0x10b34`, adds 364 (`0x16c`) at `0x10abe`, and thereby forms context base `0x20007ba0`. Thus:

```text
0x20007ba0 + 0x16c = 0x20007d0c
0x20007ba0 + 0x170 = 0x20007d10
```

The worker setup's adjacent literal at `0x13abc` is `0x20007d10`; it forms indexed record bases with stride `0x18` (`MLA` at `0x13a7c`). The atomic word is therefore exactly four bytes before that candidate record-array base, and both addresses fall at offsets `+0x16c` and `+0x170` from the bounded mode-6 initializer's candidate context base. This is a candidate address-layout relationship, not proof of shared ownership or runtime co-residence.

## Reset-time clear evidence

Within the bounded candidate path, `z_arm_reset` at `[0xbe8c,0xbebc)` directly calls `z_arm_prep_c` at `0xbeb2`. The `[0xc040,0xc094)` `z_arm_prep_c` body calls `zero_ram_region` at `0xc082` before calling `z_cstart` at `0xc08e`. `zero_ram_region` loads start `0x20001a00` and exclusive end `0x20009c94`, sets the fill byte to zero, computes the length, and calls the four-byte thunk at `0x1d24e`; that thunk branches to `fill_bytes_with_value` at `0x1ded6`, whose byte-store loop fills the half-open range. The candidate atomic word `[0x20007d0c,0x20007d10)` and the first record base `0x20007d10` both lie inside that clear range.

This establishes that the reset-preparation path contains a clear covering these addresses before its call to `z_cstart`. The two observed direct calls between the clear and `z_cstart` are `z_data_copy` and `z_arm_interrupt_init`: the former copies into SRAM `[0x20000000,0x20001900)` (its second tail copy has length zero), while the latter writes 60 bytes in the MMIO range `[0xe000e400,0xe000e43c)`. Those bounded write domains do not overlap `0x20007d0c` or `0x20007d10`. Computed/indirect writers, asynchronous interrupt effects, and actual path execution remain unverified, so this does not establish the counter's value when `setup_indexed_worker_thread` increments it.

## Bounded idle-worker path

The raw `z_cstart` span `[0x13ad0,0x13b88)` initializes `r4` to zero at `0x13ae0`, then moves it into `r0` at `0x13b76` and directly calls `setup_indexed_worker_thread` at `0x13b78`. A forced-Thumb full-image disassembly/`rg` screen found one syntactically decoded direct-`BL` hit at `0x13b78`; computed or indirect calls remain outside this screen.

For that index, `setup_indexed_worker_thread` forms the record pointer from literal `0x20007d10` with stride `0x18`, loads the entry literal `0x0001d3cd` from `0x13ac4`, and passes the entry in `r3` to `z_setup_new_thread`. The bounded helper preserves `r3` in `r8`, forwards it to `arch_new_thread`, and the latter stores `r3` into the initial stack frame at `[r2,#-32]`. The entry address with the Thumb bit cleared is `0x1d3cc`, whose manifest label is `idle`. Its bounded body calls `arch_cpu_idle` at `0x1d3de` and branches back to `0x1d3ce`; `arch_cpu_idle` contains `WFI` at `0xc18c`.

After `z_setup_new_thread` returns, the indexed setup writes index, stack-top, and thread-pointer values into the record at `+0x10`, `+4`, and `+0xc`, then performs the exclusive increment/retry loop on `0x20007d0c`. This makes idle-thread bookkeeping the strongest local interpretation of the adjacent count/record use. It still does not identify the counter's complete semantic role, RAM allocation boundaries, or whether the mode-6 object semantically owns either address. The address crosswalk alone is not an alias proof.

The mode-6 initializer stores the USBHSD base at context offset `+0x160` (`0x10ac2`) and speed byte 1 at offset `+0x16b` (`0x10ac8`). Its bounded body contains no direct `STR`-family store to `[r4,#0x16c]`. The numeric equality does not establish that both routines execute, that their object lifetimes overlap, or that the atomic word is a USB-context field.

An all-byte-offset scan of the candidate found the exact little-endian word `0x20007d0c` once, at `0x13acc`. This screens that exact literal representation only; it does not rule out computed addresses, aliases, indirect stores, or alternate bases. The address's full owner/meaning and runtime effects remain unresolved.

## Regression

`tests/test_worker_atomic_word_context_alias_round288.py` pins the image identity, mode-6/worker extents and hashes, decoded address arithmetic and atomic instructions, exact-word occurrence, absence of a direct `r4+0x16c` store in the bounded mode-6 initializer, the bounded reset-clear range and intervening copy/MMIO ranges, and the startup-to-idle-thread candidate path through `arch_cpu_idle`/`WFI`. The focused tests passed 5/5. Results remain candidate-static; they do not prove execution, complete writer coverage, or hardware behavior.

No USB/HID access, reset, write, erase, flash, parity test, or other hardware operation occurred. Separate approval remains required before any device write or flash.