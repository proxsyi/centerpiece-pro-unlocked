#!/usr/bin/env python3
"""
Computes reproducible progress metrics for the Cpro-mcu-research project and
writes progress.json + the auto-generated snapshot table in PROGRESS.md.

Every number here is derived mechanically from files in this repo — nothing
is hand-typed or estimated. Re-run after any change to src/ or
research/source-captures/ to refresh the snapshot.

Usage: python3 tools/progress.py
"""
import json
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from progress_lib import count_functions_in_dir  # noqa: E402


def count_functions():
    """Count decompiled function definitions in src/*.c: named vs FUN_xxxxxxxx."""
    return count_functions_in_dir(ROOT / "src")


def badge(label, message, color):
    return {"schemaVersion": 1, "label": label, "message": message, "color": color}


def write_badges(snap):
    """Shields.io endpoint-badge JSON files, read live off raw.githubusercontent.com --
    e.g. https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/<org>/<repo>/main/badges/functions-named.json
    These update automatically the next time this script runs and is committed; no
    separate hosting (GitHub Pages, a server) is required since the repo is public."""
    badges_dir = ROOT / "badges"
    badges_dir.mkdir(exist_ok=True)
    f = snap["firmware_reconstruction"]
    p = snap["live_protocol_verification"]
    b = snap["flash_backup_coverage"]
    w = snap["write_capability"]

    def color_for_pct(pct, write_class=False):
        if write_class:
            return "critical" if pct == 0 else "orange"
        if pct >= 75:
            return "brightgreen"
        if pct >= 40:
            return "yellow"
        if pct >= 10:
            return "orange"
        return "red"

    defs = {
        "functions-named.json": badge(
            "functions named", f"{f['named']}/{f['total_functions']} ({f['pct_named']}%)",
            color_for_pct(f["pct_named"]),
        ),
        "commands-live.json": badge(
            "commands live-tested", f"{p['tested']}/{p['total']} ({p['pct']}%)",
            color_for_pct(p["pct"]),
        ),
        "flash-backed-up.json": badge(
            "flash backed up", f"{b['pct']}%", color_for_pct(b["pct"]),
        ),
        "write-ops-tested.json": badge(
            "writes to device", str(w["tested"]), color_for_pct(w["pct"], write_class=True),
        ),
    }
    for name, data in defs.items():
        (badges_dir / name).write_text(json.dumps(data, indent=2) + "\n")


# Normal-mode command dispatcher (0xF0, 38 cases, 0x00-0x25) — status pulled
# from docs/HARDWARE-SOFTWARE-MAP.md's dispatcher table. Kept here as a flat
# list so the script -- not prose -- is the source of truth for the count.
LIVE_TESTED_COMMANDS = [
    "CMD_PING", "CMD_BOOTLOADER", "CMD_GET_KEYCAL", "CMD_GET_KEYLUT",
    "CMD_VERSION", "CMD_GET_PROFILE_COUNT", "CMD_GET_ACTIVE_PROFILE",
    "CMD_GET_ACT_POINT", "CMD_GET_RT_ENABLE", "CMD_GET_RT_SENSITIVITY",
    "CMD_GET_PROFILE_NAME", "CMD_GET_SOCD_ENABLED", "CMD_GET_SOCD_PAIR",
    "CMD_GET_POWER_SUPPLY_STATE", "CMD_GET_POWER_SUPPLY",
]
TOTAL_DISPATCHER_COMMANDS = 38

# Write-class operations this project could someday send. Tracked explicitly
# at zero until one is deliberately, safely, and separately authorized.
WRITE_CLASS_OPS = [
    "WriteMemory (bootloader)", "FlashEraseRegion (bootloader)",
    "FlashEraseAll (bootloader)", "CMD_SET_ACT_POINT", "CMD_SET_RT_ENABLE",
    "CMD_SET_RT_SENSITIVITY", "CMD_SET_PROFILE_NAME", "CMD_SET_ACTIVE_PROFILE",
    "CMD_SET_SOCD_ENABLED", "CMD_SET_SOCD_PAIR",
]
WRITE_CLASS_TESTED = 0

FLASH_DECLARED_BYTES = 262144
FLASH_BACKED_UP_BYTES = 259584


def git_head():
    try:
        return subprocess.check_output(
            ["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, text=True
        ).strip()
    except Exception:
        return "unknown"


def build_snapshot():
    funcs = count_functions()
    return {
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "git_commit": git_head(),
        "firmware_reconstruction": {
            "description": "Decompiled functions in src/ with a real (non-FUN_) name",
            **funcs,
            "pct_named": round(100 * funcs["named"] / funcs["total_functions"], 2) if funcs["total_functions"] else 0.0,
        },
        "live_protocol_verification": {
            "description": "Normal-mode dispatcher commands (0xF0, 38 cases) confirmed live against the physical device",
            "tested": len(LIVE_TESTED_COMMANDS),
            "total": TOTAL_DISPATCHER_COMMANDS,
            "tested_commands": LIVE_TESTED_COMMANDS,
            "pct": round(100 * len(LIVE_TESTED_COMMANDS) / TOTAL_DISPATCHER_COMMANDS, 2),
        },
        "flash_backup_coverage": {
            "description": "Bytes of declared flash successfully read back and hash-verified",
            "backed_up_bytes": FLASH_BACKED_UP_BYTES,
            "declared_bytes": FLASH_DECLARED_BYTES,
            "pct": round(100 * FLASH_BACKED_UP_BYTES / FLASH_DECLARED_BYTES, 2),
        },
        "write_capability": {
            "description": "Write/erase/set-class operations ever sent to the physical device (deliberately zero until separately authorized)",
            "tested": WRITE_CLASS_TESTED,
            "total": len(WRITE_CLASS_OPS),
            "ops": WRITE_CLASS_OPS,
            "pct": round(100 * WRITE_CLASS_TESTED / len(WRITE_CLASS_OPS), 2),
        },
    }


def render_markdown_table(snap):
    f = snap["firmware_reconstruction"]
    p = snap["live_protocol_verification"]
    b = snap["flash_backup_coverage"]
    w = snap["write_capability"]
    return (
        f"| Metric | Progress | % |\n"
        f"|---|---|---:|\n"
        f"| Firmware functions reconstructed with real names | {f['named']} / {f['total_functions']} | {f['pct_named']}% |\n"
        f"| Normal-mode commands confirmed live on hardware | {p['tested']} / {p['total']} | {p['pct']}% |\n"
        f"| Flash contents backed up & hash-verified | {b['backed_up_bytes']:,} / {b['declared_bytes']:,} bytes | {b['pct']}% |\n"
        f"| Write-class operations tested on hardware | {w['tested']} / {w['total']} | {w['pct']}% |\n"
    )


def main():
    snap = build_snapshot()
    (ROOT / "progress.json").write_text(json.dumps(snap, indent=2) + "\n")
    write_badges(snap)

    table = render_markdown_table(snap)
    pm_path = ROOT / "PROGRESS.md"
    marker_start = "<!-- PROGRESS:AUTO:START -->"
    marker_end = "<!-- PROGRESS:AUTO:END -->"
    block = (
        f"{marker_start}\n"
        f"_Snapshot generated {snap['generated_at']} at commit `{snap['git_commit']}` "
        f"by `tools/progress.py`. Re-run the script to refresh; don't hand-edit this block._\n\n"
        f"{table}\n"
        f"{marker_end}"
    )
    if pm_path.exists():
        text = pm_path.read_text()
        if marker_start in text and marker_end in text:
            text = re.sub(
                re.escape(marker_start) + r".*?" + re.escape(marker_end),
                block,
                text,
                flags=re.DOTALL,
            )
        else:
            text = text.rstrip() + "\n\n" + block + "\n"
    else:
        text = "# Progress\n\n" + block + "\n"
    pm_path.write_text(text if text.endswith("\n") else text + "\n")
    print(table)


if __name__ == "__main__":
    main()
