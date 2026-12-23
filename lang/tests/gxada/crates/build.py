# Builds the Alire crates' projects with gxAda (gx) and GCC's GNAT 16.1 (g16), through GPRbuild: build.py gx|g16 [crate ...]
import os,re,subprocess,sys,time,json,glob
from concurrent.futures import ThreadPoolExecutor
R='D:/claudelocal/gxada'; C=R+'/crates'; W=sys.argv[1]; ONLY=sys.argv[2:]
top={c:glob.glob(f'{C}/{c}/*/')[0].replace('\\','/').rstrip('/') for c in os.listdir(C) if c!='dl'}
DEPS={'unit_tests':['libkeccak','aunit'],'kat':['libkeccak'],'tests':['spark_unbound','aunit'],'demo':['yeison'],'json_tests':['json','aunit'],'json_tools':['json']}
def conf(d,name,ver='1.0.0'):
    os.makedirs(d+'/config',exist_ok=True); f=f'{d}/config/{name}_config.gpr'
    open(f,'w').write(''.join(f'with "{q}.gpr";\n' for q in DEPS.get(name,()))+f'''abstract project {name.title()}_Config is
   Crate_Version := "{ver}"; Crate_Name := "{name}";
   Alire_Host_OS := "windows"; Alire_Host_Arch := "x86_64"; Alire_Host_Distro := "distro_unknown";
   Ada_Compiler_Switches := ("-O2", "-gnatW8", "-gnat{2012 if name.startswith(chr(106)+"son") else 2022}");
   type Build_Profile_Kind is ("release", "validation", "development");
   Build_Profile : Build_Profile_Kind := "release";
end {name.title()}_Config;
''')
for c,d,n in (('json','/json','json'),('json','/tests','json_tests'),('json','/tools','json_tools'),('libkeccak','','libkeccak'),('libkeccak','/tests/kat','kat'),('libkeccak','/tests/unit_tests','unit_tests'),
  ('pragmarc','','pragmarc'),('spark_unbound','','spark_unbound'),('spark_unbound','/tests','tests'),('yeison','','yeison'),('yeison','/demo','demo')): conf(top[c]+d,n)
x=top['xmlada']
if True:
    s=open(x+'/xmlada_shared.gpr.in').read()
    for k,v in (('@BUILD_TYPE@','distrib'),('@SO_EXT@','.dll'),('@DEFAULT_LIBRARY_TYPE@','static'),('@HAS_SHARED@','no'),('@GNAT_BUILDS_SHARED@','no'),('@PACKAGE_VERSION@','26.0.0'),('@target@','x86_64-w64-mingw32'),('@TARGET@','x86_64-w64-mingw32')): s=s.replace(k,v)
    print('left in xmlada_shared:',set(re.findall(r'@\w+@',s))); open(x+'/xmlada_shared.gpr','w').write(s)
J={'aunit':['lib/gnat/aunit.gpr','examples/calculator/harness.gpr','examples/simple_test/harness.gpr'],
 'hac':['hac.gpr','test/hac_test.gpr'],'zipada':['zipada.gpr','zipada_test.gpr'],'gid':['gid.gpr'],'apdf':['pdf_out_project_tree.gpr'],'excel_writer':['excel_out.gpr'],
 'mathpaqs':['mathpaqs_project_tree.gpr','mathpaqs_test.gpr'],'ini_files':['ini_files.gpr'],'ada_toml':['ada_toml.gpr'],'json':['json/json.gpr','tests/json_tests.gpr','tools/json_tools.gpr'],
 'sparknacl':['tests/testall.gpr'],'libkeccak':['tests/kat/kat.gpr','tests/unit_tests/unit_tests.gpr'],'blake2s':['blake2s.gpr','b2ssum.gpr'],
 'vss_text':['gnat/vss_text.gpr','gnat/tests/vss_text_tests.gpr','gnat/tests/vss_stream_tests.gpr'],'xmlada':['schema/xmlada_schema.gpr','dom/xmlada_dom.gpr','tests/dom/dom_test.gpr','tests/sax/sax_test.gpr','tests/schema/schema_test.gpr','tests/base64/base64_test.gpr','tests/dom/conformance/conformance.gpr'],
 'spark_unbound':['tests/tests.gpr'],'pragmarc':['pragmarc.gpr'],'yeison':['demo/demo.gpr'],
 'json_x':['+json_x/json/json.gpr','+json_x/tests/json_tests.gpr','+json_x/tools/json_tools.gpr']}
J['ada_toml']+=['+toml/tomlrun.gpr', '+api_clone/api_clone.gpr', '+api_compare/api_compare.gpr', '+api_iterate_on_table/api_iterate_on_table.gpr', '+api_merge/api_merge.gpr', '+api_unset/api_unset.gpr']
J['ada_toml']+=['+api_locations/api_locations.gpr']
J['blake2s']+=['+b2s/b2stest.gpr']
X=['-XSPARKNACL_COMPILE_CHECKS=disabled','-XSPARKNACL_STYLE_CHECKS=disabled','-XTESTS_RUNTIME_CHECKS=enabled','-XSPARK_UNBOUND_RUNTIME_CHECKS=enabled']
PP=[top['aunit']+'/lib/gnat',top['gid'],top['apdf'],top['json']+'/json',top['libkeccak'],top['spark_unbound'],top['yeison'],top['ada_toml'],*[f'{x}/{k}' for k in ('unicode','input_sources','sax','dom','schema')],top['vss_text']+'/gnat']
T=R+'/build/crates-tool/'; OUT=f'{R}/build/cr-{W}'
P=[R+'/sdk/libexec/bin' if W=='gx' else R+'/gnat/bin',R+'/gprbuild/bin','C:/Windows/System32','C:/Windows']
env=dict(os.environ,PATH=';'.join(P).replace('/','\\'),GPR_PROJECT_PATH=';'.join(PP))
def one(c):
    t=time.time(); out=[]
    for g in J[c]:
        a=[R+'/gprbuild/bin/gprbuild.exe','-q','-p','-k','-j4','-P',(T+g[1:] if g[0]=='+' else f'{top[c]}/{g}'),f'--relocate-build-tree={OUT}/{c}',f'--root-dir={R}',*(['--config='+R+'/build/gpr/gx.cgpr'] if W=='gx' else []),*X]
        if W=='g16': a+=['-largs','-Wl,--stack=0x2000000']
        try: p=subprocess.run(a,cwd=top.get(c,R),env=dict(env,GPR_PROJECT_PATH=T+'json_x/json;'+env['GPR_PROJECT_PATH']) if c=='json_x' else env,capture_output=True,timeout=500); rc,o=p.returncode,(p.stdout+p.stderr).decode('latin-1')
        except subprocess.TimeoutExpired: rc,o='timeout',''
        out.append((g,rc,o))
    return c,out,time.time()-t
res={}; os.makedirs(OUT,exist_ok=True)
with ThreadPoolExecutor(3) as ex:
    for c,o,t in ex.map(one,[c for c in J if not ONLY or c in ONLY]):
        res[c]=o; print(f"{c}: {t:.0f} s "+' '.join(f"{g}:{'ok' if rc==0 else rc}" for g,rc,_ in o),flush=True)
        for g,rc,t in o:
            if rc: print('   ','\n    '.join([l[:230] for l in t.replace('\r','').splitlines() if re.search('error|failed|undefined|raised|BUG',l)][:8]))
R2=f'{OUT}-{ONLY[0] if ONLY else "all"}.json'; old=json.load(open(R2)) if os.path.exists(R2) else {}; old.update(res); json.dump(old,open(R2,'w'))
