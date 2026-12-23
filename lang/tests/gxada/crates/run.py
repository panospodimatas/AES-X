# Runs the crates' tests built by build.py: run.py gx|g16   -> build/cr-run/<w>.json; compare.py then compares the two
import glob,hashlib,json,os,re,shutil,subprocess,sys,zipfile
from concurrent.futures import ThreadPoolExecutor
R='D:/claudelocal/gxada'; C=R+'/crates'; W=sys.argv[1]; PART=sys.argv[2]; OUT=f'{R}/build/cr-run/{W}-{PART}'
if os.path.isdir(OUT): shutil.rmtree(OUT)          # this script's own output
top={c:glob.glob(f'{C}/{c}/*/')[0].replace('\\','/').rstrip('/') for c in os.listdir(C) if c!='dl'}
E={}
for a,_,fs in os.walk(f'{R}/build/cr-{W}'):
    for f in fs:
        if f.endswith('.exe'): E[a.replace('\\','/').split(f'/cr-{W}/')[1].split('/')[0]+'/'+f[:-4]]=os.path.join(a,f)
ENV=dict(os.environ,PATH=r'C:\Windows\System32;C:\Windows')
J={}
def job(name,exe,args=(),files=(),tree=None,stdin=None,expect=None,check=None,tmo=60): J[name]=(exe,list(args),list(files),tree,stdin,expect,check,tmo)
T=lambda p:open(p,encoding='latin-1').read().replace('\r','')
job('aunit calculator','aunit/test_calculator'); job('aunit simple_test','aunit/test_math')
h=top['hac']; job('hac all_silent_tests','hac/hac',['-v2','all_silent_tests.adb'],tree=(h,'test'))
for k in sorted(E):
    c,n=k.split('/')
    if c=='hac' and n!='all_noisy_tests' and not n.startswith('hac') and os.path.exists(f'{h}/test/{n}.adb'): job('hac test '+n,k,tree=(h,'test'))
z=top['zipada']; D=sorted(glob.glob(z+'/test/test_data/*'))
def zipok(d,o):
    with zipfile.ZipFile(d+'/x.zip') as f: return f.testzip() is None and all(f.read(n)==open(os.path.join(z,'test/test_data',os.path.basename(n)),'rb').read() for n in f.namelist()) and len(f.namelist())==len(D)
for m in ('-er','-es','-ef','-edf','-ed3'): job('zipada'+m,'zipada/zipada',[m,'x.zip',*[os.path.basename(x) for x in D]],D,check=None if m in ('-er','-es') else zipok)
job('zipada ziptest','zipada/ziptest',['many_formats.zip'],[z+'/test/many_formats.zip']); job('unzipada -t','zipada/unzipada',['-t','many_formats.zip'],[z+'/test/many_formats.zip'])
for n in ('test_chunk','test_llhc','test_lz77','test_lz_scramble','test_non_zip','test_unz_streams','test_zip_entry_stream','test_zip_info_traverse','demo_zip','demo_unzip','demo_csv_into_zip'): job('zipada '+n,'zipada/'+n,(),D+[z+'/test/many_formats.zip'],tree=(z,''))
for p in ('lzma','bzip2','bwt'):
    for s in ('sample.xls','sample.pgm'): job(f'zipada {p}_enc {s}',f'zipada/{p}_enc',[s,'x.out'],D)
imgs=[top['gid']+'/test/gid.gif',top['apdf']+'/demos/ada_logo.jpg',z+'/test/test_data/sample.jpg',z+'/test/test_data/sample.ppm']+glob.glob(top['aunit']+'/doc/share/*.png')
for i in imgs:
    for t in ('to_bmp','to_png'): job(f'gid {t} {os.path.basename(i)}','gid/'+t,[os.path.basename(i)],[i])
for k in E:
    c,n=k.split('/')
    if c=='apdf': job('apdf '+n,k,tree=(top['apdf'],''))
for n in ('excel_out_demo','ew_test','spreadsheet_references_demo'): job('excel '+n,'excel_writer/'+n)
for k in E:
    c,n=k.split('/')
    if c=='mathpaqs' and n.startswith('test_'): job('mathpaqs '+n,k,tmo=100)
for n in ('test_config','rosetta_read_cfg','rosetta_updt_cfg'): job('ini_files '+n,'ini_files/'+n,(),[x for x in glob.glob(top['ini_files']+'/tests/*')+glob.glob(top['ini_files']+'/*.cfg')+glob.glob(top['ini_files']+'/*.ini') if os.path.isfile(x)])
job('sparknacl testall','sparknacl/testall',expect=T(top['sparknacl']+'/tests/expected_test_results'),tmo=100)
k=top['libkeccak']+'/tests/kat'
for i,l in enumerate(x for x in T(k+'/run-all-tests.sh').splitlines() if x.startswith('bin/kat')):
    a=l.split()[1:]; job(f'libkeccak kat {i} '+' '.join(a)[:60],'libkeccak/kat',[a[0],k+'/'+a[1]])
job('libkeccak unit_tests','libkeccak/unit_tests',tmo=100)
b=lambda d,o: hashlib.blake2s(open(d+'/sample.ppm','rb').read()).hexdigest() in o.lower()
job('blake2s b2ssum','blake2s/b2ssum',['sample.ppm'],[z+'/test/test_data/sample.ppm'],check=b); job('blake2s b2stest','blake2s/b2stest')
v=top['vss_text']
for l in T(v+'/Makefile').split('check_text:\n')[1].split('\n\n')[0].splitlines():
    a=l.split(); n=os.path.basename(a[0])
    if n=='test_string_performance' or any(x.startswith('data') for x in a): continue        # the Unicode data is not in the archive
    job('vss '+' '.join([n]+a[1:2]),'vss_text/'+n,[v+'/'+x if x.startswith('testsuite') else x for x in a[1:]])
x=top['xmlada']+'/tests'
for n,d,a in (('test_base64','base64',[]),('teststate','sax',[]),('test_date_time','schema',[]),('testnumbers','schema',[])):
    e=f'{x}/{d}/{n}.expected'; job('xmlada '+n,'xmlada/'+n,a,tree=(f'{x}/{d}',''),expect=T(e) if os.path.exists(e) else None)
job('spark_unbound tests','spark_unbound/tests',check=lambda d,o: 'Total Tests' in o and not re.search(r'(Failed Assertions|Unexpected Errors): *[1-9]',o))
a=top['ada_toml']+'/tests'
for y in glob.glob(a+'/**/test.yaml',recursive=True):
    d=os.path.dirname(y).replace('\\','/'); s=T(y); n=os.path.relpath(d,a).replace('\\','/')
    if 'run-program' in s: job('ada_toml '+n,'ada_toml/api_'+os.path.basename(d),(),[f for f in glob.glob(d+'/*') if os.path.isfile(f)],expect=T(d+'/test.out'))
    else:
        m=re.search(r"^error: *(.*)$",s,re.M); q=m and m[1].strip().strip("'\"").replace("''","'")
        job('ada_toml '+n,'ada_toml/tomlrun',['input.toml'],[d+'/input.toml'],check=(lambda D,o,q=q: o.startswith('error') and (q in ('true','True') or q in o)) if q else lambda D,o: o.startswith('ok'))
job('json test_bindings','json_x/test_bindings',(),glob.glob(top['json']+'/tests/*.txt'),check=lambda d,o: 'Total Tests' in o and not re.search(r'(Failed Assertions|Unexpected Errors): *[1-9]',o))
LONG=('mathpaqs test_beta','mathpaqs test_float_poly')
J={k:v if PART!='long' else (*v[:7],550) for k,v in J.items() if (k in LONG)==(PART=='long')}
def one(n):
    exe,args,files,tree,stdin,expect,check,tmo=J[n]; r={'name':n}
    if exe not in E: return r|{'st':'not built'}
    d=OUT+'/'+re.sub(r'[^\w.-]+','_',n); w=d
    if tree: shutil.copytree(tree[0],d,ignore=shutil.ignore_patterns('obj','lib','*.exe')); w=os.path.join(d,tree[1])
    else: os.makedirs(d)
    for f in files: shutil.copy(f,d)
    p=shutil.copy(E[exe],w)
    if tree and tree[1] and exe=='hac/hac': shutil.copy(E[exe],d)
    before={q:os.stat(q).st_mtime_ns for q in glob.glob(d+'/**',recursive=True)}
    try: q=subprocess.run([p,*args],cwd=w,env=ENV,input=b'\r\n'*400,capture_output=True,timeout=tmo); rc,o=q.returncode,(q.stdout+q.stderr).decode('latin-1').replace('\r','')
    except subprocess.TimeoutExpired as e: rc,o='timeout',(e.stdout or b'').decode('latin-1')
    new={os.path.relpath(q,d):hashlib.md5(open(q,'rb').read()).hexdigest() for q in glob.glob(d+'/**',recursive=True) if os.path.isfile(q) and before.get(q)!=os.stat(q).st_mtime_ns}
    ok=None
    try:
        if expect is not None: ok=o.split()==expect.split()
        elif check: ok=bool(check(d,o))
    except Exception as e: ok=False; o+='\n'+repr(e)
    return r|{'st':'ran','rc':rc,'ok':ok,'out':o,'files':new}
with ThreadPoolExecutor(8) as ex: res=list(ex.map(one,sorted(J,key=lambda n:-J[n][7])))
json.dump(res,open(f'{R}/build/cr-run/{W}-{PART}.json','w'))
nb=[r['name'] for r in res if r['st']!='ran']
print(W,len(res),'jobs; not built:',[n for n in nb if not n.startswith('vss')],len(nb),'\n wrong:',[(r['name'],r['rc']) for r in res if r['st']=='ran' and r['ok'] is False],'\n rc not 0, no check:',[(r['name'],r['rc']) for r in res if r['st']=='ran' and r['ok'] is None and r['rc']])
