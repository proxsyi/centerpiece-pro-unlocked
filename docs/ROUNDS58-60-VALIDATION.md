# Validation: Rounds 58–60

**Date:** 2026-12-06  
**Project:** `Cpro-mcu-source`  
**Scope:** Local static/offline source reconstruction only. No firmware build, device interaction, flash, reset, commit, or push.

## Coverage and generated artifacts

- Round 58: **567/918 (61.76%)**; 351 entries unnamed.
- Round 59: **574/918 (62.53%)**; 344 entries unnamed.
- Round 60/current: **578/918 (62.96%)**; 340 entries unnamed.
- `python3 tools/progress.py` reported the current **578/918** count and unchanged hardware metrics.
- `python3 tools/treemap.py` generated `dashboard.svg` across 21 modules.

## Source and manifest reconciliation

A full source/manifest comparison found **918 manifest rows and 918 source headers**, with no missing or extra addresses, no address/name mismatches, no duplicate addresses, sorted manifest rows, and no incomplete reads. Current source and manifest named-function count: **578**.

## Tests and limits

- `python3 -m unittest discover -s tests -v`: passed, **1/1** test.
- `git diff --check`: passed.
- Hardware metrics remain **15/38** normal-mode commands live-confirmed, **259,584/262,144** flash bytes backed up/hash-verified, and **0/10** write-class operations tested. No hardware action was performed in these rounds.
- The 918-entry denominator is not proven to include every raw firmware function. Shared-tail and decompiler/source-boundary discrepancies at `0x8e74`, `0x95e4`, `0x17364`, and `0x1736a` remain documented and unresolved; do not claim 100% raw function-census coverage.

## Audit follow-up

The ten-module read-only sweep yielded candidate leads, not automatic approvals. Only candidates independently inspected against source and exact Thumb ranges were added in Rounds 58–60. Several audit outputs were incomplete or reported address-boundary issues; those entries remain unnamed. The full candidate outcomes are recorded in the session history and corresponding read-only audit transcripts.
