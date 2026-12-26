# Free Pascal's names of fields that C calls otherwise; both names where the field is the record's last
REN={}
for r in 'COMSTAT DDEACK DDEADVISE DDEDATA DDELN DDEPOKE DDEUP LDT_ENTRY'.split(): REN[r]={'flags':'flag0'}
REN.update({'CONVINFO':{'hwnd':'_hwnd'},'WINDOWPOS':{'hwnd':'_hwnd'},'FORMATRANGE':{'hdc':'_hdc'},'MENUGETOBJECTINFO':{'hmenu':'_hmenu'},'MENUBARINFO':{'hMenu':'_hmenu'},
 'NOTIFYICONDATAA':{'hWnd':'Wnd'},'NOTIFYICONDATAW':{'hWnd':'Wnd'},'IMAGE_DEBUG_DIRECTORY':{'_Type':'Type_'},
 'CPINFOEXA':{'UnicodeDefaultChar':'DefaultUnicode'},'CPINFOEXW':{'UnicodeDefaultChar':'DefaultUnicode'},
 'NEWTEXTMETRICEXA':{'ntmTm':'ntmentm','ntmFontSig':'ntmeFontSignature'},'NEWTEXTMETRICEXW':{'ntmTm':'ntmentm','ntmFontSig':'ntmeFontSignature'}})
BOTH={'MOUSEINPUT':('dwExtraInfo','ExtraInfo'),'KEYBDINPUT':('dwExtraInfo','ExtraInfo'),'IMAGE_DOS_HEADER':('e_lfanew','_lfanew')}
def norm(n): return re.sub(r'^(tag|_)+','',n).upper()
todo=set(REN)|set(BOTH)|{'SYSTEMTIME'}
for i,l in enumerate(out):
    m=re.match(r'  (\w+) = record\n',l)
    if not m: continue
    n=norm(m.group(1))
    if n in REN:
        for a,b in REN[n].items():
            l,k=re.subn(r'(?mi)^(\s+)%s: '%a,r'\g<1>%s: '%b,l); assert k==1,(n,a,k)
        ix=[j for j,r in enumerate(recs) if r[0]==m.group(1)]
        for j in ix:
            mp={a.lower():b for a,b in REN[n].items()}
            recs[j]=(recs[j][0],[(f[0],mp.get(f[1].lower(),f[1]))+tuple(f[2:]) for f in recs[j][1]])
    elif n in BOTH:
        a,b=BOTH[n]; l,k=re.subn(r'\n    %s: (\w+);\n  end;'%a,r'\n    case Integer of\n      0: (%s: \1);\n      1: (%s: \1);\n  end;'%(a,b),l); assert k==1,(n,l)
    elif n=='SYSTEMTIME':
        f=re.findall(r'    w(\w+): (\w+);',l); assert len(f)==8
        l='  %s = record\n    case Integer of\n      0: (%s);\n      1: (%s);\n  end;'%(m.group(1),'; '.join('w%s: %s'%x for x in f),'; '.join('%s: %s'%x for x in f).replace('Milliseconds','Millisecond'))
    else: continue
    todo.discard(n); out[i]=l
assert not todo,todo
