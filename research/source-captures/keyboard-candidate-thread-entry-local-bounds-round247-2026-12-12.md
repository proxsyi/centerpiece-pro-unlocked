# Round 247 — candidate thread-entry code and literal-pool bounds

**Evidence class:** candidate-static raw-image characterization. This follow-up narrows the independent entry span from Round 246; it does not establish that startup or the thread executes on hardware.

## Pinned image and local span

Image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

The exact bytes at `[0x13a08,0x13a34)` decode as 16 Thumb instructions, beginning with the local prologue and ending with `pop {r3, pc}` at `0x13a32`. The two literal loads resolve independently:

| Load | PC base and displacement | Pool address | Little-endian word | Bounded use |
| --- | --- | --- | --- | --- |
| `ldr r3, [pc, #36]` at `0x13a0c` | `Align(0x13a0c+4,4)+36` | `0x13a34` | `0x20009c91` | Address used by the entry's `strb r2,[r3]` after `r2=1` |
| `ldr r2, [pc, #12]` at `0x13a28` | `Align(0x13a28+4,4)+12` | `0x13a38` | `0x20005110` | Address base for byte load/store at offset `+12` |

Thus the candidate entry's bounded instruction span is `[0x13a08,0x13a34)` (44 bytes) and its two referenced pool words occupy `[0x13a34,0x13a3c)` (8 bytes). The next manifest-owned entry begins at `0x13a3c` (`zero_ram_region`, 16 bytes). This pins the candidate code-plus-pool interval `[0x13a08,0x13a3c)`; it is not yet a source/manifest entry, and the round does not claim that every relevant function/ownership boundary in the surrounding module has been audited.

## Relationship to Round 246 and remaining boundary work

Round 246 established a static candidate pointer flow from `z_cstart` through thread setup and `z_thread_entry` to `BLX r5` at `0x9f14`, then bounded calls from `0x13a08` to callback-range dispatcher `0x139a4` with indices 3 and 4. Round 247 adds exact local code/pool bytes and return/bounds evidence. The older 2026-11-29 capture, `keyboard-candidate-init-phase3-a9a4-dispatch-2026-11-29.txt`, is historical supporting context; its earlier description of a task entry is not runtime evidence.

At the Round 247 checkpoint, the existing manifest entry at `0x13974` still had a 238-byte span. Its raw path tail-branches at `0x1399c` to `0xbee0` before the two dispatcher-call decodings at `0x13a12` and `0x13a1c`; those calls were not attributed to `0x13974`. This round did not correct the source body or manifest extent at `0x13974`, nor add a source/manifest function for `0x13a08`. **Superseded in Round 249:** the candidate span is now `[0x13974,0x139a4)` (48 bytes), with the later dispatcher calls outside it. See `keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`. Do not infer runtime callback execution, LPADC record mutation, hardware behavior, or complete symbol ownership.

## Regression and verification

`tests/test_lpadc_range_dispatcher_thread_entry_round246.py` pins the image hash, exact 44-byte instruction span, decoded instruction addresses, independently computed pool addresses and words, and adjacent catalog entry. Focused tests: **2 passed**. The final serial Python suite ran **379 tests, 0 failed**. `python3 tools/progress.py` reported 1,033/1,033 named definitions, 15/38 historically live-confirmed commands, 259,584/262,144 readable flash bytes, and 0/10 write-class operations; `python3 tools/treemap.py` regenerated 21 modules. `git diff --check` and `git diff --cached --check` passed. After fetching `origin/feature/keyboard-firmware`, branch `feature/keyboard-firmware` remained at HEAD `92ea77d3b810c6bd2500c7a213453a7880e88ddd`, ahead/behind 0/0.

No Rust input changed; Round 238 remains the latest Rust gate. No USB/HID access, reset, device write, erase, flash, or parity operation occurred. No staging, commit, or push; the mixed worktree remains preserved.

**Next offline step (after Round 249):** trace candidate entry `0x13a08` argument/return behavior through its bounded callees before adding any source/manifest row. Round 249 supersedes the pending `0x13974` body/extent correction with candidate interval `[0x13974,0x139a4)` (48 bytes); see `keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`. Continue the LPADC writer/caller audit afterward. Runtime entry execution and complete symbol ownership remain unverified.
