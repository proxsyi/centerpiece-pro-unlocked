"""Generate FINDINGS.md / CANDIDATES.md / SUMMARY.md from cached pipeline + analysis results."""
import os, sys, re, math, collections, pickle, datetime
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pipeline as P, analyze as A, evalset as E, sigmatch as S

OUT = os.path.join(S.ROOT, "report")
SRC_PATH = {"littlefs": "refs/littlefs", "mcux-sdk": "refs/mcux-sdk", "freertos-kernel": "refs/freertos-kernel"}
UNIT_SRC = {}


def find_src_line(key):
    """repo-relative path + line of a function definition for a ref key 'lib/file.c:name'."""
    lib, rest = key.split("/", 1)
    fn, name = rest.rsplit(":", 1)
    import refbuild as R
    for u in R.UNITS:
        if u["lib"] == lib and os.path.basename(u["src"]) == fn:
            pat = re.compile(r"^[A-Za-z_][\w \t\*]*\b" + re.escape(name) + r"\s*\(")
            lines = open(u["src"], errors="replace").read().splitlines()
            for i, ln in enumerate(lines):
                if pat.match(ln):
                    # a definition reaches '{' before ';' (prototypes hit ';' first)
                    for j in range(i, min(i + 40, len(lines))):
                        c = re.sub(r"//.*|/\*.*?\*/", "", lines[j])
                        if "{" in c and (";" not in c.split("{")[0]):
                            return u["src"].replace(S.ROOT + "/", ""), i + 1
                        if ";" in c:
                            break
            return u["src"].replace(S.ROOT + "/", ""), None
    return fn, None


def rows(toks):
    out = []
    for t in toks:
        if t.startswith("#") or t.startswith("=") or re.fullmatch(r"(lsl|lsr|asr|ror)\d+", t):
            if out:
                out[-1] += " " + t
            else:
                out.append(t)
        else:
            out.append(t)
    return out


def excerpt(fwtoks, reftoks, maxrows=22):
    a, b = rows(fwtoks), rows(reftoks)
    al = S.align(a, b)
    anchors = [i for i, (x, y) in enumerate(al) if x is not None and x == y and (" #" in x or " =" in x)]
    keep = set()
    for i in anchors[:6]:
        keep.update(range(max(0, i - 1), min(len(al), i + 2)))
    if not keep:
        keep = set(range(min(len(al), maxrows)))
    lines, prev = [], -2
    for i in sorted(keep)[:maxrows]:
        if i != prev + 1:
            lines.append("   ...")
        x, y = al[i]
        mark = "=" if x == y else ("<" if y is None else (">" if x is None else "?"))
        lines.append(f"{mark} {(x or ''):<26} | {(y or '')}")
        prev = i
    return "\n".join(lines), len(anchors)


def wilson_upper(k, n, z=1.96):
    if n == 0:
        return 1.0
    p = k / n
    d = 1 + z * z / n
    c = p + z * z / (2 * n)
    r = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n))
    return (c + r) / d


def order_concordance(matches):
    """Does firmware address order agree with upstream source order within a file? (independent sanity signal)"""
    by = collections.defaultdict(list)
    for m in matches:
        sp, ln = m["srcpath"], m["srcline"]
        if ln:
            by[sp].append((m["addr"], ln))
    res = {}
    for sp, v in by.items():
        v.sort()
        conc = disc = 0
        for i in range(len(v)):
            for j in range(i + 1, len(v)):
                if v[i][1] < v[j][1]:
                    conc += 1
                elif v[i][1] > v[j][1]:
                    disc += 1
        if conc + disc:
            res[sp] = (len(v), conc, disc)
    return res


def main():
    refs, fw, sc = P.stage_refs(), P.stage_fw(), P.stage_scores()
    corp = A.Corpus(refs, fw)
    o = pickle.load(open(os.path.join(P.W, "analysis.pkl"), "rb"))
    corp.twin = o["twin"]
    p, fpb, fpn, fpa, tpa, tpb = o["best"]
    pos = E.positives()
    fwby = {f["addr"]: f for f in fw}
    man_named = {f["addr"]: not f["name"].startswith("FUN_") for f in fw}

    # ---- decisions with one-to-one assignment ---------------------------------------------------
    dec = {}
    for f in fw:
        ft = o["fwf"][f["addr"]]
        d = A.decide(p, ft, corp)
        dec[f["addr"]] = d
    claims = collections.defaultdict(list)
    for a, d in dec.items():
        if d == "HIGH":
            claims[o["fwf"][a]["top"][0]["key"]].append(a)
    assigned = {}
    for k, addrs in claims.items():
        addrs.sort(key=lambda a: -o["fwf"][a]["top"][0]["dice"])
        group = [k] + sorted(corp.alias.get(k, set()) - {k})
        for i, a in enumerate(addrs):
            if i < len(group):
                assigned[a] = group[i]          # extra claimants take an identical-body alias if one exists
            else:
                dec[a] = "CAND"                 # two firmware functions can't both be the same upstream symbol
                o["fwf"][a]["demoted"] = f"duplicate claim on {k.split(':')[-1]}"
    for a, k in assigned.items():
        ft = o["fwf"][a]
        if ft["top"][0]["key"] != k:
            ft["alias_used"] = k
    high = [a for a, d in dec.items() if d == "HIGH"]

    def match_record(a):
        f, ft = fwby[a], o["fwf"][a]
        t = ft["top"][0]
        key = assigned.get(a, t["key"])
        sp, ln = find_src_line(key)
        return dict(addr=a, name=f["name"], size=f["size"], key=key, sym=key.split(":")[-1], dice=t["dice"],
                    ev=t["ev"], n=ft["n"], margin=ft["margin"], f=f, ft=ft, t=t, srcpath=sp, srcline=ln,
                    shared=t["shared"], twin=corp.twin.get(t["key"], 0))

    matches = [match_record(a) for a in sorted(high)]
    for m in matches:
        # re-resolve ref tokens for the (possibly aliased) key
        ref = corp.best_variant(m["key"], m["f"]["toks"])
        m["ref"] = ref
    known = [m for m in matches if m["addr"] in pos or man_named[m["addr"]]]
    new = [m for m in matches if m["addr"] not in pos and not man_named[m["addr"]]]

    # ---------------------------------------------------------------- sanity table
    sanity = []
    for x in o["A"]:
        ft = x["f"]
        t = ft["top"][0]
        d = dec[x["addr"]]
        status = "MATCH (HIGH)" if d == "HIGH" and x["correct"] else None
        if x["addr"] in A.DISPUTED:
            status = "DISAGREES (tool top-1 is a different symbol; see note)"
        elif status is None:
            why = []
            if not x["correct"]:
                why.append("top-1 is a different symbol")
            else:
                if t["dice"] < p["t2"]:
                    why.append("score below threshold")
                if corp.twin.get(t["key"], 0) >= 0.8:
                    why.append(f"twin symbol Dice {corp.twin.get(t['key'],0):.2f} (demoted: indistinguishable family)")
                if ft["margin"] < p["m"]:
                    why.append(f"margin {ft['margin']:.2f}")
                if not why:
                    why.append("n/ev gate")
            status = "correct top-1, NOT flagged HIGH: " + "; ".join(why) if x["correct"] else "MISSED: " + "; ".join(why)
        sanity.append((x, t, status))

    nA = len(o["A"])
    nA_eval = nA - len([x for x in o["A"] if x["addr"] in A.DISPUTED])
    tpA = sum(1 for x, t, s in sanity if s.startswith("MATCH"))
    top1A = sum(1 for x in o["A"] if x["correct"])
    flaggedB = sum(1 for x in o["B"] if A.decide(p, x["f"], corp) == "HIGH")
    candB = sum(1 for x in o["B"] if A.decide(p, x["f"], corp) == "CAND")
    flaggedN1 = sum(1 for x in o["N1"] if dec_for(x, p, corp) == "HIGH")
    nC_high = sum(1 for x in o["C"] if A.decide(p, x["f"], corp) == "HIGH")

    conc = order_concordance(new + known)

    # ---------------------------------------------------------------- FINDINGS.md
    L = []
    w = L.append
    w("# Findings: automated signature match of firmware `0.6.2-362dfdd` against open-source references\n")
    w("SHA-256 `9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43`. Generated by `report/tools/` "
      f"({datetime.date.today()}). Static analysis only; no device access, no network, no VCS.\n")
    w("**Status of everything below: machine-generated, NOT human-verified.** The only independently verified items are "
      "the pre-existing `firmware_src/*-MATCH.md` findings, used here as the calibration set.\n")
    w("## Method in one paragraph\n")
    w("Reference sources (littlefs, NXP mcux-sdk LPC55S69 drivers, FreeRTOS-Kernel ARM_CM33_NTZ) were compiled with "
      "`arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb` at `-O1 -O2 -Os` and `-O2 -fno-inline-small-functions` "
      "(one object per function via `-ffunction-sections`). Every function (reference and firmware) is reduced to a token "
      "stream: one token per instruction mnemonic (register numbers, `s`-suffix, `.n/.w`, IT-condition suffixes dropped), "
      "followed by its architecturally meaningful constants (immediates other than stack-frame offsets, shift kind+amount, "
      "literal-pool / `movw`+`movt` constants; relocated or SRAM/code-pointer values become `=ADDR`). Similarity = Dice "
      "coefficient of the longest common subsequence (`2·LCS/(|a|+|b|)`), best over the optimisation variants. A second "
      "number, **evidence**, is the IDF-weighted sum of *distinctive constants* (|imm|≥16 or literal constants, "
      "rarer = heavier) shared by the two functions. Firmware functions are cut out of the binary with the address+size "
      "from `MANIFEST.csv` and disassembled as Thumb at their real address (literal-pool words and `tbb/tbh` tables are "
      "excluded).\n")
    w("### Decision rule (tuned, see precision section)\n")
    w(f"`HIGH` iff the top-1 upstream symbol has no near-identical sibling issue and either "
      f"(tokens ≥ {p['n1']} and Dice ≥ {p['t1']} and evidence ≥ 1 or tokens ≥ 24) or "
      f"(tokens ≥ {p['n2']} and Dice ≥ {p['t2']} and evidence ≥ {p['e2']}); in both cases the best Dice must beat the best "
      f"*different* upstream symbol by ≥ {p['m']} (identical-body aliases excluded), and upstream symbols that have a "
      f"≥0.80-Dice twin elsewhere in the same library are never `HIGH` (listed as candidates instead). "
      f"Two firmware functions may not claim the same upstream symbol (loser → candidate, unless an identical-body alias exists).\n")

    w("## 1. Sanity check against the manually verified matches\n")
    w(f"{nA} firmware functions are named in the three `*-MATCH.md` reports (FREERTOS-QUEUE-MATCH names none). The tool "
      f"ranks the documented upstream symbol **top-1 for {top1A}/{nA}**; **{tpA}/{nA_eval}** (excluding the one disputed row) "
      f"clear the HIGH bar with the correct symbol and **0 are flagged with a wrong symbol** (disputed row aside).\n")
    w("| Address | Documented name | Tool top-1 | Dice | evidence | tokens | Outcome |")
    w("|---|---|---|---|---|---|---|")
    for x, t, status in sanity:
        w(f"| `0x{x['addr']:x}` | `{x['name']}` | `{t['key'].split(':')[-1]}` | {t['dice']:.3f} | {t['ev']:.1f} | {x['n']} | {status} |")
    w("")
    w("### Discrepancy needing a human decision: `0x1c6e0` (documented as `lfs_bd_crc`)\n")
    w("Per the task rules this is **not** overridden: the manual label stands until a person decides. But the raw machine code "
      "does not look like upstream `lfs_bd_crc` (which loops over 8-byte chunks calling `lfs_bd_read`, then `lfs_crc`). "
      "It is a 62-byte straight-line function that (a) calls `0x1c3e0` (= `lfs_bd_prog`, confirmed) with "
      "`pcache=lfs+0x10`, `rcache=lfs`, `hint=0`, `block=*commit`, `off=commit[1]`, then (b) on success calls `0x12fdc` "
      "(= `lfs_crc`) with `crc=commit[3]`, stores the result back, and advances `commit[1] += size`. That is exactly upstream "
      "`lfs_dir_commitprog` (Dice 1.00, 35 tokens). Its neighbour `0x1c71e` independently scores as `lfs_dir_commitattr`, "
      "which follows `lfs_dir_commitprog` in upstream `lfs.c`. Pipeline-bug check done: the disassembly was inspected by hand "
      "(`objdump` of the 62-byte slice) and the extraction is correct; there is no `lfs_bd_read` call anywhere in it. "
      "Suggested resolution: rename `0x1c6e0` → `lfs_dir_commitprog`; `lfs_bd_crc` is most likely inlined into "
      "`lfs_dir_fetchmatch`. (Left for the owner.)\n")

    w("## 2. Measured precision / recall\n")
    w("Four evaluation sets, all computed by the same code (`report/tools/analyze.py`):\n")
    w(f"- **A – real labeled positives** ({nA} firmware functions from the MATCH reports). Recall {tpA}/{nA_eval} at HIGH "
      f"(correct top-1 for {top1A}/{nA}). Misses are listed in the table above.")
    w(f"- **N1 – known-different firmware functions** ({len(o['N1'])} functions the project itself named as its own code, "
      f"e.g. `settings_*`, `storage_*`, `vfs_*`): flagged HIGH = **{flaggedN1}/{len(o['N1'])}**.")
    w(f"- **B – cross-optimisation self-test** ({len(o['B'])} upstream symbols; the `-O2` build is the query, the "
      f"truth is the same symbol built at another optimisation level, competing against *all* other symbols incl. siblings): "
      f"HIGH for {flaggedB}, of which {tpb if False else sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])} correct "
      f"(precision {100.0*sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])/max(flaggedB,1):.1f}%), "
      f"recall {100.0*sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])/len(o['B']):.0f}% "
      f"(the rest become CANDIDATES or nothing). This is a proxy for 'compiled with different flags', not for a different "
      f"compiler version.")
    w(f"- **C – ref-vs-ref, true symbol removed** ({len(o['C'])} symbols vs. all *other* symbols): HIGH in {nC_high} cases. "
      f"These are almost all legitimate twin pairs in the upstream code (`xQueuePeek`/`xQueueReceive`, `I2C_SlaveReadBlocking`/"
      f"`...WriteBlocking`, `CLOCK_GetPLL0InClockRate`/`...PLL1...`). It is a pessimistic *sibling-confusion* bound, "
      f"not a firmware false-positive rate, and motivates the twin demotion above.\n")
    w(f"**Precision estimate.** Over A (excluding the disputed row) + N1 ({nA_eval + len(o['N1'])} labeled firmware functions) "
      f"there are {fpa + fpn} false positives; the 95% Wilson upper bound on the false-positive rate is "
      f"{100*wilson_upper(fpa+fpn, nA_eval+len(o['N1'])):.0f}% — i.e. the sample is too small to claim better than "
      f"'roughly 90–100% precise'. The larger self-test B gives {100.0*sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])/max(flaggedB,1):.1f}% precision "
      f"({flaggedB - sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])} wrong of {flaggedB}). "
      f"No parameter setting reached zero false positives on A+B+N1 ({o['nok']} of {o['ntot']} tried); the chosen "
      f"setting minimises FPs, then maximises recall. Thresholds were tuned on the same sets they are measured on, so "
      f"treat the numbers as optimistic.\n")

    w("## 3. New high-confidence matches (firmware functions not previously named)\n")
    w(f"**{len(new)}** firmware functions flagged HIGH that carry no upstream name today "
      f"({len(known)} more HIGH hits are re-confirmations of already-named functions, in section 4).\n")
    w("Confidence caveats: compiler version/flags differ from the unknown vendor build, mcux-sdk/FreeRTOS `config` macros are "
      "guesses, and CMSIS-Core headers were replaced by a small shim. A Dice of 0.5–0.7 on a large (>150-token) function with "
      "dozens of shared distinctive constants is strong evidence; the same score on a 30-token function would not be. Please "
      "judge using the *evidence* column and the excerpt, not Dice alone.\n")
    bylib = collections.defaultdict(list)
    for m in new:
        bylib[m["key"].split("/")[0] + ": " + m["key"].split("/", 1)[1].split(":")[0]].append(m)
    w("| Firmware addr | Current name | Upstream symbol | Source (line) | Dice | evid. | tokens | margin |")
    w("|---|---|---|---|---|---|---|---|")
    for m in new:
        al = ""
        if m["ft"].get("alias") or m["ft"].get("alias_used"):
            al = " (identical-body alias: " + ", ".join("`" + x.split("/", 1)[1] + "`" for x in sorted({m["t"]["key"], m["key"]} | set(m["ft"].get("alias", []))) if x != m["key"]) + ")"
        w(f"| `0x{m['addr']:x}` | `{m['name']}` | `{m['sym']}`{al} | `{m['srcpath'].split('refs/')[-1]}:{m['srcline'] or '?'}` | "
          f"{m['dice']:.3f} | {m['ev']:.1f} | {m['n']} | {m['margin']:.2f} |")
    w("")
    if conc:
        w("**Source-order check (informational, weak).** Fraction of pairs of matched functions whose firmware-address "
          "order agrees with upstream source-line order (not used by the scorer). Values near 50% mean the build "
          "reordered functions (or `lfs.c`'s public wrappers sit far from their `_`-suffixed internals), so this "
          "does **not** add corroboration for littlefs; it is mildly supportive for the smaller driver files:\n")
        for sp, (n, c, d) in sorted(conc.items()):
            w(f"- `{sp.split('refs/')[-1]}`: {n} matches, {c}/{c+d} pairs in the same order ({100.0*c/(c+d):.0f}%)")
        w("")
    w("### Evidence excerpts (new matches)\n")
    w("Legend: rows are normalized instructions (`mnemonic const...`); left = firmware, right = upstream build; `=` equal, "
      "`<` firmware-only, `>` upstream-only. Shared distinctive constants listed first. Reproduce raw bytes with "
      "`python3 -I report/tools/report.py --show 0x<addr>`.\n")
    for m in new:
        ex, nanc = excerpt(m["f"]["toks"], m["ref"]["toks"])
        sh = ", ".join(f"{t}" + (f"×{c}" if c > 1 else "") for t, c in sorted(m["shared"], key=lambda x: -corp.idf(x[0]))[:10]) or "(none)"
        w(f"<details><summary><code>0x{m['addr']:x}</code> {m['name']} → <b>{m['sym']}</b> "
          f"(Dice {m['dice']:.2f}, evidence {m['ev']:.0f}, {m['n']} tokens)</summary>\n")
        w(f"Upstream: `{m['srcpath'].split('refs/')[-1]}:{m['srcline'] or '?'}`, best-matching build `{m['ref']['opt']}`"
          f"{' (' + m['ref']['variant'] + ')' if m['ref']['variant'] != m['ref']['name'] else ''}. "
          f"Shared distinctive constants: {sh}\n")
        w("```\n" + ex + "\n```\n</details>\n")

    w("## 4. Already-named functions re-confirmed by the tool\n")
    w("| Addr | Current name | Upstream symbol | Dice | evid. | tokens |")
    w("|---|---|---|---|---|---|")
    for m in known:
        w(f"| `0x{m['addr']:x}` | `{m['name']}` | `{m['sym']}` | {m['dice']:.3f} | {m['ev']:.1f} | {m['n']} |")
    w("")
    w("## 5. Not done / unverified / limits\n")
    w("- **FreeRTOS:** `tasks.c`, `queue.c`, `list.c`, `timers.c`, `event_groups.c`, `stream_buffer.c`, port files compiled; "
      "**no firmware function reached HIGH against them**. `FUN_00013dc4` (documented as 'FreeRTOS-shaped queue send') "
      "is reported in CANDIDATES.md if it scored; the vendor `FreeRTOSConfig.h` is unknown and changes code shape heavily "
      "(trace hooks, queue sets, mutex support), so this is *absence of evidence*, not evidence against.")
    w("- **Zephyr and CMSIS-RTX were NOT compiled.** Zephyr needs a generated build tree (autoconf.h, devicetree headers, "
      "syscall stubs) and RTX needs CMSIS-RTOS2 / CMSIS-Core headers; neither is in the local clones "
      "(`refs/zephyr/modules/cmsis*` hold only wrappers). Not fetched, per rules. **Need (if wanted):** a CMSIS_6 checkout "
      "(for `cmsis_os2.h`, `core_cm33.h`) — would also replace the shim used for the mcux drivers. No Zephyr claim is made.")
    best_fr = []
    for f, sdict in zip(fw, sc):
        fr = [(d, k) for k, d in sdict.items() if k.startswith("freertos-kernel/")]
        if fr and o["fwf"][f["addr"]]["n"] >= 20:
            d, k = max(fr)
            best_fr.append((d, f, k))
    best_fr.sort(key=lambda x: -x[0])
    w("- FreeRTOS best raw scores anywhere in the firmware (functions ≥ 20 tokens): " +
      "; ".join(f"`0x{f['addr']:x}`→`{k.split(':')[-1]}` {d:.2f}" for d, f, k in best_fr[:6]) +
      ". For reference `FUN_00013dc4` (documented FreeRTOS-shaped): " +
      (", ".join(f"`{x['key'].split(':')[-1]}` {x['dice']:.2f}" for x in o['fwf'][0x13dc4]['top']) if 0x13dc4 in o['fwf'] and o['fwf'][0x13dc4] else "n/a") + ".")
    w("- libgcc/compiler-rt helpers (`__aeabi_*`), newlib/picolibc `mem*`/`str*`, and any other library not under `refs/` "
      "are out of scope.")
    w("- mcux-sdk drivers not present in `refs/` (DMA, USB, SDMMC, I2S, …) cannot be matched; `fsl_syscon.c` was skipped "
      "(missing `fsl_syscon_connections.h` in the clone).")
    w("- Token streams ignore data flow and call targets; functions that differ only in which global/callee they use (twin "
      "families) are intentionally not promoted to HIGH.")
    w("- No call-graph consistency check, no data-table byte comparison (e.g. the CRC table) was run by the tool; those "
      "are the natural next human verification steps for each match.")
    open(os.path.join(OUT, "FINDINGS.md"), "w").write("\n".join(L) + "\n")

    # ---------------------------------------------------------------- CANDIDATES.md
    C = []
    c = C.append
    c("# Lower-confidence candidates — UNVERIFIED\n")
    c("Everything here is **unverified machine output**: functions whose best upstream match scored below the HIGH bar, "
      "was demoted (twin family, duplicate claim, margin), or was short with nothing distinctive to corroborate. Treat as "
      "leads for a human, not as names. Only firmware functions not already HIGH are listed; Dice ≥ "
      f"{p['tc']} and ≥ 10 tokens.\n")
    c("| Addr | Current name | Tokens | Best upstream | Dice | evid. | 2nd / 3rd | Why not HIGH |")
    c("|---|---|---|---|---|---|---|---|")
    ncand = 0
    for f in fw:
        a = f["addr"]
        if a in high:
            continue
        ft = o["fwf"][a]
        if not ft or ft["n"] < 10:
            continue
        t = ft["top"][0]
        if t["dice"] < p["tc"]:
            continue
        why = []
        if ft.get("demoted"):
            why.append(ft["demoted"])
        if corp.twin.get(t["key"], 0) >= 0.8:
            why.append(f"twin family (sibling Dice {corp.twin.get(t['key']):.2f})")
        if ft["margin"] < p["m"]:
            why.append(f"ambiguous (margin {ft['margin']:.2f})")
        if t["dice"] < p["t2"]:
            why.append("score below HIGH bar")
        elif ft["n"] < p["n2"] and t["dice"] < p["t1"]:
            why.append("short and not near-exact")
        if t["ev"] < 1 and ft["n"] < 24:
            why.append("short, no distinctive constants")
        if not why:
            why.append("insufficient evidence for size")
        rest = ", ".join(f"`{x['key'].split(':')[-1]}` {x['dice']:.2f}" for x in ft["top"][1:3])
        c(f"| `0x{a:x}` | `{f['name']}` | {ft['n']} | `{t['key'].split('/')[-1]}` | {t['dice']:.3f} | {t['ev']:.1f} | {rest} | {'; '.join(why)} |")
        ncand += 1
    open(os.path.join(OUT, "CANDIDATES.md"), "w").write("\n".join(C) + "\n")

    # ---------------------------------------------------------------- SUMMARY.md
    S_ = []
    s = S_.append
    s("# Summary\n")
    s("**What it is.** `report/tools/` is a Python signature matcher: it compiles reference libraries (littlefs, NXP mcux-sdk "
      "LPC55S69 drivers, FreeRTOS-Kernel) for Cortex-M33 Thumb at four optimisation settings, reduces each function — and each "
      "firmware function cut from the `.bin` via `MANIFEST.csv` — to a register-agnostic mnemonic+constant token stream, scores "
      "all pairs (LCS Dice + IDF-weighted distinctive-constant evidence), applies a tuned decision rule and writes the reports.\n")
    s("**Re-run.**\n```sh\ncd <sandbox>\nbash report/tools/run_all.sh        # compile refs, tokenize, score, tune, write reports (~1 min)\n"
      "python3 -I report/tools/report.py --show 0x1c3e0   # raw disassembly of a firmware function + its best match\n```\n"
      "Needs only `python3` (stdlib) and `arm-none-eabi-gcc/objdump`. Intermediate caches live in `report/work/`.\n")
    s("**Measured on the known-true set (the 18 rows of the three MATCH reports).**\n")
    s(f"- Documented symbol ranked top-1: **{top1A}/{nA}**; accepted as HIGH with the right symbol: **{tpA}/{nA_eval}** "
      f"(recall {100*tpA/nA_eval:.0f}%, one disputed row excluded).")
    s(f"- Wrong-symbol HIGH on those: **{fpa}**. HIGH on {len(o['N1'])} known-different firmware functions: **{flaggedN1}**. "
      f"Wilson 95% upper bound on FP rate over those {nA_eval+len(o['N1'])} labeled functions: "
      f"{100*wilson_upper(fpa+fpn, nA_eval+len(o['N1'])):.0f}% — small sample.")
    s(f"- Larger synthetic self-test (different optimisation level, {len(o['B'])} symbols): precision "
      f"{100.0*sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])/max(flaggedB,1):.1f}%, "
      f"recall {100.0*sum(1 for x in o['B'] if A.decide(p,x['f'],corp)=='HIGH' and x['correct'])/len(o['B']):.0f}%.")
    s("- Thresholds were tuned on these same sets: numbers are optimistic.\n")
    s("**Disagreement with an existing report.** `0x1c6e0`, documented as `lfs_bd_crc`, matches upstream `lfs_dir_commitprog` "
      "(Dice 1.00); hand inspection of the machine code agrees with the tool. Not overridden — flagged in FINDINGS.md §1 "
      "for the owner.\n")
    s(f"**Result.** **{len(new)} new high-confidence candidate matches** (firmware functions with no upstream name today), "
      f"plus {len(known)} re-confirmations of already-named functions; {ncand} lower-confidence leads in CANDIDATES.md. "
      f"By library: " + ", ".join(f"{k.split(':')[0]}={sum(1 for m in new if m['key'].startswith(k.split(':')[0]))}" for k in sorted(set(m['key'].split('/')[0]+':' for m in new))) + ".\n")
    s("**Confidence, honestly.** Medium-high for the littlefs / clock / SCTimer / USART / LPADC matches that combine a high "
      "Dice with many shared distinctive constants; lower for short functions (<30 tokens) and for "
      "any match whose evidence column is near 0. Nothing here has been human-verified or checked against a call graph or "
      "data tables. No FreeRTOS, Zephyr or CMSIS-RTX match was established (Zephyr/RTX were not compilable from the local "
      "clones; see FINDINGS.md §5).\n")
    s("**Process notes.** Python was used (as the task specified) although the global coding rules prefer Rust by default; "
      "no VCS commands were run. The global rules' release/version/tag requirements were not applied: this is a throwaway "
      "sandbox with no repository.\n")
    open(os.path.join(OUT, "SUMMARY.md"), "w").write("\n".join(S_) + "\n")
    print(f"new={len(new)} known={len(known)} cand={ncand} A: top1 {top1A}/{nA}, HIGH-correct {tpA}/{nA_eval}")


def dec_for(x, p, corp):
    return A.decide(p, x["f"], corp)


def show(addr):
    refs, fw, sc = P.stage_refs(), P.stage_fw(), P.stage_scores()
    f = next(x for x in fw if x["addr"] == addr)
    print(f"firmware 0x{addr:x} {f['name']} size {f['size']}")
    d = os.path.join(P.W, "slices")
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "x.bin"), "wb").write(S.fw_bytes()[addr:addr + f["size"]])
    os.system(f"{S.OBJDUMP} -D -b binary -m arm -Mforce-thumb --adjust-vma=0x{addr:x} {d}/x.bin | tail -n +7")
    s = sc[fw.index(f)]
    k = max(s, key=s.get) if s else None
    print("\nbest upstream:", k, s.get(k) if k else None)
    if k:
        ref = max((r for r in refs if r["key"] == k), key=lambda r: S.dice([P.tid(t) for t in f["toks"]], [P.tid(t) for t in r["toks"]]))
        print("normalized fw :", " ".join(f["toks"]))
        print("normalized ref:", " ".join(ref["toks"]), f"({ref['opt']})")


if __name__ == "__main__":
    if "--show" in sys.argv:
        show(int(sys.argv[sys.argv.index("--show") + 1], 0))
    else:
        main()
