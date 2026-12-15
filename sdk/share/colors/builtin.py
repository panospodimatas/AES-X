r"""builtin.py - writes aesxcl\ax_colors_builtin.h from the .colors here: AESXCL's built-in colour schemes (B14a),
there with no files (the Atari).  Run it after changing a .colors here; tos\test.py and spike\test.ps1 don't, but
`builtin.py --check` says whether the header is out of date (exit 1)."""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', '..', 'aesxcl', 'ax_colors_builtin.h')
ORDER = ['theme', 'paper', 'night', 'atari', 'phosphor', 'amber', 'high-contrast']


def c_string(text):
    out = []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith('#'):
            continue
        out.append('    "%s\\n"' % line.replace('\\', '\\\\').replace('"', '\\"'))
    return '\n'.join(out) if out else '    ""'


def make():
    L = ['/* ax_colors_builtin.h - AESXCL\'s built-in colour schemes (B14a), from sdk\\share\\colors\\*.colors by its',
         ' * builtin.py: do not edit.', ' * SPDX-License-Identifier: GPL-2.0-or-later', ' */',
         'static const struct { const char *name, *text; } BUILTIN[] = {']
    for n in ORDER:
        L.append('  { "%s",\n%s },' % (n, c_string(open(os.path.join(HERE, n + '.colors'), encoding='utf-8').read())))
    L.append('};')
    return '\n'.join(L) + '\n'


if __name__ == '__main__':
    text = make()
    old = open(OUT, encoding='utf-8').read() if os.path.exists(OUT) else ''
    if '--check' in sys.argv:
        print('ax_colors_builtin.h: ' + ('up to date' if old == text else 'OUT OF DATE (run builtin.py)'))
        sys.exit(0 if old == text else 1)
    open(OUT, 'w', encoding='utf-8', newline='\n').write(text)
    print('wrote', os.path.normpath(OUT))
