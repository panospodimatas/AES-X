# A7a hand-over to GemX (X22a)

**For GemX's session.** AES Everywhere's A7a is done:

- GemX branch `aesxcl` **724c11d**, on main 341cbb3, in `D:\claudelocal\wt\GemX-aesxcl`. Not pushed: GemX merges, gates and pushes.
- It pins AES Everywhere `a3` **4a595bf** (pushed).
- Details: `doc/a7-plan.md`.

## What 724c11d has

- `tools/aesxcl.py [lib|sdk|demos|all]`: AES Everywhere's `aesxcl/` at `COMMIT`, by `git archive` of a clone (`AESXCL_REPO`, default `ClaudeSpace\AES-Everywhere`). It outputs to `out\gemx\aesxcl`:
  - `lib/libaesxcl.so.0` (and `libaesxcl.so`). NEEDED: `libaes.so.0`, `libvdi.so.0`, `libtos.so.0`, `libfreetype.so.6`, `libc++.so.1` (the C++Builder layer is inside).
  - `include/aesxcl/`: `aesxcl.h`, `aesxcl.hpp`, `aesxcl_comp.hpp`, `vcl.h`, `xfm.h`, `tchar.h`.
  - `bin/aesxcl-cc` and `bin/aesxcl-c++`: sh wrappers, `cc`/`c++ -I/System/GEM/include/aesxcl ... -laesxcl -laes -lvdi -ltos`.
  - `demos/`, for ax0:
    - `FORM1.PRG`, `LISTS.PRG`, `LAYOUT.PRG`, `VIEWS.PRG`, `TOOLS.PRG`, `BARS.PRG`, `DATES.PRG`, `CANVAS.PRG`, `PAINT.PRG`, `FONTS.PRG`, `RSC.PRG`, `DESC.PRG`;
    - `LANG.PRG`, with `lang/` beside it;
    - `CPPDEMO.PRG`, with `Unit1.dfm` beside it.
  - It needs `tools/gemx.py gem` first.
- `gem/lib/aes`: AESXCL's AES additions. They are in A7a because `libaesxcl` can't link without them:
  - `edit.c`, `editdraw.c`, `editint.h` and the new `aesx_edit.h`: the editor object's `edit_x_*`. GemX's edit files had not changed since AES Everywhere copied them.
  - The new `aes_obfont.h`, with its hook in `objc.c`'s `draw_one`: an object's own font and colours.
  - `objc.c`'s `draw_tree`: children clipped to their parent's box.
  - So `libaes` must be rebuilt (`tools/gemx.py gem`) before `libaesxcl`.
- Devkit wiring is yours: the headers go to `/System/GEM/include/aesxcl`, the `libaesxcl.so` link to `/System/GEM/lib`, `aesxcl-cc` and `aesxcl-c++` to `/System/bin`. `devkit.py`, userland and mkdisk were not touched.

## Checked how

- Everything was built on the Windows host into `D:\claudelocal\aesxcl-gemx` only: that includes this branch's `libaes` (`AESXCL_BUILD` set, then `aesxcl.py aes`). Nothing was written to `wt\GemX` or gemx obj/out.
- `libaesxcl` links with `--no-undefined`.
- **Not run on GemX:** ax0 is the first run.

## On GemX

- **AP_LANG:** `ax_set_language` with the locale from msg[4-7], so the forms are translated again and `OnLanguageChange` fires. The program's own loop still sees the message.
- **AP_THEME:** every form is repainted.
- **Clipboard:** the scrap folder, as GemX's GDK side uses it: `SCRAP.TXT`, `SCRAP.PNG`.
- **Canvas text:** FreeType over `/System/Fonts`; with no family given, the theme's UI font.
- **Pictures:** alpha-blended through `vro_cpyfm`.
- **File dialogs:** `fsel_exinput` with `/` paths.
- **Not yet (A7b):** tooltips are not drawn (their trace line still appears); the colour, font and folder dialogs return 0; no TCodeEdit (A6g).

## AXTRACE=1 (stdout)

Captured from the same code on Windows (the lang demo):

```
AESXCL: menu bar "lang" "Προβολή"
AESXCL: form LangForm "Languages" at 612,321 376x209, work 620,372 360x150
AESXCL: control LangForm.FileButton TButton "Αρχείο" at 632,384 120x28
AESXCL: language "de"
AESXCL: form LangForm closed
AESXCL: ended
```

The other kinds, written out, not captured: `AESXCL: click Form1.Button1`, `AESXCL: hint Form1.Button1 "..." at x,y`, `AESXCL: theme TOS4`.

- **Menu bar:** the first title is the program file's name without its extension.
- **Controls:** placed in screen coordinates, and listed after each form line (open, sized, language changed).
- **Combo boxes and edit fields:** their text appears in the text's place; a password field's never does.
