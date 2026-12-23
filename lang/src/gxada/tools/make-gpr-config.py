# Makes GPRbuild's configuration file for gxAda on Windows, gx.cgpr, from gx0.cgpr (gprconfig's own, for GNAT_LLVM and CLANG-C)
import re
s=open('gx0.cgpr').read(); S='D:/claudelocal/gxada/sdk'
s=re.sub(r'for Archive_Builder  use \([^)]*\);',f'for Archive_Builder  use ("{S}/libexec/bin/llvm-ar.exe", "cr");',s)
s=re.sub(r'for Archive_Indexer  use \([^)]*\);',f'for Archive_Indexer  use ("{S}/libexec/bin/llvm-ar.exe", "s");',s)
i=s.index('package Linker is'); L=s[i:]; e=L.index('end Linker;')
B=re.sub(r'for Driver use [^;]*;',f'for Driver use "{S}/libexec/bin/clang.exe";',L[:e])
B+=f'''   for Required_Switches use Linker'Required_Switches & ("--target=x86_64-w64-windows-gnu", "--sysroot={S}/mingw", "-fuse-ld=lld", "-static", "-Wl,--stack,0x2000000");
   '''
s=s[:i]+B+L[e:]
i=s.index('package Compiler is')
s=s[:i]+s[i:].replace('end Compiler;',f'''   for Leading_Required_Switches ("C") use Compiler'Leading_Required_Switches ("C") & ("--target=x86_64-w64-windows-gnu", "--sysroot={S}/mingw");
   end Compiler;''',1)
open('gx.cgpr','w').write(s)
