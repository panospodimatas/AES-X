/* AESXCL for the web (A10, W2): GEM.PRG, the AES's server, inside the page.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * GemX's server is a program of its own (gem/server/gem.c): programs ask it through shared memory and a socket, and
 * its loop waits on epoll for them, the keys and the mouse.  A page is one program, so the server is linked into it:
 * GemX's own window manager (wind.c), menu bar (menu.c) and shell (shel.c) as they are, with this file in place of
 * gem.c -- its calls' answers and its events (handle, try_event, button, take_input, gem_message ...) taken from
 * gem.c, its Linux parts (the socket, epoll, the threads, the programs it starts, the display) left out.
 *
 * libaes writes a call into its slot (always 1 here) and calls gemsys_ask(), which answers it at once -- or holds it
 * (evnt_multi, appl_read) -- and then gemsys_wait() until it is answered.  gemsys_wait() is the page's loop: the
 * browser's input taken (web/shell.html queues it, axw_input_poll reads it), the held calls tried, what was drawn put
 * on the canvas, and the browser given its turn (emscripten_sleep, ASYNCIFY) until the next thing due.
 *
 * The mouse cursor is the browser's: the AES's mouse form drawn as a CSS cursor (axw_cursor_set), none while hidden. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <emscripten.h>
#include <vdi.h>
#include "gemsrv.h"
#include "look.h"
#include "theme.h"
#include "gemsys.h"

#define APP_SYSTEM      0x01
#define MU_KEYBD        0x01
#define MU_BUTTON       0x02
#define MU_M1           0x04
#define MU_M2           0x08
#define MU_MESAG        0x10
#define MU_TIMER        0x20

void axw_present(void);
void axw_set_shift(long s);
void gemsys_view(unsigned *w, unsigned *h);
void axw_view_set(unsigned *w, unsigned *h);
void wind_screen_size(int w, int h);            /* (web\build.py's, in wind.c) */
int wind_at_owner(int16_t x, int16_t y, int16_t *handle);   /* (web\build.py's, in wind.c: W7) */
int wind_keep_in(void);                         /* (web\build.py's, in wind.c: W8) */

struct gem_state *gs;
short vh;                                   /* the server's own workstation: the frames', the menu bar's */
static int registered[GEM_SLOTS];
int gem_quit;
int gem_start_parent;
int16_t gem_focus_was[GEM_SLOTS];

/* the focus's clicks while it waited for no button, kept for its next evnt_button (gem.c's) */
static struct {
    int16_t clicks, buttons, pressed;
    int64_t first;
} pend[GEM_SLOTS];
static int16_t click_buttons[GEM_SLOTS];

/* the input's order: how many keys a slot has been given, and, for a menu's item or the closer among its messages (by
 * where the message is in its queue), how many of them came before it: evnt_multi gives it after those */
#define MN_SELECTED     10
#define WM_CLOSED       22
static uint32_t keys_in[GEM_SLOTS], keys_before[GEM_SLOTS][GEM_QUEUE / 16];
static char ordered[GEM_SLOTS][GEM_QUEUE / 16];

static int64_t now_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static void answer(int i)
{
    gs->slot[i].state = GEM_ANSWERED;
}

static int alive(int i)
{
    return i >= 0 && i < GEM_SLOTS && (i == 0 || registered[i]);
}

/* ---- for wind.c, menu.c and shel.c -------------------------------------------------------------- */

void gem_answer(int i) { answer(i); }
int gem_alive(int i) { return alive(i); }
int64_t gem_now(void) { return now_ms(); }
void gem_cursor_off(void) { }               /* the cursor is the browser's: nothing drawn over the screen */
void gem_cursor_on(void) { }
void gem_screen_hold(int on) { (void)on; }
int gem_is_acc(int i) { (void)i; return 0; }
int gem_start(const char *path, const char *tail) { (void)path; (void)tail; return 0; }    /* one program a page */
int gem_start_in(const char *path, const char *tail, const char *in) { (void)path; (void)tail; (void)in; return 0; }

const char *gem_lang_inf(void)
{
    return "/home/web_user/.config/gemx/LANG.INF";
}

static void try_read(int i);
static void try_event(int i);
static int buttons_wanted(const int16_t *intin, int16_t b);

#ifndef WM_REDRAW
#define WM_REDRAW       20
#endif

/* a message into a program's queue, 16 bytes; a window's WM_REDRAW merged with one waiting for it (gem.c's) */
void gem_message(int to, const int16_t m[8])
{
    if (!alive(to) || to == 0 || GEM_QUEUE - gs->slot[to].qlen < 16)
        return;
    struct gem_slot *d = &gs->slot[to];
    if (m[0] == WM_REDRAW && m[1] == 0 && d->qlen % 16 == 0)
        for (uint32_t at = 0; at + 16 <= d->qlen; at += 16) {
            int16_t q[8];
            uint8_t *qb = (uint8_t *)q;
            for (uint32_t k = 0; k < 16; k++)
                qb[k] = d->queue[(d->qhead + at + k) % GEM_QUEUE];
            if (q[0] != WM_REDRAW || q[1] != 0 || q[3] != m[3])
                continue;
            int x0 = q[4] < m[4] ? q[4] : m[4], y0 = q[5] < m[5] ? q[5] : m[5];
            int x1 = q[4] + q[6] > m[4] + m[6] ? q[4] + q[6] : m[4] + m[6];
            int y1 = q[5] + q[7] > m[5] + m[7] ? q[5] + q[7] : m[5] + m[7];
            q[4] = (int16_t)x0, q[5] = (int16_t)y0, q[6] = (int16_t)(x1 - x0), q[7] = (int16_t)(y1 - y0);
            for (uint32_t k = 0; k < 16; k++)
                d->queue[(d->qhead + at + k) % GEM_QUEUE] = qb[k];
            try_event(to);
            return;
        }
    const uint8_t *b = (const uint8_t *)m;
    uint32_t place = (d->qhead + d->qlen) % GEM_QUEUE / 16;
    ordered[to][place] = m[0] == MN_SELECTED || m[0] == WM_CLOSED;
    keys_before[to][place] = keys_in[to];
    for (uint32_t k = 0; k < 16; k++)
        d->queue[(d->qhead + d->qlen + k) % GEM_QUEUE] = b[k];
    d->qlen += 16;
    try_read(to);
    try_event(to);
}

/* ---- the page's input --------------------------------------------------------------------------- */

/* what web/shell.html queued since the last look, five numbers an event: 1 the buttons (a); 2 the mouse at (a, b);
 * 3 a key (its word a, the shift keys b, its Unicode c, 0 none); 4 the shift keys alone (b); 5 the browser's colour
 * scheme changed (W5); 6 the page resized to a by b (W6); 7 the wheel, a lines, b 1 across (W7) */
EM_JS(int, axw_input_poll, (int *out, int max), {
    var q = Module.axwInput || [], n = 0;
    while (q.length && n + 5 <= max) {
        var e = q.shift();
        for (var k = 0; k < 5; k++)
            HEAP32[(out >> 2) + n + k] = e[k] | 0;
        n += 5;
    }
    return n;
});

/* the AES's mouse form (vsc_form's 37 words: the hot spot, planes, the pens, the mask, the data) as the canvas's
 * cursor -- the data black, the mask white, the rest clear; hidden: none */
EM_JS(void, axw_cursor_set, (const short *f, int hidden), {
    var c = document.getElementById("screen");
    if (hidden) {
        c.style.cursor = "none";
        return;
    }
    var w = HEAP16.subarray(f >> 1, (f >> 1) + 37), cv = document.createElement("canvas");
    cv.width = 16;
    cv.height = 16;
    var x = cv.getContext("2d"), img = x.createImageData(16, 16);
    for (var r = 0; r < 16; r++)
        for (var b = 0; b < 16; b++) {
            var bit = 0x8000 >> b, o = (r * 16 + b) * 4, m = w[5 + r] & bit, d = w[21 + r] & bit;
            if (d || m) {
                var v = d ? 0 : 255;
                img.data[o] = v; img.data[o + 1] = v; img.data[o + 2] = v; img.data[o + 3] = 255;
            }
        }
    x.putImageData(img, 0, 0);
    c.style.cursor = "url(" + cv.toDataURL() + ") " + (w[0] & 15) + " " + (w[1] & 15) + ", default";
});

static void button(int16_t b);

/* 5 (W5): the browser's scheme changed -- the look read again (web\look_web.c), the program told (AP_THEME, as GemX's
 * server tells its programs: gem.c's theme_again) and the screen drawn anew */
static void look_again(void)
{
    look_reload();
    look_pens(vh);
    int16_t m[8] = { 0x4154, 0, 0, 0, 0, 0, 0, 0 };     /* AP_THEME (aes.h) */
    for (int k = 1; k < GEM_SLOTS; k++)
        if (alive(k))
            gem_message(k, m);
    wind_redraw_screen();
    printf("GEM: theme %s\n", look()->name);
    fflush(stdout);
}

/* 6 (W6): the page resized to W by H -- the AES's screen that size (the view: the framebuffer's top left part, which
 * the VDI's workstations keep), the desktop and the menu bar laid out again (wind_screen_size, web\build.py's in
 * wind.c: GEM.PRG's screen and desktop rectangles, as wind_init sets them) and the screen drawn anew.  The windows stay where they are (GEM has no word to tell a program the
 * screen changed): one left beyond a smaller page is out of sight until the page grows again */
static void page_resized(unsigned w, unsigned h)
{
    axw_view_set(&w, &h);
    if (w == gs->width && h == gs->height)
        return;
    gs->width = w;
    gs->height = h;
    wind_screen_size((int)w, (int)h);
    wind_redraw_screen();
    int asked = wind_keep_in();                 /* (W8) windows past the page asked back in: WM_MOVED */
    printf("GEM: screen %ux%u\n", w, h);
    if (asked)
        printf("GEM: %d window%s asked back in\n", asked, asked == 1 ? "" : "s");
    fflush(stdout);
}

/* 7 (W7): the wheel turned, LINES (down/right +), ACROSS the horizontal one -- GemX's WM_WHEEL (XaAES's number, 345,
 * as spike\aes_win.c sends it on Windows) to the owner of the window under the mouse: msg[3] the window, 4 and 5 the
 * mouse, 6 the shift keys (0x100: across), 7 the lines.  GemX's own server has no wheel yet; AESXCL takes the message
 * (a control's OnMouseWheel, a list's or a memo's scrolling).  None while a menu is down or the mouse is held */
static void wheel(int16_t lines, int16_t across)
{
    if (!lines || wind_mouse_owner() >= 0)
        return;
    int16_t h;
    int owner = wind_at_owner(gs->mx, gs->my, &h);
    if (getenv("GEMTRACE_INPUT"))
        printf("GEM: wheel %d%s at %d,%d: window %d of slot %d\n", lines, across ? " across" : "", gs->mx, gs->my, h,
               owner);
    if (owner < 0)
        return;
    int16_t m[8] = { 345, 0, 0, h, gs->mx, gs->my, (int16_t)((gs->kstate & 0xFF) | (across ? 0x100 : 0)), lines };
    gem_message(owner, m);
}

static void take_input(void)
{
    int ev[5 * 64];
    int n;
    while ((n = axw_input_poll(ev, 5 * 64)) > 0)
        for (int k = 0; k < n; k += 5) {
            int16_t kind = (int16_t)ev[k], a = (int16_t)ev[k + 1], b = (int16_t)ev[k + 2];
            uint32_t c = (uint32_t)ev[k + 3];
            switch (kind) {
            case 1:
                button(a);
                break;
            case 2:
                gs->mx = a;
                gs->my = b;
                wind_motion(a, b);
                if (wind_mouse_owner() < 0)
                    menu_motion(a, b);
                break;
            case 3: {
                gs->kstate = (int16_t)(b & 0x0F);
                axw_set_shift(b & 0x1F);
                int mo = wind_mouse_owner();
                int f = mo >= 0 ? mo : gs->focus;
                if (getenv("GEMTRACE_INPUT"))
                    printf("GEM: key 0x%04X (shift keys %d, U+%04X) to slot %d: state %d, op %d, %u keys waiting\n",
                           (unsigned short)a, b, (unsigned)c, f, alive(f) ? (int)gs->slot[f].state : -1,
                           alive(f) ? gs->slot[f].op : -1, alive(f) ? (unsigned)gs->slot[f].klen : 0);
                if (a && menu_escape(a))
                    break;                              /* an open menu closed */
                if (alive(f) && a && menu_accel(f, a, b))
                    break;                              /* a menu item's key: chosen */
                if (alive(f) && gs->slot[f].klen < GEM_KEYS) {
                    struct gem_slot *s = &gs->slot[f];
                    s->pckeys[(s->khead + s->klen) % GEM_KEYS] = 0;
                    s->ukeys[(s->khead + s->klen) % GEM_KEYS] = c > 0xFFFF ? 0 : c;
                    keys_in[f]++;
                    s->keys[(s->khead + s->klen++) % GEM_KEYS] = (uint32_t)(uint16_t)(b & 0x0F) << 16 | (uint16_t)a;
                }
                break;
            }
            case 4:
                gs->kstate = (int16_t)(b & 0x0F);
                axw_set_shift(b & 0x1F);
                break;
            case 5:
                look_again();
                break;
            case 6:
                page_resized((unsigned)(uint16_t)a, (unsigned)(uint16_t)b);
                break;
            case 7:
                wheel(a, b);
                break;
            }
            for (int i = 1; i < GEM_SLOTS; i++)
                try_event(i);
        }
}

/* ---- the messages and the events (gem.c's) ------------------------------------------------------ */

static void try_read(int i)
{
    struct gem_slot *s = &gs->slot[i];
    if (s->state != GEM_HELD || s->op != 11)
        return;
    uint32_t n = (uint16_t)s->intin[1];
    if (s->qlen < n)
        return;
    for (uint32_t k = 0; k < n; k++)
        s->data[k] = s->queue[(s->qhead + k) % GEM_QUEUE];
    s->qhead = (s->qhead + n) % GEM_QUEUE;
    s->qlen -= n;
    s->intout[0] = 1;
    answer(i);
}

static int inside(int16_t x, int16_t y, const int16_t *r)
{
    return x >= r[0] && y >= r[1] && x < r[0] + r[2] && y < r[1] + r[3];
}

static void try_event(int i)
{
    struct gem_slot *s = &gs->slot[i];
    if (s->state != GEM_HELD || s->op != 25)
        return;
    int16_t f = s->intin[0], which = 0, key = 0, kstate = gs->kstate;
    int64_t t = now_ms();
    uint32_t place = s->qhead % GEM_QUEUE / 16;
    int keys_first = (f & MU_KEYBD) && s->klen && s->qlen >= 16 && ordered[i][place] &&
                     (int32_t)(keys_before[i][place] - (keys_in[i] - s->klen)) > 0;
    if ((f & MU_MESAG) && s->qlen >= 16 && !keys_first) {
        for (int k = 0; k < 16; k++)
            s->data[k] = s->queue[(s->qhead + (uint32_t)k) % GEM_QUEUE];
        s->qhead = (s->qhead + 16) % GEM_QUEUE;
        s->qlen -= 16;
        which |= MU_MESAG;
    }
    if ((f & MU_KEYBD) && s->klen) {
        key = (int16_t)s->keys[s->khead];
        kstate = (int16_t)(s->keys[s->khead] >> 16);
        s->ukey = s->ukeys[s->khead];
        s->ukey_word = key;
        s->pckey = s->pckeys[s->khead];
        s->khead = (s->khead + 1) % GEM_KEYS;
        s->klen--;
        which |= MU_KEYBD;
    }
    if ((f & MU_M1) && inside(gs->mx, gs->my, s->intin + 5) != (s->intin[4] != 0))
        which |= MU_M1;
    if ((f & MU_M2) && inside(gs->mx, gs->my, s->intin + 10) != (s->intin[9] != 0))
        which |= MU_M2;
    if ((f & MU_BUTTON) && s->clicks > 0) {
        int wanted = (s->intin[1] & 0xFF) < 1 ? 1 : (s->intin[1] & 0xFF);
        int ms = 150 + (4 - gs->dclick) * 80;
        if (s->clicks >= wanted || t - s->first_click >= ms)
            which |= MU_BUTTON;
    }
    if ((f & MU_TIMER) && s->deadline >= 0 && t >= s->deadline)
        which |= MU_TIMER;
    if (!which)
        return;
    s->intout[0] = which;
    s->intout[1] = gs->mx;
    s->intout[2] = gs->my;
    s->intout[3] = (which & MU_BUTTON) && (s->intin[1] & 0x100) ? click_buttons[i] : gs->mbutton;
    s->intout[4] = kstate;
    s->intout[5] = key;
    s->intout[6] = (which & MU_BUTTON) ? s->clicks : 0;
    if ((f & MU_BUTTON) && !(which & MU_BUTTON) && s->clicks > 0) {
        pend[i].clicks = s->clicks;
        pend[i].buttons = (s->intin[1] & 0x100) ? click_buttons[i] : s->intin[3];
        pend[i].pressed = click_buttons[i];
        pend[i].first = s->first_click;
    }
    answer(i);
}

static int buttons_wanted(const int16_t *intin, int16_t b)
{
    int16_t mask = intin[2], want = intin[3];
    return (intin[1] & 0x100) ? (b & mask) != want : (b & mask) == want;
}

static void button(int16_t b)
{
    int16_t was = gs->mbutton;
    gs->mbutton = b;
    if (!b && was)
        menu_released();
    if (!(b & 1) && wind_release())
        return;
    if ((b & ~was) && wind_mouse_owner() < 0 && menu_press(gs->mx, gs->my))
        return;
    if ((b & ~was) && wind_press(gs->mx, gs->my))
        return;
    int mo = wind_mouse_owner();
    int i = mo >= 0 ? mo : gs->focus;
    static int desk_press = -1;
    if (mo < 0 && b && !was) {
        desk_press = wind_desk_at(gs->mx, gs->my);
        if (desk_press < 0)
            desk_press = wind_work_owner(gs->mx, gs->my);
    }
    if (mo < 0 && desk_press >= 0)
        i = desk_press;
    if (!b)
        desk_press = -1;
    if (!alive(i))
        return;
    struct gem_slot *s = &gs->slot[i];
    if (s->state != GEM_HELD || s->op != 25 || !(s->intin[0] & MU_BUTTON)) {
        int16_t pressed = (int16_t)(b & ~was);
        if (pressed) {
            int64_t t = now_ms();
            if (pend[i].clicks && pend[i].buttons == pressed && t - pend[i].first < 150 + (4 - gs->dclick) * 80)
                pend[i].clicks++;
            else
                pend[i].clicks = 1, pend[i].buttons = pressed, pend[i].first = t, pend[i].pressed = pressed;
        }
        return;
    }
    if (buttons_wanted(s->intin, b) && !buttons_wanted(s->intin, was)) {
        if (!s->clicks)
            s->first_click = now_ms(), click_buttons[i] = b;
        s->clicks++;
    }
}

/* ---- the cursor: what programs ask (v_hide_c, v_show_c, vsc_form through libvdi) ---------------- */

static uint32_t form_done = (uint32_t)-1;
static int cursor_hidden = -1;

static void cursor(void)
{
    uint32_t seq = gs->cur_seq;
    int hidden = gs->cur_hide > 0;
    if (gs->form_seq != form_done || hidden != cursor_hidden) {
        form_done = gs->form_seq;
        cursor_hidden = hidden;
        axw_cursor_set(gs->cur_form, hidden);
    }
    gs->cur_done = seq;
}

/* ---- a call (gem.c's handle) -------------------------------------------------------------------- */

static void handle(int i)
{
    struct gem_slot *s = &gs->slot[i];
    memset(s->intout, 0, sizeof(s->intout));
    switch (s->op) {
    case 10:                                    /* appl_init */
        registered[i] = 1;
        memcpy(s->name, s->data, 8);
        s->name[8] = 0;
        s->type = s->intin[0];
        s->intout[0] = (int16_t)i;
        gem_focus_was[i] = gs->focus;
        gs->focus = (int16_t)i;
        pend[i].clicks = 0;
        break;
    case 19:                                    /* appl_exit */
        menu_gone(i);
        wind_gone(i);
        s->intout[0] = 1;
        answer(i);
        registered[i] = 0;
        if (gs->focus == i) {
            gs->focus = 0;
            wind_refocus();
        }
        return;
    case 11:                                    /* appl_read: held until there is enough */
        s->state = GEM_HELD;
        try_read(i);
        return;
    case 12: {                                  /* appl_write(ap_id, length) */
        int t = s->intin[0];
        uint32_t n = (uint16_t)s->intin[1];
        if (!alive(t) || t == 0 || GEM_QUEUE - gs->slot[t].qlen < n) {
            s->intout[0] = 0;
            break;
        }
        struct gem_slot *d = &gs->slot[t];
        for (uint32_t k = 0; k < n; k++) {
            ordered[t][(d->qhead + d->qlen + k) % GEM_QUEUE / 16] = 0;      /* (a program's own: as it was sent) */
            d->queue[(d->qhead + d->qlen + k) % GEM_QUEUE] = s->data[k];
        }
        d->qlen += n;
        s->intout[0] = 1;
        answer(i);
        try_read(t);
        try_event(t);
        return;
    }
    case 13:                                    /* appl_find(name) */
        s->intout[0] = -1;
        for (int k = 0; k < GEM_SLOTS; k++)
            if (alive(k) && !memcmp(gs->slot[k].name, s->data, 8)) {
                s->intout[0] = (int16_t)k;
                break;
            }
        break;
    case 18: {                                  /* appl_search(mode) */
        if (s->intin[0] == 0)
            s->search = 0;
        int k = s->search;
        while (k < GEM_SLOTS && !alive(k))
            k++;
        if (k < GEM_SLOTS) {
            s->intout[0] = 1;
            s->intout[1] = gs->slot[k].type;
            s->intout[2] = (int16_t)k;
            memcpy(s->data, gs->slot[k].name, 9);
            s->search = (int16_t)(k + 1);
        } else {
            s->intout[0] = 0;
            s->search = GEM_SLOTS;
        }
        break;
    }
    case 25: {                                  /* evnt_multi: held until it comes */
        int32_t ms = (int32_t)((uint32_t)(uint16_t)s->intin[14] | (uint32_t)(uint16_t)s->intin[15] << 16);
        s->deadline = (s->intin[0] & MU_TIMER) ? now_ms() + ms : -1;
        s->clicks = 0;
        s->first_click = -1;
        if ((s->intin[0] & MU_BUTTON) && pend[i].clicks && (s->intin[3] || (s->intin[1] & 0x100)) &&
            buttons_wanted(s->intin, pend[i].buttons)) {
            s->clicks = pend[i].clicks;
            s->first_click = pend[i].first;
            click_buttons[i] = pend[i].pressed;
        } else if ((s->intin[0] & MU_BUTTON) && (s->intin[1] & 0xFF) <= 1 && buttons_wanted(s->intin, gs->mbutton)) {
            s->clicks = 1;
            s->first_click = now_ms();
            click_buttons[i] = gs->mbutton;
        }
        if (s->intin[0] & MU_BUTTON)
            pend[i].clicks = 0;
        s->state = GEM_HELD;
        try_event(i);
        return;
    }
    case 51:                                    /* form_dial(FMD_FINISH) with nothing kept: drawn again */
        wind_redraw_area(s->intin[0], s->intin[1], s->intin[2], s->intin[3]);
        s->intout[0] = 1;
        break;
    default:
        if (s->op >= 100 && s->op <= 109 && wind_call(i))
            return;
        if ((s->op == 30 || s->op == 35 || s->op == 142) && menu_call(i))
            return;
        if ((s->op == 16 || s->op == 80 || s->op == 81 || (s->op >= 121 && s->op <= 123) ||
             s->op == 126 || s->op == 127 || s->op == 129) && shel_call(i))
            return;
        s->intout[0] = 0;
        break;
    }
    answer(i);
}

/* ---- the server started with the first program's call, and its loop ----------------------------- */

static int starting;

static void server_start(void)
{
    gs = calloc(1, sizeof(*gs));
    gs->size = sizeof(*gs);
    gs->server = 0;                             /* (not this process's id: the VDI here is a program's, under GEM) */
    struct gem_slot *own = &gs->slot[0];
    own->state = GEM_IDLE;
    memcpy(own->name, "GEM     ", 9);
    own->type = APP_SYSTEM;
    for (int k = 1; k < GEM_SLOTS; k++) {
        gs->slot[k].state = GEM_FREE;
        gs->slot[k].deadline = -1;
        gs->slot[k].first_click = -1;
    }
    gs->slot[1].state = GEM_IDLE;               /* the page's program */
    gs->dclick = 3;
    static const int16_t arrow[37] = {          /* the AES's ARROW, the cursor until a program sets one */
        0, 1, 1, 0, 1,
        (int16_t)0xC000, (int16_t)0xE000, (int16_t)0xF000, (int16_t)0xF800, (int16_t)0xFC00, (int16_t)0xFE00,
        (int16_t)0xFF00, (int16_t)0xFF80, (int16_t)0xFFC0, (int16_t)0xFFE0, (int16_t)0xFE00, (int16_t)0xEF00,
        (int16_t)0xCF00, (int16_t)0x8780, 0x0780, 0x0380,
        0x0000, 0x4000, 0x6000, 0x7000, 0x7800, 0x7C00, 0x7E00, 0x7F00,
        0x7F80, 0x7C00, 0x6C00, 0x4600, 0x0600, 0x0300, 0x0300, 0x0000,
    };
    memcpy(gs->cur_form, arrow, sizeof(arrow));
    const struct theme *t = theme_get();
    snprintf(gs->theme, sizeof(gs->theme), "%.159s", t->path);
    snprintf(gs->theme_accent, sizeof(gs->theme_accent), "%.15s", t->accent_name);
    unsigned w, h;
    gemsys_view(&w, &h);                        /* (W6) the AES's screen: the page, the framebuffer's top left part */
    gs->width = w;
    gs->height = h;
    memcpy(gs->magic, GEM_MAGIC, sizeof(gs->magic));    /* ready: the VDI opened below finds GEM */
    short wi[11] = { 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 2 }, wo[57];
    v_opnwk(wi, &vh, wo);
    look_pens(vh);
    wind_init((int)gs->width, (int)gs->height);
    menu_init();
    cursor();
    printf("GEM: the AES's server in the page, %ux%u\n", (unsigned)gs->width, (unsigned)gs->height);
}

struct gem_state *gemsys_gem(int *slot)
{
    if (!gs && !starting) {
        starting = 1;
        server_start();
        starting = 0;
    }
    if (slot)
        *slot = 1;
    return gs;
}

/* when the browser last had its turn: a program whose calls are all answered at once (an evnt_multi for the button
 * down while it is held, a busy loop's evnt_timer(0)) never waits, and on GemX the server and the input go on
 * beside it -- here they are the page's, so it is given its turn every frame meanwhile */
static int64_t turn_at;

static void browser_turn(void)
{
    axw_present();
    emscripten_sleep(0);
    take_input();
    turn_at = now_ms();
}

int gemsys_ask(void)
{
    if (!gs)
        return -1;
    if (now_ms() - turn_at >= 16)
        browser_turn();
    if (gs->slot[1].state == GEM_ASKED)
        handle(1);
    cursor();
    return 0;
}

void gemsys_wake(void)
{
    if (gs)
        cursor();
}

/* a held call's answer: the page's input taken, the held calls tried, what was drawn shown, the browser given its
 * turn until the next thing due -- a held time, a double click's end, the clock on the menu bar */
int gemsys_wait(void)
{
    struct gem_slot *s = &gs->slot[1];
    static int64_t tick_at;
    for (;;) {
        take_input();
        cursor();
        int64_t t = now_ms();
        if (t >= tick_at) {
            menu_keyb_tick();
            tick_at = t + 500;
        }
        for (int i = 1; i < GEM_SLOTS; i++)
            try_event(i);
        axw_present();
        if (s->state != GEM_HELD)
            return 0;
        int64_t wait = 16;                      /* the input looked at again at the screen's pace */
        if (s->op == 25 && s->deadline >= 0 && s->deadline - t < wait)
            wait = s->deadline - t;
        emscripten_sleep(wait < 1 ? 1 : (unsigned)wait);
        turn_at = now_ms();
    }
}

/* ---- the system's, for menu.c: the keyboard's name on the bar (the browser's: one) -------------- */

void gemsys_keyb_name(char *n) { strcpy(n, "US"); }
long gemsys_keyb_set(const char *n) { (void)n; return -1; }
const char *gemsys_keyb_long_name(const char *n) { (void)n; return "the browser's"; }
long gemsys_keyb_chords(void) { return 0; }
void gemsys_keyb_halves(int on) { (void)on; }
void gemsys_keyb_shift_state(int on) { (void)on; }
