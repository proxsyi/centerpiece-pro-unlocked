# Round 7 evidence ledger

Collected 2026-12-03 for the local Cpro MCU source analysis. Static evidence only; no device transaction was sent.

## Target binding and method

- Firmware image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`
- Size: 153,296 bytes
- SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
- Analysis mapping: image offset/load base `0x00000000`, Thumb instructions. The temporary ELF wrapper's `.text` was previously checked byte-for-byte against the raw image; the cited addresses below are image offsets.
- Disassembler: Apple LLVM `llvm-objdump`, version 21.0.0; invoked as `xcrun llvm-objdump --disassemble --triple=thumbv7m-none-eabi --start-address=... --stop-address=...` on the temporary ELF wrapper.
- Full upstream source files are not vendored here. Their official tag/commit, original source path, line locations, and SHA-256 are recorded below so they can be re-fetched and independently checked.

## Hashes of the named firmware ranges

SHA-256 was computed over the exact half-open image interval `[address, address + size)` for each row.

| Address | Size | SHA-256 |
|---|---:|---|
| `0x00014098` | 72 | `2c1293fc93f2cd1ea4fe4b87517be760c53e5040c810c3f855561e6d6ce25d7f` |
| `0x00014414` | 110 | `c65bc720af30d9b6061f8ba04dc16a03c010ca76d0c37b69e3e3b97c1484be02` |
| `0x0001469c` | 56 | `a604f5fc96c775bc5b7ad9b9dc96385249591c68b50d51014e8aa3bd9ded2a8e` |
| `0x000146d8` | 114 | `74a1e31d13f8114fa5a1f1cf8b556e6814359dd2a5984b0320b778d3bba34533` |
| `0x000147ac` | 120 | `b0f48d05acda3d2b5a2bb0abd35f510d65a25a64bf6ac4accd1c842a88c0d3f1` |
| `0x00014828` | 124 | `6ff241cfffcf35b5732c8f305cd4dcee426ca865d59b0fa660ee3259ae647bb6` |
| `0x000148b0` | 44 | `a5702588042be413937b489145ce713a6f511448fc453081d8366a4c71733dd7` |
| `0x0001d3f4` | 14 | `6aecb9952e7b33aad4912194ee86da3f87d8dde7363e207d6aa79682108c16ae` |
| `0x0001d402` | 32 | `70e067b30cd3dcf4313468393b44e9f3aeaf6b4a8675f122f85e4fb2b6965bd9` |
| `0x0001d5c4` | 16 | `eb432e70ac9807af100ab873b8135c500b51b2072010bc201614d98d0cbcf764` |
| `0x0001d5d4` | 20 | `da31be0dd2aefd978161e7554749cdff65b3de69fc49d7647df38157fcdb55e6` |
| `0x0001d5e8` | 18 | `b9e43387e49a333c1f533104a2e70a9600d1a607409603fb17b0f028851b1aed` |
| `0x0001d66a` | 36 | `4c44a77ed3a6e2f112a00b70f154776719e7908f26795b4bb131d2d473106fd4` |
| `0x0001d6de` | 8 | `02870db47ba302bf281bf7bf6c5381c4e3a0e8b1037808d99e5302516c8dcdc1` |
| `0x0001d6e6` | 46 | `e76b23ec852fe765b74e22382fca2c77be374621885e3a93b3ae0e9781c87a99` |
| `0x0001d7a8` | 32 | `9b694ea7cdb23f56aa0727d999f82171f5fa37617aa0b5344f3fc83a5ea39364` |

## Decisive instruction excerpts

Raw Thumb disassembly from the hash-bound image wrapper:

```text
0x1d402  cbz   r2, 0x1d41c
0x1d404  cmp   r2, r1
0x1d406  blo   0x1d41c
0x1d408  add.w r3, r0, #0x10
0x1d40c  strd  r1, r2, [r0, #8]
0x1d410  strd  r0, r0, [r0]
0x1d414  strd  r3, r3, [r0, #16]
0x1d41c  mvn   r0, #0x15          ; -22 / -EINVAL

0x1d5c4  ldrd  r3, r2, [r0]
0x1d5c8  str   r3, [r2]
0x1d5ca  str   r2, [r3, #4]
0x1d5ce  strd  r3, r3, [r0]
0x1d5d4  bl    0x1d5c4
0x1d5dc  bic   r3, r3, #0x2       ; clear pending bit
0x1d5e4  str   r3, [r0, #8]       ; clear wait-object pointer

0x1d67c  ldr   r3, [r0, #8]
0x1d67e  cbz   r3, 0x1d684         ; guard: skip unpend if null
0x1d680  bl    0x1d5d4
0x1d684  msr   basepri, r1

0x1d6de  movs  r1, #1
0x1d6e0  subs  r0, #0x18
0x1d6e2  b.w   0x1d68e
```

The 4-byte little-endian word `df d6 01 00` (Thumb pointer value `0x0001d6df`) occurs at image offsets `0x13d20`, `0x13db8`, `0x1454c`, and `0x148ac`. This corroborates a Thumb entry reference to `0x1d6de`; it does not prove runtime invocation.

## Upstream comparison baselines

Repository: `zephyrproject-rtos/zephyr`. Commit IDs are the resolved official tags in the local source checkout.

| Tag / commit | Source file | SHA-256 | Relevant definitions / lines |
|---|---|---|---|
| `v2.7.0` / `e49eccfbc23902d8b41b274d63bf663c4063f426` | `kernel/sched.c` | `b97d07afd8ab441ec993ab8aff80082304a1f5c89443f61304bea6d758047849` | `z_sched_prio_cmp` 85; suspend/resume 534/564; queue-tail helper 325; unpend helpers 650–751; timeout callback 666; yield/sleep 1183–1258; unpend-all 1070. |
| `v3.2.0` / `17cc4a7dff5472abca4b58c6794ebbe943cdeb6e` | `kernel/sched.c` | `8f756436d7041298a926630fc56b0c0dd21b6e3ff66bbfef42b67921d127516c` | `z_sched_prio_cmp` 93; suspend/resume 663/693; queue-tail helper 393; unpend helpers 779–880; timeout callback 795; yield/sleep 1371–1445; unpend-all 1245. |
| `v2.7.0` / same commit above | `kernel/sem.c` | `ad0ca5e9c8bf0615b37433007e12ef6be15f1bc8010537db8f9650d86059bb8d` | `z_impl_k_sem_init` 41; `z_impl_k_sem_give` 86. |
| `v3.2.0` / same commit above | `kernel/sem.c` | `d0fb4ce42b0f07c0447ab4e58e0d3ba94788b2fa07372352ae6c5dd82433eca6` | `z_impl_k_sem_init` 41; `z_impl_k_sem_give` 86. |
| `v2.7.0` / same commit above | `kernel/mutex.c` | `2f60bd427dc72abfffe9eebb9d1926ab94ef485f057f195c8232f770a058f252` | `z_impl_k_mutex_init` 49. |
| `v3.2.0` / same commit above | `kernel/mutex.c` | `8c7efb4e78d308b8074c958ae1380882b7ecac5559873a631a7cda4d114071ac` | `z_impl_k_mutex_init` 49. |
| `v2.7.0` / same commit above | `include/sys/dlist.h` | `6727e934f7471bf59c08dc193e28dbb84500ca1c61fcec034e05057e7b6a1fa2` | `sys_dlist_remove` 508. A v3.2 dlist file was not included in this local evidence capture. |
| pinned checkout commit `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e` | `kernel/sched.c` | `660227863b977a7b7eb44e46052b2684487333da69cc89c8c8593ed509e485c1` | `z_unpend_thread_no_timeout` 301–308 contains the target's `pended_on != NULL` guard. This is a comparison only, not firmware-version attribution. |

## Bounded upstream excerpts

The full upstream files are not included; the lines below were extracted directly from the pinned source files on 2026-12-03. See the preceding table for source path, line range, commit, and original SHA-256.

Pinned checkout `kernel/sched.c` at `b28c9f8c57d9915f66b4430d73e4bf6a61d3116e`, lines 303–306:

```c
if (thread->base.pended_on != NULL) {
    unpend_thread_no_timeout(thread);
}
```

Tagged `kernel/sched.c` bodies for `z_unpend_thread` (v2.7.0 lines 747–751; v3.2.0 lines 876–880):

```c
z_unpend_thread_no_timeout(thread);
(void)z_abort_thread_timeout(thread);
```

The guarded pinned-checkout excerpt corroborates the extra branch in `0x0001d66a`; the tagged wrapper excerpts show the timeout-abort operation absent from the observed body at `0x0001d74c`.

## Explicit non-match and unresolved evidence

- `0x0001d74c` remains `FUN_0001d74c`. Its observed 48-byte body conditionally calls the unpend helper but does not execute the timeout-abort path found in the checked tagged `z_unpend_thread`; exact identity is not established.
- The checked v2.7.0/v3.2.0 `z_unpend_thread_no_timeout` wrapper bodies do not contain the target guard at `0x1d66a`. The later pinned checkout does; the target's exact source revision remains unknown.
- No runtime path execution was observed. These are static symbol identifications only.
