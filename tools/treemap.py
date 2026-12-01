#!/usr/bin/env python3
"""
Renders the AnyPS5-style progress dashboard: a squarified treemap where each
box is one decompiled module (src/*.c), sized by its function count, with a
green fill proportional to how much of that module has real (non-FUN_)
function names and a gray diagonal-hatch fill for the rest -- plus a
horizontal bar list of the project's top-line metrics underneath, same
layout convention as the reference dashboard's "Image formats" style lists.

Pure-Python, no dependencies (implements the standard squarify algorithm,
Bruls/Huizing/van Wijk 2000, used by the `squarify` PyPI package).

Writes: dashboard.svg

Usage: python3 tools/treemap.py
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from progress_lib import count_functions_per_file  # noqa: E402

BG = "#0b0e13"
FG = "#e6edf3"
DIM = "#8b949e"
GREEN = "#2ea043"
GREEN_DIM = "#1a6b2c"
GRAY = "#30363d"
ORANGE = "#d29922"
BORDER = "#010409"


def esc(s):
    return (str(s).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
            .replace('"', "&quot;"))


# ---- squarified treemap (Bruls et al. 2000) --------------------------------

def _layoutrow(sizes, x, y, dx, dy):
    width = sum(sizes) / dy
    rects, cy = [], y
    for s in sizes:
        h = s / width
        rects.append((x, cy, width, h))
        cy += h
    return rects


def _layoutcol(sizes, x, y, dx, dy):
    height = sum(sizes) / dx
    rects, cx = [], x
    for s in sizes:
        w = s / height
        rects.append((cx, y, w, height))
        cx += w
    return rects


def _layout(sizes, x, y, dx, dy):
    return _layoutrow(sizes, x, y, dx, dy) if dx >= dy else _layoutcol(sizes, x, y, dx, dy)


def _leftover(sizes, x, y, dx, dy):
    if dx >= dy:
        width = sum(sizes) / dy
        return x + width, y, dx - width, dy
    height = sum(sizes) / dx
    return x, y + height, dx, dy - height


def _worst(sizes, x, y, dx, dy):
    return max(max(w / h, h / w) for _, _, w, h in _layout(sizes, x, y, dx, dy))


def squarify(sizes, x, y, dx, dy):
    sizes = [s for s in sizes if s > 0]
    if not sizes:
        return []
    if len(sizes) == 1:
        return _layout(sizes, x, y, dx, dy)
    i = 1
    while i < len(sizes) and _worst(sizes[:i], x, y, dx, dy) >= _worst(sizes[:i + 1], x, y, dx, dy):
        i += 1
    current, remaining = sizes[:i], sizes[i:]
    lx, ly, ldx, ldy = _leftover(current, x, y, dx, dy)
    return _layout(current, x, y, dx, dy) + squarify(remaining, lx, ly, ldx, ldy)


def normalize_sizes(values, dx, dy):
    total = sum(values)
    area = dx * dy
    return [v * area / total for v in values]


# ---- rendering --------------------------------------------------------------

def hatch_defs():
    return (
        '<pattern id="hatch" width="6" height="6" patternTransform="rotate(45)" '
        'patternUnits="userSpaceOnUse">'
        f'<rect width="6" height="6" fill="{GRAY}"/>'
        f'<line x1="0" y1="0" x2="0" y2="6" stroke="{BORDER}" stroke-width="2"/>'
        "</pattern>"
    )


def render_box(mod, x, y, w, h, idx):
    """One treemap cell: gray-hatched background, green fill proportional to
    % named rising from the bottom, module name + pct label if there's room."""
    clip_id = f"clip{idx}"
    out = [f'<clipPath id="{clip_id}"><rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}"/></clipPath>']
    out.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
                f'fill="url(#hatch)" stroke="{BORDER}" stroke-width="1"/>')
    fill_h = h * mod["pct"] / 100
    fill_color = GREEN if mod["pct"] > 0 else GRAY
    if fill_h > 0:
        out.append(
            f'<rect x="{x:.1f}" y="{y + h - fill_h:.1f}" width="{w:.1f}" height="{fill_h:.1f}" '
            f'fill="{fill_color}"/>'
        )
    out.append(
        f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
        f'fill="none" stroke="{BORDER}" stroke-width="1.5"/>'
    )
    if w > 34 and h > 16:
        out.append(f'<g clip-path="url(#{clip_id})">')
        out.append(
            f'<text x="{x + 4:.1f}" y="{y + 13:.1f}" font-size="10.5" fill="{FG}" '
            f'font-family="ui-monospace,monospace" font-weight="600">{esc(mod["name"])}</text>'
        )
        if h > 30:
            out.append(
                f'<text x="{x + 4:.1f}" y="{y + h - 5:.1f}" font-size="9" fill="{DIM}" '
                f'font-family="ui-monospace,monospace">{mod["named"]}/{mod["total"]} '
                f'({mod["pct"]:.0f}%)</text>'
            )
        out.append("</g>")
    out.append(
        f'<title>{esc(mod["name"])}: {mod["named"]}/{mod["total"]} functions named ({mod["pct"]}%)</title>'
    )
    return "".join(out)


def render_bar(x, y, w, label, value_label, pct, color):
    bar_h = 18
    out = [
        f'<text x="{x}" y="{y - 5}" font-size="12" fill="{FG}" font-family="sans-serif">{esc(label)}</text>',
        f'<rect x="{x}" y="{y}" width="{w}" height="{bar_h}" rx="3" fill="{GRAY}"/>',
    ]
    fw = max(2, w * min(pct, 100) / 100)
    out.append(f'<rect x="{x}" y="{y}" width="{fw:.1f}" height="{bar_h}" rx="3" fill="{color}"/>')
    out.append(
        f'<text x="{x + w + 10}" y="{y + 13}" font-size="12" fill="{DIM}" '
        f'font-family="ui-monospace,monospace">{esc(value_label)}</text>'
    )
    return "".join(out)


def render_dashboard(modules, snapshot, width=900):
    pad = 24
    treemap_w = width - 2 * pad
    treemap_h = 300
    title_h = 30

    total = sum(m["total"] for m in modules)
    named = sum(m["named"] for m in modules)
    pct_all = round(100 * named / total, 2) if total else 0.0

    sizes = normalize_sizes([m["total"] for m in modules], treemap_w, treemap_h)
    rects = squarify(sizes, pad, pad + title_h, treemap_w, treemap_h)
    boxes = "".join(render_box(m, *r, idx=i) for i, (m, r) in enumerate(zip(modules, rects)))

    bars_y0 = pad + title_h + treemap_h + 50
    bar_w = width - 2 * pad - 220
    f = snapshot["firmware_reconstruction"]
    p = snapshot["live_protocol_verification"]
    b = snapshot["flash_backup_coverage"]
    w_ = snapshot["write_capability"]
    bars = [
        render_bar(pad, bars_y0, bar_w, "Firmware functions reconstructed with real names",
                   f"{f['named']}/{f['total_functions']}", f["pct_named"], GREEN),
        render_bar(pad, bars_y0 + 48, bar_w, "Normal-mode commands confirmed live on hardware",
                   f"{p['tested']}/{p['total']}", p["pct"], GREEN),
        render_bar(pad, bars_y0 + 96, bar_w, "Flash contents backed up & hash-verified",
                   f"{b['backed_up_bytes']:,}/{b['declared_bytes']:,} bytes", b["pct"], GREEN),
        render_bar(pad, bars_y0 + 144, bar_w, "Write-class operations tested on hardware",
                   f"{w_['tested']}/{w_['total']}", w_["pct"], ORANGE),
    ]

    height = int(bars_y0 + 144 + 36 + pad)

    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}">'
        f'<defs>{hatch_defs()}</defs>'
        f'<rect width="{width}" height="{height}" fill="{BG}"/>'
        f'<text x="{pad}" y="{pad + 14}" font-size="15" fill="{FG}" font-family="sans-serif" '
        f'font-weight="600">Firmware functions reconstructed, by module: {pct_all}% '
        f'({named}/{total})</text>'
        + boxes
        + f'<text x="{pad}" y="{bars_y0 - 26}" font-size="13" fill="{DIM}" '
        + 'font-family="sans-serif">Top-line metrics</text>'
        + "".join(bars)
        + "</svg>"
    )


def git_head():
    try:
        return subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, text=True).strip()
    except Exception:
        return "unknown"


def main():
    modules = count_functions_per_file(ROOT / "src")
    snap_path = ROOT / "progress.json"
    if snap_path.exists():
        snapshot = json.loads(snap_path.read_text())
    else:
        print("progress.json not found -- run tools/progress.py first", file=sys.stderr)
        sys.exit(1)
    svg = render_dashboard(modules, snapshot)
    (ROOT / "dashboard.svg").write_text(svg)
    print(f"dashboard.svg written: {len(modules)} modules in the treemap, "
          f"generated at commit {git_head()}")


if __name__ == "__main__":
    main()
