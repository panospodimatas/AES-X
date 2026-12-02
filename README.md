# AES Everywhere

A compiler suite on LLVM, an AES-based GUI library (AESVCL), and an IDE, so that one source
program runs natively on Windows, Linux, macOS and the BSDs, and on GemX.

## Goal (the user, 2026-12-02)

- Compile legacy Atari programs from their Pure C sources (not 68k binaries) and run them.
- Compile and run AES programs as on GemX.
- Use AESVCL, the VCL toolkit on the AES, to make apps in C++Builder style.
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
- **One toolkit:** AESVCL, the VCL's widgets on the AES, in C, C++ (C++Builder style), Pascal
  (Delphi style) and Basic (Visual Basic style).
- **One IDE:** NappBuilder, ported off NAppGUI onto AESVCL.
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
- A1a in progress: the AES's server for Windows with native frames (`spike/aes_win.c`); branch `a1`.
- The plan: `doc/proposal.md`.

## Related

- GemX: the operating system.
- NappBuilder, NappBasic, NappPascal: the IDE and the two compilers.
- NAppGUI: the toolkit AESVCL replaces.
