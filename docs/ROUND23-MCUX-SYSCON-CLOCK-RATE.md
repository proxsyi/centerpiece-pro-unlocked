# Round 23 — MCUX LPC SYSCON clock-rate dispatcher

- `0x00018c06` → `mcux_lpc_syscon_clock_control_get_subsys_rate`.
- Exact dispatcher match against pinned Zephyr v3.2.0 `drivers/clock_control/clock_control_mcux_syscon.c`: FlexComm subsystem IDs 0–13, HS SPI/PMIC I2C mappings, CTIMER IDs 22–26 mapped to indices 0–4, and bus clock cases 28/34; each dispatches through the matching MCUX clock API and stores the resulting rate through the output pointer.
- No ordinary direct call site in `src/`; consistent with the function being installed in the clock-control driver API table. The decompiled ABI is `(dev, subsystem, rate*)`.
- Progress: 390/916 (42.58%). Static/offline only; no device or firmware operation.
- Verification after rename: `python3 tools/progress.py` → 390/916; Python unit tests 1/1 passed; `git diff --check` clean.
