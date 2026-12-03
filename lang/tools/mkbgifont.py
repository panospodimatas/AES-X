"""
AES Everywhere
mkbgifont.py: src/bgi/bgifont.c, the BGI's fonts as C tables, from third_party:
  - DEFAULT_FONT: an 8 by 8 font in code page 437's order, from Daniel Hepper's font8x8
    (public domain); the characters it has not, drawn here
  - the stroked fonts: Hershey's (third_party/hershey/*.jhf, see hershey-fonts.notes)
Run: python tools/mkbgifont.py (from anywhere); it rewrites src/bgi/bgifont.c.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
F8 = os.path.join(ROOT, 'third_party', 'font8x8')
HER = os.path.join(ROOT, 'third_party', 'hershey')
OUT = os.path.join(ROOT, 'src', 'bgi', 'bgifont.c')

# Code page 437: its bytes' Unicode characters, the control codes as the PC's screen shows them
CTRL = '\u0000☺☻♥♦♣♠•◘○◙♂♀♪♫☼' \
       '►◄↕‼¶§▬↨↑↓→←∟↔▲▼'
CP437 = [ord(CTRL[i]) for i in range(32)] + list(range(32, 127)) + [0x2302] + \
        [ord(bytes([i]).decode('cp437')) for i in range(128, 256)]

# Characters font8x8 has not, drawn here: 8 rows, '#' a pixel set (the leftmost first)
DRAWN = {
    0x263A: ['.######.', '#......#', '#.#..#.#', '#......#', '#.####.#', '#..##..#', '#......#', '.######.'],
    0x263B: ['.######.', '########', '##.##.##', '########', '##....##', '###..###', '########', '.######.'],
    0x2665: ['.##.##..', '#######.', '#######.', '#######.', '.#####..', '..###...', '...#....', '........'],
    0x2666: ['...#....', '..###...', '.#####..', '#######.', '.#####..', '..###...', '...#....', '........'],
    0x2663: ['..###...', '.#####..', '..###...', '#######.', '#######.', '..#.#...', '..###...', '........'],
    0x2660: ['...#....', '...#....', '..###...', '.#####..', '#######.', '..###...', '..###...', '........'],
    0x2022: ['........', '........', '...##...', '..####..', '..####..', '...##...', '........', '........'],
    0x25D8: ['########', '########', '###..###', '##....##', '##....##', '###..###', '########', '########'],
    0x25CB: ['........', '..####..', '.##..##.', '.#....#.', '.#....#.', '.##..##.', '..####..', '........'],
    0x25D9: ['########', '##....##', '#..##..#', '#.####.#', '#.####.#', '#..##..#', '##....##', '########'],
    0x2642: ['....####', '......##', '.....#.#', '.####..#', '##..##..', '##..##..', '##..##..', '.####...'],
    0x2640: ['.####...', '##..##..', '##..##..', '##..##..', '.####...', '..##....', '######..', '..##....'],
    0x266A: ['..######', '..##..##', '..######', '..##....', '..##....', '.###....', '####....', '.##.....'],
    0x266B: ['.#######', '.##...##', '.#######', '.##...##', '.##...##', '.##..###', '###..##.', '##......'],
    0x263C: ['#..##..#', '.#.##.#.', '..####..', '###..###', '###..###', '..####..', '.#.##.#.', '#..##..#'],
    0x25BA: ['#.......', '###.....', '#####...', '#######.', '#####...', '###.....', '#.......', '........'],
    0x25C4: ['......#.', '....###.', '..#####.', '#######.', '..#####.', '....###.', '......#.', '........'],
    0x2195: ['...##...', '..####..', '.######.', '...##...', '...##...', '.######.', '..####..', '...##...'],
    0x203C: ['.##..##.', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '........', '.##..##.', '........'],
    0x25AC: ['........', '........', '........', '........', '.######.', '.######.', '.######.', '........'],
    0x21A8: ['...##...', '..####..', '.######.', '...##...', '.######.', '..####..', '...##...', '########'],
    0x2191: ['...##...', '..####..', '.######.', '...##...', '...##...', '...##...', '...##...', '........'],
    0x2193: ['...##...', '...##...', '...##...', '...##...', '.######.', '..####..', '...##...', '........'],
    0x2192: ['........', '....##..', '.....##.', '#######.', '.....##.', '....##..', '........', '........'],
    0x2190: ['........', '..##....', '.##.....', '#######.', '.##.....', '..##....', '........', '........'],
    0x221F: ['........', '........', '##......', '##......', '##......', '#######.', '........', '........'],
    0x2194: ['........', '..#..#..', '.##..##.', '########', '.##..##.', '..#..#..', '........', '........'],
    0x25B2: ['........', '...#....', '..###...', '.#####..', '#######.', '#######.', '........', '........'],
    0x25BC: ['........', '#######.', '#######.', '.#####..', '..###...', '...#....', '........', '........'],
    0x2302: ['...#....', '..###...', '.##.##..', '##...##.', '##...##.', '##...##.', '#######.', '........'],
    0x2310: ['........', '........', '........', '######..', '##......', '##......', '........', '........'],
    0x2261: ['........', '#######.', '........', '#######.', '........', '#######.', '........', '........'],
    0x2265: ['.##.....', '..##....', '...##...', '..##....', '.##.....', '........', '######..', '........'],
    0x2264: ['...##...', '..##....', '.##.....', '..##....', '...##...', '........', '######..', '........'],
    0x2320: ['....###.', '...##.##', '...##.##', '...##...', '...##...', '...##...', '...##...', '...##...'],
    0x2321: ['...##...', '...##...', '...##...', '...##...', '##.##...', '##.##...', '.###....', '........'],
    0x2248: ['........', '.###.##.', '##.###..', '........', '.###.##.', '##.###..', '........', '........'],
    0x2219: ['........', '........', '........', '...##...', '...##...', '........', '........', '........'],
    0x221A: ['....####', '....##..', '....##..', '....##..', '###.##..', '.##.##..', '..####..', '...###..'],
    0x207F: ['####....', '##.##...', '##.##...', '##.##...', '##.##...', '........', '........', '........'],
    0x25A0: ['........', '........', '..####..', '..####..', '..####..', '..####..', '........', '........'],
    0x221E: ['........', '........', '.##.##..', '#.##.##.', '#.##.##.', '.##.##..', '........', '........'],
    0x2229: ['........', '.####...', '##..##..', '##..##..', '##..##..', '##..##..', '##..##..', '........'],
    0x03B5: ['..###...', '.##.....', '##......', '#####...', '##......', '.##.....', '..###...', '........'],
    0x03C6: ['......##', '.....##.', '.######.', '##.##.##', '##.##.##', '.######.', '.##.....', '##......'],
}


def rows_of(name):
    """A font8x8 header's glyphs: {code point: 8 bytes}"""
    text = open(os.path.join(F8, name), encoding='latin-1').read()
    out = {}
    for m in re.finditer(r'\{\s*((?:0x[0-9A-Fa-f]{2},?\s*){8})\}[^\n]*// U\+([0-9A-Fa-f]+)', text):
        out[int(m.group(2), 16)] = [int(x, 16) for x in re.findall(r'0x([0-9A-Fa-f]{2})', m.group(1))]
    return out


def font8x8():
    glyphs = {}
    for n in ['font8x8_basic.h', 'font8x8_ext_latin.h', 'font8x8_box.h', 'font8x8_block.h', 'font8x8_greek.h', 'font8x8_misc.h']:
        glyphs.update(rows_of(n))
    # misc's 'less than or equal' etc. carry no code point: DRAWN has them
    for u, rows in DRAWN.items():
        assert len(rows) == 8 and all(len(r) == 8 for r in rows), hex(u)
        glyphs[u] = [sum(1 << i for i, ch in enumerate(r) if ch == '#') for r in rows]
    # code page 437's mathematical letters: Greek ones font8x8 has (beta as German sharp s)
    alias = {0x00DF: 0x00DF, 0x03A3: 0x03A3, 0x00B5: 0x00B5}
    table, missing = [], []
    for b in range(256):
        u = CP437[b]
        g = glyphs.get(alias.get(u, u))
        if g is None:
            missing.append('%02X U+%04X' % (b, u))
            g = [0] * 8
        table.append(g)
    return table, missing


def hershey(name):
    """A .jhf file's glyphs (ASCII 32..127 in order): (left, right, [(x, y) or None for pen up])"""
    text = open(os.path.join(HER, name), encoding='latin-1').read().split('\n')
    glyphs, i = [], 0
    while i < len(text):
        line = text[i]
        i += 1
        if line.strip() == '':
            continue
        n = int(line[5:8])
        body = line[8:]
        while len(body) < 2 * n and i < len(text):
            body += text[i]
            i += 1
        pts = [body[2 * k:2 * k + 2] for k in range(n)]
        left, right = ord(pts[0][0]) - ord('R'), ord(pts[0][1]) - ord('R')
        path = [None if p == ' R' else (ord(p[0]) - ord('R'), ord(p[1]) - ord('R')) for p in pts[1:]]
        glyphs.append((left, right, path))
    assert len(glyphs) == 96, (name, len(glyphs))
    return glyphs


# BGI's stroked fonts (1..10) and the Hershey fonts drawn for them; their size (pixels of
# the capitals' height at charsize 4, BGI's own size for them)
STROKED = [
    ('TRIPLEX_FONT', 'rowmant.jhf', 31),
    ('SMALL_FONT', 'rowmans.jhf', 7),
    ('SANS_SERIF_FONT', 'futural.jhf', 25),
    ('GOTHIC_FONT', 'gothiceng.jhf', 27),
    ('SCRIPT_FONT', 'scripts.jhf', 25),
    ('SIMPLEX_FONT', 'rowmans.jhf', 25),
    ('TRIPLEX_SCR_FONT', 'scriptc.jhf', 29),
    ('COMPLEX_FONT', 'rowmand.jhf', 27),
    ('EUROPEAN_FONT', 'timesi.jhf', 27),
    ('BOLD_FONT', 'timesrb.jhf', 31),
]


def main():
    table, missing = font8x8()
    if missing:
        print('no glyph for:', ', '.join(missing))
    o = []
    o.append('/*')
    o.append(' * AES Everywhere -- made by tools/mkbgifont.py: do not edit')
    o.append(' * bgifont.c: the BGI\'s fonts. DEFAULT_FONT: Daniel Hepper\'s font8x8 (public domain), in code')
    o.append(' * page 437\'s order, a few characters drawn by mkbgifont.py. The stroked fonts: the Hershey')
    o.append(' * fonts, created by Dr. A. V. Hershey while working at the U. S. National Bureau of Standards;')
    o.append(' * the format of their data was originally created by James Hurt, Cognition, Inc. (see')
    o.append(' * third_party/hershey/hershey-fonts.notes)')
    o.append(' */')
    o.append('')
    o.append('#include "bgifont.h"')
    o.append('')
    o.append('/* Code page 437\'s characters: their Unicode code points */')
    o.append('const uint16_t bgi_cp437[256] = {')
    for r in range(0, 256, 16):
        o.append('    ' + ', '.join('0x%04X' % CP437[b] for b in range(r, r + 16)) + ',')
    o.append('};')
    o.append('')
    o.append('/* DEFAULT_FONT: 8 rows a character, bit 0 the leftmost pixel */')
    o.append('const uint8_t bgi_font8x8[256][8] = {')
    for b in range(256):
        o.append('    {%s}, /* %02X */' % (', '.join('0x%02X' % x for x in table[b]), b))
    o.append('};')
    o.append('')
    names = []
    for bgi, f, cap in STROKED:
        gl = hershey(f)
        key = f.split('.')[0]
        if key in names:
            continue
        names.append(key)
        data, offs = [], []
        for left, right, path in gl:
            offs.append(len(data))
            data += [left, right]
            for p in path:
                data += [-128, -128] if p is None else [p[0], p[1]]
            data += [-128, 127]   # the glyph's end
        offs.append(len(data))
        o.append('/* %s */' % f)
        o.append('static const int8_t i_%s[] = {' % key)
        for k in range(0, len(data), 24):
            o.append('    ' + ', '.join(str(x) for x in data[k:k + 24]) + ',')
        o.append('};')
        o.append('static const uint16_t i_%s_at[97] = {' % key)
        for k in range(0, 97, 16):
            o.append('    ' + ', '.join(str(x) for x in offs[k:k + 16]) + ',')
        o.append('};')
        o.append('')
    o.append('/* BGI\'s fonts 1..10: the glyphs, the capitals\' top and the baseline in the')
    o.append('   glyphs\' units, the capitals\' height in pixels at charsize 4 */')
    o.append('const BGIStroked bgi_stroked[10] = {')
    for bgi, f, cap in STROKED:
        key = f.split('.')[0]
        gl = hershey(f)
        hy = [p[1] for p in gl[ord('H') - 32][2] if p is not None]
        o.append('    {i_%s, i_%s_at, %d, %d, %d}, /* %s */' % (key, key, min(hy), max(hy), cap, bgi))
    o.append('};')
    open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(o) + '\n')
    print('wrote', OUT)


if __name__ == '__main__':
    main()
