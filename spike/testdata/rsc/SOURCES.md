# Test resources (A3r)

GEM resource files made by Atari resource editors, used by `spike/test.ps1` to check `ax_rsc.c`:

| Files | From | Names file | Licence |
|-------|------|------------|---------|
| `cfdemo.rsc`, `cfdemo.h` | CF-Lib's demo (`third_party/cflib/demo/demo.rsc`, `demo.h` in GemX), made with ORCS 2.16 | a C header | LGPL-2.1 (CF-Lib) |
| `wddemo.rsc`, `wddemo.h` | WinDom's demo (`third_party/windom/demo/`), French names | a C header | LGPL (WinDom) |
| `flytest.rsc` | FlyDials' test (`third_party/flydials/test/FLYTEST.RSC`) | none | FlyDials' (as GemX carries it) |
| `fo_al.rsc`, `fo_al.rso` | rscview's sample (github.com/th-otto/rscview, `src/`), made with ORCS 2.18 | ORCS's `.RSO` | rscview's (GPL) |

The `.HRD`, `.DEF` and `.DFN` files the tests use are written by `test.ps1` itself, in the layouts ORCS reads
(rscview's `src/fileio.c`), since no editor-made sample of them was at hand.
