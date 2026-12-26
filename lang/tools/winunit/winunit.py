# The Windows unit's include files (lang/rtl/win*.inc), made from mingw-w64's headers.
#
#   py winunit.py LLVM-MINGW-FOLDER FREE-PASCAL-SOURCES [WORK-FOLDER]
#
# Free Pascal's sources give the names a Pascal program expects and how it passes its parameters (var, const);
# the types, the records' fields and the constants' values are C's.  extra.txt: newer functions Free Pascal does
# not have (name, DLL, modes); corr.json: type names of Free Pascal that C spells otherwise; pack.json: records
# the headers pack.  With lang built (spike/out/lang) every record's layout is compared with C's at the end.
import os,sys,shutil,subprocess,tempfile
H=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.normpath(H+'/../../..').replace('\\','/')
llvm,fpc=sys.argv[1:3]; W=sys.argv[3] if len(sys.argv)>3 else tempfile.mkdtemp(prefix='winunit')
os.makedirs(W+'/gen',exist_ok=True)
for f in os.listdir(H): shutil.copy(os.path.join(H,f),W)
env=dict(os.environ,WU_ROOT=ROOT,WU_LLVM=llvm.replace('\\','/'),WU_FPC=fpc.replace('\\','/'),PYTHONUTF8='1')
clang=[llvm+'/bin/clang.exe','--target=x86_64-w64-mingw32']
def out(c,f):
    with open(os.path.join(W,f),'wb') as o: return subprocess.Popen(c,cwd=W,stdout=o,stderr=subprocess.DEVNULL)
ps=[out(clang+['-fsyntax-only','-Xclang','-ast-dump=json','win.h'],'win.json'),out(clang+['-E','-dM','win.h'],'win.mac')]
for p in ps: p.wait()
for s in 'fpcnames ftypes ast mkwin consts fin macros layout'.split():
    print('==',s); r=subprocess.run([sys.executable,s+'.py'],cwd=W,env=env,capture_output=True,text=True,errors='replace')
    print('\n'.join(l[:300] for l in (r.stdout+r.stderr).split('\n')[:6]))
    if r.returncode: print(r.stderr[-1500:]); sys.exit(1)
gx=ROOT+'/spike/out/lang'
if not os.path.exists(gx+'/bin/gxpascal.exe'): sys.exit(0)
def run(c): return subprocess.run(c,cwd=W,capture_output=True,text=True,errors='replace')
import glob
r=run(clang+['-w','layc.c','-o','layc.exe'])
if r.returncode==0: r=run([gx+'/bin/gxpascal.exe','-o','gen','-I',ROOT+'/lang/rtl','-D','WINDOWS','-D','MSWINDOWS','-D','CPU64','lay.pas'])
if r.returncode==0: r=run(clang+['-std=gnu11','-O1','-w','-I'+ROOT+'/lang/src','-Igen']+glob.glob(W+'/gen/*.c')+['-L'+gx+'/lib','-lnprt','-lgxrt','-lws2_32','-luser32','-lole32','-lshell32','-o','lay.exe'])
if r.returncode: print((r.stdout+r.stderr)[:1500]); sys.exit(1)
a,b=run([W+'/layc.exe']).stdout.split('\n'),run([W+'/lay.exe']).stdout.split('\n')
bad=[(x,y) for x,y in zip(a,b) if x!=y]
print('layouts:',len(a),'values,',len(bad)+abs(len(a)-len(b)),'differ',bad[:10]); sys.exit(1 if bad or len(a)!=len(b) else 0)
