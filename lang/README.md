# gxBasic and gxPascal

The two compilers of AES Everywhere besides C/C++ (LLVM): **gxBasic**, the language of Visual Basic 6, and
**gxPascal**, Object Pascal (Delphi's, Free Pascal's and Turbo Pascal's, with the Atari dialects). Both
translate to C, which clang builds with their run-time libraries. Programs with forms use AESXCL through gx
(`gx/`): gxBasic programs in VB6's style, gxPascal programs in Delphi's.

They came from NappBuilder (main `0fc6438`, 2026-12-03), where they were NappBasic and NappPascal. Their
history before that is NappBuilder's. Here they get the AES Everywhere names. NappBuilder, NAppGUI and NappAES
are being left behind. A form is an `.xfm`, the form file AESBuilder writes and the C++ layer loads: gxBasic reads
`name.xfm` beside `name.frm` for its controls, the program carries its text, and AESXCL makes the form from it.
vbimport writes VB6 forms as `.xfm`; `gx\tools\nform2xfm.ps1` turned NappBuilder's `.nform` files into `.xfm`
(gxPascal's forms follow in A5d).

## The tree

| | |
|---|---|
| `src/gxbasic` | gxBasic's compiler (a library: the tool, the VB6 importer and the IDE use it) |
| `src/gxpascal` | gxPascal's compiler, and the Delphi (`dfmimport`) and C header (`chimport`) importers |
| `src/gxrt` | gxBasic's run time (strings, Variants, files, formats, dates...): every gxBasic and gxPascal program links it |
| `src/nprt` | gxPascal's run time (the System unit's C, Crt, Dos, threads, RTTI...) |
| `src/bgi` | the Borland Graphics Interface: `<graphics.h>` for C, the Graph unit for Pascal |
| `src/ncomp/ncdialog.*` | the system's file, colour and font dialogs (VB6's CommonDialog) |
| `src/nform/nfplace.*` | dfmimport's placement of controls in grids (until gxPascal's forms are `.xfm`) |
| `rtl/` | gxPascal's units (System's Pascal side, SysUtils, Classes, the VCL's units...) |
| `tools/` | the programs: `gxbasic`, `gxpascal`, `vbimport`, `dfmimport`, `chimport`, `ncompgen`, `mkbgifont.py` |
| `tests/` | `basic.ps1`, `pascal.ps1` and their programs; `fpcref` (gxPascal against Free Pascal 3.2.2) |
| `examples/` | Basic, Pascal and BGI examples |
| `third_party/` | Free Pascal's Objects, Free Vision, console RTL and demos; ObjectGEM; the BGI's fonts' sources |

The components' table (`ncdesc.c`, `ncomp.h`) and the C API made from it (`ncompc.h`) are AESXCL's:
`aesxcl/ncomp`. `ncompgen` makes `ncompc.h` and the Pascal units' component classes from it; `build.ps1`
checks both are up to date.

## Building and testing

    .\build.ps1                 the compilers and the run-time libraries, into spike\out\lang
    .\tests\basic.ps1           gxBasic's programs and errors
    .\tests\pascal.ps1          gxPascal's programs, errors, C headers, Turbo Vision, the BGI
    ..\gx\build.ps1             gx (the forms' run time on AESXCL), then ..\gx\basic.ps1: gxBasic's forms

The run time's C API is `gx_` (`gx_sfree`, `GxVar`, `GXV_LONG`, `GXRT_LEAKS`: was NappBasic's `nb_`, renamed by
`tools\rename-gxrt.ps1`); gxPascal's run time keeps `np_`, the components' API `NCtl`/`nctl_`.
