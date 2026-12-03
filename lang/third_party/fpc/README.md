# Free Pascal sources used by gxPascal

From Free Pascal's sources, tag `release_3_2_2` (github.com/fpc/FPCSource):

| here | there |
|---|---|
| `objects/objects.pp` | `packages/rtl-extra/src/inc/objects.pp` |
| `fv/` | `packages/fv/src/` (Free Vision) |
| `rtl-console/` | `packages/rtl-console/src/inc/` (the Video, Keyboard, Mouse and Crt units' common parts) |
| `examples/testapp.pas` | `packages/fv/examples/testapp.pas` |
| `demo/graph/` | `demo/graph/` (fpctris, mandel: the Graph unit's tests) |

From Free Pascal's main branch (gitlab.com/freepascal.org/fpc/source, December 2026), which has
Pure Pascal's `Gem` and `Tos` units that 3.2.2 lacks:

| here | there |
|---|---|
| `tosunits/` | `packages/tosunits/src/` (AES, VDI, GEMDOS, BIOS, XBIOS, Gem, Tos ...: Atari's GEM Pascal on GemX) |

Licence: Free Pascal's run-time library and packages licence, the GNU LGPL 2.1
(`COPYING.LGPL`) with the static linking exception (`COPYING.FPC`).

gxPascal's changes are marked `{$ifdef GXPASCAL}` (gxPascal defines GXPASCAL);
everything else is as Free Pascal has it. The platform parts of Video, Keyboard,
Mouse and Crt are gxPascal's own (`rtl/`, `src/nprt/`). In `tosunits/` they put the
68000's traps on GemX's libaes, libvdi and libtos, and fit GemX's 64-bit structures
(pointers four words in the AES's arrays, `long` fields pointer-sized, GemX's basepage and DTA).
