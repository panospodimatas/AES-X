# System.Object_Reader (names and lines in tracebacks): programs of Windows on ARM64.   apply-objrea-arm64.py GNAT_SRC
import sys
p = sys.argv[1] + '/libgnat/s-objrea.adb'
s = open(p, encoding='latin-1', newline='').read()
for a, b in (('''      IMAGE_FILE_MACHINE_AMD64 : constant := 16#8664#;
''', '''      IMAGE_FILE_MACHINE_AMD64 : constant := 16#8664#;
      IMAGE_FILE_MACHINE_ARM64 : constant := 16#AA64#;
'''), ('''            when PECOFF_Ops.IMAGE_FILE_MACHINE_AMD64 =>
               Res.Arch := x86_64;
''', '''            when PECOFF_Ops.IMAGE_FILE_MACHINE_AMD64 =>
               Res.Arch := x86_64;
            when PECOFF_Ops.IMAGE_FILE_MACHINE_ARM64 =>
               Res.Arch := AARCH64;
''')):
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)
open(p, 'w', encoding='latin-1', newline='').write(s)
