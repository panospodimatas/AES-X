# gxPascal's libraries: groups 3 to 5

Groups 1 and 2 of the gap list (SysUtils, Classes, Generics.Collections, Contnrs) are done: a3 f5bbb36..018ef75,
2026-12-23. This plan is for the rest of the list the GemX session drew up from its probe
(`D:\claudelocal\aesx-pasprobe\result.txt`, 160 checks against Free Pascal 3.2.2). The user asked to continue
with it on 2026-12-23 ("Continue with the plan for gxPascal and gxBasic"). gxBasic's A13 V1 comes first.

## Ground rules

- **Free Pascal's names, our code.** Each unit has the name and the declarations of Free Pascal's (`fpjson`,
  `base64`, `md5` ...). Programs written for FPC then compile unchanged. The code is ours: FPC's sources
  (`D:\claudelocal\ref\fpc-3.2.2`) are read for the declarations and for what the routines do, not copied.
  This is the same rule as for groups 1-2.
- **Checked against FPC.** Every unit gets tests in `lang\tests\pascal`. Their `.out` files are made by FPC
  3.2.2 (`cmp.py`: FPC and gxPascal must print the same). Where FPC and Delphi differ, FPC wins, because the
  names are FPC's.
- **What the compiler already has.** The probe passes `external 'lib'` declarations, `cdecl` callbacks,
  interfaces with GUIDs and late-bound variants. No compiler work is foreseen. Anything that turns up goes to
  `lang\src\gxpascal` with a test, as in group 1.
- **C where C is the sensible route.** SQLite, zlib and HTTPS are thin units over C libraries, as the GemX
  session suggested. Everything small is plain Pascal, so it runs on every target, Atari TOS included.

## Targets

gxPascal builds for Windows (x64, x86, arm64), 12 Linux/BSD kits, GemX, the web (wasm) and Atari TOS (68k).

| Unit | Windows | Linux, BSD, GemX | Web | TOS |
| --- | --- | --- | --- | --- |
| DynLibs, CTypes | yes | yes | yes (LoadLibrary gives NilHandle) | yes (LoadLibrary gives NilHandle) |
| Process, Pipes | yes | yes | no (a page starts no programs) | no |
| Sockets, SSockets | yes (Winsock) | yes | compile, every call fails | compile, every call fails |
| Windows | yes | no | no | no |
| fpjson/jsonparser, base64, md5, sha1, crc, regexpr, dom/xmlread/xmlwrite | yes | yes | yes | yes |
| zlib, zstream, zipper | yes | yes | yes | yes, if the C fits (else no) |
| sqlite3 | yes | yes | yes | no |
| fphttpclient (HTTPS), uriparser, httpprotocol | yes (Schannel) | yes (the system's OpenSSL) | compile, every request fails | compile, every request fails |

"no" is marked in each test with `// not: web tos`, as the thread tests are. Where a unit doesn't exist on a target,
`uses` reports a missing unit at compile time, not a crash.

## Group 3: system access

| Unit | What | How |
| --- | --- | --- |
| `CTypes` | cint, clong, csize_t, cchar ... | Type aliases sized per target (LP64 on Unix, LLP64 on Windows, 32-bit on wasm and TOS) |
| `DynLibs` | LoadLibrary, GetProcedureAddress, FreeLibrary, NilHandle, SharedSuffix | LoadLibraryW / dlopen in `nprt` (npsys.c) |
| `Process` | TProcess: Executable, Parameters, Options (poWaitOnExit, poUsePipes, poStderrToOutPut), Input/Output/Stderr streams, ExitStatus, Running, Terminate; RunCommand | CreateProcessW with pipes / posix_spawn with pipes, in a new `npproc.c` |
| `Pipes` | TInputPipeStream, TOutputPipeStream, CreatePipeHandles, NumBytesAvailable | The handles `npproc.c` makes, over THandleStream |
| `Sockets` | fpSocket, fpBind, fpListen, fpAccept, fpConnect, fpSend, fpRecv, CloseSocket, TInetSockAddr, StrToNetAddr | Thin over Winsock2 / BSD sockets |
| `Windows`, `Messages` | The Win32 API by Free Pascal's names: 3,800 types, 640 records, 3,200 functions, 12,000 constants, the macros | `external` declarations made from mingw-w64's headers by `lang\tools\winunit` (Free Pascal's sources give the names only) |

## Group 4: everyday libraries

| Unit(s) | What | How |
| --- | --- | --- |
| `base64` | EncodeStringBase64, DecodeStringBase64, TBase64EncodingStream/DecodingStream | Pascal |
| `md5`, `sha1`, `crc` | MD5String/MD5File/MD5Print, SHA1String/SHA1Print, crc32, crc64 | Pascal |
| `fpjson`, `jsonparser`, `jsonscanner` | TJSONData, TJSONObject, TJSONArray, GetJSON, FormatJSON, AsJSON | Pascal |
| `regexpr` | TRegExpr (Expression, Exec, ExecNext, Match[], Replace, ModifierI ...), ExecRegExpr, ReplaceRegExpr | Our own backtracking engine, in Pascal. FPC's dialect, which is Perl's. PCRE2 isn't needed. |
| `dom`, `xmlread`, `xmlwrite` (`xpath` later) | TXMLDocument, TDOMNode, ReadXMLFile, WriteXMLFile | Pascal |
| `zlib`, `zstream`, `zipper` | compress/uncompress, TCompressionStream/TDecompressionStream, TZipper/TUnZipper | zlib-ng's C (zlib licence) built into `nprt`; the units in Pascal over it |
| `sqlite3` (`sqlite3dyn` as an alias) | The SQLite C API: sqlite3_open, _prepare_v2, _step, _column_* ... | SQLite's amalgamation (public domain) in gxrt (`gxsqlite.c`; gxBasic's Database uses it too), linked when the unit is used |
| `fphttpclient`, `opensslsockets` | TFPHTTPClient: Get, Post, SimpleGet, RequestHeaders, ResponseStatusCode, HTTPS | One HTTP/1.1 client of our own over SSockets everywhere. TLS: Windows' own (Schannel: no OpenSSL to ship); Linux, BSD, GemX: the system's libssl/libcrypto, loaded at run time. `opensslsockets` is there for FPC's `uses` |

**The C sources need no download.** GemX's package tree already has SQLite 3.55.0 (`D:\claudelocal\gemx\src\pkg\sqlite`,
the amalgamation) and zlib-ng 2.3.3 (`...\pkg\zlib-ng`). They would be copied into AES-X as `lang\src\third\` with
their licences. GemX's tree is only read, never changed.

## Group 5: later

SQLDB (`sqldb`, `db`, `sqlite3conn`; other databases since 2027-01-02), FPCUnit (`fpcunit`, `testregistry`, a console runner), images
(`fpimage` with PNG, JPEG and BMP) and PDF writing (`fppdf`) are done, see the status.

Never ranked, so not planned: uriparser, character, fgl, system.uitypes, system.netencoding, getopts and
the rest of `result.txt`. Easy ones (getopts, fgl, uriparser) can join group 4 if a program needs them.

**Left out** (the GemX session's "we can skip"): the web server (fphttpserver, fpweb), COM (comobj, activex),
Google and Office APIs, GTK, FireDAC. (The MySQL, PostgreSQL and Oracle connections were left out here at first; the user
asked for them, and for Firebird and SQL Server, on 2027-01-01.)

## Order

1. Group 3: CTypes, DynLibs, Process and Pipes, then Sockets, then Windows.
2. Group 4, the plain Pascal units first: base64, md5/sha1/crc, fpjson, regexpr, dom/xml.
3. Group 4's C-backed units: zlib/zstream/zipper, sqlite3, then fphttpclient.
4. Each step: tests with FPC `.out` files, `pascal.ps1` on Windows, web and Linux (Debian VM) gxtest, TOS where
   it applies, the cross kits rebuilt, both AESBuilder copies updated, committed locally. Pushes need the user's yes.
5. Group 5 when asked.

## Compiler items found on the way

- **`PByte(PChar(S))`** (a cast of `PChar(S)`) took the address of `np_s2pchar`'s result: C did not compile. Fixed
  in `expr.c` (`PChar(S)` of a string is no variable). Needs the lang rebuild.
- **`SetString`** was missing from System: added to `sysunit.c` (AnsiString and UnicodeString). Needs the rebuild.
- **`Pointer(S)`** of a string is the string's header here, not its characters (FPC: the characters, nil for '').
  FPC code reads strings through it (`Move(Pointer(S)^, ...)`). Fixed with SQLDB: the address of the characters,
  nil for ''; `string(P)` finds the string again. Test: strptr.
- **`external 'lib' name 'x'`** kept the Pascal-mangled C name (`unit__X`), which nothing defined. Fixed with the
  Windows unit: it is the C name `x`. A Windows DLL's import library is linked when llvm-mingw has one; a function
  no import library has is looked up at its first call (GetProcAddress). `{$LINKLIB}`, `index` and `delayed` are
  read too. `stdcall` still writes nothing: x64 has one calling convention, and gxpascal.cmd builds x64 only.
  An x86 Windows kit would need it.
- **Found by fpjson and regexpr** (worked around in the units, compiler not changed yet):
  - `string(A[I].VAnsiString)` doesn't add a reference: the string is freed twice (heap corruption).
  - A cast of a TVarRec variable's field (`AnsiString(E.VAnsiString)`) is refused; only an open-array element works.
  - Variant to UTF8String is refused in an assignment.
  - QWord is treated as signed: `High(QWord) div 10` = 0, comparisons and `div`/`mod` wrong above 2^63.
  - `IntToStr` of a Word, LongWord or QWord: "fits more than one of its overloads". Fixed (with Sockets): between
    overloads that fit alike the nearest number type wins, one that holds every value of the argument's first
    (`i_distance`, expr.c); SysUtils has FPC's QWord overload. Test: overnum.
  - `property Items; default;` (an inherited property redeclared) isn't accepted.
  - `WriteLn` of text with `#13#10` writes `\r\r\n` on Windows.
  - `{$MODE OBJFPC}` doesn't turn on `{$H+}`.
  - A class method can't be assigned to an `of object` variable; a typed const of a method type set to nil makes
    bad C.
  - SysUtils has no `EStackOverflow`/`EExternal`; `as` says "Invalid class typecast" (FPC: "Invalid type cast");
    StrToInt's and StrToBool's messages differ from FPC's.
- **A hint directive after a property** (`property X: Integer read F write F; deprecated;`) is refused
  (`':' expected`); FPC accepts it. Process's deprecated properties go without it for now.
- **Procedure types:** a cast of a cast of a procedure variable (`PtrInt(Pointer(D))`) makes bad C ("cannot take
  the address of an rvalue"); a constant cast to a procedure type (`const C = TP(nil)`) is refused ("needs a value
  known when compiling"). Found by sqlite3.
- **No `varargs`:** C functions with `...` (`sqlite3_config`, `sqlite3_log` ...) are Pascal overloads over a
  prototype padded with pointer-sized arguments (wasm: the vararg buffer C's ABI uses there).
- **`S[I] := c` recounted the whole string** (np_ssetchar's character count): filling a 1 MB string took 89 s.
  Fixed in nprt: the count changes by the old and the new byte alone.
- **`@S[1]` of a `const` string parameter leaks** a unique copy (np_saddr) when the string is shared; FPC makes no
  copy there. Open (the units use PChar(S)).
- **System has no `AllocMem`; SysUtils has no `FileSetDate`, `FileSetAttr`.** Open. (`StrComp`, `StrPCopy` and
  SysUtils' other PChar routines came with the Windows unit. Test: pcharsys.)
- **json3 and regex3 on TOS need more than the runner's old 120 s** of the emulated TT's time (regex3 300-600 s;
  tos\gxtest.py's limit is now 600 s).
- **Classes' filers wrote numbers in the machine's byte order** (groups 1-2's TWriter/TReader): on the 68000 a
  `.dfm`-style binary stream had big-endian integers and reals. Found by TOS's filer test; fixed: they go through
  WriteLE/ReadLE (the stream format is little-endian everywhere).
- **zlib's `z_off_t` on the web** is C's `off_t`, 64-bit under Emscripten: `crc32_combine`/`adler32_combine`
  (and gzseek ...) were declared with 32 bits, and wasm-ld made those calls traps. zlib.pas has `z_off_t = Int64`
  there.
- **`SetLength` on a string was quadratic when growing it piece by piece**: each call made a new string, copied it
  and counted its characters twice. zlib1 (inflate a byte at a time, 250,000 times) and zstream1 therefore ran past
  any time limit on TOS and were killed; it looked like a zlib fault there, and wasn't one: zlib-ng does 250,000
  bytes on the emulated TT in about a second, the same results as elsewhere. Fixed: a string only one variable holds
  is resized in place (gx_sresize), its memory in steps of up to 1/8 (i_room), and the characters are counted only
  when asked for (`nch` -1: gx_len counts), also after `@S[1]`, `Read(S[1])` and `Move`. On the TT, to 16,000 bytes a
  byte at a time: 173 s before, 0.5 s now. Test: strgrow. (What a killed program printed ends at a full stdio buffer,
  1,024 bytes, not where it was.)
- **The web: many `try` blocks in one routine.** A `try` is a `setjmp`, and Emscripten's default setjmp support
  instruments every call in a routine that calls setjmp: a routine with ~45 try blocks (json1's first main body)
  became a 47 MB WebAssembly function, past the browser's limit. Tests keep their routines short; the real fix
  is Emscripten's wasm setjmp (`-sSUPPORT_LONGJMP=wasm`) for every web library and program, a toolchain change of
  its own.
- **`UnicodeString` and `WideString` are `AnsiString`** (System), so `strings.md`'s P20b isn't built yet. Units
  declare one AnsiString overload where FPC has both.

- **Found by the Windows unit, all fixed:**
  - `message` methods were read and forgotten: `Dispatch` always called `DefaultHandler`. Now each class has a table
    of them (NPClass's `msg`); `DispatchStr`, `DefaultHandlerStr` and a bare `inherited` in one work as FPC's. Test:
    msgmethods.
  - `PWideChar(S)` gives the text as UTF-16 (a copy kept to the routine's end); arrays of WideChar and PWideChar go
    into strings. Tests: winextern, winwide, widechars.
  - Arrays of Char compared with strings and with each other, `PChar(Arr)`, a string into an array that starts
    at 1. Test: chararrays.
  - Variant records inside variant records, more than three deep, lost fields. `constref`, `UniqueString`, a typed
    pointer for a `var Pointer` parameter. Test: recdeep.
  - `Pointer(F) := GetProcAddress(...)`. Test: proccast.
  - `{$ERROR}`, `{$FATAL}`, `{$STOP}`, `{$WARNING}` and `{$MESSAGE}` did nothing. Test: errors\fatal.

## Status

- 2026-12-23: plan written; A13 V1 first, then this.
- 2026-12-23: group 4's first units -- `base64` (strings and both streams), `md5` (MD2, MD4, MD5), `sha1`, `crc`
  (crc32, crc64) -- and Classes' `TOwnerStream`. `tests\pascal\hashes.pas` (RFC and FIPS vectors, streams,
  strict and MIME decoding, files): its `.out` is FPC's, and gxPascal prints the same with the work-arounds above
  (the test as written needs the rebuild).
- 2026-12-23: `ctypes`, `dynlibs` (over new `np_dl_*` in nprt's npsys.c), `tests\pascal\dynlibswin.pas`
  (needs the nprt rebuild). SQLite 3.55.0 and zlib-ng 2.3.3 copied to `lang\src\third` (user's yes); not built
  yet.
- 2026-12-23: `fpjson`, `jsonscanner`, `jsonreader`, `jsonparser` (tests json1-3) and `regexpr` (tests regex1-3,
  plus 28,000 random cases against FPC) written by two subagents under the same rules; all six tests print what
  FPC prints. Not matched: FPC's Windows code-page conversions in fpjson (ours keeps UTF-8, as FPC on Linux),
  case folding above ASCII in regexpr, and FPC's stack-overflow cases (an ERegExpr instead).
- 2026-12-23: `process`, `pipes` (and `processunicode` as an alias), `THandleStream` in Classes, and their C in
  `lang\src\nprt\npproc.c` (CreateProcessW and pipes on Windows, fork/exec and pipes on Unix, stubs on the web
  and TOS); tests process1, process2, pipes1 print what FPC prints on Windows. Unix not yet run. Differences: a
  pipe stream's Handle is a C run-time descriptor on Windows (SysUtils' FileRead works on those), not a Win32 HANDLE;
  TFileStream doesn't descend from THandleStream; ExitCode after WaitOnExit is the real code on Unix (FPC: 0).
- 2026-12-23: `sqlite3` (every name of FPC 3.2.2's, from SQLite 3.55's header, plus newer ones) and `sqlite3dyn`
  (re-exports it; InitializeSqlite and the rest succeed without loading anything); tests sqlite1, sqlite2 print what
  FPC prints (FPC run with a sqlite3.dll built from the same amalgamation). Column metadata, extension loading and
  sqlite3_key aren't in our build: those return nil or SQLITE_ERROR.
- 2026-12-23: `zlib`, `zbase`, `paszlib`, `zstream`, `zipper` over zlib-ng; tests zlib1, zstream1, zipper1 print
  what FPC prints (FPC's zlib run with a zlib1.dll built from the same zlib-ng). Zips made by either open in the
  other and in Python's zipfile; z_stream's layout checked against zlib.h on LLP64, LP64, 32-bit and wasm. Not as
  FPC: unzipped files keep no date or attributes (no FileSetDate), symbolic links come out as files, no TShrinker.
- 2026-12-23: zlib-ng and SQLite built into `libnprt.a` (SQLite in `libgxrt.a` since 2026-12-29) on every target (TOS: zlib only), their flags in one list,
  `lang\src\third\third.py` (lang\build.ps1 has the same for Windows). Tests that print FPC's `sLineBreak`
  (CR LF on Windows, LF elsewhere) show it as `<EOL>` or count it as one LF, so one `.out` serves every target.
- 2026-12-24: `sockets` and `ssockets` (TInetSocket, TInetServer, TUnixSocket, TUnixServer, TSocketHandler), their C in
  `lang\src\gxrt\gxsock.c` (Winsock loaded at the first call: no program's link line changes). The numbers are in
  `lang\rtl\sockconst.inc`, made by `lang\tools\sockconst.py` from every kit's own C headers, because they differ:
  32-bit Linux with 64-bit time alone (riscv32, GemX's musl) has its own SO_RCVTIMEO, and FPC's NetBSD table is an
  older NetBSD's. Tests sockaddr1, sockets1, ssockets1 print what FPC prints; the address routines read 120,000
  random texts as FPC's do. ssockets2 is where ours does more: Linger keeps its seconds, ConnectTimeout counts
  milliseconds (FPC: whole seconds), SetNonBlocking works on Windows, BytesAvailable is real, no SIGPIPE. IPv6
  addresses as text are right where FPC's writes `::` twice. Not there: the deprecated Text and File calls
  (Sock2Text ...), `resolve` and `netdb` (TInetSocket looks names up with the system's resolver), IPv6 in SSockets.
- 2026-12-24: TStream's `ReadBuffer` and `WriteBuffer` go on until all is there, as FPC's (a pipe or a socket gives
  what it has: they raised at the first short read); `CopyFrom(S, 0)` reads to the end, not to Size; ReadByte ...
  WriteQWord. Test: streampart.
  All of it run on Windows (134), Linux x64 (153), the web (141), TOS (144); the six new tests also on FreeBSD x64,
  NetBSD riscv64 and Linux riscv32.
- 2026-12-26: `fphttpclient` with `sslsockets`, `opensslsockets`, `sslbase`, `httpdefs` (EHTTP alone), `uriparser` and
  `httpprotocol`; the TLS in `lang\src\gxrt\gxtls.c` (Schannel, or OpenSSL 1.1 and 3 through dlopen; memory buffers, so
  time limits and MSG_NOSIGNAL stay SSockets'). Not WinHTTP as planned: one client behaves alike on every system.
  Certificates are checked unless VerifySSLCertificate is False (FPC checks none); what else differs is in
  fphttpclient.pas's head. Tests httpclient1, uri1, httpprotocol1, classesmore1 print what FPC prints; httpclient2 is
  where ours does more. The suites' tests have their server in the program and need no network; https was tried
  against a Python server with good, expired, self-signed, wrong-host and unknown-issuer certificates, TLS 1.2 and
  1.3, cut connections and proxies: the same on Windows, Linux x64
  and riscv32, FreeBSD x64 and NetBSD riscv64 but for the systems' own words for three handshake errors.
  `cthreads` is an empty unit, so that Free Pascal's programs with threads build on Unix as they are.
  All of it run on Windows (139), Linux x64 (157), the web (143), TOS (146); the new tests also on the other three.
  Not there: a server's side of TLS, client certificates, compressed answers, IPv6, fphttpserver.
- 2026-12-26: `Windows` and `Messages`, for programs on Windows alone (elsewhere the compiler says so and stops).
  `py lang\tools\winunit\winunit.py LLVM-MINGW FPC-SOURCES` makes the include files and compares every record with
  C's: 4,697 sizes and field offsets, all equal. 7,267 constants shared with FPC's unit: 18 differ, where FPC
  has old or 32-bit values and ours are the headers'. Of 2,824 FPC functions called with FPC's own parameter types,
  35 are refused, nearly all where FPC's declaration is not what C has.
  Text: a program that uses the unit gets a manifest that makes UTF-8 its ANSI code page (npacp.c; Windows 10 1903
  on), so the A functions take and give gxPascal's strings whole; a program's own manifest comes before it.
  Tests winbase, winuser, winctrls, winextern, winwide print what FPC prints but for Greek text, which FPC's console
  output loses; winutf8 is ours alone. Forms' programs may use the unit beside Forms, Graphics and the rest.
  Not there: `wsprintf`, dial-up networking (RAS), 16-bit leftovers, `ShellApi`/`CommCtrl` as units of their own (their
  names are in Windows). dfmimport still leaves Windows and Messages out of an imported project's `uses`, because
  such projects are meant for every system.
  All of it run on Windows (152), Linux x64 (164), the web (150), TOS (153); the new tests that are not Windows'
  also on FreeBSD x64, NetBSD riscv64 and Linux riscv32.
- 2026-12-26: `dom`, `xmlread`, `xmlwrite`, with `xmlutils`, `dtdmodel` and `xmlreader` (its types only: the error, the
  input source, the options). The reader is our own parser, straight into the tree: DTDs, the external one too,
  entities, namespaces, validation, XML 1.1, UTF-8, UTF-16, ISO-8859-1 and RegisterDecoder. DOMString is `string`
  (UTF-8), so lengths and offsets count bytes.
  Compared with FPC 3.2.2 by programs that make random input: about 126,000 damaged documents, 1 in 400 or fewer read
  differently, and the kinds looked at are FPC's faults or the order and place of two messages (FPC drops a text that
  is `>` alone, takes letters after `<?xml` for the declaration, says line 0 for a default attribute); 799 random
  sequences of 400 tree operations, 696 alike, the rest from three FPC faults (two `xmlns` on one element; SetPrefix
  refused for an element named xmlns; an attribute written with a prefix that a nearer element gave another meaning). FPC's unit hangs when a node is
  put into itself: ours raises EDOMHierarchyRequest. A 12 MB document: read 0.25 s (FPC 0.22), written 0.2 s (0.08);
  100,000 elements inside each other are read, where FPC's stack overflows.
  Tests xmldom, xmlrd, xmlwr. Not there: TXMLReader (reading piece by piece), `xpath`, `xmlconf`, `sax`.
  Found on the way, in the compiler and run time: two PChars were compared by their text (now by address, as FPC); a
  record with a dynamic array of managed elements did not compile in some places; on Windows' console a string with
  CR LF got CR CR LF; `BoolToStr` with the two texts. Tests ptrdyn, concrlf. Still refused, with a clear message: a
  record that holds a dynamic array of itself.
  All of it run on Windows (157), Linux x64 (168), FreeBSD x64 (167), the web (154), TOS (157); the new tests and
  those near them (17) on NetBSD riscv64 and Linux riscv32.
- 2026-12-26: SQLDB (group 5): `db`, `bufdataset`, `sqldb`, `sqlite3conn`, with `sqltypes`, `sqlscript`,
  `bufdataset_parser` (filters and calculated conditions), `dbconst`, `fmtbcd` and `maskutils`. The database is SQLite
  alone, the one built into the run time: nothing to install. Not on TOS, which has no SQLite; `db` and `bufdataset`
  are there (records in memory and in files).
  What there is: TSQLQuery with ApplyUpdates and its generated insert, update, delete and refresh statements or the
  program's own; parameters and macros; transactions with commit, rollback and the retaining ones; master and
  detail; filters, indexes, bookmarks, Locate, Lookup, lookup and calculated fields; lists of tables, columns, indexes and
  sequences; TSQLScript, TSQLStatement, TSQLConnector; the log; every TxxxField. BufDataset's binary files are Free
  Pascal's: each reads the other's.
  Tests bufdata1-3, dbparams1, fmtbcd1, sqlscript1, sqldb1-4 print what FPC prints with the same SQLite, but for these,
  where ours does more or is right: a lookup field has its value before the first scroll, too; TSQLConnector can read
  back a new record's number; a filter's `*` and `/` come before `+` and `-`; a NOT NULL column makes its field Required
  without SQLite's column metadata; an index that is descending on one field is so on that field alone; FormatBCD
  groups money by thousands.
  Not there: XML and other data packets for BufDataset (`xmldatapacketreader`), `memds`, `dbf`, `sdfdata`,
  `sqlite3ds`, the other databases' connections (MySQL, PostgreSQL, ODBC, Firebird ...), loading SQLite extensions.
  Found on the way, in the compiler and run time, all fixed:
  - arrays of arrays (`array of array of string`) did not compile when anything used their elements' release, and
    `SetLength(A, 3, 4)` was refused. Test: dynarr2d.
  - a call without arguments did not find an ancestor's overload when the class had only one with arguments
    (`Query.ApplyUpdates`). Test: overbare.
  - `inherited` before a property. Test: inhprops.
  - `1 shl 40` was 0 in the modes other than FPC's. Test: shiftconst.
  - a TStringList did not say OnChange after `Text :=`, `Assign` or BeginUpdate ... EndUpdate; OnChanging is new.
    Test: listchange.
  - DateToStr and its kin did not follow DefaultFormatSettings. Test: datesettings.
  - the strings of an `array of const` by `VAnsiString`. Test: varrecstr.
  100,000 records written, read, sorted and searched: as fast as Free Pascal or faster, but for a filter.
  All of it run on Windows (176), Linux x64 (187), FreeBSD x64 (186), the web (172), TOS (172); the new tests and
  those near them (30) on NetBSD riscv64 and Linux riscv32.
- 2026-12-27: FPCUnit (group 5): `fpcunit`, `testregistry`, `testdecorator`, `testutils`, `fpcunitreport`, the reports
  `plaintestreport`, `xmltestreport` and `latextestreport`, the runners `consoletestrunner` and `simpletestrunner`,
  `ubmockobject`, and `custapp` (TCustomApplication with its options), which the runners stand on. On every target.
  Tests fpcunit1 (every check, passed and failed; suites, registry, decorators, a mock) and fpcunit2 (the runner's
  options and its four formats) print what FPC prints. Free Pascal's own tests of fpcunit, run from outside the
  repository, pass, all 96 (FPC 3.2.2's own unit fails one of them with an access violation). The runner with 41 command
  lines and custapp's options with 530 did as FPC does, but for these: the help text is ours; `-ca`, a group with an
  option that needs an argument before its end, where FPC reads past the string; a test without a name in `--list`
  as text, where FPC prints what was in memory; `CheckOptions` follows an overridden `GetParams` (test custapp1).
  Differences: a failure's place is an address, there are no line numbers; `string` and UnicodeString, Currency and
  Double are one type here, so one overload stands for both; minutes in a report are minutes (FPC writes the month).
  Not there: `testreport` and `digesttestreport`; `xmlreporter`, whose original is under the GPL (`xmltestreport` does
  the same); custapp's SingleInstance.
  Found on the way, in the compiler and run time, all fixed:
  - interfaces and pointers: `Pointer(I)`, `IFoo(P)`, `Pointer(I) := P` (a reference that does not count) and an
    interface where a Pointer is wanted. Tests: intfptr, intflist.
  - an interface's GUID was read and forgotten: `GetInterface`, `Supports` with a TGUID, `IID: TGUID = '{...}'`, an
    interface's name as a TGUID, `QueryInterface`. TComponent has IInterface, as FPC's. Test: intfptr.
  - `raise E at Address` and `ExceptAddr`. Test: intfptr.
  - a virtual constructor called from another of the object's constructors ran the ancestor's, not the
    descendant's. Test: ctorself.
  - a body without its header (`constructor TFoo.Create;`) was taken for the first overload, not for the one without
    parameters; `procedure P; overload; forward;` after another P for that one's body. Test: ctorself.
  - `nil` for overloads with TObject and Pointer was refused as ambiguous: the untyped pointer's, as FPC. Test: intflist.
  New in the run time: TInterfaceList, `ShowException`, `OnShowException`, TEventType, `GetEnvironmentVariableCount`,
  `GetEnvironmentString`, `IsConsole`, `BackTraceStrFunc`.
  All of it run on Windows (182), Linux x64 (193), FreeBSD x64 (192), the web (178), TOS (178); the new tests and those near
  them (42) on NetBSD riscv64 and Linux riscv32.
- 2026-12-27: images (group 5): `fpimage` (colours, palettes, TFPMemoryImage, the compact images, the handlers),
  `fpreadpng`/`fpwritepng`, `fpreadjpeg`/`fpwritejpeg`, `fpreadbmp`/`fpwritebmp`, with `pngcomn`, `bmpcomn` and `fpimgcmn`.
  All in Pascal, so on every target; PNG over our zlib. JPEG is in a unit of ours, `gxjpeg` (baseline and progressive,
  read and written), whose arithmetic follows the Independent JPEG Group's library: this software is based in part on the
  work of the Independent JPEG Group. Tests: fpimage1, fpimgpng, fpimgjpg, fpimgbmp.
  Compared with FPC 3.2.2: 95 PNG files read the same; 864 JPEG files written byte for byte the same; 68 JPEG files, in
  6 ways each, read the same but for what follows; bitmaps of 1 to 24 bits written byte for byte the same. 1,530
  damaged files, also with range checks: read or refused, no crash (FPC has access violations).
  Where FPC 3.2.2 goes wrong and gxPascal does not:
  - PNG: grey with alpha is written as black; a line filter chosen in DetermineFilter spoils the line.
  - BMP: the reader turns round the alpha the writer stores (32 bits); wrong pixels for masks of 10 bits, for a long
    header with masks, for a gap before the pixels, and for runs that skip (skipped pixels are colour 0 here; Windows
    makes them black). Checked against Windows' own decoder.
  - CreateWebSafePalette makes one colour; `UsePalette := False` leaves garbage in the pixels.
  Other differences: a grey JPEG is not dithered (it is as Windows reads it); CMYK is worked out from the inks, always
  as Adobe's programs store it; a JPEG error says why ("JPEG error: ..."); where a cut file's data ends, one block can
  differ; ImageSize of an empty file is 0 x 0.
  Not there: the other formats (GIF, TIFF, TGA, PNM, XPM, PCX), `fpcanvas` and what draws with it, `fpquantizer`,
  `fpditherer`.
  Found on the way, in the compiler and run time, all fixed. Test: fpcnames.
  - a character of a list's string, `List[I][2]` (of any indexed property), did not compile.
  - `a <> b` of records with only an operator `=`; a property that reads or writes a field within a record field
    (`read FPoint.X`); a function whose result is a routine, called without parentheses (`FDecide := DecideWhat`);
    `P := GetMem(Size)`.
  - the C compiler was free to break programs that reuse memory under another type (`@Buffer`, `absolute`, a pointer's
    cast), and did: compressing (TCompressionStream, TZipper) failed on RISC-V, "stream error". A program's C is now
    compiled with `-fno-strict-aliasing` everywhere, on the web with `-fwrapv` too. AESBuilder needs it in its targets'
    `gxflags`, GemX in its own build of gxPascal programs.
  - on TOS a Single or Double kept the 68881's extra digits after an assignment (`-fexcess-precision=standard`).
  - `coff_t` and zlib's `z_off_t` were 32 bits on 32-bit BSD, GemX and Linux riscv32, where C's are 64.
  The RISC-V rounds had left out the zlib tests; they run all tests from now on.
  New in the run time: SarShortint, SarSmallint, SarLongint, SarInt64; TByteArray, TWordArray and their pointers;
  TSmallPoint; Point, Rect, Bounds, PointsEqual, InvalidPoint and the types by `uses Classes` alone.
  All of it run on Windows (187), Linux x64 (198), FreeBSD x64 (197), the web (183), TOS (183), NetBSD riscv64 (197) and
  Linux riscv32 (198, but for 5). Those 5 are the test machine's: Pascal's locale and vartest and Basic's locale and
  strings, as its small Linux has no locales, and Basic's classes, where QEMU 11.1.0 finds two equal registers unequal after
  `li a3,1; mul; mulh; srai` in one block (right when a jump stands before them).
- 2026-12-27: PDF (group 5, its last): `fppdf`, with `fpparsettf`, `fpttf`, `fpttfsubsetter`, `fpfonttextmapping` and
  `fpttfencodings`. All in Pascal, so on every target. The colour profile for PDF/A is the ICC's sRGB2014, with its
  notice. Tests: fppdf1, fppdf2, fpttf1 (they make their own small TrueType font) and rtlgap5.
  Compared with FPC 3.2.2: its example program (8 pages, 5 settings) and one of our own (every drawing call, 7 settings)
  give the same PDF but for what follows; Windows' own reader draws the example's pages alike. Of FPC's own 70 tests of
  `fppdf`, run from outside the repository, 65 pass; 2 need a font that is not here (FPC fails them too), 1 wants a name
  with bare parentheses, which is no valid PDF, 1 the exact size of compressed data, 1 a number written `1234567.00`.
  500 pages of text take as long as in FPC.
  Where FPC 3.2.2 goes wrong and gxPascal does not:
  - text in Infos and in the outline that is not Latin-1 is written as `?`; here as UTF-16.
  - the width table and the map back to Unicode take a TrueType text's characters byte by byte.
  - `/Prev` in the outline and the page a document opens at point to the wrong object; with a second section a page has
    the size and the links of the one before it.
  - a CreationDate that was never set is written, as 1899; a document saved twice comes out wrong the second time.
  - a raw grey JPEG is said to be RGB; the subset of a font with a composite glyph cannot be read back.
  - an underline is left out under rotated text and text in a TrueType font; its place and thickness follow the font here.
  - a name with a space, a parenthesis or the like, and a space in a link, are escaped.
  Found on the way, in the compiler and run time, all fixed (test rtlgap5):
  - variables of a routine with a value (`var N: Integer = 5;`).
  - a property whose getter is one of several routines of that name.
  - `FormatFloat` followed Basic's rules: a point with no digits after it, `%` as times a hundred, no `;` parts for
    numbers below 0 and for 0. It follows Pascal's now.
  New in the run time: BEtoN, NtoBE, LEtoN, NtoLE, UnicodeCharToString and its kin, GetLocalTimeOffset,
  LocalTimeToUniversal, UniversalTimeToLocal, RPos, RPosEx, `soFromBeginning` and its kin, ApplicationName, VendorName.
  All of it run on Windows (191), Linux x64 (202), FreeBSD x64 (201), the web (187), TOS (187), NetBSD riscv64 (201) and
  Linux riscv32 (202, but for the 5 named above).
- 2027-01-02: what newer Delphi has, in four parts. Not in Free Pascal 3.2.2 for the most part, so there is no comparison
  with it: written from Delphi's documentation and the formats' own.
  - Units: `UITypes`, `IOUtils`, `RegularExpressions` (and `RegularExpressionsCore`), `JSON`, `Hash`, `NetEncoding`, `Zip`,
    `Character`, `TimeSpan`, `Diagnostics`, `Masks`, `ShellAPI`, `ImgList`, `PngImage`, `Jpeg` and smaller ones, by their dotted names
    too (`System.IOUtils`, `Vcl.Forms`). `5.ToString`, `S.Length`, `S.Split(...)`: the helpers of numbers, Boolean and strings.
    Strings are UTF-8 here, so indexes and lengths count bytes.
  - `Threading`: TTask, IFuture, TParallel.For, TThreadPool; `SyncObjs` has TMonitor, TLightweightEvent, TSpinLock and their
    kin. A web page has no threads: a task runs as it starts. Syntax: texts over several lines (three quotes), `1_000`,
    `if` as an expression, `not in`, `is not`, `NameOf`.
  - Databases: `DBClient` and `Provider` (TClientDataSet, TDataSetProvider: change log, aggregates, groups, Delphi's XML
    files; not Delphi's binary .cds, nested datasets or remote servers) and, besides SQLite, SQLDB's connections:

    | Database | Units | Library, loaded as a connection opens | Tried with a server |
    |---|---|---|---|
    | MySQL, MariaDB | `MySQL80Conn` ... `MySQL41Conn`, `MariaDBConn` | libmariadb or libmysql | MariaDB 12.3 |
    | PostgreSQL | `PQConnection` | libpq | PostgreSQL 15.20, on Linux |
    | Firebird | `IBConnection` | fbclient | Firebird 3.0.11, on Linux: with its server and without |
    | SQL Server, Sybase | `MSSQLConn` | FreeTDS's DB-Library | not yet (the library is loaded, and says that there is no server) |
    | Oracle | `OracleConnection` | OCI (Instant Client) | not yet |

    FireDAC stays out (the user, 2027-01-01).
  - Components: TTaskDialog (Windows' own there; AESXCL's form elsewhere), TMediaPlayer (`MPlayer`: what MCI plays on Windows,
    WAV files on Linux, GemX and the BSDs, what the browser plays on the web, nothing on TOS), TGIFImage (`GIFImg`: frames, animation, writing),
    TChart (`TeEngine`, `Series`, `Chart`, `TeeProcs`: lines, areas, points, bars upright and across, beside each other or stacked, pies and
    rings, by TeeChart's names, with our own drawing; one axis of values, no 3D, no zoom, no printing). `dfmimport` keeps all four.
    TPicture takes other formats (RegisterFileFormat).
  Found on the way: a component that makes controls of its own as it is made lost them, and the program could crash as it
  ended, when it came from a form's file (gxPascal's form library: `npg_move_children`).
  Tests: dotunits, numhelpers, syntax13, ioutils1, tregex, regexengine1, sysjson, hashunit, netencode, zipunit, unichars, timespans,
  datetimes, uitypes1, tasks1, tasks2, monitors, syncobjs2, cds1 and its kin, sqlconns1; gui: taskdlg, gifpics, mediaplay, charts; delphi: studio.
