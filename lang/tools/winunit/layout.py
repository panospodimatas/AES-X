# a C and a Pascal program that print every record's size and its fields' places

import pickle
G=pickle.load(open('gen.pkl','rb'))
import re,json
c='#include "win.h"\n#include <stdio.h>\n#include <stddef.h>\nint main(void){\n'; p='program lay;\n{$MODE OBJFPC}\nuses Windows;\n'; body=[]
i=0
for n,flat in G['recs']:
    c+='printf("%s %%d\\n",(int)sizeof(%s));\n'%(n,'struct '+n if n in G['struct'] else n); body.append("  WriteLn('%s ', SizeOf(%s));"%(n,n))
    ok=[f for f in flat if f[0]]
    for a,b in ok:
        body.append("  WriteLn('%s.%s ', PtrUInt(@%s(nil^).%s));"%(n,b,n,b) if 0 else "  WriteLn('%s.%s ', PtrUInt(@P_%d(Z)^.%s) - PtrUInt(Z));"%(n,b,i,b))
        c+='printf("%s.%s %%d\\n",(int)offsetof(%s,%s));\n'%(n,b,'struct '+n if n in G['struct'] else n,a)
    i+=1
p+='var Buf: array[0..99999] of Byte; Z: Pointer = @Buf;\ntype\n'+''.join('  P_%d = ^%s;\n'%(k,n) for k,(n,f) in enumerate(G['recs']))
procs=[body[k:k+500] for k in range(0,len(body),500)]
for k,b in enumerate(procs): p+='procedure t%d;\nbegin\n%s\nend;\n'%(k,'\n'.join(b))
p+='begin\n'+''.join('  t%d;\n'%k for k in range(len(procs)))+'end.\n'
open('layc.c','w').write(c+'return 0;}\n'); open('lay.pas','w').write(p)
