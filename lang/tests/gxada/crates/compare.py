
import json,os,re
def rd(w): return {x['name']:x for p in ('rest','long') if os.path.exists(f'cr-run/{w}-{p}.json') for x in json.load(open(f'cr-run/{w}-{p}.json'))}
import os
a,b=rd('gx'),rd('g16')
def norm(s):
    s=re.sub(r'(?i)cr-run[\\/](gx|g16)-\w+','cr-run/X',s); s=re.sub(r'0x[0-9a-f]+','0x',s)
    s=re.sub(r'\d+\.\d+ *(sec|seconds)|\d+\.\d+E?[-+]?\d* seconds','T sec',s); return s
same=0; diff=[]
for n in a:
    x,y=a[n],b.get(n)
    if not y or x['st']!='ran' or y['st']!='ran': diff.append((n,'not built',x['st'],y and y['st'])); continue
    t=[]
    if x['rc']!=y['rc']: t.append(f"rc {x['rc']} / {y['rc']}")
    if x['ok']!=y['ok']: t.append(f"ok {x['ok']} / {y['ok']}")
    if norm(x['out'])!=norm(y['out']):
        k=[(p,q) for p,q in zip(norm(x['out']).split('\n'),norm(y['out']).split('\n')) if p!=q]; t.append('out '+(repr(k[0])[:230] if k else 'length')+f' ({len(k)} lines)')
    fx={k:v for k,v in x['files'].items()}; 
    if fx!=y['files']: t.append('files '+str([k for k in set(fx)|set(y['files']) if fx.get(k)!=y['files'].get(k)][:5]))
    if t: diff.append((n,*t))
    else: same+=1
ran=[x for x in a.values() if x['st']=='ran']
print('ran',len(ran),'checked right',sum(x['ok'] is True for x in ran),'checked wrong',[x['name'] for x in ran if x['ok'] is False],'identical to GNAT',same)
for d in diff:
    if d[1]!='not built': print(*d,sep='\n    ')
print('not built:',len([d for d in diff if d[1]=='not built']))
