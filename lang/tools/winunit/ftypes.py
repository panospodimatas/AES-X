# which kind of type each of Free Pascal's names is
import os
# what Free Pascal's types are: name -> kind (proc, record, enum, pointer, alias) and records' field names (for checks only)
import re,json
D=os.environ['WU_FPC']+'/rtl/win/wininc/'
T={}
for f in ('base','struct','redef','ascdef','messages'):
    s=open(D+f+'.inc',encoding='latin-1').read()
    s=re.sub(r'\{\$?[^}]*\}|//[^\n]*|\(\*.*?\*\)','',s,flags=re.S)
    for m in re.finditer(r'(?m)^\s*(\w+)\s*=\s*(packed\s+)?(\^?\s*[\w.]+)([^;]*;)',s):
        n,k=m.group(1),m.group(3).lower().replace(' ','')
        if k in('function','procedure'): T[n]=('proc',None)
        elif k=='record':
            e=m.end(3); d=1
            for w in re.finditer(r'\b(record|end)\b',s[e:],re.I):
                d+=1 if w.group(1).lower()=='record' else -1
                if d==0: break
            body=s[e:e+w.start()]
            fs=[x.strip() for g in re.findall(r'([\w ,\n]+?):',body) for x in g.split(',')]
            T[n]=('record',[x for x in fs if re.match(r'^\w+$',x) and not x.isdigit()])
        elif k.startswith('^'): T[n]=('ptr',k[1:])
        elif not re.match(r"^\d|^'",k): T[n]=('alias',k)
json.dump(T,open('ftypes.json','w'))
from collections import Counter
print(Counter(v[0] for v in T.values())); print([n for n,v in T.items() if v[0]=='proc'])
print(T.get('TInput'),T.get('_DCB'),T.get('TMsg'),T.get('tagINPUT'))
