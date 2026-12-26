# clang's syntax tree of win.h (win.json): its functions, types, records and enums, pickled
import json,pickle,time
t=time.time(); out=[]; buf=None; n=0
keep={'FunctionDecl','TypedefDecl','RecordDecl','EnumDecl'}
with open('win.json',encoding='utf-8') as f:
    for l in f:
        if l.startswith('    {') and l[4]=='{': buf=[l]; 
        elif buf is not None:
            buf.append(l)
            if l.startswith('    }'):
                k=buf[2] if len(buf)>2 else ''
                s=''.join(buf).rstrip().rstrip(','); buf=None
                if any('"kind": "%s"'%x in k for x in keep): out.append(json.loads(s))
                n+=1
pickle.dump(out,open('win.pkl','wb')); print(n,len(out),time.time()-t)
