# Round 118 — settings-source dispatch gap and `settings_load` boundary

## Scope and result

Static/offline audit of the raw gap `[0xb496,0xb528)`, plus direct caller and callback-list tracing. Added two entries and corrected the existing `settings_load` extent:

| Address | Name | Size | Code extent |
|---|---|---:|---|
| `0xb49c` | `settings_load_source_callbacks_then_commit` | 72 | `[0xb49c,0xb4e4)` |
| `0xb4ec` | `dispatch_settings_sources_with_argument_record` | 52 | `[0xb4ec,0xb520)` |
| `0x17e24` | `settings_load` | 6 | `[0x17e24,0x17e2a)` |

The `0xb490` entry ends at `0xb496`. The bytes `0xb496`–`0xb49c` are a NOP and a literal word (`0x20007564`), not a function. `0xb49c` uses literals `0xb4e4`/`0xb4e8` (`0x20001538` mutex and `0x20007568` list head). `0xb4ec` uses literals `0xb520`/`0xb524` with the same values. The next entry begins at `0xb528`; the pools were excluded from both code extents.

## `0xb49c`: source callbacks followed by commit

Raw entry instructions save `r0`, initialize a three-word stack record as `[r0,0,0]`, and set `r2:r3` to `-1` for the mutex lock. The routine locks the object at `0x20001538`, walks the registered-source list headed at `0x20007568`, and invokes each node's first operation callback with `(node, &record)`. A negative callback result exits the loop and is returned after unlock. If the list completes without a negative result—including an empty list—the routine calls `settings_commit_subtree` with the original `r0` key and returns that status after unlock. The existing `settings_src_register` entry at `0xb474` appends nodes to the same list head/tail storage.

Raw callers confirm the one-word key input and status return:

- `0x9480` calls `0xb49c` with `r0` loaded from literal `0x94a4`, whose value is `0x0002390f`; that address contains the string `keymap`. The caller tests the returned `r0` for a negative status at `0x9484`.
- `0x17e24` is not the 76-byte implementation previously attributed to it. Its raw body is only `movs r0,#0; b.w 0xb49c`, so it is a six-byte `settings_load` wrapper that supplies key zero and propagates the helper result. Its direct caller at `0x52ec` stores the returned `r0` at `0x52f2`. The old implementation model was moved to the verified `0xb49c` entry; the manifest extent was corrected to stop at the next entry, `0x17e2a`.

The mutex helper receives `r0=0x20001538` and timeout words `r2:r3=-1`; raw `z_impl_k_mutex_lock` does not consume `r1`, so the source abstraction supplies zero in that unused register.

## `0xb4ec`: dispatch with three saved arguments

The raw caller at `0x94c2` sets `r0` to the `keymap` string, `r1` to Thumb pointer `0x8edd` (entry `0x8edc`, `parse_l_subpath_and_set_record_bit`), and `r2` to a stack buffer at `sp+36`. The callee saves those three words in a local argument record, locks the same mutex, and walks the registered-source list at `0x20007568`. For each node it loads the first operation callback, calls it as `(node, &argument_record)`, and ignores that callback's return value. After the list is exhausted it unlocks and returns zero. The source caller uses the buffer after the call, matching this output-record flow.

## Validation status

After regeneration, progress reports **682/969 named (70.38%)**. All 969 manifest rows reconcile with 969 source headers, with no duplicate, missing/extra, name/size, or ordering discrepancies. The unit test suite passed (1/1), `git diff --check` is clean, and the dashboard has 21 modules. The function census denominator remains provisional; this gap audit does not prove the whole image census complete. No device interaction, firmware build, flash/reset, commit, or push was performed.
