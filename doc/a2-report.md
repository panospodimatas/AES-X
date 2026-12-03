# A2 report (2026-12-03)

A2 makes AESXCL's core and its simple components, as AES objects, and a C form runs on Windows in
Windows's own look, built from the command line. The user's decisions during A2 (2026-12-03): the name
AESXCL (was AESVCL); each OS's current theme on every platform; each OS's native menus; the SDK first
(command line and any editor), AESBuilder later. They are in `proposal.md`.

## A2a: Windows's current look (`spike\look_win.c`)

- **The theme from Windows:** GemX's `struct theme` (what the AES draws with) filled from the system
  colours, DWM's accent, the message font (Segoe UI 9pt) and Consolas; `look()` calls
  `aes_native_theme()` (a patch to `look.c`). The AES's system font is the theme's UI font, not Noto Sans
  by name (a patch to `objc.c`).
- **The standard objects by the visual styles:** `objc.c`'s `draw_one` asks `aes_native_draw()` first:
  push buttons (normal, hot, pressed, default, disabled), MagiC's styled check boxes (with the mixed
  state) and radio buttons, MagiC's group frames; the editor object asks `aes_native_edit()` for an edit
  field's border. Drawn into the framebuffer through the AES's clip and marked for the windows.
- **Focus and hot:** AESXCL tells the look which object has the focus (the focus rectangle, the default
  ring moving to a focused button) and which is under the mouse.

## A2b: AESXCL (`aesxcl\`)

- **`aesxcl.h`:** a plain C API with no AES or OS header: `AxControl`, `ax_create`, the VCL's
  properties (`Caption`, `Text`, `Left`/`Top`/`Width`/`Height`, `ClientWidth`, `Align`, `Anchors`,
  `Enabled`, `Visible`, `TabOrder`, `TabStop`, `Tag`, `Default`, `Cancel`, `ModalResult`, `Checked`,
  `State`, `AllowGrayed`, `ReadOnly`, `MaxLength`, `PasswordChar`, `SelStart`, `SelLength`, `SelText`,
  `Alignment`, `AutoSize`, `FocusControl`, `BevelOuter`, `BorderStyle`, `Position`, `KeyPreview`) and
  events (`OnClick`, `OnDblClick`, `OnChange`, `OnEnter`, `OnExit`, `OnKeyPress`, `OnKeyDown`,
  `OnResize`, `OnShow`, `OnHide`, `OnClose`, `OnCloseQuery`); `ShowModal`, `Close`, `SetFocus`, the
  clipboard calls.
- **Components:** form (an AES window; its client the root `G_BOX`), label (`G_TEXT`, or MagiC's styled
  `G_STRING` with its shortcut), button (`G_BUTTON`), edit (the editor object), check box and radio
  button (MagiC's styled `G_BUTTON`s), panel (`G_BOXTEXT`, its bevel the AES's 3D), group box (MagiC's
  frame). One object tree per form, built again when controls come or go.
- **Behaviour:** VCL's Align (top, bottom, left, right, client) and Anchors; the focus in TabOrder
  (Tab, Shift+Tab, a group's checked radio only, arrows among radios and buttons); Alt with a caption's
  letter (a label gives its `FocusControl` the focus); Return clicks the focused or the default button,
  Escape the cancel one, Space the focused one; a button clicked when the mouse is let go over it;
  `AutoSelect` (Tab selects an edit field's text); modal forms with `ModalResult`; the main form's
  closing ends the program.

## The editor object's additions (`spike\aesx\`)

GemX's `G_EDIT` gets, as `edit_x_*` calls (`aesx_edit.h`): one line scrolled by pixels; the selection
(Shift with the arrows, Home, End, the mouse; a double click's word; Ctrl+A) drawn in the theme's
colours and replaced by what is typed; words (Ctrl with the arrows, Ctrl+Backspace, Ctrl+Delete); the
clipboard through the scrap (Ctrl+C, X, V, Ctrl/Shift+Insert, Shift+Delete); read-only; a password
character; a maximum length; a field's frame; a count of changes (`OnChange`). A `G_EDIT` without a
mode is GemX's as it was. These go back into GemX at A7.

## A2c: native menus

`menu_popup` is the system's pop-up menu: libaes's `menu.c` flattens the box and the submenus
`menu_attach` gave it (`aesx\menu_native.inc`), and the shell shows it with `TrackPopupMenuEx`. The
menu bar was native already (A1a). The shell now keeps the mouse's place when a menu item is chosen, so a
program can open a pop-up beside the item (`hello.exe`'s Pop-up did not: the user saw it away from its
label).

## The SDK (`doc\sdk.md`)

`spike\out\sdk\`: `include\`, `lib\libaesxcl.a`, `bin\aesxcl-cc.cmd`, `fonts\`. `aesxcl-cc form1.c -o
form1.exe` in any folder gives a 2.1 MB program that needs only Windows's DLLs.

## Tests

`spike\test.ps1`, all passing: the A1 cases (menus, alerts, a `form_do` dialog, the native pop-up, the
Open dialog, the clipboard) and two AESXCL cases on `form1.exe`: typing into edit fields (`OnChange`),
Tab to the password field, a radio, a check box through its grayed state, Alt+H, a check box disabling a
group, a modal form closed with Return, Escape; and End, Ctrl+A, Ctrl+C (checked on the Windows
clipboard), Ctrl+V, and the window grown (`grow:`) with the Close button clicked where its anchors moved
it. New test steps: `type:`, `key:WORD,KSTATE`, `dclickw:`, `grow:`, `pick:`.

A fix in the shell: its key and button queues were apart, so a click could overtake keys typed before
it; they are answered in the order they came.

## Not done yet

- Windows's dark mode (Win32's controls have none of their own); high DPI (the AES's metrics are pixels).
- The hot look follows the mouse only over AESXCL's forms; a plain AES program's buttons do not light.
- A disabled group box's children keep their own look (as the VCL's do) but take nothing.
- A label's shortcut is underlined always (Windows hides it until Alt is pressed).
- Multi-line labels (`WordWrap`), `TMemo` (A3), and the components' descriptors (`ncdesc.c`) driving
  AESXCL (A3, A5).

## Next

A3: the complex components (lists, combo box, grids, tree view, tabs, menus as components, timers,
dialogs...) as `G_USERDEF` objects, and the descriptors.
