# Round 5 findings: Zephyr settings subsystem

## Result
The settings reference sources are readable through `refs/zephyr`; the previous “not completed” status is superseded. After extending only the local generated-header stub, all six requested settings translation units compiled at four Cortex-M33/Thumb optimization settings: **24/24 builds succeeded**. The source files themselves were not changed.

The actual v1 tokenization/scoring pipeline was used for firmware and baseline references; the four-opt settings objects were tokenized and scored with the same v1 `pipeline` scorer, `minub=0.45`, and unchanged `analyze.decide` HIGH parameters loaded from the v1 calibration artifact (`n1=12,t1=.85,n2=24,t2=.50,e2=6,m=.10,mt=.10,tt=2.0,tc=.55`). Scoring covered all 915 manifest functions against baseline references plus settings references; 84 functions in the target span had a settings symbol as top-1.

## Defensible new names
| Address | Proposed name | Tier | Scorer evidence | Hand-checked structural evidence |
|---|---|---|---|---|
| `0x00017e32` | `settings_name_steq` | A | Dice .660; evidence 14.3; margin .20; 48 tokens; HIGH | Firmware initializes optional `next` output to null, compares bounded key/name bytes, stops at NUL/`=`, and handles `/` by returning the suffix pointer. This matches `settings.c:75-112` control flow and sentinel semantics. The scorer also flags `0x17e24` with a tied score, but that body is a different function (mutex/handler iteration) and is rejected; only `0x17e32` is proposed. |
| `0x00017e7a` | `settings_call_set_handler` | A | Dice .928; evidence 0; margin .40; 49 tokens; HIGH | Firmware first applies the subtree-prefix matcher, returns when the name is outside the requested subtree, calls an optional load callback when present, otherwise resolves a registered handler and invokes its set callback. Matches `settings.c:201-239`. |
| `0x00017f04` | `settings_next_line_ctx` | A | Dice .987; evidence 2.1; margin .57; 39 tokens; HIGH | Firmware advances record seek by the previous length, clears cached length, reads a 16-bit entry length, advances past that field, stores the new length, and returns `-ESPIPE` for a short nonempty length field. Matches `settings_line.c:123-147`. |
| `0x00017f44` | `settings_line_read_cb` | A | Dice .933; evidence 2.5; margin .32; 15 tokens; HIGH | Firmware obtains read context and value offset from the callback context, performs the value read, returns bytes-read on success, and `-1` on error. Matches `settings_line.c:398-413`. |
| `0x00017f62` | `settings_line_name_read` | A | Dice 1.000; evidence 5.0; margin .33; 15 tokens; HIGH | This wrapper calls the firmware's generic settings-line reader with initial offset 0 and delimiter `'='`; `kv_record_store_open_iterate` calls it to extract each setting name before dispatching the record. Matches `settings_line.c:265-272`. |
| `0x00017f82` | `settings_line_dup_check_cb` | A | Dice .968; evidence 0; margin .44; 63 tokens; HIGH | Firmware compares the incoming name, compares stored and requested value lengths, reads values in bounded 16-byte chunks, compares each chunk, and writes the duplicate flag into the callback argument. This is the same branch/side-effect structure as `settings_line.c:371-396`. |

These are source-to-decompilation matches, not evidence of the firmware's exact Zephyr release. The settings-file path used in the compile stub is the upstream Kconfig default `/settings/run`; it is only a compile configuration and is not asserted to be the firmware's configured path. The task-provided `/storage/settings.dat` observation was not independently revalidated here.

## Scorer results not promoted
- `0x00016722` (`kv_record_store_open_iterate`) re-scored HIGH against `settings_file_load_priv` (Dice .934, evidence 36.2, margin .46, 114 tokens). It is already named, so this is corroboration, not a new rename.
- `0x00017e24` ties the `settings_name_steq` score but its decompiled body instead iterates callbacks while holding the settings mutex; it is not that source function and is not proposed.
- The three-token `0x0001671a` scores 1.0 against `settings_file.c:get_len_cb`, but is below the scorer's minimum-body gate and was not hand-identified; no rename.
- Other settings-top-1 matches among the 84 target-span functions were below HIGH or structurally ambiguous and are not listed as names.

## Build and reproduction
The earlier build failure was not a missing-source blocker. The local `report/tools_v2/zgen/autoconf.h` was augmented with settings feature defines, including `CONFIG_SETTINGS_FILE`, `CONFIG_SETTINGS_ENCODE_LEN`, `CONFIG_SETTINGS_FILE_PATH`, `CONFIG_SETTINGS_FILE_MAX_LINES`, and `CONFIG_SETTINGS_LOG_LEVEL`. The path/max-lines values use upstream Kconfig defaults, not inferred firmware values. `python3 report/round5_build.py` returned `24 / 24 compiles ok`.

`python3 report/tools_v1/pipeline.py` and `python3 report/tools_v1/analyze.py` produced the v1 caches/calibration. `python3 report/round5_score.py` reused the v1 scorer implementation to add the compiled settings objects and score the manifest. Raw scorer output is retained at `report/work5/round5_scores.json`; the build log is `report/work5/build_log.json`. The scoring helper calls v1's `_score_one` sequentially because Python 3.9 multiprocessing spawn failed when the script was first invoked without a main guard; the scoring function and HIGH rule are unchanged.

No firmware source or manifest names were modified. No git, device, or network operations were performed.
