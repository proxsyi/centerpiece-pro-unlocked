# Round 5 summary

- **Outcome:** six new source-backed Zephyr settings function names proposed; no firmware renames applied.
- **Build:** 24/24 Cortex-M33 settings source/optimization builds succeeded after adding local Kconfig-derived settings defines to `report/tools_v2/zgen/autoconf.h`.
- **Scoring:** actual v1 tokenization/scorer and unchanged HIGH rule applied to all 915 manifest functions; 84 target-span functions had settings as top-1. Six new names were hand-verified; a tied but structurally incorrect hit (`0x17e24`) was rejected. Existing `kv_record_store_open_iterate` independently scored HIGH.
- `firmware_src/src/*.c` and `firmware_src/MANIFEST.csv` were not modified. No git, device, or network operations.
- Details and evidence: `report/FINDINGS_ROUND5.md`; raw output: `report/work5/round5_scores.json`.
