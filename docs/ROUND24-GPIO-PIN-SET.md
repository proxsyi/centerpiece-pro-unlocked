# Round 24 — Zephyr GPIO logical pin set helper

- `0x00016004` → `gpio_pin_set`.
- Compared with pinned Zephyr v2.7.0/v3.2.0 `include/zephyr/drivers/gpio.h` (`include/drivers/gpio.h` in v2.7.0): reads `gpio_driver_data.invert`, flips the logical value when the selected pin is inverted, then dispatches to raw set/clear API slots depending on the resulting value. This matches the helper's logical-to-physical behavior; the device API layout and `invert` field access agree.
- Decompiled ABI is `(port, pin, value)` and both real callers in `module_00006000_00007fff.c` pass three arguments, consistent with the upstream helper.
- `0x000161d4` → `gpio_pin_set_dt`. Raw Thumb shows the two-argument `(gpio_dt_spec*, value)` wrapper extracting the port and pin, applying the same active-low inversion, then tail-branching into the set/clear API slot. Its four real callers pass two arguments, matching `gpio_pin_set_dt(spec, value)` from the pinned GPIO header.
- Deliberately left `0x00016024` unnamed: its apparent GPIO resemblance did not establish exact function identity/ABI.
- Progress after both GPIO names: 392/916 (42.79%). Verification rerun after both renames: `python3 tools/progress.py` → 392/916; 1 Python test passed; `git diff --check` clean.
- Static/offline only; no device interaction, firmware build, or flash.
