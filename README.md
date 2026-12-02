# AES Everywhere

NAppGUI over AES on GemX, and NappBuilder as the IDE that builds for it in three languages,
each with its Atari dialects.

## The idea

- **One toolkit:** NAppGUI draws through AES/VDI on GemX (the NappAES layer, already in GemX).
  A program written for NAppGUI runs on the GEM desktop like any other GEM program.
- **One IDE:** NappBuilder builds for GemX x64 (and its other targets) from C, BASIC and Pascal.
- **Atari dialects:** each language also accepts the dialects Atari programmers know, so old
  source can be brought over and new source can look familiar.

## Languages

| Language | Base | Atari dialects |
|----------|------|----------------|
| C | NappBuilder's C (llvm-mingw) | Pure C |
| BASIC | NappBasic (Visual Basic 6, BASIC to C, NAppGUI forms, no COM) | HiSoft BASIC, GFA BASIC |
| Pascal | NappPascal (Delphi-style Object Pascal to C) | Pure Pascal, ST Pascal Plus, Personal Pascal (and Turbo Pascal as `{$MODE TP}`) |

Atari libraries come with the dialects and work on top of them: for Pascal, the GEM units,
GEMSUBS/AUXSUBS and ObjectGEM (an object-oriented GEM framework).

## Status

Planning. Nothing is built in this repository yet.

## Related

- GemX: the operating system.
- NappBuilder, NappBasic, NappPascal: the IDE and the two compilers.
- NAppGUI: the toolkit.
