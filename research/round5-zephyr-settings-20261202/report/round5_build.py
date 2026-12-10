import os, sys, json
HERE=os.path.dirname(__file__)
sys.path.insert(0,os.path.join(HERE,'tools_v2'))
import refbuild2 as B
Z=B.Z
srcdir=os.path.join(Z,'subsys/settings/src')
files=['settings.c','settings_file.c','settings_line.c','settings_store.c','settings_init.c','settings_runtime.c']
incs=B.ZINC+[os.path.join(Z,'subsys/settings/include'),srcdir]
log=[]
for name in files:
 p=os.path.join(srcdir,name)
 if not os.path.exists(p): print('MISSING',p); continue
 u=dict(lib='zephyr_settings',label='subsys/settings/src/'+name,src=p,inc=incs,defs=[],flags=B.ZFLAGS)
 for opt in B.R.OPTS:
  out=os.path.join(B.ROOT,'report','work5','objs'); os.makedirs(out,exist_ok=True)
  B.compile_unit(u,opt,out,log)
os.makedirs(os.path.join(B.ROOT,'report','work5'),exist_ok=True)
json.dump(log,open(os.path.join(B.ROOT,'report','work5','build_log.json'),'w'),indent=2)
print(sum(x['ok'] for x in log),'/',len(log),'compiles ok')
for x in log:
 if not x['ok']: print('FAIL',x['unit'],x.get('err',''))
