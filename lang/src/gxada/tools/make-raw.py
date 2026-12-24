# AESXCL.Raw from aesxcl.h, AESXCL.Raw.Code from axcode.h: the C API as it is, for the Ada packages over it.
#   py make-raw.py [-check]      (writes ..\aesxcl\aesxcl-raw.ads and aesxcl-raw-code.ads; -check: only compares)
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Functions keep their C names; constants are in Raw.Const, because AX_ACTION and ax_action are one name in Ada.
# A function taking text is there twice: with char_array, and with chars_ptr where NULL means something.
# What this script does not know stops it: a new C construct must not be skipped in silence.
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'aesxcl')
INC = os.path.join(HERE, '..', '..', '..', '..', 'aesxcl')
RESERVED = set('''abort abs abstract accept access aliased all and array at begin body case constant declare delay delta
digits do else elsif end entry exception exit for function generic goto if in interface is limited loop mod new not null
of or others out overriding package parallel pragma private procedure protected raise range record rem renames requeue
return reverse select separate some subtype synchronized tagged task terminate then type until use when while with xor'''.split())
SCALAR = {'int': 'int', 'unsigned': 'unsigned', 'short': 'short', 'long': 'long', 'double': 'double', 'size_t': 'size_t',
          'uint32_t': 'Interfaces.Unsigned_32', 'uint16_t': 'Interfaces.Unsigned_16', 'intptr_t': 'ptrdiff_t',
          'uintptr_t': 'size_t', 'long long': 'Interfaces.Integer_64', 'AxKind': 'int', 'AxNode': 'int'}
HANDLE = {'AxControl': 'AxControl', 'AxCanvas': 'AxCanvas'}


def die(s):
    sys.exit('make-raw: ' + s)


def ident(n):
    n = re.sub('_+', '_', n).strip('_')
    return n + '_C' if n.lower() in RESERVED else n


def ctype(t, ret=False):
    """A C type in Ada; 'TEXT' for a const char * parameter"""
    t = ' '.join(t.replace('*', ' * ').split())
    const = t.startswith('const ')
    if t in SCALAR:
        return SCALAR[t]
    if t in CALLBACKS:
        return t
    m = re.fullmatch(r'(?:const )?(\w+) \*', t)
    if m:
        b = m[1]
        if b in HANDLE:
            return HANDLE[b]
        if b == 'char':
            return 'chars_ptr' if ret else 'TEXT' if const else 'System.Address'
        if b == 'void' or const or ret:
            return 'System.Address'
        if b in SCALAR:
            return 'access ' + SCALAR[b]
        if b in RECORDS:
            return 'access ' + b
    if t in ('const char * const *', 'char * *'):
        return 'System.Address'
    die('type ' + t)


def params(s):
    """[(name, Ada type)]"""
    s = s.strip()
    if s in ('', 'void'):
        return []
    out, depth, cur = [], 0, ''
    for c in s + ',':
        depth += (c == '(') - (c == ')')
        if c == ',' and not depth:
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
    res = []
    for p in out:
        m = re.fullmatch(r'(.*?)\(\*(\w+)\)\((.*)\)', p)
        if m:                                   # a function pointer
            key = (m[1].replace(' ', ''), re.sub(r'(\w+)$', '', m[3]).replace(' ', '') if m[3] != 'void' else 'void')
            t = {('void', 'void'): 'AxProc', ('void', 'void*'): 'AxDataProc', ('void', 'AxControl*'): 'AxControlProc',
                 ('constchar*', 'AxControl*'): 'System.Address'}.get(key) or die(f'callback {p} {key}')
            res.append((ident(m[2]), t))
            continue
        m = re.fullmatch(r'(.*?)(\w+)', p)
        res.append((ident(m[2]), ctype(m[1])))
    return res


def wrap(head, ps, tail, ind):
    """A subprogram's line, broken after a ';' where it is long"""
    items = [f'{n} : {t}' for n, t in ps]
    one = head + (' (' + '; '.join(items) + ')' if items else '') + tail
    if not items or len(ind + one.split('\n')[0]) <= 118:
        return ind + one
    lines, cur = [ind + head], ind + '  ('
    for i, x in enumerate(items):
        x += ';' if i < len(items) - 1 else ')'
        if len(cur) + len(x) > 116:
            lines.append(cur.rstrip())
            cur = ind + '   '
        cur += x + ' '
    return '\n'.join(lines + [cur.rstrip() + tail])


def subprogram(name, ret, ps, ind='   '):
    r = '' if ret == 'void' else ' return ' + ctype(ret, True)
    head = ('function ' if r else 'procedure ') + name
    out = []
    for text in (('char_array', 'chars_ptr') if any(t == 'TEXT' for _, t in ps) else ('',)):
        q = [(n, text if t == 'TEXT' else t) for n, t in ps]
        out.append(wrap(head, q, f'{r}\n{ind}  with Import, Convention => C, External_Name => "{name}";', ind))
    return out


def constants(src):
    vals, out = {}, []

    def ev(e):
        e = re.sub(r'\b(0x[0-9A-Fa-f]+|\d+)[uU]\b', r'\1', e)
        return eval(e, {'__builtins__': {}}, vals)

    def put(n, v):
        vals[n] = v
        out.append((n, v))
    for m in re.finditer(r'^#define[ ]+(AX\w+)[ ]+(.+)$|\benum(?:\s+\w+)?\s*\{([^}]*)\}', src, re.M):
        if m[1]:
            put(m[1], ev(m[2].strip()))
        else:
            v = -1
            for item in m[3].split(','):
                if item.strip():
                    n, _, e = item.partition('=')
                    v = ev(e) if e else v + 1
                    put(n.strip(), v)
    return out


def body_of(src):
    """The declarations: no comments, preprocessor lines, extern "C" braces"""
    src = re.sub(r'^\s*#(?:[^\n\\]|\\.|\\\n)*', '', src, flags=re.M)
    src = src.replace('extern "C" {', '')
    return src


def generate(header, package, known=()):
    text = open(os.path.join(INC, header), encoding='utf-8').read()
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    consts, decl = constants(text), body_of(text)
    recs, cbs, subs = [], [], []
    # typedefs first: callbacks and records
    for m in re.finditer(r'typedef struct \w+ \{(.*?)\} (\w+);', decl, re.S):
        fields = []
        for f in m[1].split(';'):
            f = ' '.join(f.split())
            if f:
                g = re.fullmatch(r'void \(\*(\w+)\)\(void\)', f)
                n, t = (g[1], 'AxProc') if g else (re.search(r'(\w+)$', f)[1], ctype(re.sub(r'\w+$', '', f)))
                fields.append((ident(n), 'chars_ptr' if t == 'TEXT' else t))
        RECORDS.add(m[2])
        recs.append((m[2], fields))
    decl = re.sub(r'typedef struct \w+ \{.*?\} \w+;', '', decl, flags=re.S)
    decl = re.sub(r'(typedef )?enum(\s+\w+)?\s*\{[^}]*\}(\s*\w+)?;', '', decl)
    for m in re.finditer(r'typedef void \(\*(\w+)\)\((.*?)\);', decl, re.S):
        CALLBACKS.add(m[1])
    for st in decl.split(';'):
        st = ' '.join(st.split())
        if not st or st == '}':
            continue
        if re.fullmatch(r'typedef (struct (\w+) \2|int AxNode)', st):
            continue
        m = re.fullmatch(r'typedef void \(\*(\w+)\)\((.*)\)', st)
        if m:
            ps = [(n, 'chars_ptr' if t == 'TEXT' else t) for n, t in params(m[2])]
            cbs.append(wrap(f'type {m[1]} is access procedure', ps, '\n     with Convention => C;', '   '))
            continue
        m = re.fullmatch(r'((?:const )?[\w ]+?[ *]+(?:const \*)?)(ax_\w+)\((.*)\)', st)
        if m:
            subs += subprogram(m[2], m[1].strip(), params(m[3]))
            continue
        if 'ax_code_unit' in st:
            continue
        die(f'{header}: what is: {st}')
    o = [f'--  AESXCL for Ada: {header} as it is -- written by tools/make-raw.py; not to be edited.',
         '--  Functions have their C names, constants are in Const.  See the C header for what they do.',
         '--  SPDX-License-Identifier: GPL-2.0-or-later', '',
         'pragma Style_Checks (Off);', '']
    if package == 'AESXCL.Raw':
        o += ['with Interfaces.C.Strings;', 'with System;', '', 'package AESXCL.Raw is', '',
              '   use Interfaces.C;', '   use Interfaces.C.Strings;', '',
              '   pragma Linker_Options ("-laesxcl");', '',
              '   subtype AxControl is System.Address;', '   subtype AxCanvas is System.Address;', '',
              '   type AxProc is access procedure with Convention => C;',
              '   type AxDataProc is access procedure (data : System.Address) with Convention => C;',
              '   type AxControlProc is access procedure (c : AxControl) with Convention => C;', '']
    else:
        o += [f'package {package} is', '']
    o += ['   package Const is'] + [f'      {n} : constant := {v if v < 0x80000000 else "16#%X#" % v};' for n, v in consts]
    o += ['   end Const;', '']
    for n, fs in recs:
        o += [f'   type {n} is record'] + [f'      {f} : {t};' for f, t in fs] + ['   end record', '     with Convention => C;', '']
    o += cbs + [''] + subs + ['', f'end {package};', '']
    name = package.lower().replace('.', '-') + '.ads'
    return name, '\n'.join(o), len(subs), len(consts)


CALLBACKS, RECORDS = set(), set()
bad = 0
for h, p in (('aesxcl.h', 'AESXCL.Raw'), ('axcode.h', 'AESXCL.Raw.Code')):
    name, s, n, k = generate(h, p)
    path = os.path.join(OUT, name)
    if '-check' in sys.argv:
        same = os.path.exists(path) and open(path, encoding='utf-8').read() == s
        bad += not same
        print(name, 'up to date' if same else 'DIFFERS from the header')
    else:
        open(path, 'w', encoding='utf-8', newline='\n').write(s)
        print(f'{name}: {n} subprograms, {k} constants')
sys.exit(bad)
