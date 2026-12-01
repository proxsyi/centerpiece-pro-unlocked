"""
Shared, dependency-free helper for counting named vs. FUN_xxxxxxxx (Ghidra
placeholder) function definitions in a directory of decompiled .c files.

Used by both tools/progress.py (current snapshot) and
tools/progress_history.py (same count, replayed against past git commits via
`git show <sha>:<path>`), so the counting rule only lives in one place.
"""
import re
from pathlib import Path

DEF_RE = re.compile(r'^\S.*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*$')
FUN_RE = re.compile(r'^FUN_[0-9a-f]{8}$')


def count_functions_in_text(text):
    """Count function definitions in one decompiled .c file's text: named vs FUN_."""
    total = fun_ = named = 0
    lines = text.splitlines(keepends=True)
    for i, line in enumerate(lines):
        if not line.strip() or line.startswith(("/*", " ", "\t")):
            continue
        m = DEF_RE.match(line.rstrip("\n"))
        if not m:
            continue
        j = i + 1
        while j < len(lines) and lines[j].strip() == "":
            j += 1
        if j < len(lines) and lines[j].strip() == "{":
            total += 1
            if FUN_RE.match(m.group(1)):
                fun_ += 1
            else:
                named += 1
    return total, fun_, named


def count_functions_in_dir(src_dir: Path):
    """Count function definitions across every *.c file in a directory on disk."""
    total = fun_ = named = 0
    for f in sorted(Path(src_dir).glob("*.c")):
        t, fn, nm = count_functions_in_text(f.read_text(encoding="utf-8", errors="replace"))
        total += t
        fun_ += fn
        named += nm
    return {"total_functions": total, "unnamed_fun_": fun_, "named": named}


def count_functions_per_file(src_dir: Path):
    """Per-file breakdown: [{name, total, named, pct}], sorted by total desc.
    Feeds the module-level treemap -- each box is one decompiled module."""
    out = []
    for f in sorted(Path(src_dir).glob("*.c")):
        t, fn, nm = count_functions_in_text(f.read_text(encoding="utf-8", errors="replace"))
        if t == 0:
            continue
        out.append({
            "name": f.stem,
            "total": t,
            "named": nm,
            "pct": round(100 * nm / t, 2),
        })
    out.sort(key=lambda d: d["total"], reverse=True)
    return out
