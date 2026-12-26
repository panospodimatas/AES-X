# the constants: their values from a C program that prints them
import os
import re,json,pickle,subprocess
G=pickle.load(open('gen.pkl','rb')); F=json.load(open('fpc.json'))
L=os.environ['WU_LLVM']+'/bin/clang.exe'
mac={}
for l in open('win.mac'):
    m=re.match(r'#define (\w+)\s+(.*)$',l)
    if m and m.group(2).strip(): mac[m.group(1)]=m.group(2).strip()
decls=pickle.load(open('win.pkl','rb')); enumc=set()
def walk(d):
    for e in d.get('inner',[]):
        if e['kind']=='EnumConstantDecl': enumc.add(e['name'])
for d in decls:
    if d['kind']=='EnumDecl': walk(d)
low={}
for n in list(mac)+list(enumc): low.setdefault(n.lower(),n)
want=[];miss=[]
pre=re.compile(r'^(WM|VK|SM|SW|SWP|WS|WS_EX|MB|HT|MF|TPM|DT|CS|GWL|GWLP|SPI|MOD|KEYEVENTF|MOUSEEVENTF|LLKHF|WH|HC|COLOR|IDC|IDI|LR|PM|QS|RDW|DWLP|ES|BS|SS|LBS|CBS|EM|BM|CB|LB|SB|EN|BN|CBN|LBN|STM|DM|SC|SIZE|CF|GMEM|LMEM|FILE|GENERIC|PAGE|MEM|KEY|REG|HKEY|ERROR|WAIT|STILL|CREATE|OPEN|TRUNCATE|FORMAT_MESSAGE|LANG|SUBLANG|STARTF|DRIVE|CTRL|ENABLE|FOREGROUND|BACKGROUND|TOKEN|SE|PROCESS|THREAD|LOAD_LIBRARY|CSIDL|SEE_MASK|OFN|CC|CF|NIM|NIF|NIIF|LVM|LVS|LVN|TVM|TVS|TVN|TCM|TCS|TCN|TBS|TBM|PBM|PBS|UDM|UDS|HDM|HDS|TTM|TTS|TTN|SBARS|CCM|CCS|NM|ICC|CLR|PS|HS|BLACK|WHITE|GRAY|LTGRAY|DKGRAY|NULL|HOLLOW|SYSTEM|DEFAULT|ANSI|OEM|FW|TA|BI|DIB|SRC|TRANSPARENT|OPAQUE|MM|STD|INVALID|INFINITE|MAX|S|E|DUPLICATE|SYNCHRONIZE|STANDARD|DELETE|READ|WRITE|ACCESS|TIME|LOCALE|CP|MWMO|MOVEFILE|LOCKFILE|COPY|VER|TH32CS|SHGFI|GA|GW|GCL|GCLP|ULW|AC|LWA|AW|FLASHW|MONITOR|MONITORINFOF|USER_DEFAULT|DPI)_\w+$')
names=set(F['consts'])|set(G['ENUMV'])|{'INFINITE','CSIDL_APPDATA'}
for n in low.values():
    if pre.match(n): names.add(n)
defd=G['defd']; fn={f[0].lower() for f in G['funcs']}
clash=[]
seen=set()
for n in sorted(names):
    l=n.lower()
    if l in seen: continue
    seen.add(l)
    c=low.get(l)
    if not c: miss.append(n); continue
    if l in defd or l in fn: clash.append(n); continue
    want.append((n,c))
def src(ws,out):
    s='#include "win.h"\n#include <stdio.h>\n#include <initguid.h>\n#define K(x) _Generic((x),char*:3,const char*:3,wchar_t*:4,const wchar_t*:4,float:2,double:2,long double:2,int:1,long:1,short:1,signed char:1,char:1,long long:1,unsigned:5,unsigned long:5,unsigned short:5,unsigned char:5,unsigned long long:5,HWND:7,HKEY:8,HANDLE:9,default:6)\n#define FL(x) _Generic((x),float:(x),double:(x),long double:(x),default:0.0)\n#pragma clang diagnostic ignored "-Weverything"\nstatic void p(const char*n,int k,long long v,double f){if(k==2)printf("%s\\t2\\t%.17g\\n",n,f);else if(k==3&&v>65535)printf("%s\\t3\\t%s\\n",n,(char*)v);else if(k==4&&v>65535)printf("%s\\t4\\t%ls\\n",n,(wchar_t*)v);else printf("%s\\t%d\\t%lld\\n",n,k,v);}\n'
    # one function per 400 names; one name a line
    line=s.count('\n'); lines={}
    for i in range(0,len(ws),400):
        s+='static void f%d(void){\n'%i; line+=1
        for n,c in ws[i:i+400]:
            s+='p("%s",K(%s),(long long)(%s),FL(%s));\n'%(n,c,c,c); line+=1; lines[line]=n
        s+='}\n'; line+=1
    s+='int main(){'+''.join('f%d();'%i for i in range(0,len(ws),400))+'}\n'
    open(out,'w').write(s); return lines
bad=set()
for t in range(6):
    ws=[w for w in want if w[0] not in bad]
    lines=src(ws,'c.c')
    r=subprocess.run([L,'--target=x86_64-w64-mingw32','-O0','-w','-ferror-limit=0','c.c','-o','c.exe'],capture_output=True,text=True,errors='replace')
    e={lines[int(x)] for x in re.findall(r'c\.c:(\d+):\d+: error',r.stderr) if int(x) in lines}
    e|={n for n,c in ws for u in re.findall(r'undefined symbol: (\w+)',r.stderr) if re.search(r'\b%s\b'%u,mac.get(c,''))}
    if r.returncode==0: break
    if not e: print(r.stderr[:800]); break
    bad|=e
rr=subprocess.run(['./c.exe'],capture_output=True)
assert rr.returncode==0,('the constants program failed',rr.returncode)
o=rr.stdout.decode('latin-1').split('\n')
V=[l.rstrip('\r').split('\t',2) for l in o if '\t' in l]
pickle.dump(dict(V=V,miss=miss,clash=clash,bad=sorted(bad)),open('const.pkl','wb'))
from collections import Counter
lost=sorted({w[0] for w in ws}-{v[0] for v in V}); assert not lost,lost[:20]
print(len(V),Counter(v[1] for v in V)); print('clash',clash); print('bad',len(bad),sorted(bad)[:150]); print('miss',len(miss),miss)
