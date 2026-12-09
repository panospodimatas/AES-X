/* AESXCL for the web (A10, W2): a plain AES program in a page -- GemX's AES and its server (web/gem_web.c) in it.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * A menu bar (Test: About, Quit; File: Alert..., Dialog...), a window with a dialog's objects drawn in it, the event
 * loop.  It says what it is given -- keys, clicks, menu choices, the alert's and the dialog's answers, the window
 * moved -- and where its parts are ("AXW at NAME x,y": web/shell.html's steps click them), so that web/test.py can
 * play a person's input to it and check what it said.  It ends when its window is closed or Quit is chosen. */
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <vdi.h>
#include "wframe.h"

static short vh, wh = -1, failed;
static short kind = NAME | CLOSER | FULLER | MOVER | SIZER;

/* ---- the menu bar ---- */
enum { M_ROOT, M_BAR, M_ACTIVE, M_TTEST, M_TFILE, M_SCREEN, M_BTEST, M_ABOUT, M_SEP, M_QUIT, M_BFILE, M_ALERT,
       M_DIALOG, M_N };
static OBJECT menu[M_N];
static char t_test[] = " Test ", t_file[] = " File ", i_about[] = "  About Test", i_sep[] = "------------",
            i_quit[] = "  Quit", i_alert[] = "  Alert...", i_dialog[] = "  Dialog...";

static void link(OBJECT *t, short parent, short child)
{
    if (t[parent].ob_tail == NIL)
        t[parent].ob_head = child;
    else
        t[t[parent].ob_tail].ob_next = child;
    t[parent].ob_tail = child;
    t[child].ob_next = parent;
}

static void obj(OBJECT *t, short i, unsigned short type, char *s, long spec, short x, short y, short w, short h)
{
    t[i].ob_next = t[i].ob_head = t[i].ob_tail = NIL;
    t[i].ob_type = type;
    if (s)
        t[i].ob_spec.free_string = s;
    else
        t[i].ob_spec.index = spec;
    t[i].ob_x = x, t[i].ob_y = y, t[i].ob_width = w, t[i].ob_height = h;
}

static void build_menu(short sw, short sh)
{
    memset(menu, 0, sizeof(menu));
    obj(menu, M_ROOT, G_IBOX, NULL, 0, 0, 0, sw, sh);
    obj(menu, M_BAR, G_BOX, NULL, 0x00001100L, 0, 0, sw, 19);
    obj(menu, M_ACTIVE, G_IBOX, NULL, 0, 2, 0, 120, 19);
    obj(menu, M_TTEST, G_TITLE, t_test, 0, 0, 0, 56, 19);
    obj(menu, M_TFILE, G_TITLE, t_file, 0, 56, 0, 52, 19);
    obj(menu, M_SCREEN, G_IBOX, NULL, 0, 0, 19, sw, (short)(sh - 19));
    obj(menu, M_BTEST, G_BOX, NULL, 0x00FF1100L, 2, 0, 140, 60);
    obj(menu, M_ABOUT, G_STRING, i_about, 0, 0, 0, 140, 20);
    obj(menu, M_SEP, G_STRING, i_sep, 0, 0, 20, 140, 20);
    obj(menu, M_QUIT, G_STRING, i_quit, 0, 0, 40, 140, 20);
    obj(menu, M_BFILE, G_BOX, NULL, 0x00FF1100L, 58, 0, 140, 40);
    obj(menu, M_ALERT, G_STRING, i_alert, 0, 0, 0, 140, 20);
    obj(menu, M_DIALOG, G_STRING, i_dialog, 0, 0, 20, 140, 20);
    menu[M_SEP].ob_state = OS_DISABLED;
    link(menu, M_ROOT, M_BAR);
    link(menu, M_BAR, M_ACTIVE);
    link(menu, M_ACTIVE, M_TTEST);
    link(menu, M_ACTIVE, M_TFILE);
    link(menu, M_ROOT, M_SCREEN);
    link(menu, M_SCREEN, M_BTEST);
    link(menu, M_BTEST, M_ABOUT);
    link(menu, M_BTEST, M_SEP);
    link(menu, M_BTEST, M_QUIT);
    link(menu, M_SCREEN, M_BFILE);
    link(menu, M_BFILE, M_ALERT);
    link(menu, M_BFILE, M_DIALOG);
    menu[M_DIALOG].ob_flags |= OF_LASTOB;
}

/* ---- the dialog: drawn in the window, and as form_do's ---- */
enum { D_BOX, D_LABEL, D_EDIT, D_CHECK, D_RADIO, D_OK, D_CANCEL, D_N };
static OBJECT dlg[D_N];
static char s_name[] = "Name:", s_ok[] = "OK", s_cancel[] = "Cancel", s_check[] = "Check box", s_radio[] = "Radio";
static char s_text[32] = "AESXCL", s_tmplt[] = "________________________", s_valid[] = "X";
static TEDINFO ted = { s_text, s_tmplt, s_valid, 3, 0, 0, 0x1180, 0, 1, 25, 25 };   /* (te_txtlen: 24 characters) */

static void build_dialog(void)
{
    memset(dlg, 0, sizeof(dlg));
    obj(dlg, D_BOX, G_BOX, NULL, 0x00021100L, 0, 0, 360, 170);
    obj(dlg, D_LABEL, G_STRING, s_name, 0, 16, 16, 64, 16);
    obj(dlg, D_EDIT, G_FTEXT, NULL, 0, 90, 14, 240, 20);
    dlg[D_EDIT].ob_spec.tedinfo = &ted;
    dlg[D_EDIT].ob_flags = OF_EDITABLE;
    obj(dlg, D_CHECK, G_BUTTON, s_check, 0, 16, 56, 120, 24);
    dlg[D_CHECK].ob_flags = OF_SELECTABLE;
    dlg[D_CHECK].ob_state = OS_SELECTED;
    obj(dlg, D_RADIO, G_BUTTON, s_radio, 0, 150, 56, 120, 24);
    dlg[D_RADIO].ob_flags = OF_SELECTABLE | OF_RBUTTON;
    obj(dlg, D_OK, G_BUTTON, s_ok, 0, 16, 120, 90, 28);
    dlg[D_OK].ob_flags = OF_SELECTABLE | OF_DEFAULT | OF_EXIT;
    obj(dlg, D_CANCEL, G_BUTTON, s_cancel, 0, 120, 120, 90, 28);
    dlg[D_CANCEL].ob_flags = OF_SELECTABLE | OF_EXIT | OF_LASTOB;
    for (short i = 1; i < D_N; i++)
        link(dlg, D_BOX, i);
}

static void say_at(const char *name, OBJECT *t, short i)
{
    short x, y;
    objc_offset(t, i, &x, &y);
    printf("AXW at %s %d,%d\n", name, x + t[i].ob_width / 2, y + t[i].ob_height / 2);
}

/* the frame's parts, where the server finds them (wframe.h, GemX's sums) */
static void say_frame(void)
{
    short x, y, w, h;
    wind_get(wh, WF_CURRXYWH, &x, &y, &w, &h);
    struct wf_parts p = wf_layout(kind, (struct wrect){ x, y, w, h });
    printf("AXW at closer %d,%d\n", p.closer.x + p.closer.w / 2, p.closer.y + p.closer.h / 2);
    printf("AXW at title %d,%d\n", p.name.x + p.name.w / 2, p.name.y + p.name.h / 2);
    printf("AXW at work %d,%d\n", p.work.x + p.work.w - 30, p.work.y + p.work.h - 20);
}

static int inter(const short *a, const short *b, short *r)
{
    short x0 = a[0] > b[0] ? a[0] : b[0], y0 = a[1] > b[1] ? a[1] : b[1];
    short x1 = (short)(a[0] + a[2] < b[0] + b[2] ? a[0] + a[2] : b[0] + b[2]);
    short y1 = (short)(a[1] + a[3] < b[1] + b[3] ? a[1] + a[3] : b[1] + b[3]);
    r[0] = x0, r[1] = y0, r[2] = (short)(x1 - x0), r[3] = (short)(y1 - y0);
    return r[2] > 0 && r[3] > 0;
}

/* the window's work drawn again inside clip, through its rectangles */
static void redraw(const short *clip)
{
    short work[4], rc[4], part[4];
    wind_get(wh, WF_WORKXYWH, &work[0], &work[1], &work[2], &work[3]);
    dlg[D_BOX].ob_x = (short)(work[0] + 20);
    dlg[D_BOX].ob_y = (short)(work[1] + 20);
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, 0);
    wind_get(wh, WF_FIRSTXYWH, &rc[0], &rc[1], &rc[2], &rc[3]);
    while (rc[2] && rc[3]) {
        if (inter(rc, clip, part) && inter(part, work, part)) {
            short pxy[4] = { part[0], part[1], (short)(part[0] + part[2] - 1), (short)(part[1] + part[3] - 1) };
            vs_clip(vh, 1, pxy);
            vsf_color(vh, 0);
            vsf_interior(vh, FIS_SOLID);
            vr_recfl(vh, pxy);
            objc_draw(dlg, D_BOX, 8, part[0], part[1], part[2], part[3]);
        }
        wind_get(wh, WF_NEXTXYWH, &rc[0], &rc[1], &rc[2], &rc[3]);
    }
    graf_mouse(M_ON, 0);
    wind_update(END_UPDATE);
}

/* form_do on the dialog, centred: what it ended with, the check box and the text */
static void dialog(void)
{
    short x, y, w, h, sx = dlg[D_BOX].ob_x, sy = dlg[D_BOX].ob_y;
    form_center(dlg, &x, &y, &w, &h);
    say_at("dlgcheck", dlg, D_CHECK);
    say_at("dlgok", dlg, D_OK);
    say_at("dlgcancel", dlg, D_CANCEL);
    form_dial(FMD_START, 0, 0, 0, 0, x, y, w, h);
    objc_draw(dlg, D_BOX, 8, x, y, w, h);
    short exit = (short)(form_do(dlg, D_EDIT) & 0x7FFF);
    dlg[exit].ob_state &= (unsigned short)~OS_SELECTED;
    form_dial(FMD_FINISH, 0, 0, 0, 0, x, y, w, h);
    printf("dialog: %s, check %s, text \"%s\"\n", exit == D_OK ? "OK" : exit == D_CANCEL ? "Cancel" : "?",
           dlg[D_CHECK].ob_state & OS_SELECTED ? "on" : "off", s_text);
    dlg[D_BOX].ob_x = sx, dlg[D_BOX].ob_y = sy;
}

int main(void)
{
    short ap = appl_init();
    printf("appl_init: %s (%d)\n", ap >= 0 ? "ok" : "FAIL", ap);
    if (ap < 0)
        return 1;
    short cw, ch, bw, bh;
    vh = graf_handle(&cw, &ch, &bw, &bh);
    short wi[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 }, wo[57];
    v_opnvwk(wi, &vh, wo);
    short dx, dy, dw, dh;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    printf("desktop: %d,%d %dx%d\n", dx, dy, dw, dh);
    build_menu(dw, (short)(dy + dh));
    menu_bar(menu, MENU_SHOW);
    build_dialog();
    graf_mouse(ARROW, NULL);
    wh = wind_create(kind, dx, dy, dw, dh);
    wind_set_str(wh, WF_NAME, " AES-X on the web ");
    wind_open(wh, (short)(dx + 40), (short)(dy + 30), 440, 260);
    printf("window: %s (%d)\n", wh > 0 ? "ok" : "FAIL", wh);
    say_frame();
    int redraws = 0, done = 0;
    while (!done) {
        short msg[8], mx, my, mb, ks, key, clicks;
        short ev = evnt_multi(MU_MESAG | MU_KEYBD | MU_BUTTON, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 0, &mx, &my,
                              &mb, &ks, &key, &clicks);
        if (ev & MU_KEYBD)
            printf("key: %c (0x%04X, shift keys %d)\n", (key & 0xFF) >= 32 ? key & 0xFF : '?', (unsigned short)key, ks);
        if (ev & MU_BUTTON) {
            printf("button: %d at %d,%d\n", clicks, mx, my);
            short d;
            evnt_button(1, 1, 0, &d, &d, &d, &d);   /* until it is let go, as GEM's programs wait */
        }
        if (!(ev & MU_MESAG))
            continue;
        switch (msg[0]) {
        case WM_REDRAW:
            redraw(&msg[4]);
            if (!redraws++)
                printf("redraw: ok\n");
            break;
        case WM_TOPPED:
            wind_set(wh, WF_TOP, 0, 0, 0, 0);
            break;
        case WM_MOVED:
        case WM_SIZED: {
            wind_set(wh, WF_CURRXYWH, msg[4], msg[5], msg[6], msg[7]);
            short x, y, w, h;
            wind_get(wh, WF_CURRXYWH, &x, &y, &w, &h);
            int ok = x == msg[4] && y == msg[5] && w == msg[6] && h == msg[7];
            failed += !ok;
            printf("%s: %s (%d,%d %dx%d)\n", msg[0] == WM_MOVED ? "moved" : "sized", ok ? "ok" : "FAIL", x, y, w, h);
            say_frame();
            break;
        }
        case WM_FULLED:
            printf("fulled\n");
            break;
        case 345:                           /* (W7) WM_WHEEL, GemX's (XaAES's number): the mouse at 4, 5; the keys and
                                             * 0x100 the horizontal wheel at 6; the lines at 7, down/right + */
            printf("wheel: %d lines%s at %d,%d, window %s\n", msg[7], msg[6] & 0x100 ? " across" : "", msg[4], msg[5],
                   msg[3] == wh ? "ok" : "FAIL");
            failed += msg[3] != wh;
            break;
        case WM_CLOSED:
            printf("closed\n");
            done = 1;
            break;
        case MN_SELECTED:
            menu_tnormal(menu, msg[3], 1);
            if (msg[4] == M_ABOUT)
                form_alert(1, "[1][AES-X on the web:|GemX's AES and VDI|in WebAssembly][ OK ]");
            else if (msg[4] == M_QUIT)
                done = 1;
            else if (msg[4] == M_ALERT)
                printf("alert: %d\n", form_alert(1, "[2][Is this GEM|in a browser?][Yes|No]"));
            else if (msg[4] == M_DIALOG)
                dialog();
            printf("menu: %d\n", msg[4]);
            break;
        }
    }
    wind_close(wh);
    wind_delete(wh);
    menu_bar(menu, MENU_HIDE);
    v_clsvwk(vh);
    appl_exit();
    printf("ended: %d failed\n", failed);
    return 0;
}
