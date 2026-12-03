# gxPascal's strings: UTF-8 by default, UTF-16 where asked (decided 2026-12-03)

## The decision

| Mode | `string` | `Char` | `UnicodeString`, `WideString` |
|------|----------|--------|-------------------------------|
| every mode, Delphi's included (default) | UTF-8 `AnsiString` (code page 0, the system's) | `AnsiChar`, one byte | UTF-16 (P20b) |
| `delphiunicode` (`-M delphiunicode`, `{$MODESWITCH UNICODESTRINGS}`) (P20c) | `UnicodeString`, UTF-16 | `WideChar`, two bytes | UTF-16 |

- **UTF-8 by default**, as Free Pascal's `{$mode delphi}` on Linux and Lazarus have it: everything around gxPascal is
  UTF-8 (gxBasic's strings, AESXCL, `.xfm` files, GemX, the `.po` packs), so nothing converts at those boundaries,
  and Free Pascal's programs behave as there.
- **P20b: real UTF-16 `UnicodeString` and `WideString`**, a 2-byte `WideChar` and `PWideChar`; assignments between
  them and `string` convert, as Free Pascal's do. For Windows's W functions and the code-page tests that need them.
- **P20c: `delphiunicode`**, for code written for Delphi 2009 and later, which indexes `s[i]` and counts `Length` in
  UTF-16 units (with UTF-8, `Copy(s, 1, 3)` of a Greek word cuts a letter in two). **dfmimport turns it on** for the
  Delphi projects it imports; code written for gxPascal keeps UTF-8 unless it asks.
- Not chosen: UTF-16 for Delphi mode by default -- a conversion at every call into AESXCL and the run time, strings
  twice the size, the RTL (SysUtils, Classes, TStrings, files) reworked, Free Pascal's commonest mode no longer
  matched.

## Order

P20 (code-page `AnsiString`s, from the gxPascal session's efe2ec0) is finished first; P20b after AES Everywhere's A7a
(AESXCL on GemX), as nothing of GemX's apps or AESBuilder waits for it; P20c after P20b, when an imported Delphi
project needs it.
