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


def render_svg(series, width=760, height=260):
    if not series:
        return "<svg/>"
    pad_l, pad_r, pad_t, pad_b = 48, 20, 24, 36
    plot_w = width - pad_l - pad_r
    plot_h = height - pad_t - pad_b
    max_pct = max(10.0, max(p["pct_named"] for p in series) * 1.25)
    n = len(series)

    def x_of(i):
        return pad_l + (plot_w if n == 1 else plot_w * i / (n - 1))

    def y_of(pct):
        return pad_t + plot_h - (plot_h * pct / max_pct)

    pts = [(x_of(i), y_of(p["pct_named"])) for i, p in enumerate(series)]
    path = "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts)

    grid = []
    for frac in (0.0, 0.25, 0.5, 0.75, 1.0):
        gy = pad_t + plot_h * (1 - frac)
        label = f"{max_pct * frac:.1f}%"
        grid.append(
            f'<line x1="{pad_l}" y1="{gy:.1f}" x2="{width - pad_r}" y2="{gy:.1f}" '
            f'stroke="#888" stroke-opacity="0.25" stroke-width="1"/>'
            f'<text x="{pad_l - 6}" y="{gy + 4:.1f}" font-size="10" fill="#888" '
            f'text-anchor="end" font-family="monospace">{label}</text>'
        )

    dots = []
    for i, (x, y) in enumerate(pts):
        p = series[i]
        dots.append(
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.5" fill="#58a6ff"/>'
            f'<title>{p["date"][:10]} ({p["short_sha"]}): {p["named"]}/{p["total_functions"]} '
            f'named ({p["pct_named"]}%)</title>'
        )
        if i == 0 or i == len(pts) - 1 or n <= 6:
            dots.append(
                f'<text x="{x:.1f}" y="{height - pad_b + 16}" font-size="10" fill="#888" '
                f'text-anchor="middle" font-family="monospace">{p["date"][:10]}</text>'
            )

    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}" font-family="sans-serif">'
        f'<rect width="{width}" height="{height}" fill="transparent"/>'
        f'<text x="{pad_l}" y="16" font-size="13" fill="#888">'
        f'Firmware functions reconstructed with real names, over time (%)</text>'
        + "".join(grid)
        + f'<path d="{path}" fill="none" stroke="#58a6ff" stroke-width="2"/>'
        + "".join(dots)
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
