# Free Pascal's names of Windows' functions, types and constants, how it passes the parameters: which names
# this unit should have (names only: the declarations are made from the C headers)
import os
import re,json,glob
D=os.environ['WU_FPC']+'/rtl/win/wininc/'
fn={}; types=set(); consts=set()
for f in ('base','errors','defines','struct','messages','ascfun','unifun','ascdef','func','redef'):
    s=open(D+f+'.inc',encoding='latin-1').read()
    s=s.split('{$ifdef read_implementation}')[0] if f not in('base',) else s
    s=re.sub(r'\{\$?[^}]*\}|//[^\n]*|\(\*.*?\*\)','',s,flags=re.S)
    for m in re.finditer(r'\b(function|procedure)\s+(\w+)\s*(\(([^)]*)\))?\s*(:\s*(\w+))?\s*;',s,re.I):
        ps=[]
        for g in (m.group(4) or '').split(';'):
            g=g.strip()
            if not g: continue
            mode=''
            mm=re.match(r'(var|const|out|constref)\s+(.*)',g,re.I|re.S)
            if mm: mode=mm.group(1).lower(); g=mm.group(2)
            nm,_,ty=g.partition(':')
            for x in nm.split(','): ps.append((mode,ty.split('=')[0].strip()))
        rest=s[m.end():m.end()+160]
        ext=re.match(r"\s*(stdcall|cdecl|overload|\s|;)*external\s*'(\w+)[^']*'(\s*name\s*'(\w+)')?",rest,re.I)
        fn.setdefault(m.group(2).lower(),[]).append((m.group(2),f,ps,m.group(6),ext.group(4) or m.group(2) if ext else None, ext.group(2).lower() if ext else None))
    sec=None
    for l in s.split('\n'):
        w=re.match(r'\s*(type|const|var|function|procedure|implementation|interface)\b',l,re.I)
        if w: sec=w.group(1).lower(); l=l[w.end():]
        m=re.match(r'\s*(\w+)\s*(:[^=]+)?=',l)
        if m and sec=='type': types.add(m.group(1))
        if m and sec=='const': consts.add(m.group(1))
json.dump({'fn':fn,'types':sorted(types),'consts':sorted(consts)},open('fpc.json','w'))
print(len(fn),sum(1 for v in fn.values() if any(x[4] for x in v)),len(types),len(consts))
print([v[0][0] for v in fn.values() if not any(x[4] for x in v)])
