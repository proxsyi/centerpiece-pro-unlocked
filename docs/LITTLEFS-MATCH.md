# Candidate littlefs core: confirmed by exact algorithm/table/constant match

**Scope:** static analysis of the public CDN candidate firmware `0.6.2-362dfdd`,
SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. This
document records a **library match**, not a guess: nine candidate functions
are matched against the upstream open-source
[littlefs](https://github.com/littlefs-project/littlefs) project (commit
state as of 2026-12-02, cloned read-only for comparison; no code from
littlefs is vendored into this repository). No device access occurred.

## Why this is a confirmed match, not a naming guess

Three independent, falsifiable types of evidence line up:

1. **Byte-exact table and algorithm match.** The candidate's checksum core
   (previously documented in `docs/CHECKSUM.md` as address `0x12fdc`) uses
   the *exact* 16-entry nibble CRC-32 lookup table, in the exact same order,
   as littlefs's own `lfs_crc()` in `lfs_util.c`:
   ```c
   // littlefs lfs_util.c, lfs_crc()
   static const uint32_t rtable[16] = {
       0x00000000, 0x1db71064, 0x3b6e20c8, 0x26d930ac,
       0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
       0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c,
       0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c,
   };
   crc = (crc >> 4) ^ rtable[(crc ^ (data[i] >> 0)) & 0xf];
   crc = (crc >> 4) ^ rtable[(crc ^ (data[i] >> 4)) & 0xf];
   ```
   This is identical, table entry for table entry and shift-sequence for
   shift-sequence, to the raw-instruction reconstruction already in
   `docs/CHECKSUM.md` (recovered independently, before this comparison, from
   Thumb disassembly). Renamed `crc32_reflected_update` → `lfs_crc`.

2. **Exact numeric tag-type constant match.** littlefs's `lfs.h` defines
   `LFS_TYPE_CRC = 0x500`. The candidate's directory-traversal function
   (`0x10df4`) tests `(tag >> 0x14 & 0x700) == 0x500`, and the candidate's
   commit-CRC writer (`0x1c936`) computes `0x500 - ((int)x >> 0x1f)` as part
   of building a tag word — both use the identical `0x500` constant in the
   identical bit position (tag type field) that littlefs's tag encoding
   defines. This is not a generic/common constant; it is littlefs's specific
   tag-type encoding.

3. **Structural/parameter match against named upstream functions.** Each
   candidate function below was compared line-by-line against the
   corresponding upstream `lfs.c` function: parameter count and order,
   pointer-arithmetic offsets into the shared `lfs_t`/`lfs_cache_t`-shaped
   structures, callback-table dispatch (`cfg->read`/`cfg->prog` function
   pointers at the same relative struct offsets), and control-flow shape
   (loop bounds, early-return codes, cache-hit/cache-miss branches).

## Matched functions

| Candidate address | Renamed to | Upstream littlefs function | Match basis |
|---|---|---|---|
| `0x12fdc` | `lfs_crc` | `lfs_crc` (`lfs_util.c`) | Byte-exact 16-entry table + two-nibbles-per-byte algorithm |
| `0x1be0c` | `lfs_bd_read` | `lfs_bd_read` (`lfs.c`) | 8-param signature (lfs,pcache,rcache,hint,block,off,buffer,size); pcache/rcache hit-range checks; `cfg->read` callback dispatch at matching struct offset |
| `0x1c3e0` | `lfs_bd_prog` | `lfs_bd_prog` (`lfs.c`) | 8-param signature; pcache fill/flush-on-full logic; memcpy into pcache buffer at `off-pcache->off` |
| `0x1c368` | `lfs_bd_flush` | `lfs_bd_flush` (`lfs.c`) | 4-param signature (lfs,pcache,rcache,validate); `cfg->prog` callback dispatch; conditional validate-compare; cache-zero on success |
| `0x1c048` | `lfs_bd_cmp` | `lfs_bd_cmp` (`lfs.c`) | 8-byte chunked read-and-compare loop; return codes `0`/`1`/`2` matching `LFS_CMP_EQ`/`LT`/`GT` |
| `0x1c2a4` | `lfs_cache_zero` | `lfs_cache_zero` (`lfs.c`) | memset buffer to `0xff`; sets block field to `0xffffffff` (`LFS_BLOCK_NULL`) |
| `0x1c6e0` | `lfs_bd_crc` | `lfs_bd_crc` (`lfs.c`) | Reads via `lfs_bd_read`-equivalent then updates CRC via `lfs_crc`-equivalent; same two-call sequence |
| `0x10df4` | `lfs_dir_fetchmatch` | `lfs_dir_fetchmatch` (`lfs.c`) | `uint16_t *id` out-parameter in matching argument position; `0x500` `LFS_TYPE_CRC` check; CRC-seeded-by-`dir->rev` pattern |
| `0x1c936` | `lfs_dir_commitcrc` | `lfs_dir_commitcrc` (`lfs.c`) | `0x500`/`0x3ff`/`0xffc00` tag-encoding constants; periodic CRC-tag-flush chunking bounded by `~0x400`-byte windows |

Firmware-functions-named count moves from 50/868 to 58/868 (one rename,
eight new names) as a direct result of this match.

## What this does and does not establish

- **Establishes:** the candidate links a build of littlefs (or a
  byte-identical derivative) as its block-device/metadata-commit layer, not
  merely a filesystem inspired by it. The match is specific enough (exact
  table, exact tag constant, exact multi-field struct layout across nine
  functions) to rule out coincidence.
- **Does not establish:** the exact littlefs version/commit used, whether
  any patches were applied, the physical storage medium behind
  `cfg->read`/`cfg->prog`, or that this code path executes successfully on
  the physical unit (no device write/mount traffic was observed; see
  `docs/STORAGE.md` for the separate live-evidence caveats).
- **Does not establish:** that the settings-registry path (`0x39b8`/`0x3a60`,
  `docs/STORAGE.md` §2) is implemented via littlefs — that path borrows the
  same `lfs_crc` helper but seeds it differently (`0` vs. littlefs's own
  `0xffffffff` metadata-CRC seed) and is not part of the `lfs_dir_*`/`lfs_bd_*`
  call graph identified here. Treat the registry and the littlefs core as
  two separate, evidence-distinct consumers of the same borrowed CRC routine.

## Reproduction

```sh
git clone --depth 1 https://github.com/littlefs-project/littlefs.git
grep -n -A6 'static const uint32_t rtable' littlefs/lfs_util.c
grep -n 'LFS_TYPE_CRC' littlefs/lfs.h
grep -n 'static int lfs_bd_read\|static int lfs_bd_prog\|static int lfs_bd_flush\|static int lfs_bd_cmp\|static inline void lfs_cache_zero\|static int lfs_bd_crc\|static lfs_stag_t lfs_dir_fetchmatch\|static int lfs_dir_commitcrc' littlefs/lfs.c
```
Compare against `src/storage.c`, `src/module_00010000_00011fff.c`,
`src/module_0001a000_0001bfff.c`, and `src/module_0001c000_0001dfff.c` at the
addresses in the table above.
