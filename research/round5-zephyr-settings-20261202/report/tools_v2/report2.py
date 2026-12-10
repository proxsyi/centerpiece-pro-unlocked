"""Round-2 tables: new matches (FINDINGS body), RTOS-region statistics, per-library candidate table. Writes md fragments to report/work2."""
import os, sys, re, pickle, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import refbuild2 as B2
sys.path.insert(0, B2.V1)
import sigmatch as S
import report as R1  # v1 excerpt()/rows()

W2 = B2.WORK
REGION = (0x0a00, 0x16000)
RTOS = ("zephyr", "freertos-kernel", "threadx")
SRCDIR = {"zephyr": ("kernel/", "kernel/"), "arch_cortex_m/": "arch/arm/core/cortex_m/"}


def src_path(key):
    lib, rest = key.split("/", 1)
    label, name = rest.rsplit(":", 1)
    if lib == "zephyr":
        p = "refs/zephyr/" + (label if label.startswith("kernel/") else "arch/arm/core/cortex_m/" + label.split("/", 1)[1])
    elif lib == "threadx":
        p = "refs/threadx/" + ("ports/cortex_m33/gnu/src/" + label.split("/")[-1] if label.startswith("ports/") else "common/src/" + label.split("/", 1)[1])
    elif lib == "mcux-sdk":
        p = "refs/mcux-sdk/" + label
    else:
        return None, None
    full = os.path.join(S.ROOT, p)
    if not os.path.exists(full) or full.endswith(".S"):
        return p, None
    pat = re.compile(r"^[A-Za-z_][\w \t\*]*\b" + re.escape(name) + r"\s*\(")
    lines = open(full, errors="replace").read().splitlines()
    for i, ln in enumerate(lines):
        if pat.match(ln):
            for j in range(i, min(i + 40, len(lines))):
                c = re.sub(r"//.*|/\*.*?\*/", "", lines[j])
                if "{" in c and ";" not in c.split("{")[0]:
                    return p, i + 1
                if ";" in c:
                    break
    return p, None


def libof(key):
    return key.split("/", 1)[0]


def main():
    o = pickle.load(open(os.path.join(W2, "result.pkl"), "rb"))
    fw = pickle.load(open(os.path.join(S.ROOT, "report", "work", "fw.pkl"), "rb"))
    man = {a: n for a, n, s in S.load_manifest()}
    fwby = {f["addr"]: f for f in fw}
    d1, d2 = o["v1"]["dec"], o["v1v2"]["dec"]
    f1, f2 = o["v1"]["fwf"], o["v1v2"]["fwf"]
    alias = {k: set(v) for k, v in o["v1v2"]["alias"].items()}
    # one-to-one assignment (v1 rule): two firmware functions cannot both be the same upstream symbol
    claims = collections.defaultdict(list)
    for a, d in d2.items():
        if d == "HIGH":
            claims[f2[a]["top"][0]["key"]].append(a)
    dec, assigned = dict(d2), {}
    for k, addrs in claims.items():
        addrs.sort(key=lambda a: -f2[a]["top"][0]["dice"])
        group = [k] + sorted(alias.get(k, set()) - {k})
        for i, a in enumerate(addrs):
            if i < len(group):
                assigned[a] = group[i]
            else:
                dec[a] = "CAND"
    high_old = {a for a, d in d1.items() if d == "HIGH"}
    new, changed = [], []
    for a in sorted(a for a, d in dec.items() if d == "HIGH"):
        named = not man[a].startswith("FUN_")
        k2 = assigned.get(a, f2[a]["top"][0]["key"])
        if a in high_old:
            k1 = f1[a]["top"][0]["key"]
            if k1 != k2 and k2 not in alias.get(k1, ()):
                changed.append((a, k1, f1[a], k2, f2[a]))
        elif not named:
            new.append((a, k2))
    L = []
    w = L.append
    w(f"## New HIGH matches introduced by the Zephyr / ThreadX / extra-mcux references: {len(new)}\n")
    w("Rule and thresholds are round 1's, unchanged. Not human-verified unless marked in the manual-verification section.\n")
    w("| Address | Size | Upstream symbol | Source | Dice | Evidence | Margin |")
    w("|---|---|---|---|---|---|---|")
    ex = []
    for a, k in new:
        t = f2[a]["top"][0]
        sp, ln = src_path(k)
        src = f"`{sp}`" + (f":{ln}" if ln else "") if sp else ""
        w(f"| `0x{a:x}` | {fwby[a]['size']} | `{k.split(':')[-1]}` | {src} | {t['dice']:.2f} | {t['ev']:.0f} | {f2[a]['margin']:.2f} |")
        ex.append((a, k, t))
    w("")
    w("### Evidence excerpts\n")
    w("`=` identical token, `?` substitution, `<` firmware-only, `>` reference-only. Registers are not compared.\n")
    for a, k, t in ex:
        txt, n_anch = R1.excerpt(fwby[a]["toks"], t["ref"]["toks"])
        w(f"#### `0x{a:x}` -> `{k.split(':')[-1]}` (Dice {t['dice']:.2f}, {n_anch} constant anchors, ref opt {t['ref']['opt']})\n")
        w("```\n" + txt + "\n```\n")
    if changed:
        w("### Round-1 HIGH matches whose top-1 changes with the new references\n")
        for a, k1, ft1, k2, ft2 in changed:
            w(f"- `0x{a:x}`: round 1 `{k1}` (Dice {ft1['top'][0]['dice']:.2f}) -> now `{k2}` (Dice {ft2['top'][0]['dice']:.2f})")
        w("")
    open(os.path.join(W2, "new_matches.md"), "w").write("\n".join(L))

    # ---- region statistics (per library, best Dice over that library's symbols)
    sc = o["v1v2"]["sc"]
    libs = ["freertos-kernel", "zephyr", "threadx", "littlefs", "mcux-sdk"]
    inreg = [f for f in fw if REGION[0] <= f["addr"] < REGION[1] and len(f["toks"]) >= 10]
    outreg = [f for f in fw if not (REGION[0] <= f["addr"] < REGION[1]) and len(f["toks"]) >= 10]
    R = []
    w = R.append
    w(f"| Library | in-region fns >=0.55 | in-region mean best Dice | outside fns >=0.55 | outside mean best Dice |")
    w("|---|---|---|---|---|")

    def best(f, lib):
        s = sc[fw.index(f)] if False else None
    idx = {f["addr"]: i for i, f in enumerate(fw)}
    perlib = {}
    for f in fw:
        s = sc[idx[f["addr"]]]
        bl = {}
        for k, d in s.items():
            lb = libof(k)
            if d > bl.get(lb, (0, None))[0]:
                bl[lb] = (d, k)
        perlib[f["addr"]] = bl
    for lib in libs:
        def stat(fs):
            v = [perlib[f["addr"]].get(lib, (0, None))[0] for f in fs]
            return sum(1 for x in v if x >= 0.55), len(v), (sum(v) / len(v) if v else 0)
        a1, n1, m1 = stat(inreg)
        a2, n2, m2 = stat(outreg)
        w(f"| {lib} | {a1}/{n1} ({100*a1/n1:.0f}%) | {m1:.2f} | {a2}/{n2} ({100*a2/n2:.0f}%) | {m2:.2f} |")
    open(os.path.join(W2, "region_stats.md"), "w").write("\n".join(R))

    # ---- per-function candidate table for the region
    C = ["| Address | Size | Tokens | Decision | Best FreeRTOS | Best Zephyr | Best ThreadX | Overall top-1 (margin, evidence) |", "|---|---|---|---|---|---|---|---|"]
    for f in sorted(inreg, key=lambda f: f["addr"]):
        a = f["addr"]
        pl = perlib[a]

        def cell(lib):
            d, k = pl.get(lib, (0, None))
            return f"{k.split(':')[-1]} {d:.2f}" if k else "-"
        ft = f2[a]
        t = ft["top"][0] if ft else None
        top = f"`{t['key'].split('/')[0]}:{t['key'].split(':')[-1]}` ({ft['margin']:.2f}, {t['ev']:.0f})" if t else "-"
        nm = "" if man[a].startswith("FUN_") else f" ({man[a]})"
        C.append(f"| `0x{a:x}`{nm} | {f['size']} | {len(f['toks'])} | {dec[a] or '-'} | {cell('freertos-kernel')} | {cell('zephyr')} | {cell('threadx')} | {top} |")
    open(os.path.join(W2, "region_candidates.md"), "w").write("\n".join(C))
    pickle.dump(dict(new=new, changed=[(a, k1, k2) for a, k1, _, k2, _ in changed], dec=dec, perlib=perlib), open(os.path.join(W2, "report2.pkl"), "wb"))
    print(len(new), "new HIGH;", len(changed), "changed;", sum(1 for a in dec if dec[a] == "HIGH"), "HIGH total")


if __name__ == "__main__":
    main()
