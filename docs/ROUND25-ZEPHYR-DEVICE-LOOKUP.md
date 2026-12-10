# Round 25 — Zephyr device lookup

- `0x00013920` → `device_get_binding`.
- Matches the pinned Zephyr v2.7.0/v3.2.0 `kernel/device.c` two-pass lookup: reject null/empty names; scan ready devices first by name-pointer identity; then scan ready devices by string equality; return the matching device or null. The firmware table uses a 24-byte stride matching the six-word Zephyr `struct device` layout; its `storage_device_pointer_valid` helper tests the state fields corresponding to `z_device_ready` (v2.7.0) / `z_device_is_ready` (v3.2.0). The second pass calls the local string-equality helper.
- Firmware ABI: one `char *` argument and a device-pointer return. The only real caller is in `module_00006000_00007fff.c`, passing one name pointer. Renamed that caller and updated the manifest.
- **Not renamed:** `0x000139a4` resembles `z_sys_init_run_level`, but raw Thumb shows the null-device callback path calls through the function pointer without setting the device argument to null; that behavior is not explained by either pinned implementation. `0x00013ad0` resembles `z_cstart`, but its startup ordering and architecture setup differ from the pinned source; left unresolved pending stronger source-level evidence.
- Progress: 393/916 (42.90%). `python3 tools/progress.py`, unit tests (1 passed), and `git diff --check` all passed.
- Static/offline comparison only; no firmware build, device interaction, or flash.
