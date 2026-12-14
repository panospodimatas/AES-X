# AES Everywhere

🌐 **Website: [panospodimatas.github.io/GemX/aesx](https://panospodimatas.github.io/GemX/aesx/)** · 🗺️ **[Roadmap](https://panospodimatas.github.io/GemX/#roadmap)**

A compiler suite on LLVM, an AES-based GUI library (AESXCL, the AES eXtra Component Library), and
later an IDE (AESBuilder), so that one source program runs natively on Windows, Linux, macOS and the
BSDs, and on GemX, in each system's own current look.

<p align="center"><a href="https://panospodimatas.github.io/GemX/aesx/"><img src="https://panospodimatas.github.io/GemX/images/gemx-desktop.png" alt="The GemX Desktop with Calendar, Notepad and Activity open: three AESXCL programs" width="90%"></a></p>
<p align="center"><em>On GemX: Calendar, Notepad and Activity, each an AESXCL program.</em></p>

## Goal (the user, 2026-12-02)

- Compile legacy Atari programs from their Pure C sources (not 68k binaries) and run them.
- Compile and run AES programs as on GemX.
- Use AESXCL, the VCL toolkit on the AES, to make apps in C++Builder style.
- Run the apps natively on Windows, Linux, macOS and BSD, and in the browser, from the same source
  code.
- Pascal with Turbo Pascal (Pure Pascal), Delphi style and compatibility, Personal Pascal and ST
  Pascal modes; ObjectGEM or the VCL toolkit.
- Visual Basic 6 (the base, as NappBasic has it now: forms, events, control arrays, the VB6
  project importer), with HiSoft BASIC and GFA BASIC modes.
- All the language capabilities NappBuilder has today, without NAppGUI.

## The idea

- **One interface:** the AES (and VDI) API. Each OS supplies its native equivalent underneath:
  windows, events, menus and dialogs from the OS, drawing from the OS's own graphics where that
  is the better fit (GDI on Windows) and cairo elsewhere. On GemX the AES is the real one.
- **One toolkit:** AESXCL, the VCL's widgets on the AES, in C, C++ (C++Builder style), Pascal
  (Delphi style) and Basic (Visual Basic style), drawn in each system's current theme.
- **An SDK first:** headers, a library and a build command, for the command line and any editor
  (Geany, for example).
- **Then an IDE:** AESBuilder, like NappBuilder (form designer, Object Inspector), on the same SDK.
- **Atari dialects:** each language also accepts the dialects Atari programmers know.

## Languages

| Language | Base | Atari dialects |
|----------|------|----------------|
| C | NappBuilder's C (llvm-mingw) | Pure C |
| BASIC | NappBasic (Visual Basic 6, BASIC to C, no COM) | HiSoft BASIC, GFA BASIC |
| Pascal | NappPascal (Delphi-style Object Pascal to C) | Pure Pascal, ST Pascal Plus, Personal Pascal (and Turbo Pascal as `{$MODE TP}`) |

Atari libraries come with the dialects and work on top of them: for Pascal, the GEM units,
GEMSUBS/AUXSUBS and ObjectGEM (an object-oriented GEM framework).

## Status

- A0 done: the spike, the audits and the report (`doc/a0-report.md`, `spike/`); branch `a0`.
- A1 done: the AES's server for Windows with native frames, the VDI on GDI (`doc/a1-report.md`);
  branch `a1`.
- A2 in progress (branch `a2`): AESXCL's core and simple components (`aesxcl/`), Windows's current
  look (`spike/look_win.c`), the editor object's additions (`spike/aesx/`).
- The plan: `doc/proposal.md`.

## Related

- GemX: the operating system.
- NappBuilder, NappBasic, NappPascal: the IDE and the two compilers.
- NAppGUI: the toolkit AESXCL replaces.

## Licence

GPL-2.0-or-later (`LICENSE`). Third-party code keeps its own licence, named beside it.
