# GNAT-LLVM's own sources to Unix line endings (GNAT's style check wants them)
import os, sys
root = sys.argv[1]
exts = ('.ads', '.adb', '.adc', '.gpr', '.control', '.c', '.cc', '.h', '.sh', '.rtl', '.sed', '.target', '.S')
n = {}
for d, dirs, files in os.walk(root):
    dirs[:] = [x for x in dirs if x != '.git']
    for f in files:
        if not (f.endswith(exts) or '-tmpl' in f or f in ('Makefile', 'move-if-change')):
            continue
        p = os.path.join(d, f)
        with open(p, 'rb') as h:
            b = h.read()
        if b'\r\n' in b and b'\0' not in b:
            with open(p, 'wb') as h:
                h.write(b.replace(b'\r\n', b'\n'))
            k = os.path.relpath(d, root)
            n[k] = n.get(k, 0) + 1
print(sum(n.values()), 'converted', dict(sorted(n.items(), key=lambda x: -x[1])[:8]))
