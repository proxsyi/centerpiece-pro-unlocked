"""Scoring features, decision rule tuning, and result tables (consumed by report.py)."""
import os, sys, math, collections, pickle, itertools
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pipeline as P, evalset as E, sigmatch as S


# Labeled by a *-MATCH.md but the raw machine code disagrees with the label (see FINDINGS.md); excluded from FP tuning.
DISPUTED = {0x1c6e0}
TWIN = {}
CORP = None


def consts(toks):
    out = []
    for t in toks:
        if t.startswith("="):
            if t not in ("=ADDR", "=0x0", "=0x1", "=?"):
                out.append(t)
        elif t.startswith("#"):
            try:
                v = int(t[1:])
            except ValueError:
                continue
            if abs(v) >= 16 and v != 0xff:
                out.append(t)
    return out


class Corpus:
    def __init__(self, refs, fw):
        self.refs, self.fw = refs, fw
        self.bykey = collections.defaultdict(list)
        for r in refs:
            self.bykey[r["key"]].append(r)
        docs = [set(consts(v[0]["toks"])) for v in self.bykey.values()] + [set(consts(f["toks"])) for f in fw]
        self.N = len(docs)
        self.df = collections.Counter(t for d in docs for t in d)
        # alias groups: different keys with an identical token sequence in some variant
        sig = collections.defaultdict(set)
        for r in refs:
            sig[tuple(r["toks"])].add(r["key"])
        self.twin = {}  # key -> best Dice vs any other (non-alias) upstream symbol: how confusable is it
        self.alias = collections.defaultdict(set)
        for ks in sig.values():
            for k in ks:
                self.alias[k] |= ks

    def idf(self, t):
        return math.log(self.N / self.df.get(t, 1))

    def evidence(self, a, b):
        ca, cb = collections.Counter(consts(a)), collections.Counter(consts(b))
        shared = [(t, min(c, cb[t])) for t, c in ca.items() if t in cb]
        return sum(self.idf(t) * m for t, m in shared), shared

    def best_variant(self, key, toks):
        ids = [P.tid(t) for t in toks]
        return max(self.bykey[key], key=lambda r: S.dice(ids, [P.tid(x) for x in r["toks"]]))


def features(corp, toks, scores, exclude_key=None, topn=3):
    """scores: {refkey: dice}. -> dict(top list [(key,dice,ev)], margin, n)"""
    items = sorted(((k, d) for k, d in scores.items() if k != exclude_key), key=lambda x: -x[1])
    if not items:
        return None
    k1, d1 = items[0]
    group = corp.alias.get(k1, {k1})
    d2 = next((d for k, d in items[1:] if k not in group), 0.0)
    top = []
    for k, d in items[:topn]:
        bv = corp.best_variant(k, toks)
        ev, shared = corp.evidence(toks, bv["toks"])
        top.append(dict(key=k, dice=d, ev=ev, shared=shared, ref=bv))
    return dict(top=top, margin=d1 - d2, n=len(toks), alias=sorted(group - {k1}))


def decide(p, f, corp=None):
    """Two-tier rule. Returns 'HIGH' | 'CAND' | None. p = rule params."""
    if f is None:
        return None
    t = f["top"][0]
    d, ev, n, m = t["dice"], t["ev"], f["n"], f["margin"]
    twin = (corp.twin.get(t["key"], 0.0) if corp else TWIN.get(t["key"], 0.0)) >= 0.80
    need = p["mt"] if twin else p["m"]
    if twin and d < p["tt"]:
        return "CAND" if n >= 10 and d >= p["tc"] else None
    # very short bodies with no distinctive constant are not accepted as HIGH (nothing to corroborate the shape)
    if n >= p["n1"] and d >= p["t1"] and m >= need and (ev >= 1 or n >= 24):
        return "HIGH"
    if n >= p["n2"] and d >= p["t2"] and ev >= p["e2"] and m >= need:
        return "HIGH"
    if n >= 10 and d >= p["tc"]:
        return "CAND"
    return None


def build_eval_sets(corp, fw, sc, refv):
    pos = E.positives()
    man = S.load_manifest()
    neg = set(E.known_different(man, pos))
    fwf = {}
    for f, s in zip(fw, sc):
        ex = None
        fwf[f["addr"]] = features(corp, f["toks"], s)
    A = []  # real labeled positives
    for a, (name, md) in pos.items():
        f = next(x for x in fw if x["addr"] == a)
        ft = fwf[a]
        true = [k for k in corp.bykey if k.endswith(":" + name)]
        A.append(dict(addr=a, name=name, md=md, f=ft, n=len(f["toks"]), true=true,
                      correct=bool(ft and ft["top"][0]["key"] in true)))
    N1 = [dict(addr=a, name=next(x["name"] for x in fw if x["addr"] == a), f=fwf[a]) for a in neg]
    # B: cross-optimisation positives; C: ref-vs-ref different-symbol negatives
    B, C = [], []
    keys = sorted(corp.bykey)
    queries = []
    for k in keys:
        vs = {v["opt"]: v for v in corp.bykey[k]}
        q = vs.get("O2") or next(iter(vs.values()))
        if len(q["toks"]) >= 5:
            queries.append((k, q))
    res = P.score_all([[P.tid(t) for t in q["toks"]] for _, q in queries], refv, minub=0.4)
    for (k, q), s in zip(queries, res):
        others = {kk: d for kk, d in s.items() if kk != k}
        # exclude alias twins (identical code, legitimately same function)
        others = {kk: d for kk, d in others.items() if kk not in corp.alias.get(k, ())}
        C.append(dict(key=k, f=features(corp, q["toks"], others)))
        corp.twin[k] = max(others.values(), default=0.0)
        # B: best similarity of q to a *different-opt* variant of the same key
        ids = [P.tid(t) for t in q["toks"]]
        sims = [S.dice(ids, [P.tid(t) for t in v["toks"]]) for v in corp.bykey[k] if v["opt"] != q["opt"]]
        if sims:
            fk = features(corp, q["toks"], {**others, k: max(sims)})
            B.append(dict(key=k, f=fk, correct=bool(fk and fk["top"][0]["key"] == k)))
    return A, B, C, N1, fwf


def tune(A, B, C, N1):
    grid = dict(n1=[12, 16, 20], t1=[0.70, 0.75, 0.80, 0.85, 0.90], n2=[24, 30, 40], t2=[0.45, 0.50, 0.55],
                e2=[6, 8, 12, 16], m=[0.0, 0.03, 0.06, 0.10], mt=[0.10, 0.15, 0.25, 0.4], tt=[0.85, 0.95, 2.0])
    best = None
    rows = []
    for vals in itertools.product(*grid.values()):
        p = dict(zip(grid, vals), tc=0.55)
        fp_c = sum(1 for x in B if decide(p, x["f"], CORP) == "HIGH" and not x["correct"])
        fp_n = sum(1 for x in N1 if decide(p, x["f"], CORP) == "HIGH")
        # a flagged A item with the WRONG symbol is also a false positive
        fp_a = sum(1 for x in A if decide(p, x["f"], CORP) == "HIGH" and not x["correct"] and x["addr"] not in DISPUTED)
        tp_a = sum(1 for x in A if decide(p, x["f"], CORP) == "HIGH" and x["correct"])
        tp_b = sum(1 for x in B if decide(p, x["f"], CORP) == "HIGH" and x["correct"])
        rows.append((p, fp_c, fp_n, fp_a, tp_a, tp_b))
    # objective: no FP anywhere; among those maximise real recall, then synthetic recall; prefer stricter params
    ok = [r for r in rows if r[1] + r[2] + r[3] == 0]
    if ok:
        pool = ok
    else:  # no zero-FP setting exists: minimise FP, then maximise recall
        mn = min(r[1] + r[2] + r[3] for r in rows)
        pool = [r for r in rows if r[1] + r[2] + r[3] <= mn + 1]
    pool.sort(key=lambda r: (r[1] + r[2] + r[3], -r[4], -r[5], -r[0]["t1"], -r[0]["t2"]))
    return pool[0], len(ok), len(rows)


def run():
    global CORP
    refs, fw, sc = P.stage_refs(), P.stage_fw(), P.stage_scores()
    corp = CORP = Corpus(refs, fw)
    refv = P.refvariants(refs)
    A, B, C, N1, fwf = build_eval_sets(corp, fw, sc, refv)
    best, nok, ntot = tune(A, B, C, N1)
    out = dict(A=A, B=B, C=C, N1=N1, fwf=fwf, best=best, nok=nok, ntot=ntot)
    out["twin"] = corp.twin
    pickle.dump(out, open(os.path.join(P.W, "analysis.pkl"), "wb"))
    return corp, fw, out


if __name__ == "__main__":
    corp, fw, o = run()
    p, fpc, fpn, fpa, tpa, tpb = o["best"]
    print("params", p)
    print("FP cross-opt-wrong", fpc, "FP known-diff fw", fpn, "FP labeled-wrong", fpa, "TP real", tpa, "/", len(o["A"]), "TP xopt", tpb, "/", len(o["B"]))
    print("param combos with zero FP:", o["nok"], "of", o["ntot"])
    hi = [(f["addr"], f["name"]) for f in fw if decide(p, o["fwf"][f["addr"]], corp) == "HIGH"]
    print(len(hi), "HIGH on all fw;", sum(1 for f in fw if decide(p, o["fwf"][f["addr"]], corp) == "CAND"), "CAND")
