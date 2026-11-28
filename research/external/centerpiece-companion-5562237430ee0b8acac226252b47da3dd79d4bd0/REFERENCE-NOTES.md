# Pinned third-party source snapshot

This directory preserves the limited public-source subset used for the offline comparison in [`docs/STUDIO-KEYMAP-CORRELATION.md`](../../../docs/STUDIO-KEYMAP-CORRELATION.md).

- Upstream: `https://github.com/lilwoii/centerpiece-companion`
- Commit: `5562237430ee0b8acac226252b47da3dd79d4bd0` (the `main` tip returned by GitHub on 2026-11-28)
- The upstream README identifies the project as an unofficial community preview and says it is not replacement firmware; see `README.md` and the MIT license preserved here.
- Retrieval was read-only through GitHub CLI/API. No upstream code was executed, no device was opened or contacted, and no HID packet was sent.
- The preserved subset contains the upstream README, license, package metadata, HID/configuration client files, and the five protobuf schemas used for this comparison. It is not a complete repository checkout.
- `SOURCE-MANIFEST.sha256` pins every preserved file. All entries passed `shasum -a 256 -c` after copying into this directory.

This snapshot is a research reference, not a vetted firmware-update tool. The upstream app's behavior and compatibility with the user's physical keyboard remain unverified.
