# wintypes.inc, winconst.inc, winfunc.inc
import os
import pickle,re,json
G=pickle.load(open('gen.pkl','rb')); C=pickle.load(open('const.pkl','rb')); F=json.load(open('fpc.json'))
R=os.environ['WU_ROOT']+'/lang/rtl/'
H="{ %s\n  Made by lang\\tools\\winunit\\winunit.py from mingw-w64's headers (public domain, ZPL): not by hand. }\n\n"
w=lambda n,s:open(R+n,'w',encoding='utf-8',newline='').write(s)
for a,b in (('TSmallPoint','POINTS'),('PSmallPoint','^POINTS')):
    if a.lower() not in G['defd']: G['out'].append('  %s = %s;'%(a,b))
w('wintypes.inc',H%"Windows' types"+'type\n'+'\n'.join(G['out'])+'\n')
body={}
for l in open('win.mac'):
    m=re.match(r'#define (\w+)\s+(.*)$',l)
    if m: body[m.group(1).lower()]=m.group(2)
o=[];odd=[]
defd=G['defd']
def num(n,v,u):
    b=body.get(n.lower(),'')
    if v>=0 and re.search(r'0[xX]',b) and v>9: return '$%X'%v
    if v==-2**63: return 'Int64($8000000000000000)'
    return str(v)
names=set()
for n,k,v in C['V']:
    if n.lower() in defd or n.lower() in names: continue
    names.add(n.lower())
    if k in '15':
        v=int(v); v=v%2**64 if k=='5' else v; t=num(n,v,k=='5')
    elif k=='2': t=v if '.' in v or 'e' in v else v+'.0'
    elif k in '34':
        if re.match(r'^-?\d+$',v) and not body.get(n.lower(),'').strip().startswith(('"','L"','TEXT')) and 'TEXT' not in body.get(n.lower(),''): t=('PAnsiChar(%s)' if k=='3' else 'PWideChar(%s)')%v
        else: t="'"+''.join(ch if 32<=ord(ch)<127 and ch!="'" else "''" if ch=="'" else "'#%d'"%ord(ch) for ch in v)+"'"
    elif k=='7': t='HWND(%s)'%(int(v))
    elif k=='8': t='HKEY($%X)'%(int(v)%2**64)
    elif k=='9': t='HANDLE(%s)'%int(v)
    elif re.match(r'^\(\((\w+)\) ?-?\d+\)$',body.get(n.lower(),'')) and re.match(r'^\(\((\w+)\)',body[n.lower()]).group(1).lower() in defd: t='%s(%s)'%(re.match(r'^\(\((\w+)\)',body[n.lower()]).group(1),v)
    elif n.startswith('TVI_'): t='HTREEITEM(%s)'%v
    elif n.startswith('DPI_AWARENESS_CONTEXT_'): t='HANDLE(%s)'%v
    else: 
        odd.append((n,v,body.get(n.lower()))); continue
    o.append('  %s = %s;'%(n,t))
hand={**G['BM'],**{'GWL_WNDPROC':-4,'GWL_HINSTANCE':-6,'GWL_HWNDPARENT':-8,'GWL_USERDATA':-21,'GCL_MENUNAME':-8,'GCL_HBRBACKGROUND':-10,'GCL_HCURSOR':-12,'GCL_HICON':-14,'GCL_HMODULE':-16,'GCL_WNDPROC':-24,'GCL_HICONSM':-34,'DWL_MSGRESULT':0,'DWL_DLGPROC':8,'DWL_USER':16,'WM_CTLCOLOR':25,'CS_KEYCVTWINDOW':4,'CS_NOKEYCVT':256,'LR_LOADREALSIZE':128,'IMAGE_DIRECTORY_ENTRY_COPYRIGHT':7,'_MOUSE_EVENT':2,'cMOUSE_EVENT':2},**{'VK_%d'%i:48+i for i in range(10)},**{'VK_%c'%c:c for c in range(65,91)}}
for n,v in hand.items():
    if n.lower() not in names: names.add(n.lower()); o.append('  %s = %d;'%(n,v))
o.sort(key=str.lower)
OC=list(o)
w('winconst.inc',H%"Windows' constants"+'const\n'+'\n'.join(o)+'\n')
fs=G['funcs']; fs.sort(key=lambda f:f[0].lower()); fl=[]
cnt={}
for f in fs: cnt[f[0].lower()]=cnt.get(f[0].lower(),0)+1
# a program's resources are gxpascal's own tables first, then the .exe's (nprt's npres.c)
RES={'FindResource':'np_res_find','FindResourceA':'np_res_find','LoadResource':'np_res_load','LockResource':'np_res_lock','SizeofResource':'np_res_size'}
for pn,cn,lib,sig in fs:
    if pn.lower() in names: odd.append(('func',pn)); continue
    if pn in RES: fl.append("%s; cdecl; external name '%s';"%(sig,RES[pn])); continue
    fl.append("%s; stdcall;%s external '%s' name '%s';"%(sig,' overload;' if cnt[pn.lower()]>1 else '',lib,cn))
w('winfunc.inc',H%"Windows' functions: without A or W the A ones, as Free Pascal's (strings are UTF-8 here: see windows.pas)"+'\n'.join(fl)+'\n')
print(len(G['out']),len(o),len(fl)); print(odd)

exec(open('msg.py').read())
