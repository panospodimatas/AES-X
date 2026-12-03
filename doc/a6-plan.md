# A6: canvas, text and fonts, clipboard, printing, languages

The proposal's A6 is done when "the apps' needs are covered". The apps are GemX's 13 NAppGUI programs (rewritten on
the SDK in A11; about 10,700 lines: Notepad, Calendar, Music, Notes, Contacts, NetSurf, Reminders, Activity,
Archives, Preview, Movies, Screenshot, pimui) and AESBuilder. A survey of them (2026-12-03) found:

| Area | What the apps use |
|------|-------------------|
| Drawing | owner-drawn views (Calendar's grid, Movies, Preview): filled and stroked rectangles, lines, colours; RGBA pictures drawn each frame or page, scaled; scrolling content views; the mouse, the wheel, keys and size on a view; NetSurf and Notepad's Scintilla draw on the native context (cairo on GemX): gradients, alpha rectangles, off-screen ARGB pictures, clipping |
| Text, fonts | drawn text with alignment, wrapping (a width) and an ellipsis at the end; the system font at its regular and small sizes, bold, larger for titles; a control's own font (`label_font`); a named monospace font on a multi-line edit (Fira Code); multi-line edits |
| Clipboard | UTF-8 text only (GEM's `SCRAP.TXT` on GemX) |
| Printing | none yet; GemX has a print API (`dprint_*`) and Print to PDF as the default printer |
| Languages | a string pack per app, keyed by `TXT_*` ids, English the default; translations from gettext `.po` files (44 languages); the language from `LANG`, changed while the program runs (AP_LANG), its menus and dialogs re-labelled at once; some strings are `printf` formats |

What earlier phases left to A6: the members AESXCL keeps but shows nothing of (`doc/a3-descriptors.md`: hints,
fonts, a panel's colour, an edit's `TextHint`, `Alignment`, `WordWrap`, a draw grid's `OnDrawCell`, a colour box's
`Style`, a rich edit's styles, a web browser's page) and high DPI.

## Steps

| Step | Content |
|------|---------|
| A6a | **The canvas.** `AxCanvas` in AESXCL (`ax_canvas.c`, from gxPascal's A5d canvas): a picture of 0xAARRGGBB pixels drawn with TCanvas's rules (GDI's: pens, brushes, fonts, pen and copy modes, shapes, polygons, arcs, text, pictures, pixels), plus what the apps need beyond the VCL (text in a rectangle aligned, wrapped and trimmed with an ellipsis; pictures alpha-blended and scaled; alpha rectangles; gradients; clipping; the pixels themselves, for an engine that draws its own). A paint box's, an image's and a draw grid's cells' Canvas; bitmaps; PNG and BMP saved. gxPascal's Graphics and the C++ `TCanvas` on it. Text through the system (GDI on Windows; GemX's VDI fonts at A7). |
| | **A6a done 2026-12-03:** `aesxcl/ax_canvas.c` (the `ax_cv_*` calls in `aesxcl.h`), `ax_text_win.c` (GDI's text); a paint box paints through it, an image's canvas keeps its picture, a draw grid's `OnDrawCell` (`ax_on_draw_cell`, `ax_drawing_cell`; the descriptors' `DrawCol`, `FillCell`, `TextOut`, `Line`); gxPascal's `npc_*` and the C++ `TCanvas`, `TPen`, `TBrush`, `TBitmap`, `TRect`, `TPoint`, `OnDrawCell` on it; test `canvas` (20 checks) and `cpp-form`'s bitmap. |
| A6b | **Fonts, colours and the kept members.** A control's Font (name, size, style, colour) and Color; the system font's sizes; `Alignment`, `WordWrap`, `TextHint`, `MultiLine`; hints (tool tips); a colour box's Style. |
| | **A6b done 2026-12-03:** a control's Font (its own, or its parent's: ParentFont) and Color, drawn by the AES through one hook it asks for each object (`spike/aesx/aes_obfont.h`, patched into `objc.c`: the text's font and ink, the ground), by the native look's buttons, check boxes, radio buttons and group boxes (GDI's font, the theme's text in its colour), and by the editor object (`edit_set_font`, `edit_set_colour`; an edit's, a memo's, a combo box's); labels sized in their font; a label's WordWrap (drawn by the canvas, its height its lines'); an edit's and a combo box's TextHint and Alignment (`edit_x_hint`, `edit_x_align`); Hint as a tool tip (`spike/tip_win.c`, 0.6 s at rest, 5 s shown, a click or a key hides it; the VCL's short hint before a `|`); the member layer's Font.*, FontName/FontSize/FontBold/ForeColor (VB6), Color/BackColor, ParentFont, ParentColor, Hint/ToolTipText, TextHint, WordWrap; system colours by Windows's COLOR_ numbers both ways; the `.xfm` loader honours fonts (a form's stock Delphi font stays the system's). Kept: 68 to 15 (A6g's rich edit and web browser; a memo's WordWrap; an edit's MultiLine; a paint box's Scrollbars). Test `fonts`. |
| A6c | **Clipboard.** `TClipboard`: text (UTF-8) and pictures, whether it has a format, cleared; the AES's scrap on GemX. |
| | **A6c done 2026-12-03:** `aesxcl/ax_clip_win.c`: `ax_clipboard_has/text/set_text/picture/set_picture/clear` (text as CF_UNICODETEXT, `\n` lines; pictures as CF_DIBV5 with alpha and PNG, read back from PNG, then a 24- or 32-bit DIB; the AES's scrap follows the text by itself); C++ `TClipboard`/`Clipboard()` (AsText, HasFormat, Assign, GetBitmap); Pascal unit `Clipbrd` (AsText, HasFormat, Clear, `Clipboard.Assign(Bitmap)`, `Bitmap.Assign(Clipboard)`); gxBasic's `Clipboard.SetData`/`GetData` and `GetFormat(vbCFBitmap)`. Tests: pascal `cliptest`, basic `cliptest`, `cpp-form`'s clipboard lines (spike\test.ps1 puts the clipboard's text back). Also: a form's controls drawn and clicked at any depth (`AX_DEPTH`, AESBuilder's report). |
| A6d | **Languages.** A program's strings by id from `.po` files (the apps' 44 languages as they are), the language from the system or set while the program runs, a form's captions translated as it loads, and an event so a program re-labels what it made in code. |
| A6e | **Printing.** `TPrinter` (BeginDoc, a Canvas per page at the printer's resolution, NewPage, EndDoc), `TPrintDialog` and `TPrinterSetupDialog` (the system's), Print to PDF of AESXCL's own for systems without one. |
| A6f | **High DPI.** Windows's per-monitor DPI: the AES's metrics, the fonts and the pictures scaled. |
| A6g | **The rest:** a rich edit's styles (text runs on the canvas's text), a web browser (WebView2 on Windows), if time allows within A6; else they move to A11 with the apps that need them (no app needs rich text; NetSurf draws its own pages). |
