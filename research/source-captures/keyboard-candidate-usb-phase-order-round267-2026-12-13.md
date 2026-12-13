# Round 267 — candidate USB phase initialization order

Date: 2026-12-13
Repository branch: `feature/keyboard-firmware`
Candidate: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin` (153,296 bytes)
Candidate SHA-256: `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`
Scope: offline candidate-static trace only. No USB/HID access, firmware execution, reset, write, erase, flash, or device parity operation.

## Finding

The candidate thread-entry code at `[0x13a08,0x13a34)` calls the phase dispatcher at `0x139a4` with index 3, calls helper `0x1dcbe`, then calls the dispatcher with index 4. The pinned boundary table maps these indices to phase-3 records `[0x1e040,0x1e1b0)` and phase-4 records `[0x1e1b0,0x1e1e8)`.

Phase 3 contains callback row `[0x1e1a0,0x1e1a8)`, `(0x0000a9a5, 0)`. With the dispatcher's zero-second-word arm, it indirectly calls `0xa9a4`. That function calls descriptor walker `0xab78` only when byte `[0x20007370+0xb8]` is zero; a zero walker return takes an error path, and a nonzero return is followed by `0xa978`. Thus template walking is a conditional phase-3 action, not an unconditional startup fact. A second phase-3 row at `[0x1e1a8,0x1e1b0)` points to `0xcad4`, a short callback candidate in a manifest gap; its code sets `r0=1`, loads `r1=0x222ec`, and tail-branches to uncataloged `0xca6c`. No semantic name is assigned to that gap path.

Phase 4 contains `(0x00009671,0)` at `[0x1e1d8,0x1e1e0)`, followed by `(0x00007e7d,0)` at `[0x1e1e0,0x1e1e8)`. The first row points to wrapper `0x9670`, which loads Thumb pointer `0x000096bd` (entry `0x96bc`) into `r0` and calls `usb_enable` at `0xa9cc`. `usb_enable` stores that incoming callback pointer at `[0x20007370+0x20]`. The next row points to `0x7e7c`, which conditionally finds the `HID_0` row, calls `0xd044` to register its descriptor, then updates fields through `0x187ce`/`0x187d8`. Candidate table order therefore places the descriptor walker before this phase-4 USB-enable wrapper and places the `HID_0` descriptor-registration callback after the wrapper.

## Candidate-static shared descriptor and endpoint-table path

The earlier reset-data-copy trace maps image `[0x23c3c,0x2553c)` to SRAM `[0x20000000,0x20001900)` if that startup path executes. Under that conditional mapping, the candidate template at image `0x25304` lands at RAM `0x200016c8`; the two interface rows at `0x253e8` and `0x2540c` land at `0x200017ac` and `0x200017d0`; their exclusive end is `0x200017f4`. The CDC/HID endpoint-pair arrays at image `0x248d0` and `0x24910` map to RAM `0x20000c94` and `0x20000cd4`. Existing copy-path evidence is recorded in `docs/STORAGE.md` and the Round 199/206/230 tests; this capture does not upgrade it to runtime SRAM observation.

The walker's PC-relative literals are independently resolved: `[0xad3c] = 0x200016c8` is its template base; `[0xad40] = 0x200017ab` is its walk end; `[0xad48] = 0x200017ac` and `[0xad44] = 0x200017f4` bound the interface-row table. On the complete-walk path, raw code at `0xab9c` loads the template-base literal into `r0` and branches to the epilogue at `0xac08`, returning that pointer. Error paths return zero. Phase-3 wrapper `0xa9a4` calls the walker only when `[0x20007370+0xb8]` is zero; it rejects a zero return and otherwise calls `0xa978`. Raw `0xa978` stores incoming `r0` at context offset `+0x24` using base literal `0x20007370`.

Phase-4 `usb_enable` `0xa9cc` loads `[0x20007370+0x24]` into a callee-saved register before its intervening calls, then reads bytes `+1` and `+7`; these are the candidate device-descriptor type and EP0 maximum-packet-size fields at template base `0x200016c8` (image template bytes `0x25305 = 1` and `0x2530b = 0x40`). This proves a candidate-static descriptor-pointer consumer for those fields, not delivery of the configuration descriptor to a host.

The same RAM interface-row range is also used by the endpoint-pair producer/consumer path. Candidate source rows contain counts 3 and 2, with pair pointers `0x20000c94` and `0x20000cd4`. The walker loads count from row `+0x1c`, pair-array pointer from row `+0x20`, matches each endpoint descriptor against pair byte `+4`, and on successful allocation writes the chosen address to both descriptor byte `+2` and pair byte `+4`. Later, `usb_enable` loads row bounds `0x200017ac`/`0x200017f4`, advances rows by `0x24`, reloads the same count/pair fields, and calls `0xd918` with pair callback in `r1` and pair address byte `+4` in `r0`. The bounded `usb_dc_ep_set_callback` body at `0xd918` computes the internal endpoint row as `((address >> 7) + 2*address) & 0xff`, rejects indices above 11, loads its table pointer from context `0x200049b8+0xb4` when state byte `+0xb8` is nonzero, and stores the callback at selected-row offset `+0x10`. This is a conditional candidate-static path; the distinct context bases and internal selector rows are not host-visible endpoint/report identities.

## Evidence and bounds

- Phase dispatcher `[0x139a4,0x13a04)`, 96 bytes, SHA-256 `a17e2e56d0c7091d909364464efeacc10dd986403849ac2cd42f1795f396a8a4`. It loads adjacent phase boundaries, iterates 8-byte records, and for a zero second word branches to `BLX r3` at `0x13a00`.
- Thread entry `[0x13a08,0x13a34)`, 44 bytes, SHA-256 `709da32c625bae210001f141fc5e72c0d405668e83f18ef35b4bbd2560322a0e`. Exact call order: `0x13a12 → 0x139a4` with `r0=3`; `0x13a16 → 0x1dcbe`; `0x13a1c → 0x139a4` with `r0=4`.
- Boundary words `[0x226bc,0x226d4)`: `0x1dfd0, 0x1dfd0, 0x1e038, 0x1e040, 0x1e1b0, 0x1e1e8`; SHA-256 `eb51817813a29826ee6ee4c0bf2d483bf45f42251a85e554ef72d66f3c6b785c`.
- Phase-3 rows `[0x1e040,0x1e1b0)`, SHA-256 `79ed5a30a82f82d09fac6cf617197aec170036b25abc76a79effb8fd5b3e483d`. `0xa9a4` is row 44; `0xcad4` is row 45.
- Phase-4 rows `[0x1e1b0,0x1e1e8)`, SHA-256 `7ec7b733c72e0d137e4df9f6d2a86193dfa8acc30f537645d38f70086908e8c1`. `0x9670` is row 5; `0x7e7c` is row 6.
- Descriptor initializer `[0xa9a4,0xa9c8)`, 36 bytes, SHA-256 `a6e7accd85538c488fa3bb751aa16b9545d503bdc7df69348ec30eb9ed3018b7`.
- USB-enable wrapper `[0x9670,0x9684)`, 20 bytes, SHA-256 `7e60505b8e8df072441dcad4e7feaefc880253c02155c00d855427635c52cd6a`; adjacent literal at `0x9684` is `0x000096bd`.
- `usb_enable` `[0xa9cc,0xaad6)`, 266 bytes, SHA-256 `87684070ec3030650516da975237e05e5abe08e992dd14aab58ed70e92dbd157`. Its literal at `0xaad8` is `0x20007370`; raw instructions move incoming `r0` to `r4` and store `r4` at `[r5,#32]`.
- Descriptor-context writer `[0xa978,0xa990)`, 24 bytes, SHA-256 `0db41272725c3a5547b0e07b3ca8cd49827a9335ceebf9ed6aecdf5cf880fbad`; its separate literal range `[0xa990,0xa9a4)` hashes to `4076a85a971fe67e68036d0d4e226227833768249fe5ffc1eaed4e09a46dd0f0` and includes context base `0x20007370`.
- Walker template/interface-row/endpoint-pair spans are pinned in the Round 266 capture; Round 267 additionally resolves the walker literal pool `[0xad34,0xad50)` (SHA-256 `799dfe8bfb817765fb1259fecce30beaadf30c460d909183234a42de979441cd`), USB-enable row-bound literals `[0xaae8,0xaaf0)` (`8250539dce0c5f753edc4125e9e1197ba59b1712c8c62abd04cfc2017f5541a5`), and setter `[0xd918,0xd946)` (`2c4da5af521bdf569d6d7f0d9eae47403e54684aa5f45d5a854038f5c22585f5`) with pointer literal `[0xd948,0xd94c) = 0x200049b8`.
- HID registration callback `[0x7e7c,0x7eac)`, 48 bytes, SHA-256 `9a59993207e8fc5a7f51d441cb4de0a725165f0b62fde3ccdcd837255d85a573`.
- Gap callback bytes `[0xcad4,0xcadc)`, SHA-256 `ca241db4142e28ede5b759d8ec8f679c468583a61c4e835d07ff0165801333dd`; following literal `[0xcadc,0xcae0)` is `0x000222ec`.

## Limits

This is conditional ordering and candidate-static pointer/field/call-argument dataflow—not proof that the entry is created or scheduled, that all earlier callbacks return, that the state guards pass, or that any path executes on the physical keyboard. The dispatcher leaves `r0` unspecified for its zero-argument callback arm; wrapper `0x9670` overwrites `r0`, but its incoming `r1` is not reconstructed here. The stored callback pointer does not prove later invocation. In particular, the intervening `0xcad4` callback is unresolved and may affect state before phase 4. The raw linkage does not prove successful startup copy, runtime SRAM contents, USB controller setup success, configuration-descriptor delivery, actual enumeration, host-visible endpoint/report-ID mapping, or host traffic. The `0xcad4` target remains uncataloged and the phase-3 callback path beyond it is unresolved.

See `tests/test_usb_phase_order_candidate_round267.py`. The Round 266 descriptor-template model remains conditional candidate-static evidence; this round does not upgrade it to a runtime capture.
