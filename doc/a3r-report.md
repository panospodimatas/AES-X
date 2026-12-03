# A3r: GEM resources as AESXCL forms (2026-12-03)

A dialog made in a GEM resource editor runs as an AESXCL form on Windows, its controls named by the editor's names,
its handlers attached by those names or by object number. Its menu trees become main menus.

```c
if (!ax_rsc_load("DEMO.RSC"))               /* rsrc_load, and the names file beside it */
    return 1;
AxControl *dlg = ax_form_from_rsc(ax_rsc_tree_index("OBJDIAL"));
ax_menu_from_rsc(dlg, ax_rsc_tree_index("MENUTREE"));
ax_on_click(ax_find(dlg, "CHECKBUT"), CheckClick, NULL);         /* by the editor's name */
ax_on_click(ax_rsc_control(dlg, 16), EndeClick, NULL);           /* or by object number */
int mr = ax_show_modal(dlg);                /* an EXIT button closes it */
int exit_obj = ax_rsc_exit_object(dlg);     /* which one, as form_do's answer */
```

`ax_form_load_rsc(path, tree)` does the first two steps at once. `ax_form_from_tree` and `ax_menu_from_tree` take
a program's own `OBJECT` arrays (a `.RSH`, or trees built in code) with names by object number.

## The names

The resource is read by the AES's own `rsrc_load`, an Atari file (big-endian) or a PC one, its strings made UTF-8.
It stays the program's resource as in GEM, so `rsrc_gaddr` still reaches its free strings and alerts. The names come
from the editor's file beside it, tried in ORCS's order:

| File | Editor | Layout (as ORCS reads it: rscview's `src/fileio.c`) |
|------|--------|-----|
| `.RSO` | ORCS | `RSOH`, header size; comments; trees (index, kind, name) and their objects (number, name) |
| `.HRD` | Interface, ResourceMaster, ORCS | header of 8 (version 1); entries: kind, tree, object, name to a 0 |
| `.DFN` | DRI's RCS 1 | records of 14: count (little-endian), object, tree, kind, tree/object, name in 8 |
| `.DEF`, `.RSD` | DRI's RCS 2, K-Resource | records of 16: count, flags, tree, object, tree/object, kind, name in 8 |
| `.H` | any editor's C output | `#define NAME n`, the comment saying a tree's kind or the object's tree ("in tree", "dans l'arbre", "im Baum") |

With no names file, a tree is a menu when it has titles, otherwise a dialog, and its objects are named `Obj<n>`.

## The layout

GEM lays a dialog out on its 8x16 font's cells: every button, check box and field is one 16-pixel row, too low for
the system's own controls. So a row is made as high as a system control needs (the UI font's line + 9: 25 pixels
with Windows's 9-point Segoe UI) and positions and containers grow down with it. A one-row control gets its native
height (a button 23 to 25, a field 23), centred in its row. Across, GEM's 8 pixels a character stay. The form is as
large as all its objects (some reach past the root's box), with a small margin. When a menu bar wraps onto more lines
than a window's size allowed for, the shell grows the window to keep its work area.

## Objects to components

| GEM | AESXCL |
|-----|--------|
| `G_BUTTON`: EXIT, TOUCHEXIT or plain | TButton. DEFAULT is Default and mrOK. A Cancel (by its text, in several languages) is Cancel and mrCancel. Any other EXIT is ModalResult 100 + its object |
| `G_BUTTON`: SELECTABLE alone; with RBUTTON | TCheckBox; TRadioButton (SELECTED: Checked) |
| MagiC's group frame (`G_BUTTON`, WHITEBAK, high byte 0xFE); a `G_BUTTON` not clicked and higher than a row (WinDom's and FlyDials' frames) | TGroupBox, its text the title |
| `G_STRING`, `G_TEXT`, `G_FTEXT` not editable | TLabel (its justification) |
| `G_BOXTEXT`, `G_FBOXTEXT` not editable | TPanel with its text |
| `G_FTEXT`, `G_FBOXTEXT` EDITABLE | TEdit: the template's `_`s are its MaxLength, the text before them a label; RCS's `@` an empty text |
| `G_BOX`, `G_IBOX` | TPanel (an IBOX's without a frame), its children in it |
| `G_BOXCHAR` | a TButton of its character when clickable, else a TLabel |
| `G_IMAGE`, `G_ICON` | TImage (GEM's colours; an icon's mask and text) |
| `G_EDIT` (MagiC) | TMemo |

DISABLED and HIDETREE become Enabled and Visible. Shortcuts come from MagiC's underline (the state's high byte) and
from FlyDials' and WinDom's `[` before a letter (`[[` is a `[`). In a menu tree, an item's `^O` becomes the shortcut
Ctrl+O; dashed lines become separators; the desk menu's accessory places after its first line are dropped. The AI
view gives each control its `rscObject`.

## Tests

The new checks (`spike/test.ps1`, resources in `spike/testdata/rsc`, see its `SOURCES.md`):

- `rsc-list`, `rsc-windom`, `rsc-rso`, `rsc-noname`: the trees and their kinds from a C header (CF-Lib's, English;
  WinDom's, French), ORCS's `.RSO` and none (FlyDials').
- `rsc-dialog`: CF-Lib's OBJDIAL with its menu bar, driven by the editor's names: a check box, a radio button, a
  typed field, then its EXIT button. It closes with ModalResult 108 and exit object 8 (EXITBUT); the AI view shows
  each class and `rscObject`.
- `rsc-hrd`, `rsc-def`, `rsc-dfn`: the same dialog named by each binary format. The test writes these files itself
  in ORCS's layouts, since no editor-made sample was at hand.

All 26 checks pass. `dates-dialogs`, which waits for Windows's own file dialog, failed once out of three runs.

## Not yet

- Extended object types (a library's own kinds in `ob_type`'s high byte) are made as their base type; frames are
  recognised (above), the rest (CF-Lib's and FlyDials' pop-up buttons, for one) are not.
- Windows's proportional font is wider than GEM's 8-pixel cells, so a long label set close to its neighbour may
  touch it.
- An edit's template literals inside the field (`__.__.__`) and its validation string (`te_pvalid`) are not applied.
- Free strings and alerts are left to `rsrc_gaddr` and `form_alert`, as before.
