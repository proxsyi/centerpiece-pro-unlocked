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


BARE_TYPE_RE = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \*]*[A-Za-z0-9_\*]$')


def count_functions_in_text(text):
    """Count function definitions in one decompiled .c file's text: named vs FUN_.

    Handles both single-line signatures and Ghidra's wrapped multi-line
    parameter lists. Continuation lines are indented, so the per-line
    candidate filter below already skips them as separate candidates; this
    joins them onto the starting line before matching DEF_RE so a
    definition whose parameter list spans multiple lines is not silently
    dropped from the count (an undercount this project's own metrics relied
    on until 2026-12-02 — see CHANGELOG.md).

    Also handles Ghidra occasionally placing a long return type alone on its
    own line immediately before the function name, then placing the opening
    parameter list on a third line. That shape must be joined before the
    normal unbalanced-paren continuation scan; otherwise the function is
    omitted from both the named and total counts."""
    total = fun_ = named = 0
    lines = text.splitlines(keepends=True)
    n = len(lines)
    i = 0
    MAX_CONTINUATION_LINES = 6
    while i < n:
        line = lines[i]
        if not line.strip() or line.startswith(("/*", " ", "\t")):
            i += 1
            continue
        combined = line.rstrip("\n")
        start = i
        # A bare return-type line (no parens, no statement punctuation) directly
        # followed by a `name(params)` line: pull the next line in before doing
        # the normal unbalanced-paren continuation scan below.
        if "(" not in combined and BARE_TYPE_RE.match(combined.strip()) and i + 1 < n:
            nxt_stripped = lines[i + 1].strip()
            if nxt_stripped and "(" in nxt_stripped:
                i += 1
                combined = combined.strip() + " " + nxt_stripped
            elif (
                re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", nxt_stripped)
                and i + 2 < n
                and lines[i + 2].strip().startswith("(")
            ):
                i += 2
                combined = (
                    combined.strip()
                    + " "
                    + nxt_stripped
                    + " "
                    + lines[i].strip()
                )
        balance = combined.count("(") - combined.count(")")
        j = i
        cont = 0
        while balance > 0 and cont < MAX_CONTINUATION_LINES and j + 1 < n:
            j += 1
            nxt = lines[j].rstrip("\n")
            combined += " " + nxt.strip()
            balance += nxt.count("(") - nxt.count(")")
            cont += 1
        m = DEF_RE.match(combined)
        if not m:
            i = start + 1
            continue
        k = j + 1
        while k < n and lines[k].strip() == "":
            k += 1
        if k < n and lines[k].strip() == "{":
            total += 1
            if FUN_RE.match(m.group(1)):
                fun_ += 1
            else:
                named += 1
            i = k + 1
            continue
        i += 1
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
