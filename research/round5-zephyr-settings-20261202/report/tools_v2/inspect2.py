import sys, pickle, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import refbuild2 as B2
sys.path.insert(0, B2.V1)
import sigmatch as S
o = pickle.load(open(os.path.join(B2.WORK, "result.pkl"), "rb"))
man = {a: (n, s) for a, n, s in S.load_manifest()}
d1, d2 = o["v1"]["dec"], o["v1v2"]["dec"]
f2 = o["v1v2"]["fwf"]; f1 = o["v1"]["fwf"]
def top(f): 
    t = f["top"][0]; return f'{t["key"]} d={t["dice"]:.2f} ev={t["ev"]:.0f} m={f["margin"]:.2f}'
print("== changed decisions (v1 -> v1v2)")
for a in sorted(d2):
    if d1[a] != d2[a] or (d2[a]=="HIGH" and f1[a]["top"][0]["key"] != f2[a]["top"][0]["key"]):
        print(hex(a), man[a][0][:20], man[a][1], d1[a], "->", d2[a], "|", top(f1[a]) if f1[a] else None, "=>", top(f2[a]) if f2[a] else None)
