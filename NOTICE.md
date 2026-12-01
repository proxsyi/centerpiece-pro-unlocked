# Notice: scope of copyright and license

This repository contains three categories of content with different
ownership and licensing status. The `LICENSE` file (MIT) applies **only**
to the first category.

## 1. Original work (MIT-licensed)

- `docs/` — all written analysis, protocol write-ups, and the hardware/
  software reference map.
- `research/` — capture notes, hash logs, and evidence write-ups (not the
  third-party sources they describe, which remain external excerpts under
  their own rights).
- `offline-model/` — the synthetic, dependency-free Rust update-state model.
- `MANIFEST.csv`, `README.md`, build/reproduction scripts.

These are original analysis and tooling written by the repository author
and are released under the MIT license in `LICENSE`.

## 2. Vendor firmware binary (not licensed by this repository)

`firmware/cp-pro-mcu-0.6.2-362dfdd.bin` is a copy of Finalmouse's published
firmware update image for the Centerpiece Pro, fetched from Finalmouse's own
public CDN for hash-verification purposes (see `README.md` for the exact
URL and hash). This repository makes **no claim of ownership** over this
file and does not license it under `LICENSE` or otherwise. It is included
for research reproducibility (so the hash and byte offsets cited throughout
`docs/` can be independently verified) and remains Finalmouse's property. If
you are Finalmouse / Versyi and would prefer this binary not be redistributed
here, please open an issue and it will be removed promptly in favor of a
hash-only reference.

## 3. Decompiled pseudocode (derivative work, not separately licensed)

Every `.c` file under `src/` is Ghidra decompiler **output**, mechanically
generated from the vendor binary in (2). It is not original source code,
was not written by a human, and is a derivative work of the vendor's
copyrighted firmware. This repository does not assert copyright over it and
does not license it under `LICENSE`. It is shared, as in category (2), for
research/interoperability purposes (understanding the device the author
owns) consistent with common reverse-engineering research practice, not as
licensed software for reuse. See `README.md`'s "Known limitations" section
for how unreliable this decompiled output is as a reflection of the real
firmware.

## General

Nothing in this repository has been executed against, nor altered, the
vendor's firmware. All hardware interaction documented in `research/` was
explicitly read-only except two user-authorized operations (entering the
bootloader and resetting back to the application) that are fully logged
with their exact commands and verified clean recovery. No write, erase, or
update command has ever been sent to the device by this project.
