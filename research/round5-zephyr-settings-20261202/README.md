# Round 5 evidence archive: Zephyr settings

This folder preserves the Round 5 matching report, exact reference source snapshots, license, v1/v2
scoring/build scripts, baseline cache, compiled settings objects, build log, and the scoring result.
The settings sources were compiled in the scratch sandbox against the local Zephyr checkout at
`b28c9f8c57d9915f66b4430d73e4bf6a61d3116e`; the generated Kconfig stub was modified only there.

## Re-score archived objects

From this directory, with Python 3 and `arm-none-eabi-objdump` available:

```sh
python3 report/round5_score.py
```

The replay uses the archived `report/work/*.pkl` baseline and `report/work5/objs/` objects and
writes `report/work5/round5_scores.json`. This is a scorer replay, not a rebuild.

Rebuilding the upstream translation units needs the full Zephyr checkout at this exact commit and
the local compatible Kconfig/Devicetree shim environment. The two source snapshots retained under
`references/zephyr-settings/` are the exact files cited in this report, not a complete Zephyr tree;
the build log and source-file hashes document the sandbox run. The scorer's 915-row manifest and
its cached firmware corpus are the worker dataset; the project's user-facing progress metric counts
914 functions under its own definition.

`PARENT-VERIFICATION.md` preserves an additional exploratory comparison of two low-token-count
file-I/O candidates against firmware-local VFS dispatch behavior. Their callback-field semantics and
caller argument mapping were not closed; both remain unnamed and are excluded from progress. The
archived `settings_file.c` is only a comparison snapshot, not proof of the firmware's exact Zephyr
revision.

No hardware/device commands or writes were involved.
