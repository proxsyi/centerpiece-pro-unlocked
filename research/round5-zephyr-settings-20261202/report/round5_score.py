import os,sys,re,pickle,collections,json
ROOT=os.path.dirname(__file__)
V1=os.path.join(ROOT,'tools_v1'); sys.path.insert(0,V1)
import pipeline as P, sigmatch as S, analyze as A
sys.path.insert(0,os.path.join(ROOT,'tools_v2'))
import refbuild2 as B
W=os.path.join(ROOT,'work5')
base_refs=P.stage_refs(); fw=P.stage_fw()
settings=[]
for row in json.load(open(os.path.join(W,'build_log.json'))):
    if not row['ok']: raise SystemExit('failed source build '+row['unit'])
    label=row['unit']; stem=label.replace('/','__')[:-2]
    obj=os.path.join(W,'objs',f"zephyr_settings__{stem}__{row['opt']}.o")
    for name,f in S.disasm_object(obj).items():
        toks=S.tokenize(f['insns'],f['data'],S.ref_lit(f['data']))
        if toks:
            sym=re.sub(r'(\.(constprop|isra|part|cold|lto_priv)(\.\d+)?)+$','',name)
            settings.append(dict(lib='zephyr_settings',src=label,opt=row['opt'],name=sym,variant=name,key=f"zephyr_settings/{label}:{sym}",toks=toks,ninsn=len(f['insns'])))
refs=base_refs+settings; refv=P.refvariants(refs)
P._init(refv)
sc=[P._score_one(([P.tid(t) for t in f['toks']],0.45)) for f in fw]
corp=A.Corpus(refs,fw)
params=pickle.load(open(os.path.join(P.W,'analysis.pkl'),'rb'))['best'][0]
rows=[]
for f,s in zip(fw,sc):
    if not (0x16000<=f['addr']<0x1a000): continue
    ft=A.features(corp,f['toks'],s)
    if ft and ft['top'][0]['key'].startswith('zephyr_settings/'):
        rows.append((f,ft,A.decide(params,ft,corp)))
rows.sort(key=lambda x:-x[1]['top'][0]['dice'])
out=[]
for f,ft,d in rows:
    t=ft['top'][0]
    out.append(dict(address=f['addr'],current=f['name'],size=f['size'],tokens=ft['n'],decision=d,ref=t['key'],dice=t['dice'],evidence=t['ev'],margin=ft['margin'],shared=t['shared'],next=ft['top'][1:3]))
json.dump(dict(params=params,nsettings=len(settings),rows=out),open(os.path.join(W,'round5_scores.json'),'w'),indent=2)
print('settings symbols',len({r['key'] for r in settings}),'variants',len(settings),'firmware with settings top1',len(rows))
for x in out:
 print(f"{x['address']:#08x} {x['current']} {x['decision']} {x['ref']} dice={x['dice']:.3f} ev={x['evidence']:.1f} margin={x['margin']:.2f} n={x['tokens']}")
