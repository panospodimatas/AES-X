import re, collections
A = 'D:/claudelocal/gxada/src/gnat-llvm/llvm-interface/lib/gnat-llvm/x86_64-w64-windows-gnu/rts-native/adainclude/'
names = sorted({x.strip() for l in ('libgnat', 'libgnarl') for x in open(A + l + '.lst') if x.strip()})
c = collections.Counter(); odd = []
for n in names:
    try: t = re.sub(r'[\s\-*/]+', ' ', open(A + n, encoding='latin-1').read(8000))
    except OSError: c['absent'] += 1; continue
    if re.search(r'Runtime Library Exception|special exception', t, re.I): c['GPL with the runtime exception'] += 1
    elif re.search(r'Ada Reference Manual|Ada standard|copied and used', t, re.I): c['Reference Manual text'] += 1
    elif 'General Public License' in t: c['GPL, no exception seen'] += 1; odd.append(n)
    else: c['no notice seen'] += 1; odd.append(n)
print(len(names), dict(c)); print(odd[:40])
