# AES-X

🌐 **Website: [panospodimatas.github.io/GemX/aesx](https://panospodimatas.github.io/GemX/aesx/)** · 🗺️ **[Roadmap](https://panospodimatas.github.io/GemX/#roadmap)**

GEM's AES, extended, everywhere (named AES Everywhere until 2026-12-05).

A compiler suite on LLVM, an AES-based GUI library (AESXCL, the AES eXtra Component Library), and
later an IDE (AESBuilder), so that one source program runs natively on Windows, Linux, macOS and the
BSDs, and on GemX, in each system's own current look.

<p align="center"><a href="https://panospodimatas.github.io/GemX/aesx/"><img src="https://panospodimatas.github.io/GemX/images/gemx-desktop.png" alt="The GemX Desktop with Calendar, Notepad and Activity open: three AESXCL programs" width="90%"></a></p>
<p align="center"><em>On GemX: Calendar, Notepad and Activity, each an AESXCL program.</em></p>

## Goal (the user, 2026-12-02)

- Compile legacy Atari programs from their Pure C sources (not 68k binaries) and run them.
- Compile and run AES programs as on GemX.
- Use AESXCL, a component library on the AES modelled on the VCL, to make apps in C++Builder style.
- Run the apps natively on Windows, Linux, macOS and BSD, and in the browser, from the same source
  code.
- Pascal with Turbo Pascal (Pure Pascal), Delphi style and compatibility, Personal Pascal and ST
  Pascal modes; ObjectGEM or AESXCL.
- Visual Basic 6 (the base, as NappBasic has it now: forms, events, control arrays, the VB6
  project importer), with HiSoft BASIC and GFA BASIC modes.
- The suite's two compilers are **gxBasic** and **gxPascal** (the user, 2026-12-03): NappBasic and
  NappPascal carried over onto AESXCL.
- **gxAda** is the third (the user, 2026-12-23): full standard Ada, GNAT's front end on LLVM (`lang/doc/gxada.md`).
- All the language capabilities NappBuilder has today, without NAppGUI.

## The idea

- **One interface:** the AES (and VDI) API. Each OS supplies its native equivalent underneath:
  windows, events, menus and dialogs from the OS, drawing from the OS's own graphics where that
  is the better fit (GDI on Windows) and cairo elsewhere. On GemX the AES is the real one.
- **One toolkit:** AESXCL, components modelled on the VCL's, on the AES, in C, C++ (C++Builder style), Pascal
  (Delphi style), Basic (Visual Basic style) and Ada, drawn in each system's current theme.
- **An SDK first:** headers, a library and a build command, for the command line and any editor
  (Geany, for example).
- **Then an IDE:** AESBuilder, like NappBuilder (form designer, Object Inspector), on the same SDK.
- **Atari dialects:** each language also accepts the dialects Atari programmers know.

## Languages

| Language | Base | Atari dialects |
|----------|------|----------------|
| C | NappBuilder's C (llvm-mingw) | Pure C |
| BASIC | **gxBasic**, from NappBasic (Visual Basic 6, BASIC to C, no COM) | HiSoft BASIC, GFA BASIC |
| Pascal | **gxPascal**, from NappPascal (Delphi-style Object Pascal to C) | Pure Pascal, ST Pascal Plus, Personal Pascal (and Turbo Pascal as `{$MODE TP}`) |
| Ada | **gxAda**, GNAT's front end on LLVM (Ada 2022; AESXCL as tagged types; Windows x64 and Linux x64 so far) | none |

Atari libraries come with the dialects and work on top of them: for Pascal, the GEM units,
GEMSUBS/AUXSUBS and ObjectGEM (an object-oriented GEM framework).

## Status

- A0 done: the spike, the audits and the report (`doc/a0-report.md`, `spike/`); branch `a0`.
- A1 done: the AES's server for Windows with native frames, the VDI on GDI (`doc/a1-report.md`);
  branch `a1`.
- A2 done: AESXCL's core and simple components (`aesxcl/`), Windows's current look
  (`spike/look_win.c`), the editor object's additions (`spike/aesx/`), the SDK (`doc/sdk.md`).
- A3 done (branch `a3`): the complex components, menus, dialogs, actions, the AI view, and NappBuilder's
  descriptor table running on AESXCL: all 62 components made by class name, their 675 members reached by
  name (`doc/a3-descriptors.md`).
- A4 done: C++Builder's classes over AESXCL (`aesxcl.hpp`; the components' classes generated from the descriptors),
  forms loaded from `.dfm`/`.xfm` files at run time, a C++Builder project building unchanged with the SDK's
  `aesxcl-c++` (`doc/a4-report.md`).
- A3r done: GEM resources (`.RSC`) as AESXCL forms and menus, named by the resource editor's names file
  (`.RSO`, `.HRD`, `.DEF`, `.DFN`, `.H`) (`doc/a3r-report.md`).
- A5 (in progress): gxBasic and gxPascal on AESXCL. gxBasic's forms run on AESXCL (`gx/`); the two
  compilers, their run times, units and tests moved here from NappBuilder (`lang/`, 2026-12-03). Forms
  will be `.xfm` (the user, 2026-12-03): `.nform` goes, and in the end NappBuilder, NAppGUI and NappAES go
  too; GemX's NAppGUI programs get rewritten on the AES-X SDK.
- The plan: `doc/proposal.md`.

## Trademarks

C++Builder and Delphi are trademarks of Embarcadero Technologies, Inc., and VCL is the name of their component
library; Visual Basic is a trademark of Microsoft Corporation. AES-X is not affiliated with or endorsed by either
company. Their names are used here only to say what AES-X is compatible with: `vcl.h`, the VCL's class and property
names and Delphi's form format are there so existing projects build, and AES-X contains none of their code.

## Related

- GemX: the operating system.
- NappBuilder, NappBasic, NappPascal: the IDE and the two compilers that AESBuilder, gxBasic and
  gxPascal come from.
- NAppGUI: the toolkit AESXCL replaces.

## Licence

GPL-2.0-or-later (`LICENSE`). Third-party code keeps its own licence, named beside it.
