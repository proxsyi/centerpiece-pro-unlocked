#!/usr/bin/env python3
"""
Walks this repo's own git history for every commit that touched src/, and
replays the same named-vs-FUN_ function count (tools/progress_lib.py) at
each one via `git show <sha>:<path>` -- no working-tree checkout needed.

Writes:
  - history.json   machine-readable {date, sha, named, total, pct}[] series
  - history.md      the same series as a markdown table
  - history.svg     a dependency-free line chart (pure-Python SVG) of
                     "% of decompiled functions reconstructed with real
                     names" over time, embedded in README.md / PROGRESS.md

This mirrors the "history chart" pattern used by large reverse-engineering
projects (e.g. AnyPS5's history.svg/history.json): plot a count/percentage
that is purely mechanically derived from source, not estimated.

Usage: python3 tools/progress_history.py
"""
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from progress_lib import count_functions_in_text  # noqa: E402


def run(args):
    return subprocess.check_output(args, cwd=ROOT, text=True)


def commits_touching(path):
    """First-parent commits (oldest first) on the current branch that touched `path`."""
    out = run(["git", "log", "--first-parent", "--reverse", "--pretty=%H", "--", path])
    return [l for l in out.splitlines() if l]


def commit_date(sha):
    return run(["git", "show", "-s", "--format=%cI", sha]).strip()


def files_at(sha, path):
    out = run(["git", "ls-tree", "-r", "--name-only", sha, "--", path])
    return [l for l in out.splitlines() if l.endswith(".c")]


def show_file(sha, path):
    try:
        return run(["git", "show", f"{sha}:{path}"])
    except subprocess.CalledProcessError:
        return ""


def count_at_commit(sha):
    total = fun_ = named = 0
    for f in files_at(sha, "src"):
        t, fn, nm = count_functions_in_text(show_file(sha, f))
        total += t
        fun_ += fn
        named += nm
    return total, fun_, named


def build_series():
    shas = commits_touching("src")
    head = run(["git", "rev-parse", "HEAD"]).strip()
    if not shas or shas[-1] != head:
        shas.append(head)
    series = []
    seen_counts = None
    for sha in shas:
        total, fun_, named = count_at_commit(sha)
        if total == 0:
            continue
        pct = round(100 * named / total, 2)
        point = {
            "sha": sha,
            "short_sha": sha[:7],
            "date": commit_date(sha),
            "named": named,
            "total_functions": total,
            "pct_named": pct,
        }
        # Collapse consecutive identical counts (e.g. the HEAD commit landed
        # the same src/ state as the commit before it) into one point.
        if seen_counts == (named, total):
            series[-1] = point
        else:
            series.append(point)
        seen_counts = (named, total)
    return series


def _smooth_path(pts):
    """Catmull-Rom-ish smoothing via cubic Beziers between points, for a
    rounded area/line chart instead of sharp straight segments."""
    if len(pts) < 3:
        return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    d = f"M {pts[0][0]:.1f},{pts[0][1]:.1f} "
    for i in range(len(pts) - 1):
        p0 = pts[i - 1] if i > 0 else pts[i]
        p1 = pts[i]
        p2 = pts[i + 1]
        p3 = pts[i + 2] if i + 2 < len(pts) else p2
        c1 = (p1[0] + (p2[0] - p0[0]) / 6, p1[1] + (p2[1] - p0[1]) / 6)
        c2 = (p2[0] - (p3[0] - p1[0]) / 6, p2[1] - (p3[1] - p1[1]) / 6)
        d += f"C {c1[0]:.1f},{c1[1]:.1f} {c2[0]:.1f},{c2[1]:.1f} {p2[0]:.1f},{p2[1]:.1f} "
    return d


def render_svg(series, width=900, height=420):
    """AnyPS5-style dashboard card: big stat callouts up top, a smooth
    gradient-filled area chart of the history below -- dark card background,
    not a bare plot on a transparent page."""
    if not series:
        return "<svg/>"

    bg = "#0d1117"
    border = "#30363d"
    text_dim = "#8b949e"
    text_bright = "#e6edf3"
    accent = "#58a6ff"

    latest = series[-1]
    first = series[0]
    delta = round(latest["pct_named"] - first["pct_named"], 2)

    pad_l, pad_r, pad_t, pad_b = 56, 28, 210, 46
    plot_w = width - pad_l - pad_r
    plot_h = height - pad_t - pad_b
    max_pct = max(5.0, max(p["pct_named"] for p in series) * 1.4)
    n = len(series)

    def x_of(i):
        return pad_l + (plot_w if n == 1 else plot_w * i / (n - 1))

    def y_of(pct):
        return pad_t + plot_h - (plot_h * pct / max_pct)

    pts = [(x_of(i), y_of(p["pct_named"])) for i, p in enumerate(series)]
    line_path = _smooth_path(pts)
    area_path = (
        line_path
        + f" L {pts[-1][0]:.1f},{pad_t + plot_h:.1f} L {pts[0][0]:.1f},{pad_t + plot_h:.1f} Z"
    )

    grid = []
    for frac in (0.0, 0.25, 0.5, 0.75, 1.0):
        gy = pad_t + plot_h * (1 - frac)
        grid.append(
            f'<line x1="{pad_l}" y1="{gy:.1f}" x2="{width - pad_r}" y2="{gy:.1f}" '
            f'stroke="{border}" stroke-width="1"/>'
            f'<text x="{pad_l - 10}" y="{gy + 4:.1f}" font-size="11" fill="{text_dim}" '
            f'text-anchor="end" font-family="ui-monospace,monospace">{max_pct * frac:.1f}%</text>'
        )

    dots, xlabels = [], []
    label_every = max(1, n // 6)
    for i, (x, y) in enumerate(pts):
        p = series[i]
        dots.append(
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="{accent}" stroke="{bg}" stroke-width="1.5"/>'
            f'<title>{p["date"][:10]} ({p["short_sha"]}): {p["named"]}/{p["total_functions"]} '
            f'named ({p["pct_named"]}%)</title>'
        )
        if i == 0 or i == n - 1 or i % label_every == 0:
            xlabels.append(
                f'<text x="{x:.1f}" y="{height - pad_b + 20}" font-size="11" fill="{text_dim}" '
                f'text-anchor="middle" font-family="ui-monospace,monospace">{p["date"][:10]}</text>'
            )

    def stat_card(cx, label, value, sub, value_color=text_bright):
        return (
            f'<text x="{cx}" y="54" font-size="12" fill="{text_dim}" '
            f'font-family="sans-serif" letter-spacing="0.5">{label}</text>'
            f'<text x="{cx}" y="98" font-size="40" font-weight="700" fill="{value_color}" '
            f'font-family="sans-serif">{value}</text>'
            f'<text x="{cx}" y="124" font-size="12" fill="{text_dim}" '
            f'font-family="sans-serif">{sub}</text>'
        )

    cards = (
        stat_card(56, "FUNCTIONS NAMED", f"{latest['pct_named']}%",
                   f"{latest['named']} of {latest['total_functions']} decompiled functions", accent)
        + stat_card(330, "SINCE FIRST SNAPSHOT",
                    f"{'+' if delta >= 0 else ''}{delta}%",
                    f"{first['date'][:10]} -> {latest['date'][:10]}",
                    "#3fb950" if delta > 0 else text_bright)
        + stat_card(604, "LATEST COMMIT", latest["short_sha"],
                    f"as of {latest['date'][:10]}", text_bright)
    )

    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}">'
        f'<defs>'
        f'<linearGradient id="area" x1="0" y1="0" x2="0" y2="1">'
        f'<stop offset="0%" stop-color="{accent}" stop-opacity="0.35"/>'
        f'<stop offset="100%" stop-color="{accent}" stop-opacity="0"/>'
        f'</linearGradient>'
        f'</defs>'
        f'<rect width="{width}" height="{height}" rx="12" fill="{bg}"/>'
        f'<rect x="0.5" y="0.5" width="{width - 1}" height="{height - 1}" rx="12" '
        f'fill="none" stroke="{border}"/>'
        f'<line x1="0" y1="150" x2="{width}" y2="150" stroke="{border}" stroke-width="1"/>'
        + cards
        + f'<text x="{pad_l}" y="{pad_t - 16}" font-size="13" fill="{text_dim}" '
        + f'font-family="sans-serif">Firmware functions reconstructed with real names, over time</text>'
        + "".join(grid)
        + f'<path d="{area_path}" fill="url(#area)"/>'
        + f'<path d="{line_path}" fill="none" stroke="{accent}" stroke-width="2.5"/>'
        + "".join(dots)
        + "".join(xlabels)
        + "</svg>"
    )


def render_markdown(series):
    lines = ["# Progress history\n",
             "Auto-generated by `tools/progress_history.py` by replaying every commit "
             "that touched `src/` -- not hand-typed. See `history.json` for the raw "
             "series and `history.svg` for the chart embedded in README.md.\n",
             "| Date | Commit | Named / total | % |",
             "|---|---|---|---:|"]
    for p in series:
        lines.append(
            f"| {p['date'][:10]} | [`{p['short_sha']}`](../../commit/{p['sha']}) | "
            f"{p['named']} / {p['total_functions']} | {p['pct_named']}% |"
        )
    return "\n".join(lines) + "\n"


def main():
    series = build_series()
    (ROOT / "history.json").write_text(json.dumps(series, indent=2) + "\n")
    (ROOT / "history.svg").write_text(render_svg(series))
    (ROOT / "history.md").write_text(render_markdown(series))
    print(f"{len(series)} history points written to history.json/history.svg/history.md")
    for p in series:
        print(f"  {p['date'][:10]}  {p['short_sha']}  {p['named']}/{p['total_functions']}  {p['pct_named']}%")


if __name__ == "__main__":
    main()
