/* AESXCL on Atari TOS (A12): a test's input, AESW_INJECT, played inside the program -- as linux\aes_x11.c's shell
 * plays it on X11 (its steps: wait:, key:, type:, click:, clickw:, dclickw:, rclickw:, movew:, downw:, upw:,
 * wheelw:, press, menu:, mbar:, pick:, dlg:, file:, close, grow:, drag:, shot:, wshot:; and arrowed:N, the
 * window's slider's WM_ARROWED, where ax0 clicks the frame's track; inkw:X,Y,W,H: whether a place has more than one
 * colour).  The Atari's AES (XaAES)
 * plays nothing: every call of the program's that waits for input comes here (tos/include/aes.h) -- evnt_multi,
 * graf_mkstate, form_do (its keys and clicks the script's), and the AES's own modal boxes, which a step answers
 * without their being shown: form_alert (dlg:N,
 * the button of that word: 1 OK, 2 Cancel, 6 Yes, 7 No), fsel_exinput (file:NAME), menu_popup (pick:N, the N-th of
 * its items).  The mouse and its buttons are the script's (the Atari's own mouse stands still); keys and messages
 * the script's and the AES's both.  Without AESW_INJECT each call is the AES's as it is.
 * The pictures: shot:NAME the screen, wshot:NAME the top window -- Hatari's (XBIOS Scrdmp, --bios-intercept),
 * named in D:\OUT\SHOTS.TXT ("NAME" or "NAME X Y W H": tos\hatari\run.py crops it), as tos\hatari\autorun.c's.
 * A step not played here: "AESTOS: step ...: not here" on stderr (tos\test.py fails the case).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#define TOS_INJECT_SELF
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <osbind.h>
#include <support.h>
#include "aes_int.h"

unsigned char tos_atari_char(unsigned u);  /* (vdi_tos.c: a character's code in the Atari's set, 0 if none) */
void tos_key_unicode(short key, unsigned u);    /* (ax_tos.c: ot_key_char's answer for that key) */

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* ---- the script and its queue ------------------------------------------------------------------------------ */

static int g_on = -1;                       /* AESW_INJECT: -1 not looked at yet, 0 none, 1 playing */
static char g_inj[8192], *g_at;
static long long g_next;
static short g_mx = 320, g_my = 240, g_mb, g_ks;   /* the script's mouse and keyboard state */
static int g_pick = -1, g_dlg = -1, g_file_on;
static char g_file[256];
static OBJECT *g_bar;                       /* the menu bar's tree (menu_bar's) */

enum { Q_MOVE, Q_BUTTON, Q_KEY, Q_MESAG, Q_SHOT };
struct qev {
    int kind;
    short a, b, c;                          /* move: x, y; button: state, clicks; key: key, kstate */
    short msg[8];
    char name[64];                          /* (shot: its name; c: 1 the top window's) */
};
#define QMAX 512
static struct qev g_q[QMAX];
static int g_qh, g_qn;

static struct qev *push(int kind)
{
    if (g_qn == QMAX)
        return NULL;
    struct qev *e = &g_q[(g_qh + g_qn++) % QMAX];
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    return e;
}

static struct qev *front(void) { return g_qn ? &g_q[g_qh] : NULL; }

static void pop(void)
{
    if (g_qn)
        g_qh = (g_qh + 1) % QMAX, g_qn--;
}

static void q_move(int x, int y)
{
    struct qev *e = push(Q_MOVE);
    if (e)
        e->a = (short)x, e->b = (short)y;
}

static void q_button(int state, int clicks)
{
    struct qev *e = push(Q_BUTTON);
    if (e)
        e->a = (short)state, e->b = (short)clicks;
}

static void q_key(unsigned key, int ks)
{
    struct qev *e = push(Q_KEY);
    if (e)
        e->a = (short)key, e->b = (short)ks;
}

static short *q_msg(short type, short h)
{
    struct qev *e = push(Q_MESAG);
    if (!e)
        return NULL;
    e->msg[0] = type, e->msg[1] = aes_global[2], e->msg[3] = h;
    return e->msg;
}

static int playing(void)
{
    if (g_on < 0) {
        const char *e = getenv("AESW_INJECT");
        g_on = e && *e;
        if (g_on) {
            snprintf(g_inj, sizeof(g_inj), "%s", e);
            g_at = g_inj;
            g_next = now_ms() + 300;
        }
    }
    return g_on;
}

static int script_left(void) { return g_at && *g_at; }

/* ---- the steps ------------------------------------------------------------------------------------------- */

static short top_window(short *x, short *y, short *w, short *h, int work)
{
    short top = 0, d;
    wind_get(0, WF_TOP, &top, &d, &d, &d);
    if (top > 0)
        wind_get(top, work ? WF_WORKXYWH : WF_CURRXYWH, x, y, w, h);
    else
        *x = *y = 0, *w = (short)aes_screen_width(), *h = (short)aes_screen_height();
    return top;
}

/* an ASCII character's key: the Atari's scan code (a US keyboard's) and the character */
static unsigned ascii_key(unsigned char c)
{
    static const char *rows[] = { "1234567890-=", "qwertyuiop[]", "asdfghjkl;'`", "\\zxcvbnm,./",
                                  "!@#$%^&*()_+", "QWERTYUIOP{}", "ASDFGHJKL:\"~", "|ZXCVBNM<>?" };
    static const unsigned char first[] = { 0x02, 0x10, 0x1E, 0x2B };
    if (c == ' ')
        return 0x3920;
    if (c == '\r' || c == '\n')
        return 0x1C0D;
    if (c == '\t')
        return 0x0F09;
    for (int r = 0; r < 8; r++) {
        const char *p = strchr(rows[r], c);
        if (p && c)
            return (unsigned)(first[r % 4] + (p - rows[r])) << 8 | c;
    }
    return c;
}

static unsigned utf8_next(const char **p)
{
    const unsigned char *s = (const unsigned char *)*p;
    unsigned c = *s++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more)
        c &= (unsigned)(0x3F >> more);
    while (more-- > 0 && (*s & 0xC0) == 0x80)
        c = c << 6 | (*s++ & 0x3F);
    *p = (const char *)s;
    return c;
}

/* a bar's item: its title (the bar's N-th title opens the N-th box under the screen's root) */
static short title_of(OBJECT *t, short item)
{
    if (!t)
        return 0;
    short bar = t[0].ob_head, active = t[bar].ob_head, screen = t[bar].ob_next;
    short parent = -1, cur = item;
    for (int i = 0; i < 4096 && parent < 0; i++) {     /* (its parent: its last sibling's ob_next, whose tail it is) */
        short k = t[cur].ob_next;
        if (k < 0)
            return 0;
        if (t[k].ob_tail == cur)
            parent = k;
        cur = k;
    }
    int n = 0;
    for (short b = t[screen].ob_head; b >= 0 && b != screen; b = t[b].ob_next, n++)
        if (b == parent)
            break;
    short title = t[active].ob_head;
    for (int i = 0; i < n && title >= 0 && title != active; i++)
        title = t[title].ob_next;
    return title >= 0 && title != active ? title : 0;
}

/* the N-th child (0 the first) of a box of a tree */
static short nth_child(OBJECT *t, short box, int n)
{
    short k = t[box].ob_head;
    for (int i = 0; i < n && k >= 0 && k != box; i++)
        k = t[k].ob_next;
    return k >= 0 && k != box ? k : -1;
}

/* menu:N's N as AESXCL's trace numbers a bar's items: an attached submenu's past the tree (its object plus the
 * tree's size without the program's menu, which is added last -- its title first in the bar -- times the copy),
 * as XaAES's MN_SELECTED names it: its object */
static short item_of(OBJECT *t, short n)
{
    if (!t)
        return n;
    short count = 0;
    while (count < 4096 && !(t[count].ob_flags & OF_LASTOB))
        count++;
    count++;
    if (n < count)
        return n;
    short bar = t[0].ob_head, active = t[bar].ob_head, first = t[active].ob_head;
    short base = first > 0 && t[first].ob_next != active && first > t[first].ob_next ? first : count;
    return (short)(n % base);
}

static void menu_chosen(short item)
{
    item = item_of(g_bar, item);
    short *m = q_msg(MN_SELECTED, title_of(g_bar, item));
    if (m)
        m[4] = item;
}

static void step(char *s)
{
    short x, y, w, h, top = top_window(&x, &y, &w, &h, 1);
    int a = 0, b = 0, c = 0;
    if (!strncmp(s, "wait:", 5)) {
        g_next = now_ms() + atoi(s + 5);
    } else if (!strncmp(s, "key:", 4)) {        /* key:WORD (hex: scan << 8 | ASCII)[,KSTATE] */
        char *more = NULL;
        unsigned k = (unsigned)strtoul(s + 4, &more, 16);
        q_key(k, more && *more == ',' ? atoi(more + 1) : 0);
    } else if (!strncmp(s, "type:", 5)) {       /* type:TEXT (UTF-8): each character as its key gives it */
        const char *p = s + 5;
        while (*p) {
            unsigned u = utf8_next(&p);
            unsigned char at = u < 0x80 ? (unsigned char)u : tos_atari_char(u);
            unsigned k = u < 0x80 ? ascii_key((unsigned char)u) : at ? at : 0x7F;
            if (u >= 0x80)
                tos_key_unicode((short)k, u);
            q_key(k, 0);
        }
    } else if (!strncmp(s, "click:", 6) || !strncmp(s, "clickw:", 7) || !strncmp(s, "dclickw:", 8)) {
        int dbl = s[0] == 'd', rel = dbl || s[5] == 'w';
        sscanf(s + (dbl ? 8 : rel ? 7 : 6), "%d,%d", &a, &b);
        if (rel && top > 0)
            a += x, b += y;
        q_move(a, b);
        q_button(1, dbl ? 2 : 1);
        q_button(0, 1);
    } else if (!strncmp(s, "rclickw:", 8) || !strncmp(s, "wheelw:", 7)) {
        int wheel = s[0] == 'w';
        sscanf(s + (wheel ? 7 : 8), "%d,%d,%d", &a, &b, &c);
        if (top > 0) {
            q_move(a + x, b + y);
            if (wheel) {
                short *m = q_msg(WM_WHEEL, top);
                if (m)
                    m[4] = (short)(a + x), m[5] = (short)(b + y), m[6] = 0, m[7] = (short)c;
            } else {
                q_button(2, 1);
                q_button(0, 1);
            }
        }
    } else if (!strncmp(s, "movew:", 6) || !strncmp(s, "downw:", 6) || !strncmp(s, "upw:", 4)) {
        int up = s[0] == 'u', down = s[0] == 'd';
        sscanf(s + (up ? 4 : 6), "%d,%d", &a, &b);
        if (top > 0) {
            q_move(a + x, b + y);
            if (down || up)
                q_button(down ? 1 : 0, 1);
        }
    } else if (!strncmp(s, "inkw:", 5)) {       /* inkw:X,Y,W,H of the top window: is anything drawn there? */
        int d = 0, any = 0;
        sscanf(s + 5, "%d,%d,%d,%d", &a, &b, &c, &d);
        short vh = aes_screen_handle(), pel, pen, first = -1;
        graf_mouse(M_OFF, NULL);
        for (int j = 0; j < d && !any; j++)
            for (int i = 0; i < c && !any; i++) {
                v_get_pixel(vh, (short)(x + a + i), (short)(y + b + j), &pel, &pen);
                if (first < 0)
                    first = pel;
                any = pel != first;
            }
        graf_mouse(M_ON, NULL);
        fprintf(stderr, "AESTOS: inkw %d,%d: %s\n", a, b, any ? "drawn" : "empty");
    } else if (!strcmp(s, "press")) {
        q_button(1, 1);
        q_button(0, 1);
    } else if (!strncmp(s, "pick:", 5)) {
        g_pick = atoi(s + 5);
    } else if (!strncmp(s, "dlg:", 4)) {
        g_dlg = atoi(s + 4);
    } else if (!strncmp(s, "file:", 5)) {
        snprintf(g_file, sizeof(g_file), "%s", s + 5);
        g_file_on = 1;
    } else if (!strncmp(s, "menu:", 5)) {
        menu_chosen((short)atoi(s + 5));
    } else if (!strncmp(s, "mbar:", 5)) {       /* the bar's title N opened, its item then pick:'s */
        int n = atoi(s + 5);
        if (g_bar) {
            short bar = g_bar[0].ob_head, screen = g_bar[bar].ob_next;
            short box = nth_child(g_bar, screen, n);
            short item = box >= 0 && g_pick >= 0 ? nth_child(g_bar, box, g_pick) : -1;
            g_pick = -1;
            if (item > 0)
                menu_chosen(item);
        }
    } else if (!strncmp(s, "arrowed:", 8)) {  /* arrowed:N, the top window's arrows or track (WA_: 0 a page up, 1 a page
                                             * down, 2 a line up, 3 a line down, 4..7 the same sideways) as the AES
                                             * tells it -- the frame's own parts are the AES's, not the program's */
        if (top > 0) {
            short *m = q_msg(WM_ARROWED, top);
            if (m)
                m[4] = (short)atoi(s + 8);
        }
    } else if (!strcmp(s, "close")) {
        if (top > 0)
            q_msg(WM_CLOSED, top);
    } else if (!strncmp(s, "grow:", 5) || !strncmp(s, "drag:", 5)) {
        sscanf(s + 5, "%d,%d", &a, &b);
        short cx, cy, cw, ch;
        if (top > 0 && top_window(&cx, &cy, &cw, &ch, 0) == top) {
            short *m = q_msg(s[0] == 'g' ? WM_SIZED : WM_MOVED, top);
            if (m && s[0] == 'g')
                m[4] = cx, m[5] = cy, m[6] = (short)(cw + a), m[7] = (short)(ch + b);
            else if (m)
                m[4] = (short)(cx + a), m[5] = (short)(cy + b), m[6] = cw, m[7] = ch;
        }
    } else if (!strncmp(s, "shot:", 5) || !strncmp(s, "wshot:", 6)) {
        struct qev *e = push(Q_SHOT);
        if (e) {
            e->c = s[0] == 'w';
            snprintf(e->name, sizeof(e->name), "%s", s + (e->c ? 6 : 5));
        }
    } else if (!strncmp(s, "dlgshot:", 8)) {
        /* (a native dialog's picture on Windows: the Atari's are in the screen's shots) */
    } else if (*s) {
        fprintf(stderr, "AESTOS: step %s: not here\n", s);
    }
}

/* the steps due now played (their input queued) */
static void tick(void)
{
    if (!playing())
        return;
    while (script_left() && now_ms() >= g_next) {
        char *s = g_at, *end = strchr(s, ';');
        if (end)
            *end = 0;
        g_at = end ? end + 1 : s + strlen(s);
        g_next = now_ms() + 200;
        step(s);
        if (g_at && *g_at == '&')           /* "&STEP": at the same moment as the one before it */
            g_at++, g_next = 0;
    }
}

static void shoot(const struct qev *e)
{
    FILE *f = fopen("d:\\OUT\\SHOTS.TXT", "a");
    if (f) {
        short x, y, w, h;
        if (e->c && top_window(&x, &y, &w, &h, 0) > 0)
            fprintf(f, "%s %d %d %d %d\n", e->name, x, y, w, h);
        else
            fprintf(f, "%s\n", e->name);
        fclose(f);
    }
    Scrdmp();
    fprintf(stderr, "AESTOS: %s %s\n", e->c ? "wshot" : "shot", e->name);
}

/* ---- the calls ------------------------------------------------------------------------------------------- */

static int inside(short x, short y, short w, short h) { return g_mx >= x && g_mx < x + w && g_my >= y && g_my < y + h; }

static int button_now(short clicks, short mask, short state)
{
    if (clicks & 0x100)                     /* (XaAES's, MagiC's: any of the buttons not in that state) */
        return ((g_mb ^ state) & mask) != 0;
    return (g_mb & mask) == (state & mask);
}

/* a menu this AES has not (tos/menu_tos.c): the script's pick:N for it */
int tos_inject_pick(void)
{
    if (!playing())
        return -1;
    int n = g_pick;
    g_pick = -1;
    return n >= 0 ? n : script_left() || g_qn ? -1 : -2;
}

/* The AES's evnt_multi, but a menu's item or a window's closer waits for the keys typed before it.  Under MiNT they all
 * come while a program is busy, and the AES hands its messages out first; it does not say which was first, so all the
 * keys there are go before.  (On an AES alone no menu opens while a program is busy.) */
static short real_multi(short type, short clicks, short mask, short state, short m1f, short m1x, short m1y, short m1w,
                        short m1h, short m2f, short m2x, short m2y, short m2w, short m2h, short *msg,
                        unsigned long timer, short *mx, short *my, short *mb, short *ks, short *key, short *nclk)
{
    static short held[8];
    static int holding;
    short r, none[8];
    if (!holding) {
        r = mt_evnt_multi(type, clicks, mask, state, m1f, m1x, m1y, m1w, m1h, m2f, m2x, m2y, m2w, m2h, msg, timer, mx,
                          my, mb, ks, key, nclk, aes_global);
        if (!(r & MU_MESAG) || !(type & MU_KEYBD) || (msg[0] != MN_SELECTED && msg[0] != WM_CLOSED))
            return r;
        memcpy(held, msg, sizeof(held));
        holding = 1;
        if (r & MU_KEYBD)                   /* (one came with it: that one first) */
            return (short)(r & ~MU_MESAG);
        r &= (short)~MU_MESAG;
        if (r & MU_BUTTON)                  /* (a click with it: the message goes with the click, as it came) */
            goto give;
    } else
        r = 0;
    if (type & MU_KEYBD) {
        short k = mt_evnt_multi(MU_KEYBD | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, none, 20, mx, my, mb, ks, key,
                                nclk, aes_global);
        if (k & MU_KEYBD)
            return (short)(r | MU_KEYBD);
    }
    if (!(type & MU_MESAG))                 /* (it stays for who asks for messages) */
        return mt_evnt_multi(type, clicks, mask, state, m1f, m1x, m1y, m1w, m1h, m2f, m2x, m2y, m2w, m2h, msg, timer, mx,
                             my, mb, ks, key, nclk, aes_global);
    mt_graf_mkstate(mx, my, mb, ks, aes_global);
    *key = 0, *nclk = 0;
give:
    memcpy(msg, held, sizeof(held));
    holding = 0;
    return (short)(r | MU_MESAG);
}

static short evnt_wait(short type, short clicks, short mask, short state, short m1f, short m1x, short m1y, short m1w,
                       short m1h, short m2f, short m2x, short m2y, short m2w, short m2h, short *msg,
                       unsigned long timer, short *mx, short *my, short *mb, short *ks, short *key, short *nclk)
{
    if (!playing())
        return real_multi(type, clicks, mask, state, m1f, m1x, m1y, m1w, m1h, m2f, m2x, m2y, m2w, m2h, msg,
                          timer, mx, my, mb, ks, key, nclk);
    long long until = (type & MU_TIMER) ? now_ms() + (long long)timer : -1;
    short got = 0, k = 0, n = 0, rk = 0, d;
    for (;;) {
        tick();
        struct qev *e;
        while (!got && (e = front()) != NULL) {
            if (e->kind == Q_MOVE) {
                g_mx = e->a, g_my = e->b;
                pop();
            } else if (e->kind == Q_BUTTON) {
                if (!(type & MU_BUTTON))
                    break;
                g_mb = e->a;
                int c = e->b;
                pop();
                if (button_now(clicks, mask, state))
                    got |= MU_BUTTON, n = (short)c;
            } else if (e->kind == Q_KEY) {
                if (!(type & MU_KEYBD))
                    break;
                k = e->a, g_ks = e->b;
                pop();
                got |= MU_KEYBD;
            } else if (e->kind == Q_MESAG) {
                if (!(type & MU_MESAG))
                    break;
                memcpy(msg, e->msg, sizeof(e->msg));
                pop();
                got |= MU_MESAG;
            } else {                        /* Q_SHOT: once the AES's messages (redraws) are answered */
                short r = (type & MU_MESAG) ? mt_evnt_multi(MU_MESAG | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                                            msg, 0, &d, &d, &d, &d, &d, &d, aes_global) : 0;
                if (r & MU_MESAG) {
                    got |= MU_MESAG;
                    break;
                }
                shoot(e);
                pop();
            }
        }
        if ((type & MU_M1) && (m1f ? !inside(m1x, m1y, m1w, m1h) : inside(m1x, m1y, m1w, m1h)))
            got |= MU_M1;
        if ((type & MU_M2) && (m2f ? !inside(m2x, m2y, m2w, m2h) : inside(m2x, m2y, m2w, m2h)))
            got |= MU_M2;
        if (!(got & MU_BUTTON) && (type & MU_BUTTON) && !(g_qn && front()->kind == Q_BUTTON) &&
            button_now(clicks, mask, state) && !(clicks & 0x100))
            got |= MU_BUTTON, n = 1;        /* (the state already as asked: at once, as the AES answers) */
        if (!got) {                         /* the AES's own messages and keys, till the next step or the timer */
            long long t = now_ms(), wake = until >= 0 ? until : t + 1000000;
            if (script_left() && g_next < wake)
                wake = g_next;
            if (g_qn && wake > t + 20)
                wake = t + 20;
            if (wake < t)
                wake = t;
            short real = (short)(type & (MU_MESAG | MU_KEYBD));
            if (real || wake - t < 1000000) {
                short r = real_multi((short)(real | MU_TIMER), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg,
                                     (unsigned long)(wake - t), &d, &d, &d, &d, &rk, &d);
                if (r & MU_KEYBD)
                    k = rk, got |= MU_KEYBD;
                got |= (short)(r & MU_MESAG);
            }
            if (until >= 0 && now_ms() >= until)
                got |= MU_TIMER;
        }
        if (got)
            break;
    }
    *mx = g_mx, *my = g_my, *mb = g_mb, *ks = g_ks, *key = k, *nclk = n;
    if (got & MU_KEYBD)
        g_ks = 0;
    return got;
}

extern int gx_tos_idle(void) __attribute__((weak));     /* (gx's green threads, tos\gxcompat: libgxrt's) */

/* (gx's green threads: before the AES waits, their turn; while one still can run, the wait a moment at a time, the
   caller's events only) */
short tos_evnt_multi(short type, short clicks, short mask, short state, short m1f, short m1x, short m1y, short m1w,
                     short m1h, short m2f, short m2x, short m2y, short m2w, short m2h, short *msg,
                     unsigned long timer, short *mx, short *my, short *mb, short *ks, short *key, short *nclk)
{
    long long end = (type & MU_TIMER) ? now_ms() + (long long)timer : -1;
    while (gx_tos_idle && gx_tos_idle()) {
        long long left = end < 0 ? 20 : end - now_ms();
        short r = evnt_wait(type | MU_TIMER, clicks, mask, state, m1f, m1x, m1y, m1w, m1h, m2f, m2x, m2y, m2w, m2h,
                            msg, left > 20 ? 20 : left < 0 ? 0 : (unsigned long)left, mx, my, mb, ks, key, nclk);
        if (r & MU_MESAG && msg[0] == MN_SELECTED && !tos_menu_told(g_bar, msg))
            r &= ~MU_MESAG;
        if (!(type & MU_TIMER))
            r &= ~MU_TIMER;
        else if (r & MU_TIMER && now_ms() < end)
            r &= ~MU_TIMER;
        if (r)
            return r;
    }
    if (end >= 0) {
        long long left = end - now_ms();
        timer = left > 0 ? (unsigned long)left : 0;
    }
    for (;;) {
        short r = evnt_wait(type, clicks, mask, state, m1f, m1x, m1y, m1w, m1h, m2f, m2x, m2y, m2w, m2h, msg, timer, mx,
                            my, mb, ks, key, nclk);
        if (r & MU_MESAG && msg[0] == MN_SELECTED && !tos_menu_told(g_bar, msg))
            r &= ~MU_MESAG;
        if (r)
            return r;
    }
}

short tos_graf_mkstate(short *mx, short *my, short *mb, short *ks)
{
    if (!playing())
        return mt_graf_mkstate(mx, my, mb, ks, aes_global);
    tick();
    struct qev *e;
    while ((e = front()) != NULL && e->kind == Q_MOVE) {
        g_mx = e->a, g_my = e->b;
        pop();
    }
    *mx = g_mx, *my = g_my, *mb = g_mb, *ks = g_ks;
    return 1;
}

/* the script played on till WHAT holds (an answer given), or it ends */
static void play_until(int *what)
{
    while (*what < 0 && script_left()) {
        tick();
        evnt_timer(20);
    }
}

/* an AES box of GemX's the Atari's has not (its colour selector): the script's answer (dlg:N) -- 1 OK; -1 no
 * script */
int tos_inject_answer(void)
{
    if (!playing())
        return -1;
    play_until(&g_dlg);
    int id = g_dlg;
    g_dlg = -1;
    return id;
}

short tos_form_alert(short def, const char *text)
{
    if (!playing())
        return mt_form_alert(def, text, aes_global);
    play_until(&g_dlg);
    int id = g_dlg;
    g_dlg = -1;
    const char *word = id == 1 ? "OK" : id == 2 ? "Cancel" : id == 6 ? "Yes" : id == 7 ? "No" : "";
    const char *b = strrchr(text, '[');         /* the buttons: "[ A | B | C ]", the last [ ] */
    short n = 0, hit = 0;
    if (b)
        for (const char *p = b + 1; *p && *p != ']';) {
            while (*p == ' ' || *p == '|')
                p++;
            if (!*p || *p == ']')
                break;
            n++;
            size_t l = strlen(word);
            if (l && !hit && !strncasecmp(p, word, l) && (p[l] == ' ' || p[l] == '|' || p[l] == ']'))
                hit = n;
            while (*p && *p != '|' && *p != ']')
                p++;
        }
    short r = hit ? hit : (id == 1 || id == 6) ? (def > 0 ? def : 1) : (n ? n : 1);
    fprintf(stderr, "AESTOS: alert %s: %d\n", text, r);
    return r;
}

short tos_fsel_exinput(char *path, char *file, short *button, const char *title)
{
    if (!playing()) {
        extern int __mint;
        char dos[512];
        if (__mint || _unx2dos(path, dos, sizeof(dos)))
            return mt_fsel_exinput(path, file, button, title, aes_global);
        short r = mt_fsel_exinput(dos, file, button, title, aes_global);
        _dos2unx(dos, path, 256);           /* (without MiNT: a drive's name in, and out as C has it) */
        return r;
    }
    int on = g_file_on ? 0 : -1;
    while (on < 0 && script_left()) {
        tick();
        if (g_file_on)
            on = 0;
        else
            evnt_timer(20);
    }
    if (!g_file_on) {
        *button = 0;
        return 1;
    }
    g_file_on = 0;
    strcpy(file, g_file);
    *button = 1;
    fprintf(stderr, "AESTOS: fsel %s: %s\n", path, file);
    return 1;
}

short tos_menu_popup(MENU *m, short x, short y, MENU *chosen)
{
    if (tos_menu_own())
        return tos_menu_follow(m, x, y, chosen);
    if (!playing())
        return mt_menu_popup(m, x, y, chosen, aes_global);
    play_until(&g_pick);
    int n = g_pick;
    g_pick = -1;
    short item = n >= 0 ? nth_child(m->mn_tree, m->mn_menu, n) : -1;
    if (item < 0)
        return 0;
    *chosen = *m;
    chosen->mn_item = item;
    return 1;
}

/* form_do: the script's keys and clicks on the dialog (Return its default exit, a click its exit or touchexit
 * object, a selectable one's state turned); the queue's pictures taken meanwhile */
short tos_form_do(OBJECT *tree, short start)
{
    if (!playing())
        return mt_form_do(tree, start, aes_global);
    for (;;) {
        tick();
        struct qev *e = front();
        if (!e) {
            if (!script_left())
                return -1;
            evnt_timer(20);
            continue;
        }
        if (e->kind == Q_MOVE) {
            g_mx = e->a, g_my = e->b;
        } else if (e->kind == Q_SHOT) {
            shoot(e);
        } else if (e->kind == Q_KEY && ((e->a & 0xFF) == 0x0D || (e->a & 0xFF) == 0x1B)) {
            int esc = (e->a & 0xFF) == 0x1B;
            pop();
            for (short i = 0; i < 4096; i++) {
                if (!esc && (tree[i].ob_flags & OF_DEFAULT))
                    return i;
                if (esc && (tree[i].ob_flags & OF_EXIT) && !(tree[i].ob_flags & OF_DEFAULT))
                    return i;
                if (tree[i].ob_flags & OF_LASTOB)
                    break;
            }
            continue;
        } else if (e->kind == Q_BUTTON && e->a) {
            short obj = objc_find(tree, 0, 8, g_mx, g_my);
            pop();
            if (obj >= 0 && (tree[obj].ob_flags & OF_SELECTABLE))
                tree[obj].ob_state ^= OS_SELECTED;
            if (obj >= 0 && (tree[obj].ob_flags & (OF_EXIT | OF_TOUCHEXIT)))
                return (short)(obj | (e->b > 1 ? 0x8000 : 0));
            continue;
        }
        pop();
    }
}

short tos_menu_bar(OBJECT *tree, short mode)
{
    if (mode == 1)
        g_bar = tree;
    else if (mode == 0 && tree == g_bar)
        g_bar = NULL;
    return mt_menu_bar(tree, mode, aes_global);
}
