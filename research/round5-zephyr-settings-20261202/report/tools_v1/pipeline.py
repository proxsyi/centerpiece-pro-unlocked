"""Stages: refs (compile+tokenize), fw (tokenize), score (all-pairs w/ prefilter). Results cached as pickles in report/work."""
import os, sys, glob, pickle, re, collections, multiprocessing as mp
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sigmatch as S, refbuild as R

W = R.WORK
VOCAB = {}


def tid(t):
    return VOCAB.setdefault(t, len(VOCAB))


def stage_refs(rebuild=False):
    pk = os.path.join(W, "refs.pkl")
    if os.path.exists(pk) and not rebuild:
        return pickle.load(open(pk, "rb"))
    objs, log = R.build_all()
    refs = []
    for lib, src, opt, obj in objs:
        for name, f in S.disasm_object(obj).items():
            toks = S.tokenize(f["insns"], f["data"], S.ref_lit(f["data"]))
            if toks:
                base = re.sub(r"(\.(constprop|isra|part|cold|lto_priv)(\.\d+)?)+$", "", name)
                refs.append(dict(lib=lib, src=src, opt=opt, name=base, variant=name, key=f"{lib}/{src}:{base}", toks=toks,
                                 ninsn=len(f["insns"])))
    pickle.dump(refs, open(pk, "wb"))
    return refs


def stage_fw(rebuild=False):
    pk = os.path.join(W, "fw.pkl")
    if os.path.exists(pk) and not rebuild:
        return pickle.load(open(pk, "rb"))
    man = S.load_manifest()
    starts = {a for a, _, _ in man}
    lit = S.fw_lit(starts)
    d = os.path.join(W, "slices")
    os.makedirs(d, exist_ok=True)
    fw = []
    for addr, name, size in man:
        f = S.disasm_fw_range(addr, size, d)
        toks = S.tokenize(f["insns"], f["data"], lit, starts)
        fw.append(dict(addr=addr, name=name, size=size, toks=toks, ninsn=len(f["insns"])))
    pickle.dump(fw, open(pk, "wb"))
    return fw


# ---- scoring -------------------------------------------------------------------------------
_REFV = None  # list of (key, ids, Counter, n)


def _init(refv):
    global _REFV
    _REFV = refv


def _score_one(args):
    ids, minub = args
    ca = collections.Counter(ids)
    la = len(ids)
    best = {}
    for key, rid, rc, lb in _REFV:
        if lb * 2.5 < la or la * 2.5 < lb:
            continue
        inter = 0
        for t, c in ca.items():
            o = rc.get(t)
            if o:
                inter += c if c < o else o
        if 2.0 * inter / (la + lb) < minub:
            continue
        d = S.dice(ids, rid)
        if d > best.get(key, 0):
            best[key] = d
    return best


def refvariants(refs):
    seen, out = set(), []
    for r in refs:
        ids = [tid(t) for t in r["toks"]]
        sig = (r["key"], tuple(ids))
        if sig in seen:
            continue
        seen.add(sig)
        out.append((r["key"], ids, collections.Counter(ids), len(ids)))
    return out


def score_all(queries, refv, minub=0.5, procs=None):
    """queries: list of id-lists. -> list of {refkey: best dice}"""
    with mp.Pool(procs or os.cpu_count(), initializer=_init, initargs=(refv,)) as p:
        return p.map(_score_one, [(q, minub) for q in queries], chunksize=8)


def stage_scores(rebuild=False):
    pk = os.path.join(W, "scores.pkl")
    if os.path.exists(pk) and not rebuild:
        return pickle.load(open(pk, "rb"))
    refs, fw = stage_refs(), stage_fw()
    refv = refvariants(refs)
    res = score_all([[tid(t) for t in f["toks"]] for f in fw], refv, minub=0.45)
    pickle.dump(res, open(pk, "wb"))
    return res


if __name__ == "__main__":
    refs = stage_refs(rebuild="--rebuild" in sys.argv)
    fw = stage_fw(rebuild="--rebuild" in sys.argv)
    print(len(refs), "ref fn variants;", len({r['key'] for r in refs}), "ref symbols;", len(fw), "fw fns")
    sc = stage_scores(rebuild="--rebuild" in sys.argv)
    print("scored")
