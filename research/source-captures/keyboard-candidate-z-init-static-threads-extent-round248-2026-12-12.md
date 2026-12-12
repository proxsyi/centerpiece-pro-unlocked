# Round 248 — static-thread initializer extent and candidate caller

**Evidence class:** offline, candidate-static raw-image analysis. No runtime, hardware, or parity claim is made.

## Pinned artifact and extent

Candidate image: `firmware/cp-pro-mcu-0.6.2-362dfdd.bin`, 153,296 bytes, SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`.

At `0x13d24`, the existing `z_init_static_threads` source/manifest size was 188 bytes, which extended through later catalog rows. The pinned raw interval `[0x13d24,0x13dbc)` is 152 bytes with SHA-256 `76c3abb00260bf66c498e939f08e17cfb18e98bbb7310a4575809892a4df89d3`. The manifest row and source-header size were corrected to 152; no function body, ABI, or runtime behavior was changed.

A forced-Thumb disassembly of `[0x13d24,0x13de0)` shows the initializer's reachable blocks through the loop branch at `0x13dac`. The `0x13dae` NOP is alignment; the bounded instruction flow does not continue through the later catalog rows. Literal loads resolve as follows:

| Load | Pool address | Little-endian word | Bounded role |
| --- | --- | --- | --- |
| `ldr r4,[pc,#136]` at `0x13d26` | `0x13db0` | `0x0001e620` | Candidate static-thread table begin |
| `ldr r5,[pc,#136]` at `0x13d28` | `0x13db4` | `0x0001e680` | Candidate table end |
| `ldr r4,[pc,#116]` at `0x13d3a` | `0x13db0` | `0x0001e620` | Re-load table begin |
| `ldr r6,[pc,#120]` at `0x13d3c` | `0x13db8` | `0x0001d6df` | Bounded downstream use in the candidate body |

The next existing catalog row starts at `0x13dbc`. Its four bytes are `48 00 47 70`, decoded as `ldr r0,[pc,#0]; bx lr`; the literal at `0x13dc0` is `0x03050000`. The following catalog entry begins at `0x13dc4` with bytes `2d e9 f3 41`. This supports the 152-byte catalog/source extent correction and keeps the neighboring entry distinct; it does not establish runtime invocation of that leaf.

## Candidate caller and correction to the historical note

The Round 246/247 candidate thread-entry code at `0x13a08` contains a direct `BL 0x13d24` at `0x13a20`. The image-pinned regression `tests/test_lpadc_range_dispatcher_thread_entry_round246.py::test_candidate_thread_entry_calls_static_thread_initializer` now pins the instruction and catalog row. Earlier static analysis traces a candidate pointer from `z_cstart` through thread setup and `z_thread_entry` to `BLX r5` at `0x9f14`, targeting `0x13a08` if the path executes. Together these are static control-flow/argument-path findings only: thread creation, startup, scheduling, initializer execution, and all resulting effects remain unobserved.

The 2026-11-28 Ghidra-seeded capture's “no direct references” result is retained as a historical checkpoint and superseded for this one candidate-static direct call. This does not establish a complete caller census or runtime reachability. At the Round 248 checkpoint, the candidate entry's dispatcher calls at `0x13a12` and `0x13a1c` remained after the unconditional tail branch at `0x1399c` in the `0x13974` entry path; they were not attributed to `0x13974`. **Round 249 supersedes the 238-byte extent/source-body status:** the candidate raw span is `[0x13974,0x139a4)` (48 bytes), and both dispatcher decodings are outside it. See `keyboard-candidate-fatal-halt-entry-extent-round249-2026-12-12.md`; runtime reachability and complete symbol ownership remain unproven.

For the adjacent leaf at `0x13dbc`, a bounded whole-image forced-Thumb transfer screen found no decoded direct `BL` or unconditional `B` target, and an every-byte-offset scan found no exact words `0x00013dbc` or `0x00013dbd`. These negative screens do not exclude computed, relative, indirect, or runtime-generated references and do not prove the leaf is unreachable.

## Reproduction and verification

Disassembly command:

```sh
arm-none-eabi-objdump -D -b binary -m arm -M force-thumb --adjust-vma=0 \
  --start-address=0x13d24 --stop-address=0x13de0 \
  firmware/cp-pro-mcu-0.6.2-362dfdd.bin
```

Image and range hashes, literal-pool bytes, adjacent catalog entries, manifest/source sizes, and the candidate caller are covered by `tests/test_static_thread_initializer_extent_round248.py` and the caller assertion in `tests/test_lpadc_range_dispatcher_thread_entry_round246.py`.

Focused Round 246/248 regressions: **4 passed**. Final serial Python suite: **381 passed, 0 failed**. `tools/progress.py`: **1,033/1,033** named definitions; **15/38** historically live-confirmed commands; **259,584/262,144** readable flash bytes; **0/10** write-class operations. `tools/treemap.py`: **21 modules**. `git diff --check` and `git diff --cached --check` passed. Fetched `origin/feature/keyboard-firmware`; branch and upstream are **0/0** at HEAD `92ea77d3b810c6bd2500c7a213453a7880e88ddd`.

No Rust inputs changed; Round 238 remains the latest `kb-core` test, clippy, Cortex-M33 build, and ELF gate. No USB/HID access, device reset, write, erase, flash, or parity operation occurred. No staging, commit, or push; the mixed worktree remains preserved. Separate approval remains required before any device write or flash.