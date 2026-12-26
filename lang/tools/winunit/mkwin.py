# the types, records and functions, from C's declarations by Free Pascal's names
import re,json,pickle,subprocess,sys,os
A=os.environ['WU_ROOT']+'/'
decls=pickle.load(open('win.pkl','rb')); F=json.load(open('fpc.json')); FT=json.load(open('ftypes.json'))
FT_l={k.lower():(k,v) for k,v in FT.items()}
TD={};REC={};ENUM={};FN={};byid={}
for d in decls:
    k,n=d['kind'],d.get('name')
    if k=='TypedefDecl': TD[n]=d
    elif k=='RecordDecl':
        byid[d['id']]=d
        if d.get('completeDefinition') and n: REC[n]=d
    elif k=='EnumDecl':
        byid[d['id']]=d
        if n: ENUM[n]=d
    elif k=='FunctionDecl': FN.setdefault(n,d)
def owned(d):   # the record or enum a typedef names
    def f(o):
        if isinstance(o,dict):
            for k in('ownedTagDecl','decl'):
                x=o.get(k)
                if x and x.get('kind') in('RecordDecl','EnumDecl'): return x['id']
            for i in o.get('inner',[])[:1]:
                r=f(i)
                if r: return r
    return f(d)
BUILTIN={'int':'LongInt','signed int':'LongInt','unsigned int':'LongWord','unsigned':'LongWord','long':'LongInt','unsigned long':'LongWord','short':'SmallInt','unsigned short':'Word',
 'char':'AnsiChar','signed char':'ShortInt','unsigned char':'Byte','long long':'Int64','unsigned long long':'QWord','float':'Single','double':'Double','wchar_t':'WideChar','__int64':'Int64','_Bool':'Boolean','size_t':'SizeUInt','long double':'Double'}
FIXED={'BYTE':'Byte','WORD':'Word','DWORD':'DWORD','BOOLEAN':'Boolean','CHAR':'AnsiChar','WCHAR':'WideChar','HRESULT':'HRESULT','GUID':'TGUID','size_t':'SizeUInt','POINT':'TPoint','POINTL':'TPoint','_POINTL':'TPoint','RECT':'TRect','RECTL':'TRect','_RECTL':'TRect','SIZE':'TSize','SIZEL':'TSize','CRITICAL_SECTION':'TRTLCriticalSection','RTL_CRITICAL_SECTION':'TRTLCriticalSection','HANDLE':'HANDLE','BOOL':'BOOL','WINBOOL':'BOOL',
 'INT8':'ShortInt','INT16':'SmallInt','INT32':'LongInt','INT64':'Int64','UINT8':'Byte','UINT16':'Word','UINT32':'LongWord','UINT64':'QWord','PVOID':'Pointer','LPVOID':'Pointer','VOID':'Pointer','LPCVOID':'Pointer',
 'PBYTE':'PByte','PWORD':'PWord','PDWORD':'PDWORD','PINT64':'PInt64','HINSTANCE':'HINST','INPUT':'tagINPUT','TRACKMOUSEEVENT':'tagTRACKMOUSEEVENT','INITCOMMONCONTROLSEX':'tagINITCOMMONCONTROLSEX','PINPUT':'PInput','LPINPUT':'PInput','PBOOLEAN':'PBoolean','FARPROC':'FARPROC','NEARPROC':'FARPROC','PROC':'FARPROC','PSTR':'PAnsiChar','TCHAR':'AnsiChar','CCHAR':'AnsiChar','PCHAR':'PAnsiChar','PCH':'PAnsiChar','PWCHAR':'PWideChar','IID':'TGUID','CLSID':'TGUID','DOUBLE':'Double','LONGLONG':'Int64','ULONGLONG':'QWord','DWORDLONG':'QWord','DWORD64':'QWord','ULONG64':'QWord','LONG64':'Int64','INT':'LongInt','__int64':'Int64'}
PTR={'AnsiChar':'PAnsiChar','WideChar':'PWideChar','LongInt':'PLongInt','LongWord':'PLongWord','Byte':'PByte','Word':'PWord','DWORD':'PDWORD','SmallInt':'PSmallInt','ShortInt':'PShortInt','Int64':'PInt64','QWord':'PQWord','Single':'PSingle','Double':'PDouble',
 'Pointer':'PPointer','TGUID':'PGUID','TPoint':'PPoint','TRect':'PRect','TSize':'PSize','TRTLCriticalSection':'PRTLCriticalSection','PAnsiChar':'PPAnsiChar','PWideChar':'PPWideChar','Boolean':'PBoolean','SizeUInt':'PSizeUInt','HANDLE':'PHANDLE','BOOL':'PBOOL','TextRec':'P'}
SYS=set('tpoint ppoint trect prect tsize psize trtlcriticalsection prtlcriticalsection byte word dword longint longword integer cardinal smallint shortint int64 qword boolean char ansichar widechar single double pointer pbyte pword pdword pint64 pqword plongint plongword pinteger pcardinal psmallint pshortint psingle pdouble pboolean pansichar pwidechar ppansichar pguid tguid hresult ppointer psizeuint ppchar pchar sizeuint sizeint ptrint ptruint string text file int8 uint8 int16 uint16 int32 uint32 input output comp currency variant extended real real48 longbool wordbool bytebool punicodechar thandle uint64 pstring ptext pshortstring ansistring widestring unicodestring'.split())
KW=set('and array as asm begin case class const constructor destructor div do downto else end except exports file finalization finally for function goto if implementation in inherited initialization inline interface is label library mod nil not object of on operator or out packed procedure program property raise record repeat resourcestring set shl shr string then threadvar to try type unit until uses var while with xor'.split())
out=[]; defd={}; queue=[]; done=set(); busy=set(); recs=[]; probs=[]
def strip(q):
    q=re.sub(r'__attribute__\(\(.*?\)\)','',q)
    q=re.sub(r'\b(const|volatile|__unaligned|__restrict|restrict)\b','',q)
    return re.sub(r'\s+',' ',q).strip()
def define(pas,text):
    l=pas.lower()
    if l in defd: return
    defd[l]=pas; out.append('  %s = %s;'%(pas,text))
def canon(tag,kind):    # a record's Pascal name: its first typedef's, else the tag
    d=(REC if kind=='rec' else ENUM).get(tag)
    return d
tdof={}
for n,d in TD.items():
    q=strip(d['type']['qualType'])
    if '*' in q or '(' in q or '[' in q: continue
    i=owned(d)
    if i in byid and re.match(r'(struct|union|enum) ',q): tdof.setdefault(i,n)
# the complete definition of a forward-declared tag
def full(i):
    d=byid[i]
    if d.get('name') and d['kind']=='RecordDecl' and d['name'] in REC: return REC[d['name']]
    if d.get('name') and d['kind']=='EnumDecl' and d['name'] in ENUM: return ENUM[d['name']]
    return d
tagname={}
for i,n in list(tdof.items()):
    d=full(i)
    if d.get('name'): tagname.setdefault(d['name'],n)
def basename(b,byval):
    """a base type's Pascal name; by value it is defined before the user"""
    m=re.match(r'(struct|union|enum) (.*)',b)
    if m: b=m.group(2)
    if not m and b in FIXED: return FIXED[b]
    if not m and b in BUILTIN: return BUILTIN[b]
    if not m and b in TD: return typedef(b,byval)
    if b in ENUM or (m and m.group(1)=='enum'): return enum(b)
    if b in REC:
        n=tagname.get(b,b)
        if n in FIXED: return FIXED[n]
        return record(n,REC[b],byval)
    return None     # unknown or incomplete: Pointer to it
def mkptr(base,cname):
    if base is None: return 'Pointer'
    if base in PTR and PTR[base]!='P':
        p=PTR[base]
        if p in('PHANDLE','PBOOL'): define(p,'^'+base)
        if p=='PPWideChar': define(p,'^PWideChar')
        return p
    # an existing typedef P<name> of it
    b=base.lstrip('_'); n='P'+b
    if n.lower() in defd: return defd[n.lower()]
    if n in TD and '*' in TD[n]['type']['qualType'] and n not in FIXED:
        q=strip(TD[n]['type']['qualType']); bb=q[:-1].strip()
        if q.endswith('*') and '*' not in bb and '(' not in q and basename(bb,False)==base: 
            define(n,'^'+base); return n
    define(n,'^'+base); return n
def ctype(q,byval=True):
    q=strip(q)
    if '(' in q and 'anonymous' not in q: return 'Pointer'
    stars=q.count('*'); b=q.replace('*','').strip()
    if b=='void': 
        return 'Pointer' if stars<=1 else 'PPointer'
    base=basename(b,byval and stars==0)
    if stars and base is None: return 'Pointer' if stars==1 else 'PPointer'
    if base is None: probs.append('type '+q); return 'Pointer'
    for _ in range(stars): base=mkptr(base,b)
    return base
def pname(n,used,i):
    n=n or 'p%d'%(i+1)
    if n.lower() in KW: n='_'+n
    while n.lower() in used: n+='_'
    used.add(n.lower()); return n
def procsplit(q):
    q=strip(q); m=re.match(r'(.*?)\s*\(\s*\*?\s*\)\s*\((.*)\)\s*$',q)
    if not m: return None
    ps=[]; d=0; c=''
    for ch in m.group(2):
        if ch==',' and d==0: ps.append(c.strip()); c=''
        else: d+= ch=='('; d-= ch==')'; c+=ch
    if c.strip(): ps.append(c.strip())
    return m.group(1).strip(),[p for p in ps if p!='void']
def proctype(q):
    s=procsplit(q)
    if not s or '...' in s[1]: return 'Pointer'
    ps='; '.join('p%d: %s'%(i+1,ctype(p)) for i,p in enumerate(s[1])); ps='(%s)'%ps if ps else ''
    return ('procedure%s; stdcall'%ps) if s[0]=='void' else 'function%s: %s; stdcall'%(ps,ctype(s[0]))
def typedef(n,byval=True):
    if n in FIXED: return FIXED[n]
    l=n.lower()
    if l in defd and (n in done): return defd[l]
    if n in busy: return n
    d=TD[n]; q=strip(d['type']['qualType'])
    if l in SYS:
        r=ctype(q,byval); return r
    m=re.match(r'struct (\w+__) \*$',q)
    if m or n in('HGDIOBJ',): define(n,'HANDLE'); done.add(n); return n
    if '(' in q and 'unnamed' not in q and 'anonymous' not in q:
        f=FT_l.get(l)
        busy.add(n)
        if f and f[1][0]=='proc' or n in('WNDPROC','DLGPROC','HOOKPROC','TIMERPROC'): t=proctype(q)
        else: t='FARPROC'
        busy.discard(n); define(n,t); done.add(n); return n
    if '*' in q:
        b=q.replace('*','').strip(); st=q.count('*')
        if b=='void': define(n,'Pointer' if st==1 else 'PPointer'); done.add(n); return n
        base=basename(b,False)
        for _ in range(st-1): base=mkptr(base,b) if base else None
        done.add(n)
        if base is None: define(n,'Pointer')
        elif PTR.get(base) in('PAnsiChar','PWideChar'): define(n,PTR[base])
        elif base in PTR and PTR[base].lower() in SYS and PTR[base].lower()!=l: define(n,PTR[base])
        else: define(n,'^'+base)
        return n
    i=owned(d)
    if i in byid and re.match(r'(struct|union|enum) ',q):
        fd=full(i)
        if fd['kind']=='EnumDecl':
            enumvals(fd); define(n,'LongInt'); done.add(n); return n
        if not fd.get('completeDefinition'): return None
        c=tagname.get(fd.get('name'),tdof.get(i,n)) if fd.get('name') else tdof.get(i,n)
        if c==n:
            r=record(n,fd,byval); return r
        r=basename(c,byval) if c not in FIXED else FIXED[c]
        if r and r.lower()!=l: define(n,r)
        done.add(n); return n
    m=re.match(r'(.*?)((\[\d+\])+)$',q)
    if m:
        t=arr(m.group(1),m.group(2)); define(n,t); done.add(n); return n
    r=basename(q,byval)
    if r is None: return None
    if r.lower()!=l: define(n,r)
    done.add(n); return n
def arr(b,dims):
    ds=[int(x) for x in re.findall(r'\d+',dims)]
    t=ctype(b)
    for x in reversed(ds): t='array[0..%d] of %s'%(max(x,1)-1,t)
    return t
ENUMV={}
def enumvals(d):
    for e in d.get('inner',[]):
        if e['kind']=='EnumConstantDecl': ENUMV[e['name']]=1
def enum(tag):
    d=ENUM.get(tag); n=tagname.get(tag,tag)
    if d: enumvals(d)
    if n not in done: done.add(n); define(n,'LongInt')
    return n
def record(n,d,byval):
    if n in done: return defd.get(n.lower(),n)
    if n in busy: return n
    if not byval:
        queue.append((n,d)); return n
    busy.add(n)
    size=[0]
    lines,flat=members(d,2,n)
    busy.discard(n); done.add(n)
    if n.lower() in defd: probs.append('record name twice '+n); return n
    pk=PACK.get(n)
    if pk: out.append('  {$PACKRECORDS %d}'%pk)
    define(n,'record\n'+'\n'.join(lines)+'\n  end')
    if pk: out.append('  {$PACKRECORDS C}')
    recs.append((n,flat)); return n
PACK=json.load(open('pack.json')) if os.path.exists('pack.json') else {}
def kids(d):
    """fields in order: ('f',name,type,bits) or ('a',decl) for an anonymous struct or union"""
    r=[]; pend={}
    inner=d.get('inner',[])
    for i,x in enumerate(inner):
        if x['kind']=='RecordDecl' and x.get('completeDefinition'): pend[x['id']]=x; last=x
        elif x['kind']=='FieldDecl':
            q=x['type']['qualType']
            if x.get('isImplicit') or not x.get('name'):
                if '(unnamed' in q or '(anonymous' in q: r.append(('a',last))
                elif x.get('isBitfield'): r.append(('f',None,q,bits(x)))
            elif ('(unnamed' in q or '(anonymous' in q): r.append(('n',x['name'],last,q))
            else: r.append(('f',x['name'],q,bits(x) if x.get('isBitfield') else None))
    return r
def bits(x):
    v=x['inner'][0]; return int(v.get('value',0))
def ftype(q):
    m=re.match(r'(.*?)\s*((\[\d*\])+)$',strip(q))
    if m and '(' not in m.group(1): return arr(m.group(1),m.group(2).replace('[]','[1]'))
    return ctype(q)
def members(d,ind,path,used=None,tail=None):
    pad='  '*ind; lines=[]; flat=[]; used=used if used is not None else set()
    ks=kids(d); 
    if tail: ks=ks+tail
    if d.get('tagUsed')=='union':
        return union(ks,ind,path,used,[])
    i=0; nb=0
    while i<len(ks):
        k=ks[i]
        if k[0]=='f' and k[3] is not None:
            t=ctype(k[2]); w={'Byte':8,'Word':16,'SmallInt':16,'Boolean':8,'AnsiChar':8}.get(k[2] in TD and strip(TD[k[2]]['type']['qualType']) and t,32)
            if strip(k[2]) in('unsigned short','USHORT','WORD','short'): w=16
            if strip(k[2]) in('BYTE','unsigned char','UCHAR'): w=8
            if strip(k[2]) in('ULONGLONG','DWORD64','ULONG64','unsigned long long','__int64','DWORDLONG'): w=64
            tot=0
            while i<len(ks) and ks[i][0]=='f' and ks[i][3] is not None and ks[i][2]==k[2] and tot+ks[i][3]<=w: tot+=ks[i][3]; i+=1
            nb+=1; nm='flags' if nb==1 else 'flags%d'%nb
            nm=pname(nm,used,0)
            lines.append('%s%s: %s;'%(pad,nm,{8:'Byte',16:'Word',32:'LongWord',64:'QWord'}[w])); continue
        if k[0]=='f':
            nm=pname(k[1],used,i); lines.append('%s%s: %s;'%(pad,nm,ftype(k[2]))); flat.append((k[1],nm)); i+=1; continue
        if k[0]=='n':
            nm=pname(k[1],used,i); l,fl=members(k[2],ind+1,path)
            m=re.search(r'\)\s*((\[\d+\])+)$',k[3])
            pre='record'
            if m: pre=''.join('array[0..%d] of '%(int(x)-1) for x in re.findall(r'\d+',m.group(1)))+'record'
            lines.append('%s%s: %s'%(pad,nm,pre)); lines+=l; lines.append(pad+'end;')
            if not m: flat+=[(k[1],nm)]+[(k[1]+'.'+a,nm+'.'+b) for a,b in fl]
            i+=1; continue
        a=k[1]
        if a.get('tagUsed')=='struct':
            ks=ks[:i]+kids(a)+ks[i+1:]; continue
        l,fl=union(kids(a),ind,path,used,ks[i+1:]); lines+=l; flat+=fl; break
    return lines,flat
def alts(k):
    return kids(k[1]) if k[0]=='a' and k[1].get('tagUsed')=='struct' else [k]
def union(ks,ind,path,used,rest):
    pad='  '*ind; lines=[pad+'case Integer of']; flat=[]
    big=0
    if rest and len(ks)>1:
        big=BIG.get((path,tuple(x[1] if x[0]!='a' else '?' for x in ks)),None)
        if big is None:
            big=max(range(len(ks)),key=lambda j:weight(alts(ks[j])))
    for j,k in sorted(enumerate(ks),key=lambda x:(x[0]!=big,x[0])):
        d={'tagUsed':'struct','inner':[]}
        l,fl=members(d,ind+2,path,used,alts(k)+(rest if j==big else []))
        if not l: continue
        lines.append('%s  %d: ('%(pad,j)); lines+=l; lines.append(pad+'  );'); flat+=fl
    return lines,flat
BIG={}
def weight(ks):
    s=0
    for k in ks:
        if k[0]=='f':
            q=strip(k[2]); m=re.search(r'\[(\d+)\]',q); n=int(m.group(1)) if m else 1; b=re.sub(r'\[.*','',q).strip()
            r=TD[b]['type'].get('desugaredQualType',TD[b]['type']['qualType']) if b in TD else b
            for _ in range(6):
                if r in TD: r=TD[r]['type'].get('desugaredQualType',TD[r]['type']['qualType'])
            z=8 if '*' in r or 'long long' in r or 'double' in r else 2 if 'short' in r or 'wchar' in r else 1 if 'char' in r else 4
            m=re.match(r'(struct|union) (\w+)',r)
            if m and m.group(2) in REC: z=weight(kids(REC[m.group(2)]))
            s=(s+min(z,8)-1)//min(z,8)*min(z,8)+z*n
        elif k[0]=='a':
            kk=kids(k[1]); s+= weight(kk) if k[1].get('tagUsed')=='struct' else max([weight([x]) for x in kk] or [0])
        else: s+=weight(kids(k[2])) if k[2].get('tagUsed')=='struct' else max([weight([x]) for x in kids(k[2])] or [0])
    return s
def drain():
    while queue:
        n,d=queue.pop(0)
        record(n,d,True)
# basic names first
for a,b in [('POINT','TPoint'),('RECT','TRect'),('SIZE','TSize'),('LPPOINT','^TPoint'),('LPRECT','^TRect'),('LPSIZE','^TSize'),('BOOL','LongBool'),('WINBOOL','LongBool'),('HANDLE','THandle'),('FARPROC','Pointer'),('TFarProc','Pointer'),('LONG','LongInt'),('ULONG','LongWord'),('UINT','LongWord'),('USHORT','Word'),('SHORT','SmallInt'),('UCHAR','Byte'),('FLOAT','Single'),('WINT','LongInt'),('HINST','HANDLE'),
  ('PUINT','^UINT'),('PULONG','^ULONG'),('PLONG','^LONG'),('LPDWORD','PDWORD'),('LPHANDLE','^HANDLE'),('PHANDLE','^HANDLE'),('PBOOL','^BOOL'),('LPBOOL','^BOOL'),('PWINBOOL','^BOOL'),('PUSHORT','^USHORT'),('PSHORT','^SHORT'),('PUCHAR','^UCHAR'),('PFLOAT','^FLOAT'),('LPBYTE','PByte'),('LPWORD','PWord'),('LPLONG','^LONG'),('LPINT','PLongInt'),('PINT','PLongInt')]:
    define(a,b); 
    if a in TD: done.add(a)
FIXED['BOOL']=FIXED['WINBOOL']='BOOL'
record('tagINPUT',REC['tagINPUT'],True); define('PInput','^tagINPUT'); define('LPINPUT','^tagINPUT'); define('TInput','tagINPUT')
record('tagTRACKMOUSEEVENT',REC['tagTRACKMOUSEEVENT'],True); define('TTrackMouseEvent','tagTRACKMOUSEEVENT')
record('tagINITCOMMONCONTROLSEX',REC['tagINITCOMMONCONTROLSEX'],True); define('TInitCommonControlsEx','tagINITCOMMONCONTROLSEX'); define('PInitCommonControlsEx','^tagINITCOMMONCONTROLSEX')
# functions
funcs=[]; missing=[]
def fsig(cname):
    d=FN.get(cname)
    if not d: return None
    q=d['type']['qualType']; ret=strip(q[:q.index('(')])
    ps=[(x.get('name'),x['type']['qualType']) for x in d.get('inner',[]) if x['kind']=='ParmVarDecl']
    return ret,ps,d.get('variadic')
def deref(q):
    """T for a parameter of type T *"""
    q=strip(q)
    for _ in range(5):
        if q.endswith('*'): return q[:-1].strip()
        if q in TD: q=strip(TD[q]['type']['qualType'])
        else: break
    return None
MA={}
for l in open('win.mac'):
    m=re.match(r'#define (\w+) (\w+)\s*$',l)
    if m: MA[m.group(1)]=m.group(2)
    m=re.match(r'#define (\w+) __MINGW_NAME_(AW|UAW)\((\w+)\)',l)
    if m: MA[m.group(1)]=m.group(3)+('_A' if m.group(2)=='UAW' else 'A')
extra={}; xmode={}
for l in open('extra.txt'):
    l=l.split()
    if l and l[0][0]!='#':
        extra[l[0]]=l[1]
        if len(l)>2: xmode[l[0]]=[x.split(':') for x in l[2].split(',')]
want=[]
for l,es in F['fn'].items():
    for e in es:
        if e[4]: want.append((e[0],e[4],e[5],[m for m,t in e[2]],[t for m,t in e[2]]))
for n,lib in extra.items():
    want.append((n,n,lib,None,None))
    if n in xmode: want.append((n,n,lib,[x[0] for x in xmode[n]],[x[1] if len(x)>1 else 'x' for x in xmode[n]]))
    if n.endswith('W') and n[:-1]+'A' in extra: want.append((n[:-1],n[:-1]+'A',lib,None,None))
SKIP={'entercriticalsection','leavecriticalsection','tryentercriticalsection'}
SKIP|={'interlockedincrement','interlockeddecrement','interlockedexchange','interlockedexchangeadd','interlockedcompareexchange','getenvironmentstringsa','wnetsetconnection','wnetsetconnectiona','wnetsetconnectionw'}
define('TLargeInteger','Int64'); define('PLargeInteger','^TLargeInteger'); define('TULargeInteger','QWord'); define('PULargeInteger','^TULargeInteger')
# Free Pascal's own types where they are not C's; its const PChar is a PChar
USEF={'tlargeinteger':'TLargeInteger','plargeinteger':'PLargeInteger','tulargeinteger':'TULargeInteger','pulargeinteger':'PULargeInteger','tkeyboardstate':'TKeyboardState','pwohandlearray':'PWOHandleArray','iunknown':'IUnknown'}
CPTR=set('lpcstr lpstr pchar pansichar lpwstr lpcwstr pwidechar lpctstr lptstr'.split())
OV={('formatmessage',6):'Pointer',('enumfonts',3):'Pointer'}
twin={}
seen=set()
for pn,cn,lib,modes,tys in want:
    if any(t.lower() in('emptyrecord','lpemptyrecord') for t in tys or []): continue
    if pn.lower() in SKIP: continue
    s=fsig(cn)
    if s is None and fsig(cn+'A'): cn+='A'; s=fsig(cn)
    if s is None: missing.append(cn); continue
    ret,ps,var=s
    if var: missing.append(cn+' (varargs)'); continue
    used=set(); pp=[]; 
    if modes is None: modes=['']*len(ps); tys=['']*len(ps)
    if len(modes)!=len(ps): missing.append('%s params %d/%d'%(pn,len(modes),len(ps))); modes=['']*len(ps); tys=['']*len(ps)
    sig=[]
    for i,(nm,q) in enumerate(ps):
        nm=pname(nm,used,i); m=modes[i]; ft=tys[i].lower(); ov=OV.get((re.sub('[AW]$','',pn).lower(),i)) if ft!='lparam' else None
        if m=='const' and ft in CPTR: m=''
        if ov or ft in USEF:
            pp.append('%s%s: %s'%({'':'','const':'constref '}.get(m,m+' '),nm,ov or USEF[ft])); sig.append(('c' if m=='const' else 'v' if m else '')+ft); continue
        if m:
            b=deref(q)
            if b is None: m=''        # by value there too
            elif b=='void' or tys[i]=='':
                pp.append('%s %s'%('var' if m in('var','out') else 'const',nm)); sig.append(m[0]+'?'); continue
            else:
                pp.append('%s %s: %s'%({'const':'constref'}.get(m,m),nm,ctype(b))); sig.append('v' if m!='const' else 'c'); continue
        t=ctype(q)
        pp.append('%s: %s'%(nm,t)); sig.append('')
    key=(pn.lower(),cn,tuple(sig))
    if key in seen: continue
    seen.add(key)
    # the same parameters by var and by const: the const form takes both
    tk=(pn.lower(),tuple('r'+x[1:] if x[:1] in('c','v') else x for x in sig),tuple(p.split(':')[-1] for p in pp))
    if tk in twin:
        if 'c' in ''.join(x[:1] for x in sig): funcs[twin[tk]]=None
        else: continue
    twin[tk]=len(funcs)
    ps_='(%s)'%'; '.join(pp) if pp else ''
    r='' if ret=='void' else ': '+ctype(ret)
    funcs.append((pn,cn,lib,('procedure ' if ret=='void' else 'function ')+pn+ps_+r))
funcs=[f for f in funcs if f]
drain()
# Free Pascal's type names
norm=lambda s:s.replace('_','').lower()
cn={}
for n in list(TD)+list(REC)+list(ENUM)+[a for a,b in MA.items() if b in TD or b in REC]: cn.setdefault(norm(n),[]).append(n)
unres=[]
def cresolve(n):
    if n not in TD and n not in REC and n not in ENUM and n in MA: n=MA[n]
    if n in TD: return typedef(n)
    if n in REC or n in ENUM: return basename('struct '+n if n in REC else 'enum '+n,True)
alias=[]
for n in F['types']:
    l=n.lower()
    if l in defd or l in SYS: continue
    c=cn.get(norm(n)) or []
    # the same spelling first
    ex=[x for x in c if x.lower()==l]
    if ex:
        r=cresolve(ex[0]); 
        if r and r.lower()!=l and l not in defd: define(n,r)
        drain(); 
        if l in defd or r: continue
    alias.append(n)
CORR=json.load(open('corr.json')) if os.path.exists('corr.json') else {}
ec={e['name'].lower() for d in decls if d['kind']=='EnumDecl' for e in d.get('inner',[]) if e['kind']=='EnumConstantDecl'}
for n in alias:
    l=n.lower()
    if l in defd or l in ec: continue
    if n in CORR:
        if CORR[n]:
            b=CORR[n].lstrip('^')
            if b in TD: typedef(b)
            define(n,CORR[n])
        continue
    r=None
    for pre,p in (('t',0),('p',1),('lp',1),('pp',2),('',0)):
        if l.startswith(pre):
            c=cn.get(norm(n)[len(pre):]) or cn.get(norm(n)[len(pre):]+'a')
            if c:
                r=cresolve(sorted(c,key=lambda x:(x not in TD,len(x)))[0])
                if r:
                    for _ in range(p): r=mkptr(r,'')
                    break
    if r and r.lower()!=l:
        if l not in defd: define(n,r)
    elif l not in defd: unres.append(n)
drain()
for d_ in list(ENUM.values()): pass
BM={}
for tag,pre in (('_DCB','DCB'),('_COMSTAT','COMSTAT')):
    p=0
    for k in kids(REC[tag]):
        if k[0]=='f' and k[3] is not None:
            BM['bm_%s_%s'%(pre,k[1])]=((1<<k[3])-1)<<p; BM['bp_%s_%s'%(pre,k[1])]=p; p+=k[3]
exec(open('ren.py').read())
pickle.dump(dict(BM=BM,out=out,funcs=funcs,recs=recs,struct=[n for n,_ in recs if n not in TD],ENUMV=ENUMV,defd=defd,unres=unres,missing=missing,tag=[(n,tagname) for n in ()]),open('gen.pkl','wb'))
print('types',len(out),'records',len(recs),'functions',len(funcs)); print('problems',len(probs),probs[:20]); print('missing functions',len(missing),missing); print('unresolved types',len(unres),[u for u in unres if not u.upper().startswith('TWM')])
