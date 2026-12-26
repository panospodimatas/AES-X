import os
# C's macros of the common controls as functions, by the parameters Free Pascal gives them
import json,re
F=json.load(open('fpc.json'))['fn']; R=os.environ['WU_ROOT']+'/lang/rtl/'; mac={}
for l in open('win.mac'):
    m=re.match(r'#define (\w+)\(([^)]*)\)\s*(.*)$',l)
    if m: mac[m.group(1).lower()]=([x.strip() for x in m.group(2).split(',')],m.group(3))
def split(s):
    o=[''];d=0
    for ch in s:
        if ch=='(':d+=1
        if ch==')':d-=1
        if ch==',' and d==0:o.append('')
        else:o[-1]+=ch
    return [x.strip() for x in o]
def bare(e):
    while True:
        n=re.sub(r'^\((?:const )?[A-Za-z_]+(?: ?\*)*\)(?=.)','',e.strip()) if not re.match(r'^\(\w+\)$',e.strip()) else e.strip()
        if re.match(r'^\([^()]*\)$',n): n=n[1:-1].strip()
        if n==e: return e
        e=n
TY={'longint':'LongInt','dword':'DWORD','lptstr':'LPSTR','lpctstr':'LPCSTR','wint':'LongInt','lpvoid':'Pointer','rect':'TRect','point':'TPoint','lppoint':'PPoint'}
HAND={'propsheet_removepage':['HWND','LongInt','HPROPSHEETPAGE'],'listview_setimagelist':['HWND','HIMAGELIST','LongInt'],'propsheet_isdialogmessage':['HWND','PMSG']}
D=[];B=[];skip=[]
for k,v in F.items():
    if not re.match(r'(listview|treeview|tabctrl|header|propsheet|animate|commdlg)_',k): continue
    n,f,ps,ret,cn,lib=v[0]
    if cn: continue
    if k not in mac and k+'a' in mac: names,body=mac[k+'a']
    elif k in mac: names,body=mac[k]
    else: skip.append(n); continue
    ty=[TY.get(t.lower(),t) for m,t in ps]; ty=HAND.get(k,ty); byref=[bool(m) for m,t in ps]
    if len(ty)!=len(names): skip.append(n); continue
    pn=['Wnd']+['A'+re.sub(r'^_','',x)[:1].upper()+re.sub(r'^_','',x)[1:] for x in names[1:]]; sub=dict(zip(names,pn)); ref={a for a,r in zip(pn,byref) if r}
    ex=lambda e,w: (lambda x: '0' if x in('0','NULL') else 'MAKELPARAM(%s)'%', '.join(sub.get(bare(y),bare(y)) for y in split(x[x.index('(')+1:-1])) if x.startswith(('MAKELPARAM','MAKELONG')) else '%s(%s%s)'%(w,'@' if sub.get(x) in ref else '',sub.get(x,x)))(re.sub(r'^(\(\w+\))+(?=MAKE)','',e) if 'MAKEL' in e else bare(e))
    m=re.match(r'^(?:\([A-Za-z_]+\))?(SNDMSG|PostMessage)\((.*)\)$',body)
    if m:
        a=split(m.group(2))
        if len(a)!=4: skip.append(n); continue
        call='%s(Wnd, %s, %s, %s)'%({'SNDMSG':'SendMessage'}.get(m.group(1),m.group(1)),a[1],ex(a[2],'WPARAM'),ex(a[3],'LPARAM'))
        if m.group(1)=='PostMessage': call='Ord(%s)'%call
    elif re.match(r'^\w+_\w+\(',body) and body.split('(')[0].lower() in F:
        call='%s(%s)'%(body.split('(')[0],', '.join('nil' if x=='NULL' else sub.get(x,x) for x in split(body[body.index('(')+1:-1])))
    else: skip.append(n); continue
    if ret.upper() in('WINBOOL','BOOL'): call+=' <> 0'
    elif ret.lower()=='longint': call='LongInt(%s)'%call
    sig='function %s(%s): %s;'%(n,'; '.join(('var ' if r else '')+a+': '+t for a,t,r in zip(pn,ty,byref)),{'longint':'LongInt','winbool':'BOOL'}.get(ret.lower(),ret))
    D.append(sig); B.append(sig+'\nbegin\n  Result := %s;\nend;\n'%call)
H="{ %s\n  Made by lang\\tools\\winunit\\winunit.py from mingw-w64's headers (public domain, ZPL): not by hand. }\n\n"
open(R+'winmacro.inc','w',newline='').write(H%"The common controls' macros as functions: a message to the control"+'\n'.join(D)+'\n')
open(R+'winmacrb.inc','w',newline='').write(H%"The common controls' macros as functions: their bodies"+'\n'.join(B))
print(len(D),'macros; by hand:',skip)
