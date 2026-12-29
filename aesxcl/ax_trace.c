/* AESXCL (A7a): AXTRACE=1 -- what a program's forms do, one line each on its standard output, for the gates that
 * drive it (GemX's ax0: where to click, what came up).  Every system the same:
 *
 *   AESXCL: form Form1 "Notepad" at 120,80 640x480, work 121,100 638x459
 *   AESXCL: control Form1.Button1 TButton "OK" at 300,400 75x25
 *   AESXCL: menu bar "notepad" "File" "Edit" "Help"
 *   AESXCL: click Form1.Button1
 *   AESXCL: language "el"
 *   AESXCL: theme TOS4
 *   AESXCL: hint Form1.Button1 "Saves the file" at 310,440
 *   AESXCL: form Form1 closed
 *   AESXCL: ended
 *
 * A form's controls are listed once it is open, and again when it is laid out anew (sized, a language changed);
 * places are the screen's, the AES's own.  A name is the form's and the control's (Form1.Button1); a text is in
 * quotes, a quote or a backslash in it after a backslash.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __linux__
#include <unistd.h>
#endif
#include "ax_int.h"

static char g_prog[64];

int ax_tracing(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("AXTRACE");
        on = v && *v && strcmp(v, "0") != 0;
    }
    return on;
}

void ax_trace(const char *fmt, ...)
{
    if (!ax_tracing())
        return;
    va_list a;
    va_start(a, fmt);
    fputs("AESXCL: ", stdout);
    vprintf(fmt, a);
    va_end(a);
    fputc('\n', stdout);
    fflush(stdout);
}

/* s quoted (one of four kept at a time, for one line's) */
const char *ax_trace_q(const char *s)
{
    static char ring[4][512];
    static int at;
    char *o = ring[at++ & 3], *e = o + sizeof(ring[0]) - 3;
    char *p = o;
    *p++ = '"';
    for (; s && *s && p < e; s++) {
        if (*s == '"' || *s == '\\')
            *p++ = '\\';
        *p++ = *s == '\n' || *s == '\r' || *s == '\t' ? ' ' : *s;
    }
    *p++ = '"';
    *p = 0;
    return o;
}

/* the program's name: its file's, without its folder and type ("notepad" of /System/Apps/Notepad.gbx/notepad.prg) */
void ax_trace_program(const char *argv0)
{
#ifdef __linux__
    char self[512];
    if (!argv0 || !*argv0) {                /* (no argv: a run time's own start) the program's file */
        ssize_t n = readlink("/proc/self/exe", self, sizeof(self) - 1);
        self[n > 0 ? n : 0] = 0;
        argv0 = self;
    }
#endif
    const char *b = argv0 ? argv0 : "";
    for (const char *p = b; *p; p++)
        if (*p == '/' || *p == '\\')
            b = p + 1;
    snprintf(g_prog, sizeof(g_prog), "%s", b);
    char *dot = strchr(g_prog, '.');
    if (dot)
        *dot = 0;
}

const char *ax_trace_program_name(void)
{
    return g_prog;
}

/* Form1.Button1 */
const char *ax_trace_name(const AxControl *c)
{
    static char ring[2][160];
    static int at;
    char *o = ring[at++ & 1];
    if (!c)
        return "-";
    if (c->kind == AX_FORM || !c->form)
        snprintf(o, sizeof(ring[0]), "%s", c->name[0] ? c->name : "?");
    else
        snprintf(o, sizeof(ring[0]), "%s.%s", c->form->name[0] ? c->form->name : "?", c->name[0] ? c->name : "?");
    return o;
}

static void controls(AxControl *form, AxControl *p)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (AX_NONVISUAL(c->kind) || !c->visible)
            continue;
        if (c->obj > 0 && form->f->tree) {
            short x, y;
            objc_offset(form->f->tree, c->obj, &x, &y);
            /* its caption, or its text (an edit's, a combo box's); a password field's never */
            const char *t = c->kind == AX_EDIT && c->password_char ? "" : c->shown && *c->shown ? c->shown : ax_text(c);
            ax_trace("control %s %s %s at %d,%d %dx%d", ax_trace_name(c), ax_class_name(c), ax_trace_q(t ? t : ""),
                     x, y, c->width, c->height);
        }
        if (c->nkids)
            controls(form, c);
    }
}

/* the form, where it is, and its controls */
void ax_trace_form(AxControl *form)
{
    if (!ax_tracing() || !form || !form->f || !form->f->whandle)
        return;
    short h = form->f->whandle, cx, cy, cw, ch, wx, wy, ww, wh;
    wind_get(h, WF_CURRXYWH, &cx, &cy, &cw, &ch);
    wind_get(h, WF_WORKXYWH, &wx, &wy, &ww, &wh);
    ax_mdi_on_screen(form, &cx, &cy);       /* (an MDI child's: its Left and Top are its frame's) */
    ax_trace("form %s %s at %d,%d %dx%d, work %d,%d %dx%d", ax_trace_name(form), ax_trace_q(form->shown ? form->shown : ""),
             cx, cy, cw, ch, wx, wy, ww, wh);
#ifdef AESXCL_GDI
    {   /* (Windows: whether its window has the program's menu bar, as Windows has it -- a dialog's has none) */
        extern void *aesw_window_hwnd(int wh, short *wx, short *wy);
        extern void *aesw_has_menu(void *hwnd);
        ax_trace("form %s menu bar %s", ax_trace_name(form), aesw_has_menu(aesw_window_hwnd(axw_real(h), NULL, NULL)) ? "yes" : "no");
    }
#endif
    controls(form, form);
}
