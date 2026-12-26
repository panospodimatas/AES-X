/* AESXCL: TCodeEdit -- a source-code editor (as Delphi's TSynEdit): Scintilla, the system's own on each platform
 * (Windows: Scintilla's Win32 window inside the AES window; GemX, Linux, the BSDs: GemX's Scintilla on cairo; macOS:
 * Scintilla's Cocoa view), its colours and font from the system's theme, the language's colouring from Lexilla.
 *
 * A program that has one includes this header and links Scintilla and Lexilla (aesxcl-cc does).  Its Text is
 * ax_set_text/ax_text; OnChange (ax_on_change) when the text changes, OnStatusChange when the caret, the selection
 * or the modified state does; Scintilla's own messages, the same on every system, through ax_code_send.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AXCODE_H
#define AXCODE_H

#include <stdint.h>
#include "aesxcl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* the languages it colours */
#define AX_CODE_ADA 1
enum { AX_LANG_TEXT, AX_LANG_C, AX_LANG_CPP, AX_LANG_PASCAL, AX_LANG_BASIC, AX_LANG_DFM,
       AX_LANG_ADA };                       /* (plain text where Lexilla's Ada lexer is not built in: GemX, Linux) */

void ax_code_set_language(AxControl *c, int lang);
int ax_code_language(const AxControl *c);
int ax_code_language_of(const char *path);          /* by the file's extension */
/* its colours (B14a): a scheme's name or path (aesxcl.h's ax_colors_*), NULL or "" the theme's; 1 the scheme found
 * (0: the theme's).  Its font is ax_set_font's: family NULL or "" and size 0 the system's (GemX the theme's mono
 * font, Windows Consolas 10, the Atari 8x16: there below 10 points the 8x8). */
#define AX_CODE_COLORS 1
int ax_code_set_colors(AxControl *c, const char *scheme);
const char *ax_code_colors(const AxControl *c);    /* as set; "" the theme's */
/* its scroll bars on GemX and the Atari: the window's own sliders when it fills the window's right edge (the
 * vertical one; from its top to its bottom but for tool and status bars) or its bottom edge (the horizontal one,
 * across its width), as a GEM program's own window scrolls -- decided as the form's window opens, the editor's own
 * bars again while it no longer fills that edge.  on 0: always its own bars.  (Windows: Scintilla's own, always.) */
#define AX_CODE_WINDOW_BARS 1
void ax_code_set_window_bars(AxControl *c, int on);
int ax_code_window_bars(const AxControl *c);

/* files: UTF-8, their line ends kept (the first one found is the one new lines get) */
int ax_code_load_file(AxControl *c, const char *path);   /* 0 done (the language from the extension), -1 not */
int ax_code_save_file(AxControl *c, const char *path);   /* 0 done; the text then unmodified */

int ax_code_modified(const AxControl *c);           /* changed since loaded, saved or ax_code_set_unmodified */
void ax_code_set_unmodified(AxControl *c);
void ax_code_set_read_only(AxControl *c, int on);

/* the Edit menu's */
int ax_code_can_undo(const AxControl *c);
int ax_code_can_redo(const AxControl *c);
void ax_code_undo(AxControl *c);
void ax_code_redo(AxControl *c);
void ax_code_empty_undo(AxControl *c);
void ax_code_cut(AxControl *c);
void ax_code_copy(AxControl *c);
void ax_code_paste(AxControl *c);
void ax_code_select_all(AxControl *c);

/* where the caret is (from 1), and going there (shown, a line's middle when it was out of sight) */
int ax_code_line(const AxControl *c);
int ax_code_column(const AxControl *c);
int ax_code_line_count(const AxControl *c);
void ax_code_goto(AxControl *c, int line, int column);

/* finding: from the caret (the selection's end, or its start backwards); found: selected and shown */
enum { AX_FIND_CASE = 1, AX_FIND_WORD = 2, AX_FIND_BACK = 4, AX_FIND_WRAP = 8 };
int ax_code_find(AxControl *c, const char *what, int flags);            /* 1 found */
int ax_code_replace_all(AxControl *c, const char *what, const char *with, int flags);   /* how many */

/* a line's mark in the margin (a compiler's message): line 0 every mark of that kind gone */
enum { AX_MARK_ERROR, AX_MARK_WARNING, AX_MARK_HERE };
void ax_code_mark(AxControl *c, int line, int kind);

/* Scintilla's own messages (Scintilla.h's SCI_...) */
intptr_t ax_code_send(AxControl *c, unsigned msg, uintptr_t wp, intptr_t lp);

void ax_on_status_change(AxControl *c, AxNotifyEvent fn, void *data);

/* Scintilla's notifications (Scintilla.h's SCN_...), given after Scintilla's own call returns, in their order:
 *   SCN_CHARADDED a: the character        SCN_DWELLSTART a: the position (-1 none), b: x << 16 | y (the window's)
 *   SCN_DWELLEND                          SCN_AUTOCCOMPLETED, SCN_AUTOCCANCELLED, SCN_CALLTIPCLICK a: where
 *   SCN_MARGINCLICK a: the line's start, b: the margin (a margin made sensitive: SCI_SETMARGINSENSITIVEN)
 * (AESBuilder's code intelligence: completions after a word's letters, a diagnostic's message on the mouse; its
 * debugger: a breakpoint set by a click in the margin) */
typedef void (*AxCodeNotify)(AxControl *c, int code, intptr_t a, intptr_t b, void *data);
void ax_code_on_notify(AxControl *c, AxCodeNotify fn, void *data);

/* (the unit is linked when this header is used) */
extern const int ax_code_unit;
static const int *const ax_code_unit_ref __attribute__((used)) = &ax_code_unit;

#ifdef __cplusplus
}
#endif

#endif
