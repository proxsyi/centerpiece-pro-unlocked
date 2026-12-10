"""Round 2 driver: tokenise new reference units, score every firmware function against v1+v2 refs with the v1 scorer, and
apply the v1-tuned HIGH rule UNCHANGED. Caches in report/work2. Requires report/work (v1 caches) to exist."""
import os, sys, re, pickle, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import refbuild2 as B2
sys.path.insert(0, B2.V1)
import pipeline as P, analyze as A, sigmatch as S

W2 = B2.WORK
os.makedirs(W2, exist_ok=True)


def stage_refs2(rebuild=False):
    pk = os.path.join(W2, "refs2.pkl")
    if os.path.exists(pk) and not rebuild:
        return pickle.load(open(pk, "rb"))
    objs, log = B2.build_all()
    refs = []
    for lib, label, opt, obj in objs:
        for name, f in S.disasm_object(obj).items():
            toks = S.tokenize(f["insns"], f["data"], S.ref_lit(f["data"]))
            if toks:
                base = re.sub(r"(\.(constprop|isra|part|cold|lto_priv)(\.\d+)?)+$", "", name)
                refs.append(dict(lib=lib, src=label, opt=opt, name=base, variant=name, key=f"{lib}/{label}:{base}", toks=toks,
                                 ninsn=len(f["insns"])))
    pickle.dump(refs, open(pk, "wb"))
    return refs


def stage_scores2(refs, fw, tag, rebuild=False):
    pk = os.path.join(W2, f"scores_{tag}.pkl")
    if os.path.exists(pk) and not rebuild:
        return pickle.load(open(pk, "rb"))
    refv = P.refvariants(refs)
    res = P.score_all([[P.tid(t) for t in f["toks"]] for f in fw], refv, minub=0.45)
    pickle.dump(res, open(pk, "wb"))
    return res


def evaluate(refs, fw, sc, params):
    """-> corp, (A,B,C,N1,fwf), decision dict addr->'HIGH'/'CAND'/None."""
    corp = A.Corpus(refs, fw)
    refv = P.refvariants(refs)
    sets = A.build_eval_sets(corp, fw, sc, refv)
    fwf = sets[4]
    dec = {a: A.decide(params, f, corp) for a, f in fwf.items()}
    return corp, sets, dec


def fp_report(sets, params, corp):
    Aset, Bset, Cset, N1, _ = sets
    fp_c = sum(1 for x in Bset if A.decide(params, x["f"], corp) == "HIGH" and not x["correct"])
    fp_n = sum(1 for x in N1 if A.decide(params, x["f"], corp) == "HIGH")
    fp_a = sum(1 for x in Aset if A.decide(params, x["f"], corp) == "HIGH" and not x["correct"] and x["addr"] not in A.DISPUTED)
    tp_a = sum(1 for x in Aset if A.decide(params, x["f"], corp) == "HIGH" and x["correct"])
    tp_b = sum(1 for x in Bset if A.decide(params, x["f"], corp) == "HIGH" and x["correct"])
    hb = sum(1 for x in Bset if A.decide(params, x["f"], corp) == "HIGH")
    return dict(fp_xopt=fp_c, fp_known_diff=fp_n, fp_labeled=fp_a, tp_real=tp_a, n_real=len(Aset), tp_xopt=tp_b, n_xopt=len(Bset), high_xopt=hb)


def main(rebuild=False):
    refs1 = P.stage_refs()
    fw = P.stage_fw()
    refs2 = stage_refs2(rebuild)
    params = pickle.load(open(os.path.join(P.W, "analysis.pkl"), "rb"))["best"][0]
    out = dict(params=params)
    for tag, refs in (("v1", refs1), ("v1v2", refs1 + refs2)):
        sc = stage_scores2(refs, fw, tag, rebuild) if tag != "v1" else P.stage_scores()
        corp, sets, dec = evaluate(refs, fw, sc, params)
        out[tag] = dict(dec=dec, fp=fp_report(sets, params, corp), fwf=sets[4], sc=sc, nref=len({r["key"] for r in refs}))
        out[tag]["twin"] = dict(corp.twin)
        out[tag]["alias"] = {k: sorted(v) for k, v in corp.alias.items()}
        print(tag, out[tag]["nref"], "ref symbols", out[tag]["fp"], "HIGH", sum(1 for v in dec.values() if v == "HIGH"),
              "CAND", sum(1 for v in dec.values() if v == "CAND"), flush=True)
    pickle.dump(out, open(os.path.join(W2, "result.pkl"), "wb"))
    return out


if __name__ == "__main__":
    main(rebuild="--rebuild" in sys.argv)
