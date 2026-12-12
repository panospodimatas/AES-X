/*
 * AES-X
 * bgiwin.c: the BGI's window, its keys and its mouse; the tests' frames.
 *
 * Windows: initgraph opens a window of its own, on a thread of its own, which shows
 * the visual page whenever the picture has changed (at most 60 times a second) -- the
 * program never has to let it: it may draw, wait for a key or read the console. The
 * keys and the mouse go into queues: C's getch and kbhit (graphics.h), and Pascal's
 * Crt, Keyboard and Mouse through npcon's hooks (the Graph unit sets them), take them.
 * Its close box ends the program (Pascal: Halt, through bgi_set_onclose), at its next
 * drawing or wait, or after two seconds when it does neither.
 *
 * Tests (NPCON_TEST set, as npcon's): no window. A frame -- the visual page -- is a
 * line "graph <w>x<h> <crc32 of its colours>" and "----" added to NPCON_TEST's file,
 * at closegraph, at the end, and at a "dump" in the keys (npcon's NPCON_KEYS, or C's
 * getch here); with NPBGI_PNG=<prefix> it is <prefix>NNN.png too.
 *
 * X11 (Linux, the BSDs; A11 G5): the same, with Xlib, loaded when initgraph first asks
 * (dlopen: a program that opens no window, or a machine without X, needs no libX11).  No
 * display, or no TrueColor visual: no window (initgraph says grNotDetected).
 *
 * GemX and the web (G5): a GEM window -- on the web in the page's canvas, GemX's AES and VDI
 * being AESXCL's there -- shown from the program's own thread (GemX's AES is the program's one
 * connection): at most 50 times a second while it draws, and whenever it waits or asks.
 */

#include "bgiint.h"
#include "bgifont.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#include <conio.h>
#define i_WINDOW 1
#elif (defined(__GEMX__) || defined(__MINT__) || defined(__EMSCRIPTEN__)) && !defined(BGI_NO_WINDOW)
/* (the web: GemX's AES and VDI in the page, its screen the page's canvas -- AESXCL's, web\build.py's.  BGI_NO_WINDOW:
 * none -- web\build.py's libbgi_node.a, for a program run by node, with no page) */
#include <aes.h>
#include <vdi.h>
#include <time.h>
#include <unistd.h>
#define i_WINDOW 1
#define i_GEM 1
#elif defined(BGI_NO_WINDOW)
#include <time.h>
#include <unistd.h>
#define i_WINDOW 0
#else
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <dlfcn.h>
#include <poll.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#define i_WINDOW 1
#define i_X11 1
#endif

#define G bgi_g

/*---------------------------------------------------------------------------*/
/* The queues */

#define i_QN 64

#if i_WINDOW
static uint32_t i_keys[i_QN];
static int i_nkeys = 0;
static int32_t i_mice[i_QN][4]; /* x, y, buttons, action (1 pressed, 2 released, 4 moved) */
static int i_nmice = 0;
#endif
static int32_t i_mx = 0, i_my = 0, i_mb = 0;
static void (*i_onclose)(void) = NULL;
static int i_test = -1;

int bgi_win_test(void)
{
    if (i_test < 0)
        i_test = getenv("NPCON_TEST") != NULL;
    return i_test;
}

void bgi_set_onclose(void (*fn)(void))
{
    i_onclose = fn;
}

/* The window was closed: the program ends (once) */
void bgi_quit(void)
{
    static int quitting = 0;
    if (quitting)
        return;
    quitting = 1;
    if (i_onclose != NULL)
        i_onclose();
    bgi_closegraph();
    exit(0);
}

/*---------------------------------------------------------------------------*/
/* Tests: frames */

static uint32_t i_crc_table[256];

static uint32_t i_crc(uint32_t crc, const uint8_t *p, size_t n)
{
    size_t i;
    if (i_crc_table[1] == 0)
    {
        uint32_t c, k;
        int j;
        for (k = 0; k < 256; k++)
        {
            c = k;
            for (j = 0; j < 8; j++)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            i_crc_table[k] = c;
        }
    }
    crc = ~crc;
    for (i = 0; i < n; i++)
        crc = i_crc_table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

static void i_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v;
}

static void i_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t n)
{
    uint8_t b[4];
    uint32_t crc;
    i_be32(b, n);
    fwrite(b, 1, 4, f);
    fwrite(type, 1, 4, f);
    if (n > 0)
        fwrite(data, 1, n, f);
    crc = i_crc(i_crc(0, (const uint8_t *)type, 4), data, n);
    i_be32(b, crc);
    fwrite(b, 1, 4, f);
}

/* The visual page as a PNG: the palette's colours, the rows stored (not compressed) */
static void i_png(const char *path, const uint8_t *pix, int w, int h)
{
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    size_t raw = (size_t)(w + 1) * (size_t)h, blocks = raw / 65535 + 1, n, at = 0, i;
    uint8_t *z = malloc(2 + raw + blocks * 5 + 4), *q, hdr[13], pal[768];
    uint32_t a = 1, b = 0;
    FILE *f;
    int y, x;
    if (z == NULL)
        return;
    q = z;
    *q++ = 0x78, *q++ = 0x01;
    for (y = 0; y < h; y++)
    {
        for (x = -1; x < w; x++)
        {
            uint8_t v = x < 0 ? 0 : pix[(size_t)y * (size_t)w + (size_t)x];
            if (at % 65535 == 0)
            {
                n = raw - at < 65535 ? raw - at : 65535;
                *q++ = (uint8_t)(at + n == raw), *q++ = (uint8_t)n, *q++ = (uint8_t)(n >> 8), *q++ = (uint8_t)~n, *q++ = (uint8_t)(~n >> 8);
            }
            *q++ = v, at++;
            a = (a + v) % 65521, b = (b + a) % 65521;
        }
    }
    i_be32(q, b << 16 | a), q += 4;
    i_be32(hdr, (uint32_t)w), i_be32(hdr + 4, (uint32_t)h);
    hdr[8] = 8, hdr[9] = 3, hdr[10] = hdr[11] = hdr[12] = 0;
    for (i = 0; i < 256; i++)
        pal[3 * i] = (uint8_t)(G.pal[i] >> 16), pal[3 * i + 1] = (uint8_t)(G.pal[i] >> 8), pal[3 * i + 2] = (uint8_t)G.pal[i];
    f = fopen(path, "wb");
    if (f != NULL)
    {
        fwrite(sig, 1, 8, f);
        i_chunk(f, "IHDR", hdr, 13);
        i_chunk(f, "PLTE", pal, 768);
        i_chunk(f, "IDAT", z, (uint32_t)(q - z));
        i_chunk(f, "IEND", NULL, 0);
        fclose(f);
    }
    free(z);
}

void bgi_win_frame(void)
{
    static int count = 0;
    const char *path = getenv("NPCON_TEST"), *png = getenv("NPBGI_PNG");
    const uint8_t *pix = G.page[G.visual];
    uint32_t crc = 0;
    size_t i, n = (size_t)G.w * (size_t)G.h;
    if (pix == NULL)
        return;
    for (i = 0; i < n; i++)
    {
        uint32_t c = G.pal[pix[i]];
        uint8_t rgb[3] = {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
        crc = i_crc(crc, rgb, 3);
    }
    if (path != NULL && *path != '\0')
    {
        FILE *f = fopen(path, "ab");
        if (f != NULL)
        {
            fprintf(f, "graph %dx%d %08x\n----\n", G.w, G.h, (unsigned)crc);
            fclose(f);
        }
    }
    count++;
    if (png != NULL && *png != '\0')
    {
        char name[1024];
        snprintf(name, sizeof(name), "%s%03d.png", png, count);
        i_png(name, pix, G.w, G.h);
    }
}

static void i_atexit(void)
{
    if (G.open && bgi_win_test())
        bgi_closegraph();
}

/*---------------------------------------------------------------------------*/
/* Keys as the PC's BIOS gives them (npcon's codes): shift 1 right, 2 left, 4 Ctrl, 8 Alt */

static uint32_t i_fkey(int n, int shift)
{
    if (n <= 10)
        return (uint32_t)((shift & 8) ? 0x68 + n - 1 : (shift & 4) ? 0x5E + n - 1 : (shift & 3) ? 0x54 + n - 1 : 0x3B + n - 1) << 8;
    return (uint32_t)((shift & 8) ? 0x8B + n - 11 : (shift & 4) ? 0x89 + n - 11 : (shift & 3) ? 0x87 + n - 11 : 0x85 + n - 11) << 8;
}

/* k: 0 Home, 1 Up, 2 PgUp, 3 Left, 4 Right, 5 End, 6 Down, 7 PgDn, 8 Ins, 9 Del */
static uint32_t i_navkey(int k, int shift)
{
    static const uint8_t plain[] = {0x47, 0x48, 0x49, 0x4B, 0x4D, 0x4F, 0x50, 0x51, 0x52, 0x53};
    static const uint8_t ctrl[] = {0x77, 0x8D, 0x84, 0x73, 0x74, 0x75, 0x91, 0x76, 0x92, 0x93};
    static const uint8_t alt[] = {0x97, 0x98, 0x99, 0x9B, 0x9D, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3};
    return (uint32_t)((shift & 8) ? alt[k] : (shift & 4) ? ctrl[k] : plain[k]) << 8;
}

/* 0 Enter, 1 Esc, 2 Backspace, 3 Tab */
static uint32_t i_ctlkey(int which, int shift)
{
    switch (which)
    {
    case 0: return (shift & 8) ? 0x1C00 : (shift & 4) ? 0x1C0A : 0x1C0D;
    case 1: return (shift & 8) ? 0x0100 : 0x011B;
    case 2: return (shift & 8) ? 0x0E00 : (shift & 4) ? 0x0E7F : 0x0E08;
    default: return (shift & 8) ? 0xA500 : (shift & 4) ? 0x9400 : (shift & 3) ? 0x0F00 : 0x0F09;
    }
}

#if i_WINDOW
/* A character as code page 437 has it, '?' when it has not */
static uint8_t i_to437(uint32_t u)
{
    int i;
    if (u < 128)
        return (uint8_t)u;
    for (i = 128; i < 256; i++)
        if (bgi_cp437[i] == u)
            return (uint8_t)i;
    return '?';
}
#endif

/* The PC's scan code of an ASCII character's key (US layout) */
static uint8_t i_scan_of(uint8_t c)
{
    static const char *const rows[] = {"1234567890-=", "qwertyuiop[]", "asdfghjkl;'`", "\\zxcvbnm,./"};
    static const uint8_t first[] = {0x02, 0x10, 0x1E, 0x2B};
    int r;
    if (c >= 'A' && c <= 'Z')
        c = (uint8_t)(c - 'A' + 'a');
    for (r = 0; r < 4 && c != 0; r++)
    {
        const char *p = strchr(rows[r], c);
        if (p != NULL)
            return (uint8_t)(first[r] + (p - rows[r]));
    }
    return c == ' ' ? 0x39 : 0;
}

/*---------------------------------------------------------------------------*/
/* The window */

#if i_WINDOW
static int i_dw = 0, i_dh = 0;
static unsigned i_shown = 0;
#endif

#if defined(_WIN32)

static HANDLE i_thread = NULL, i_ready = NULL, i_event = NULL;
static HWND i_hwnd = NULL;
static CRITICAL_SECTION i_cs;
static int i_locked = 0;
static int i_swallow = 0;

static void i_lock(void)
{
    EnterCriticalSection(&i_cs);
}

static void i_unlock(void)
{
    LeaveCriticalSection(&i_cs);
}

static void i_wake(void)
{
    SetEvent(i_event);
}

static void i_waitev(unsigned ms)
{
    WaitForSingleObject(i_event, ms);
}

static int i_running(void)
{
    return i_thread != NULL;
}

static void i_tend(void) {}

#elif i_X11

/* X11 (Linux, the BSDs): Xlib loaded when initgraph first asks (dlopen: a program without a
 * window, or a machine without X, needs no libX11), a window of its own on a thread of its
 * own with a connection of its own -- the thread alone calls Xlib.  The picture: the visual
 * page scaled into a 32-bit image (a TrueColor visual of depth 24 or 32; else no window) */

static struct
{
    void *lib;
    Display *(*OpenDisplay)(const char *);
    int (*CloseDisplay)(Display *);
    Window (*CreateSimpleWindow)(Display *, Window, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long);
    int (*StoreName)(Display *, Window, const char *);
    Atom (*InternAtom)(Display *, const char *, Bool);
    Status (*SetWMProtocols)(Display *, Window, Atom *, int);
    void (*SetWMNormalHints)(Display *, Window, XSizeHints *);
    int (*SelectInput)(Display *, Window, long);
    int (*MapRaised)(Display *, Window);
    int (*UnmapWindow)(Display *, Window);
    int (*DestroyWindow)(Display *, Window);
    int (*SetInputFocus)(Display *, Window, int, Time);
    int (*Pending)(Display *);
    int (*NextEvent)(Display *, XEvent *);
    int (*Flush)(Display *);
    int (*LookupString)(XKeyEvent *, char *, int, KeySym *, XComposeStatus *);
    XImage *(*CreateImage)(Display *, Visual *, unsigned, int, int, char *, unsigned, unsigned, int, int);
    int (*PutImage)(Display *, Drawable, GC, XImage *, int, int, int, int, unsigned, unsigned);
    GC (*CreateGC)(Display *, Drawable, unsigned long, XGCValues *);
    int (*FreeGC)(Display *, GC);
} X;

static pthread_mutex_t i_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t i_cond = PTHREAD_COND_INITIALIZER;
static int i_signalled = 0;
static pthread_t i_xthread;
static volatile int i_xon = 0;    /* the thread runs */
static volatile int i_xready = 0; /* 1 the window is there, -1 it could not be */
static volatile int i_xquit = 0, i_xhide = 0;

static void i_lock(void)
{
    pthread_mutex_lock(&i_mtx);
}

static void i_unlock(void)
{
    pthread_mutex_unlock(&i_mtx);
}

static void i_wake(void)
{
    pthread_mutex_lock(&i_mtx);
    i_signalled = 1;
    pthread_cond_broadcast(&i_cond);
    pthread_mutex_unlock(&i_mtx);
}

static void i_waitev(unsigned ms)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += ms / 1000;
    t.tv_nsec += (long)(ms % 1000) * 1000000L;
    if (t.tv_nsec >= 1000000000L)
        t.tv_sec++, t.tv_nsec -= 1000000000L;
    pthread_mutex_lock(&i_mtx);
    while (!i_signalled)
        if (pthread_cond_timedwait(&i_cond, &i_mtx, &t) != 0)
            break;
    i_signalled = 0;
    pthread_mutex_unlock(&i_mtx);
}

static int i_running(void)
{
    return i_xon;
}

static void i_tend(void) {}

static unsigned long i_now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long)t.tv_sec * 1000UL + (unsigned long)(t.tv_nsec / 1000000L);
}
#elif i_GEM

/* GemX: one thread (GemX's AES is a program's one connection, and AESXCL's or gxrt's may be it): no lock;
 * waiting is the AES's events, i_events, and the window is shown from the program's own calls (i_tend) */
static short i_win = 0, i_vh = 0;
static GRECT i_work;

static void i_lock(void) {}
static void i_unlock(void) {}
static void i_wake(void) {}
static void i_events(unsigned ms);
static void i_waitev(unsigned ms) { i_events(ms); }
static void i_tend(void);

static int i_running(void)
{
    return i_win > 0;
}

static unsigned long i_now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long)t.tv_sec * 1000UL + (unsigned long)(t.tv_nsec / 1000000L);
}
#endif

#if i_WINDOW

static void i_push_key(uint32_t code, int shift)
{
    i_lock();
    if (i_nkeys < i_QN)
        i_keys[i_nkeys++] = (code & 0xFFFF) | ((uint32_t)(shift & 0xFF) << 16) | (3u << 24);
    i_unlock();
    i_wake();
}

static void i_push_mouse(int32_t x, int32_t y, int32_t buttons)
{
    int32_t action;
    i_lock();
    if (buttons != i_mb)
        action = (buttons & ~i_mb) != 0 ? 1 : 2;
    else if (x != i_mx || y != i_my)
        action = 4;
    else
        action = 0;
    i_mx = x, i_my = y, i_mb = buttons;
    if (action != 0 && i_nmice < i_QN)
    {
        i_mice[i_nmice][0] = x, i_mice[i_nmice][1] = y, i_mice[i_nmice][2] = buttons, i_mice[i_nmice][3] = action;
        i_nmice++;
    }
    i_unlock();
    if (action != 0)
        i_wake();
}


/* The picture's size in the window, as Windows's (i_size): the old modes 4 by 3, the small ones doubled, all
 * within sw by sh (X11's, GemX's) */
static void i_fit(int sw, int sh)
{
    i_dw = G.w, i_dh = G.h;
    if (G.w <= 720 && G.w * 3 != G.h * 4)
        i_dh = G.w * 3 / 4;
    if (i_dw < 600)
        i_dw *= 2, i_dh *= 2;
    if (sw > 0 && i_dw > sw)
        i_dh = i_dh * sw / i_dw, i_dw = sw;
    if (sh > 0 && i_dh > sh)
        i_dw = i_dw * sh / i_dh, i_dh = sh;
}

/* The mouse at x, y of the window: the picture's place */
static void i_mouse_scaled(int x, int y, int32_t buttons)
{
    if (i_dw > 0 && i_dh > 0)
    {
        x = x * G.w / i_dw, y = y * G.h / i_dh;
        x = x < 0 ? 0 : x >= G.w ? G.w - 1 : x;
        y = y < 0 ? 0 : y >= G.h ? G.h - 1 : y;
    }
    i_push_mouse(x, y, buttons);
}
#endif

#if defined(_WIN32)

static int i_shift(void)
{
    int s = 0;
    if (GetKeyState(VK_RSHIFT) & 0x8000)
        s |= 1;
    if (GetKeyState(VK_LSHIFT) & 0x8000)
        s |= 2;
    if (GetKeyState(VK_CONTROL) & 0x8000)
        s |= 4;
    if (GetKeyState(VK_MENU) & 0x8000)
        s |= 8;
    /* AltGr is Ctrl+Alt: a character, not a shortcut */
    if ((GetKeyState(VK_RMENU) & 0x8000) && (GetKeyState(VK_LCONTROL) & 0x8000))
        s &= ~(4 | 8);
    return s;
}

/* A key down: 1 when it is a key of its own (its character, if any, is not wanted) */
static int i_keydown(WPARAM vk, LPARAM lp)
{
    static const WPARAM nav[] = {VK_HOME, VK_UP, VK_PRIOR, VK_LEFT, VK_RIGHT, VK_END, VK_DOWN, VK_NEXT, VK_INSERT, VK_DELETE};
    int shift = i_shift(), n;
    uint8_t scan = (uint8_t)((lp >> 16) & 0xFF);
    if (vk >= VK_F1 && vk <= VK_F12)
    {
        if (vk == VK_F4 && (shift & 8))
            return 0;
        i_push_key(i_fkey((int)(vk - VK_F1) + 1, shift), shift);
        return 1;
    }
    for (n = 0; n < 10; n++)
        if (vk == nav[n])
        {
            i_push_key(i_navkey(n, shift), shift);
            return 1;
        }
    if (vk == VK_RETURN || vk == VK_ESCAPE || vk == VK_BACK || vk == VK_TAB)
    {
        i_push_key(i_ctlkey(vk == VK_RETURN ? 0 : vk == VK_ESCAPE ? 1 : vk == VK_BACK ? 2 : 3, shift), shift);
        return 1;
    }
    if ((shift & 8) && !(shift & 4))
    {
        /* Alt: the scan code alone; Alt+digits and - = have their own */
        if (vk >= '1' && vk <= '9')
            i_push_key((uint32_t)(0x78 + vk - '1') << 8, shift);
        else if (vk == '0')
            i_push_key(0x8100, shift);
        else if (vk == VK_OEM_MINUS)
            i_push_key(0x8200, shift);
        else if (vk == VK_OEM_PLUS)
            i_push_key(0x8300, shift);
        else if (scan != 0 && ((vk >= 'A' && vk <= 'Z') || vk == VK_SPACE))
            i_push_key((uint32_t)scan << 8, shift);
        else
            return 0;
        return 1;
    }
    if ((shift & 4) && !(shift & 8) && vk >= 'A' && vk <= 'Z')
    {
        i_push_key((uint32_t)i_scan_of((uint8_t)vk) << 8 | (uint32_t)(vk - 'A' + 1), shift);
        return 1;
    }
    return 0;
}

static void i_mouse_at(HWND h, LPARAM lp, int32_t buttons)
{
    (void)h;
    i_mouse_scaled((short)LOWORD(lp), (short)HIWORD(lp), buttons);
}

static int32_t i_buttons(WPARAM wp)
{
    return ((wp & MK_LBUTTON) ? 1 : 0) | ((wp & MK_RBUTTON) ? 2 : 0) | ((wp & MK_MBUTTON) ? 4 : 0);
}

static LRESULT CALLBACK i_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_TIMER:
        if (wp == 1 && G.gen != i_shown)
            InvalidateRect(h, NULL, FALSE);
        else if (wp == 2)
            ExitProcess(0); /* closed, and the program did not end */
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        struct
        {
            BITMAPINFOHEADER hdr;
            RGBQUAD c[256];
        } bi;
        const uint8_t *src = G.page[G.visual];
        int i;
        i_shown = G.gen;
        memset(&bi, 0, sizeof(bi));
        bi.hdr.biSize = sizeof(bi.hdr);
        bi.hdr.biWidth = G.w;
        bi.hdr.biHeight = -G.h;
        bi.hdr.biPlanes = 1;
        bi.hdr.biBitCount = 8;
        bi.hdr.biCompression = BI_RGB;
        bi.hdr.biClrUsed = 256;
        for (i = 0; i < 256; i++)
        {
            bi.c[i].rgbRed = (BYTE)(G.pal[i] >> 16);
            bi.c[i].rgbGreen = (BYTE)(G.pal[i] >> 8);
            bi.c[i].rgbBlue = (BYTE)G.pal[i];
        }
        if (src != NULL)
        {
            SetStretchBltMode(dc, COLORONCOLOR);
            StretchDIBits(dc, 0, 0, i_dw, i_dh, 0, 0, G.w, G.h, src, (BITMAPINFO *)&bi, DIB_RGB_COLORS, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wp == VK_SHIFT || wp == VK_CONTROL || wp == VK_MENU || wp == VK_CAPITAL || wp == VK_NUMLOCK || wp == VK_SCROLL || wp == VK_LWIN || wp == VK_RWIN)
            break;
        if (i_keydown(wp, lp))
        {
            i_swallow = 1;
            return 0;
        }
        i_swallow = 0;
        break;
    case WM_CHAR:
        if (i_swallow)
            i_swallow = 0;
        else
            i_push_key((uint32_t)((lp >> 16) & 0xFF) << 8 | i_to437((uint32_t)wp), i_shift());
        return 0;
    case WM_SYSCHAR:
        return 0;
    case WM_MOUSEMOVE:
        i_mouse_at(h, lp, i_buttons(wp));
        return 0;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        SetCapture(h);
        i_mouse_at(h, lp, i_buttons(wp));
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        if (i_buttons(wp) == 0)
            ReleaseCapture();
        i_mouse_at(h, lp, i_buttons(wp));
        return 0;
    case WM_CLOSE:
        G.closing = 1;
        SetEvent(i_event);
        SetTimer(h, 2, 2000, NULL);
        return 0;
    case WM_APP:
        DestroyWindow(h);
        return 0;
    case WM_APP + 1:
        ShowWindow(h, wp ? SW_HIDE : SW_SHOW);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* The window's size on the screen: the old modes 4 by 3, the small ones doubled, all within the desktop */
static void i_size(void)
{
    RECT work;
    i_dw = G.w, i_dh = G.h;
    if (G.w <= 720 && G.w * 3 != G.h * 4)
        i_dh = G.w * 3 / 4;
    if (i_dw < 600)
        i_dw *= 2, i_dh *= 2;
    if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0))
    {
        int ww = work.right - work.left - 16, wh = work.bottom - work.top - 48;
        if (i_dw > ww)
            i_dh = i_dh * ww / i_dw, i_dw = ww;
        if (i_dh > wh)
            i_dw = i_dw * wh / i_dh, i_dh = wh;
    }
}

static DWORD WINAPI i_run(LPVOID arg)
{
    static const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    WNDCLASSW wc;
    RECT r;
    MSG m;
    WCHAR title[MAX_PATH], *t, *dot;
    (void)arg;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = i_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.lpszClassName = L"gxBGI";
    RegisterClassW(&wc);
    /* the title: the program's name */
    GetModuleFileNameW(NULL, title, MAX_PATH);
    t = wcsrchr(title, L'\\') != NULL ? wcsrchr(title, L'\\') + 1 : title;
    dot = wcsrchr(t, L'.');
    if (dot != NULL)
        *dot = 0;
    i_size();
    r.left = 0, r.top = 0, r.right = i_dw, r.bottom = i_dh;
    AdjustWindowRect(&r, style, FALSE);
    i_hwnd = CreateWindowW(L"gxBGI", t, style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (i_hwnd != NULL)
    {
        ShowWindow(i_hwnd, SW_SHOW);
        SetForegroundWindow(i_hwnd);
        SetTimer(i_hwnd, 1, 16, NULL);
    }
    SetEvent(i_ready);
    if (i_hwnd == NULL)
        return 0;
    while (GetMessageW(&m, NULL, 0, 0) > 0)
    {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}

int bgi_win_open(void)
{
    static int once = 0;
    if (!once)
    {
        once = 1;
        atexit(i_atexit);
    }
    i_nkeys = i_nmice = 0;
    i_mx = i_my = i_mb = 0;
    if (bgi_win_test())
        return 1;
    if (!i_locked)
    {
        InitializeCriticalSection(&i_cs);
        i_event = CreateEventW(NULL, FALSE, FALSE, NULL);
        i_locked = 1;
    }
    i_ready = CreateEventW(NULL, TRUE, FALSE, NULL);
    i_hwnd = NULL;
    i_thread = CreateThread(NULL, 0, i_run, NULL, 0, NULL);
    if (i_thread == NULL)
        return 0;
    WaitForSingleObject(i_ready, 10000);
    CloseHandle(i_ready);
    i_ready = NULL;
    if (i_hwnd == NULL)
    {
        WaitForSingleObject(i_thread, 1000);
        CloseHandle(i_thread);
        i_thread = NULL;
        return 0;
    }
    return 1;
}

void bgi_win_close(void)
{
    if (i_thread == NULL)
        return;
    PostMessageW(i_hwnd, WM_APP, 0, 0);
    WaitForSingleObject(i_thread, 3000);
    CloseHandle(i_thread);
    i_thread = NULL;
    i_hwnd = NULL;
}

void bgi_win_hide(int hide)
{
    if (i_hwnd != NULL)
        PostMessageW(i_hwnd, WM_APP + 1, (WPARAM)hide, 0);
}

#elif i_X11

static int i_xload(void)
{
    static const char *const names[] = {"libX11.so.6", "libX11.so.7", "libX11.so"};
    size_t i;
    if (X.lib != NULL)
        return 1;
    for (i = 0; i < sizeof(names) / sizeof(names[0]) && X.lib == NULL; i++)
        X.lib = dlopen(names[i], RTLD_NOW | RTLD_LOCAL);
    if (X.lib == NULL)
        return 0;
#define i_SYM(f) (*(void **)&X.f = dlsym(X.lib, "X" #f)) == NULL
    if (i_SYM(OpenDisplay) || i_SYM(CloseDisplay) || i_SYM(CreateSimpleWindow) || i_SYM(StoreName) || i_SYM(InternAtom) ||
        i_SYM(SetWMProtocols) || i_SYM(SetWMNormalHints) || i_SYM(SelectInput) || i_SYM(MapRaised) || i_SYM(UnmapWindow) ||
        i_SYM(DestroyWindow) || i_SYM(SetInputFocus) || i_SYM(Pending) || i_SYM(NextEvent) || i_SYM(Flush) ||
        i_SYM(LookupString) || i_SYM(CreateImage) || i_SYM(PutImage) || i_SYM(CreateGC) || i_SYM(FreeGC))
    {
        dlclose(X.lib);
        X.lib = NULL;
        return 0;
    }
#undef i_SYM
    return 1;
}

/* A key pressed, as i_keydown does Windows's (npcon's codes) */
static void i_xkey(XKeyEvent *e)
{
    static const KeySym nav[] = {XK_Home, XK_Up, XK_Prior, XK_Left, XK_Right, XK_End, XK_Down, XK_Next, XK_Insert, XK_Delete};
    static const KeySym kpnav[] = {XK_KP_Home, XK_KP_Up, XK_KP_Prior, XK_KP_Left, XK_KP_Right, XK_KP_End, XK_KP_Down, XK_KP_Next, XK_KP_Insert, XK_KP_Delete};
    char buf[16];
    KeySym ks = NoSymbol;
    int n = X.LookupString(e, buf, (int)sizeof(buf), &ks, NULL), k;
    int shift = ((e->state & ShiftMask) ? 2 : 0) | ((e->state & ControlMask) ? 4 : 0) | ((e->state & Mod1Mask) ? 8 : 0);
    uint32_t u = 0;
    if (IsModifierKey(ks) || ks == XK_Caps_Lock || ks == XK_Num_Lock || ks == XK_Scroll_Lock || ks == XK_ISO_Level3_Shift)
        return;
    if (ks >= XK_F1 && ks <= XK_F12)
    {
        if (!(ks == XK_F4 && (shift & 8)))
            i_push_key(i_fkey((int)(ks - XK_F1) + 1, shift), shift);
        return;
    }
    for (k = 0; k < 10; k++)
        if (ks == nav[k] || ks == kpnav[k])
        {
            i_push_key(i_navkey(k, shift), shift);
            return;
        }
    if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_Escape || ks == XK_BackSpace || ks == XK_Tab || ks == XK_ISO_Left_Tab)
    {
        i_push_key(i_ctlkey(ks == XK_Return || ks == XK_KP_Enter ? 0 : ks == XK_Escape ? 1 : ks == XK_BackSpace ? 2 : 3, shift), shift);
        return;
    }
    if (ks >= 'A' && ks <= 'Z')
        ks = ks - 'A' + 'a';
    if ((shift & 8) && !(shift & 4))
    {
        /* Alt: the scan code alone; Alt+digits and - = have their own */
        if (ks >= '1' && ks <= '9')
            i_push_key((uint32_t)(0x78 + ks - '1') << 8, shift);
        else if (ks == '0')
            i_push_key(0x8100, shift);
        else if (ks == '-')
            i_push_key(0x8200, shift);
        else if (ks == '=')
            i_push_key(0x8300, shift);
        else if ((ks >= 'a' && ks <= 'z') || ks == ' ')
            i_push_key((uint32_t)i_scan_of((uint8_t)ks) << 8, shift);
        return;
    }
    if ((shift & 4) && !(shift & 8) && ks >= 'a' && ks <= 'z')
    {
        i_push_key((uint32_t)i_scan_of((uint8_t)ks) << 8 | (uint32_t)(ks - 'a' + 1), shift);
        return;
    }
    /* a character: Latin-1's key symbols are its code points, and 0x1000000 + a code point the rest */
    if ((ks >= 0x20 && ks <= 0x7E) || (ks >= 0xA0 && ks <= 0xFF))
        u = (uint32_t)ks;
    else if ((ks & 0xFF000000UL) == 0x01000000UL)
        u = (uint32_t)(ks & 0xFFFFFF);
    else if (n == 1)
        u = (uint8_t)buf[0];
    if (u == 0)
        return;
    if ((e->state & ShiftMask) && u >= 'a' && u <= 'z')
        u = u - 'a' + 'A';
    i_push_key((uint32_t)(u < 128 ? i_scan_of((uint8_t)u) : 0) << 8 | i_to437(u), shift);
}

static int32_t i_xbuttons(unsigned state)
{
    return ((state & Button1Mask) ? 1 : 0) | ((state & Button3Mask) ? 2 : 0) | ((state & Button2Mask) ? 4 : 0);
}

static int32_t i_xbutton(unsigned b)
{
    return b == Button1 ? 1 : b == Button3 ? 2 : b == Button2 ? 4 : 0;
}

static int i_shift_of(unsigned long mask)
{
    int s = 0;
    if (mask == 0)
        return 0;
    while (!(mask & 1))
        mask >>= 1, s++;
    return s;
}

/* The visual page, scaled, into the image; then to the window */
static void i_xpaint(Display *d, Window w, GC gc, XImage *img, Visual *v)
{
    const uint8_t *src = G.page[G.visual];
    uint32_t px[256], *dst = (uint32_t *)img->data;
    int rs = i_shift_of(v->red_mask), gs = i_shift_of(v->green_mask), bs = i_shift_of(v->blue_mask);
    int x, y, i;
    i_shown = G.gen;
    if (src == NULL)
        return;
    for (i = 0; i < 256; i++)
        px[i] = (uint32_t)((((G.pal[i] >> 16) & 0xFF) << rs) | (((G.pal[i] >> 8) & 0xFF) << gs) | ((G.pal[i] & 0xFF) << bs));
    for (y = 0; y < i_dh; y++)
    {
        const uint8_t *row = src + (size_t)(y * G.h / i_dh) * (size_t)G.w;
        uint32_t *out = (uint32_t *)((char *)dst + (size_t)y * (size_t)img->bytes_per_line);
        for (x = 0; x < i_dw; x++)
            out[x] = px[row[x * G.w / i_dw]];
    }
    X.PutImage(d, w, gc, img, 0, 0, 0, 0, (unsigned)i_dw, (unsigned)i_dh);
    X.Flush(d);
}

static void *i_xrun(void *arg)
{
    Display *d;
    Window w;
    GC gc;
    XImage *img;
    Visual *v;
    Atom del;
    XSizeHints hints;
    XEvent e;
    int scr, mapped = 0, hidden = 0, dirty = 1;
    unsigned long closed_at = 0;
    const char *title = "graph";
    (void)arg;
#if defined(__GLIBC__)
    {
        extern char *program_invocation_short_name;
        title = program_invocation_short_name;
    }
#else
    title = getprogname();
#endif
    d = X.OpenDisplay(NULL);
    if (d == NULL)
    {
        i_xready = -1;
        i_wake();
        return NULL;
    }
    scr = DefaultScreen(d);
    v = DefaultVisual(d, scr);
    if (v->class != TrueColor || (DefaultDepth(d, scr) != 24 && DefaultDepth(d, scr) != 32))
    {
        X.CloseDisplay(d);
        i_xready = -1;
        i_wake();
        return NULL;
    }
    i_fit(DisplayWidth(d, scr) - 16, DisplayHeight(d, scr) - 48);
    img = X.CreateImage(d, v, (unsigned)DefaultDepth(d, scr), ZPixmap, 0, calloc((size_t)i_dw * (size_t)i_dh, 4), (unsigned)i_dw, (unsigned)i_dh, 32, 0);
    if (img == NULL || img->data == NULL || img->bits_per_pixel != 32)
    {
        X.CloseDisplay(d);
        i_xready = -1;
        i_wake();
        return NULL;
    }
    {
        /* the image's bytes as this machine writes a 32-bit word (Xlib swaps them for the server) */
        const uint16_t one = 1;
        img->byte_order = *(const uint8_t *)&one ? LSBFirst : MSBFirst;
    }
    w = X.CreateSimpleWindow(d, RootWindow(d, scr), 0, 0, (unsigned)i_dw, (unsigned)i_dh, 0, BlackPixel(d, scr), BlackPixel(d, scr));
    X.StoreName(d, w, title);
    memset(&hints, 0, sizeof(hints));
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = i_dw;
    hints.min_height = hints.max_height = i_dh;
    X.SetWMNormalHints(d, w, &hints);
    del = X.InternAtom(d, "WM_DELETE_WINDOW", False);
    X.SetWMProtocols(d, w, &del, 1);
    X.SelectInput(d, w, ExposureMask | KeyPressMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | StructureNotifyMask);
    gc = X.CreateGC(d, w, 0, NULL);
    X.MapRaised(d, w);
    X.Flush(d);
    i_xready = 1;
    i_wake();
    while (!i_xquit)
    {
        struct pollfd p;
        while (X.Pending(d) > 0)
        {
            X.NextEvent(d, &e);
            switch (e.type)
            {
            case Expose:
                dirty = 1;
                break;
            case MapNotify:
                if (!mapped)
                    X.SetInputFocus(d, w, RevertToParent, CurrentTime);
                mapped = 1;
                dirty = 1;
                break;
            case UnmapNotify:
                mapped = 0;
                break;
            case KeyPress:
                i_xkey(&e.xkey);
                break;
            case ButtonPress:
            case ButtonRelease:
            {
                int32_t b = i_xbutton(e.xbutton.button);
                int32_t now = i_xbuttons(e.xbutton.state);
                if (b == 0)
                    break; /* (the wheel) */
                i_mouse_scaled(e.xbutton.x, e.xbutton.y, e.type == ButtonPress ? (now | b) : (now & ~b));
                break;
            }
            case MotionNotify:
                i_mouse_scaled(e.xmotion.x, e.xmotion.y, i_xbuttons(e.xmotion.state));
                break;
            case ClientMessage:
                if ((Atom)e.xclient.data.l[0] == del && !G.closing)
                {
                    G.closing = 1;
                    closed_at = i_now_ms();
                    i_wake();
                }
                break;
            default:
                break;
            }
        }
        if (i_xhide != hidden)
        {
            hidden = i_xhide;
            if (hidden)
                X.UnmapWindow(d, w);
            else
                X.MapRaised(d, w);
            X.Flush(d);
        }
        if (mapped && (dirty || G.gen != i_shown))
        {
            i_xpaint(d, w, gc, img, v);
            dirty = 0;
        }
        if (closed_at != 0 && i_now_ms() - closed_at > 2000)
            _exit(0); /* closed, and the program did not end */
        p.fd = ConnectionNumber(d);
        p.events = POLLIN;
        p.revents = 0;
        poll(&p, 1, 16);
    }
    X.FreeGC(d, gc);
    X.DestroyWindow(d, w);
    XDestroyImage(img);
    X.CloseDisplay(d);
    return NULL;
}

int bgi_win_open(void)
{
    static int once = 0;
    if (!once)
    {
        once = 1;
        atexit(i_atexit);
    }
    i_nkeys = i_nmice = 0;
    i_mx = i_my = i_mb = 0;
    if (bgi_win_test())
        return 1;
    if (i_xon || !i_xload())
        return i_xon;
    i_xready = 0, i_xquit = 0, i_xhide = 0;
    if (pthread_create(&i_xthread, NULL, i_xrun, NULL) != 0)
        return 0;
    while (i_xready == 0)
        i_waitev(100);
    if (i_xready < 0)
    {
        pthread_join(i_xthread, NULL);
        return 0;
    }
    i_xon = 1;
    return 1;
}

void bgi_win_close(void)
{
    if (!i_xon)
        return;
    i_xquit = 1;
    pthread_join(i_xthread, NULL);
    i_xon = 0;
}

void bgi_win_hide(int hide)
{
    i_xhide = hide;
}

#elif i_GEM

/* GemX (G5): a GEM window of its own, as GemX's own BGI (libgraphics) shows its: the visual page scaled into a
 * 32-bit picture and copied to the window's visible parts by the VDI -- at most 50 times a second while the
 * program draws (bgi_win_changed: the clock looked at once in 512 changes, a system call under QEMU being
 * slow), and whenever it waits or asks (getch, kbhit, delay, the mouse).  Its close box ends the program at once.
 * Under AXTRACE, its place as AESXCL's form line gives it (GemX's ax0 plays it as it plays AESXCL's forms). */

const char *gemsys_own_path(void);     /* (GemX's libvdi, the web's gemsys_web.c: the program's file) */

static uint32_t *i_rgb = NULL;
static int i_stride = 0, i_since = 0, i_closed = 0;
static unsigned long i_last = 0;
static char i_title[80];

static void i_show(void)
{
    const uint8_t *src = G.page[G.visual];
    GRECT r;
    int x, y;
    i_shown = G.gen;
    i_last = i_now_ms();
    if (i_win <= 0 || i_closed || src == NULL || i_rgb == NULL)
        return;
    for (y = 0; y < i_dh; y++)
    {
        const uint8_t *row = src + (size_t)(y * G.h / i_dh) * (size_t)G.w;
        uint32_t *out = i_rgb + (size_t)y * (size_t)i_stride;
        for (x = 0; x < i_dw; x++)
            out[x] = G.pal[row[x * G.w / i_dw]] & 0xFFFFFF;
    }
    {
        MFDB m = {i_rgb, (short)i_stride, (short)i_dh, (short)(i_stride / 16), 0, 32, 0, 0, 0}, scr = {0};
        short none[4] = {0, 0, 0, 0};
        wind_update(BEG_UPDATE);
        graf_mouse(M_OFF, NULL);
        wind_get(i_win, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
        while (r.g_w && r.g_h)
        {
            short x1 = r.g_x > i_work.g_x ? r.g_x : i_work.g_x, y1 = r.g_y > i_work.g_y ? r.g_y : i_work.g_y;
            short x2 = (short)((r.g_x + r.g_w < i_work.g_x + i_dw ? r.g_x + r.g_w : i_work.g_x + i_dw) - 1);
            short y2 = (short)((r.g_y + r.g_h < i_work.g_y + i_dh ? r.g_y + r.g_h : i_work.g_y + i_dh) - 1);
            if (x1 <= x2 && y1 <= y2)
            {
                short clip[4] = {x1, y1, x2, y2};
                short pxy[8] = {(short)(x1 - i_work.g_x), (short)(y1 - i_work.g_y), (short)(x2 - i_work.g_x),
                                (short)(y2 - i_work.g_y), x1, y1, x2, y2};
                vs_clip(i_vh, 1, clip);
                vro_cpyfm(i_vh, S_ONLY, pxy, &m, &scr);
            }
            wind_get(i_win, WF_NEXTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
        }
        vs_clip(i_vh, 0, none);
        graf_mouse(M_ON, NULL);
        wind_update(END_UPDATE);
    }
}

static void i_trace(void)
{
    GRECT o;
    if (getenv("AXTRACE") == NULL || i_win <= 0)
        return;
    wind_get(i_win, WF_CURRXYWH, &o.g_x, &o.g_y, &o.g_w, &o.g_h);
    printf("AESXCL: form BGI \"%s\" at %d,%d %dx%d, work %d,%d %dx%d\n", i_title, o.g_x, o.g_y, o.g_w, o.g_h,
           i_work.g_x, i_work.g_y, i_work.g_w, i_work.g_h);
    fflush(stdout);
}

/* The AES's events, waiting ms at most (0: those there are): keys into the queue, the mouse's moves and
 * buttons (in the picture, or held), a redraw shown, the close box the end */
static void i_events(unsigned ms)
{
    for (;;)
    {
        short m[8], mx, my, mb, ks, key, cl;
        short ev;
        if (i_win <= 0)
            return;
        ev = evnt_multi((short)(MU_MESAG | MU_KEYBD | MU_TIMER), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, m, (long)ms,
                        &mx, &my, &mb, &ks, &key, &cl);
        if (ev & MU_KEYBD)
            i_push_key((uint32_t)(uint16_t)key, ks & 0x0F);
        if ((ev & MU_MESAG) && m[3] == i_win)
        {
            if (m[0] == WM_REDRAW)
                i_show();
            else if (m[0] == WM_TOPPED)
                wind_set(i_win, WF_TOP, 0, 0, 0, 0);
            else if (m[0] == WM_MOVED)
            {
                wind_set(i_win, WF_CURRXYWH, m[4], m[5], m[6], m[7]);
                wind_get(i_win, WF_WORKXYWH, &i_work.g_x, &i_work.g_y, &i_work.g_w, &i_work.g_h);
                i_trace();
            }
            else if (m[0] == WM_CLOSED)
            {
                G.closing = 1;
                bgi_quit();
            }
        }
        graf_mkstate(&mx, &my, &mb, &ks);
        mb &= 3;
        if (mb != 0 || i_mb != 0 ||
            (mx >= i_work.g_x && my >= i_work.g_y && mx < i_work.g_x + i_dw && my < i_work.g_y + i_dh))
            i_mouse_scaled(mx - i_work.g_x, my - i_work.g_y, mb);
        if (ev & MU_TIMER)
            return;
        ms = 0;
    }
}

static void i_tend(void)
{
    if (G.gen != i_shown)
        i_show();
    i_events(0);
}

void bgi_win_changed(void)
{
    unsigned long t;
    if (i_win <= 0 || ++i_since < 512)
        return;
    i_since = 0;
    t = i_now_ms();
    if (t - i_last >= 20)
    {
        i_show();
        i_events(0);
    }
}

int bgi_win_open(void)
{
    static int once = 0;
    short wc, hc, wb, hb, wi[11] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2}, wo[57], x, y;
    GRECT d, o;
    int kind = NAME | MOVER | CLOSER;
    const char *path, *name, *q;
    if (!once)
    {
        once = 1;
        atexit(i_atexit);
    }
    i_nkeys = i_nmice = 0;
    i_mx = i_my = i_mb = 0;
    if (bgi_win_test())
        return 1;
    if (i_win > 0)
        return 1;
    /* (the program's connection to the AES if it has one -- AESXCL's, gxrt's -- else a new one, kept to the end:
     * appl_exit would end theirs too) */
    if (appl_init() < 0)
        return 0;
    i_vh = graf_handle(&wc, &hc, &wb, &hb);
    v_opnvwk(wi, &i_vh, wo);
    if (i_vh <= 0)
        return 0;
    wind_get(0, WF_WORKXYWH, &d.g_x, &d.g_y, &d.g_w, &d.g_h);
    wind_calc(WC_BORDER, (short)kind, 0, 0, 100, 100, &o.g_x, &o.g_y, &o.g_w, &o.g_h);
    i_fit(d.g_w - (o.g_w - 100), d.g_h - (o.g_h - 100));
    wind_calc(WC_BORDER, (short)kind, 0, 0, (short)i_dw, (short)i_dh, &o.g_x, &o.g_y, &o.g_w, &o.g_h);
    x = (short)(d.g_x + (d.g_w - o.g_w) / 2), y = (short)(d.g_y + (d.g_h - o.g_h) / 2);
    i_stride = (i_dw + 15) & ~15;
    i_rgb = calloc((size_t)i_stride * (size_t)i_dh, 4);
    i_win = i_rgb != NULL ? wind_create((short)kind, x, y, o.g_w, o.g_h) : -1;
    if (i_win <= 0)
    {
        free(i_rgb);
        i_rgb = NULL;
        i_win = 0;
        v_clsvwk(i_vh);
        return 0;
    }
    /* the title: the program's file's name, as the AES has it (GemX's /proc/self/exe; the page's program) */
    path = name = gemsys_own_path();
    for (q = path; *q; q++)
        if (*q == '/' || *q == '\\')
            name = q + 1;
    snprintf(i_title, sizeof(i_title), " %s ", name);
    wind_set_str(i_win, WF_NAME, i_title);
    wind_open(i_win, x, y, o.g_w, o.g_h);
    wind_get(i_win, WF_WORKXYWH, &i_work.g_x, &i_work.g_y, &i_work.g_w, &i_work.g_h);
    snprintf(i_title, sizeof(i_title), "%s", name);
    i_closed = 0, i_since = 0;
    i_trace();
    i_show();
    return 1;
}

void bgi_win_close(void)
{
    if (i_win <= 0)
        return;
    wind_close(i_win);
    wind_delete(i_win);
    v_clsvwk(i_vh);
    free(i_rgb);
    i_rgb = NULL;
    i_win = 0;
}

void bgi_win_hide(int hide)
{
    if (i_win <= 0 || hide == i_closed)
        return;
    i_closed = hide;
    if (hide)
        wind_close(i_win);
    else
    {
        GRECT o;
        wind_calc(WC_BORDER, NAME | MOVER | CLOSER, i_work.g_x, i_work.g_y, (short)i_dw, (short)i_dh, &o.g_x, &o.g_y,
                  &o.g_w, &o.g_h);
        wind_open(i_win, o.g_x, o.g_y, o.g_w, o.g_h);
        i_show();
    }
}


#endif

#if i_WINDOW
/* the window's keys and mouse, Windows's and X11's */

uint32_t bgi_win_key(int wait)
{
    uint32_t k = 0;
    i_tend();
    for (;;)
    {
        if (G.closing)
            bgi_quit();
        if (!i_running())
            return 0;
        i_lock();
        if (i_nkeys > 0)
        {
            k = i_keys[0];
            memmove(i_keys, i_keys + 1, (size_t)(--i_nkeys) * sizeof(i_keys[0]));
        }
        i_unlock();
        if (k != 0 || !wait)
            return k;
        i_waitev(100);
    }
}

uint32_t bgi_win_peekkey(void)
{
    uint32_t k;
    if (G.closing)
        bgi_quit();
    if (!i_running())
        return 0;
    i_tend();
    i_lock();
    k = i_nkeys > 0 ? i_keys[0] : 0;
    i_unlock();
    return k;
}

int bgi_win_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int take)
{
    int got = 0;
    if (G.closing)
        bgi_quit();
    if (!i_running())
        return 0;
    i_tend();
    i_lock();
    if (i_nmice > 0)
    {
        *x = i_mice[0][0], *y = i_mice[0][1], *buttons = i_mice[0][2], *action = i_mice[0][3];
        if (take)
            memmove(i_mice, i_mice + 1, (size_t)(--i_nmice) * sizeof(i_mice[0]));
        got = 1;
    }
    i_unlock();
    return got;
}

void bgi_win_mousestate(int32_t *x, int32_t *y, int32_t *buttons)
{
    if (!i_running())
    {
        *x = i_mx, *y = i_my, *buttons = i_mb;
        return;
    }
    i_lock();
    *x = i_mx, *y = i_my, *buttons = i_mb;
    i_unlock();
}
#endif

#if defined(_WIN32)

static void i_sleep(unsigned ms)
{
    Sleep(ms);
}

static int i_con_getch(void)
{
    return _getch();
}

static int i_con_kbhit(void)
{
    return _kbhit();
}

#else

#if !i_WINDOW
int bgi_win_open(void)
{
    static int once = 0;
    if (!once)
    {
        once = 1;
        atexit(i_atexit);
    }
    return bgi_win_test();
}

void bgi_win_close(void) {}
void bgi_win_hide(int hide) { (void)hide; }
uint32_t bgi_win_key(int wait) { (void)wait; return 0; }
uint32_t bgi_win_peekkey(void) { return 0; }
int bgi_win_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int take) { (void)x, (void)y, (void)buttons, (void)action, (void)take; return 0; }
void bgi_win_mousestate(int32_t *x, int32_t *y, int32_t *buttons) { *x = i_mx, *y = i_my, *buttons = i_mb; }
#endif

static void i_sleep(unsigned ms)
{
#if i_GEM
    /* the window open: its events while the time passes (a key keeps for getch) */
    if (i_win > 0)
    {
        unsigned long end = i_now_ms() + ms, now;
        i_tend();
        while ((now = i_now_ms()) < end)
            i_events((unsigned)(end - now));
        return;
    }
#endif
    {
        struct timespec t;
        t.tv_sec = ms / 1000, t.tv_nsec = (long)(ms % 1000) * 1000000L;
        nanosleep(&t, NULL);
    }
}


static int i_con_getch(void)
{
    return getchar();
}

static int i_con_kbhit(void)
{
    return 0;
}

#endif

#if !i_GEM
/* (Windows's and X11's window show the picture from a thread of their own; no window, nothing) */
void bgi_win_changed(void) {}
#endif

/*---------------------------------------------------------------------------*/
/* npcon's hooks (Pascal's Crt, Keyboard and Mouse; the Graph unit sets them): while the
 * window is open its keys and mouse are theirs, and npcon's "dump" is its frame */

uint32_t bgi_con_key(int32_t wait)
{
    if (!G.open || G.hidden || bgi_win_test())
        return 0xFFFFFFFFu;
    return bgi_win_key(wait);
}

uint32_t bgi_con_peekkey(void)
{
    if (!G.open || G.hidden || bgi_win_test())
        return 0xFFFFFFFFu;
    return bgi_win_peekkey();
}

int32_t bgi_con_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take)
{
    if (!G.open || G.hidden || bgi_win_test())
        return -1;
    return bgi_win_mouse(x, y, buttons, action, take);
}

int32_t bgi_con_mousestate(int32_t *x, int32_t *y, int32_t *buttons)
{
    if (!G.open || G.hidden || bgi_win_test())
        return 0;
    bgi_win_mousestate(x, y, buttons);
    return 1;
}

int32_t bgi_con_dump(void)
{
    if (!G.open || !bgi_win_test())
        return 0;
    bgi_win_frame();
    return 1;
}

/*---------------------------------------------------------------------------*/
/* C's getch, kbhit and delay. In a test, the keys are NPCON_KEYS's: words -- a
 * character, "text", Space, Enter, Esc, Tab, Backspace, F1..F12, Up, Down, Left, Right,
 * Home, End, PgUp, PgDn, Ins, Del -- and "dump", a frame; when they have run out, the
 * program ends */

static const char *i_script = NULL;
static int i_pending = -1; /* an extended key's scan code, after its 0 */
static int i_idle = 0;

/* The script's next key: its code (scan << 8 | character); 0 when it has run out */
static uint32_t i_script_key(void)
{
    static const char *const nav[] = {"Home", "Up", "PgUp", "Left", "Right", "End", "Down", "PgDn", "Ins", "Del"};
    static const char *const ctl[] = {"Enter", "Esc", "Backspace", "Tab"};
    static const char *text = NULL;
    char tok[64];
    size_t n = 0;
    int i;
    if (i_script == NULL)
        i_script = getenv("NPCON_KEYS") != NULL ? getenv("NPCON_KEYS") : "";
    for (;;)
    {
        if (text != NULL)
        {
            if (*text != '\0' && *text != '"')
            {
                uint8_t c = (uint8_t)*text++;
                return (uint32_t)i_scan_of(c) << 8 | c;
            }
            i_script = *text == '"' ? text + 1 : text;
            text = NULL;
        }
        while (*i_script == ' ')
            i_script++;
        if (*i_script == '\0')
            return 0;
        if (*i_script == '"')
        {
            text = i_script + 1;
            continue;
        }
        n = 0;
        while (*i_script != '\0' && *i_script != ' ' && n + 1 < sizeof(tok))
            tok[n++] = *i_script++;
        tok[n] = '\0';
        if (strcmp(tok, "dump") == 0)
        {
            if (G.open)
                bgi_win_frame();
            continue;
        }
        if (strcmp(tok, "Space") == 0)
            return 0x3920;
        for (i = 0; i < 4; i++)
            if (strcmp(tok, ctl[i]) == 0)
                return i_ctlkey(i, 0);
        for (i = 0; i < 10; i++)
            if (strcmp(tok, nav[i]) == 0)
                return i_navkey(i, 0);
        if (tok[0] == 'F' && tok[1] >= '1' && tok[1] <= '9')
            return i_fkey(atoi(tok + 1), 0);
        if (n == 1)
            return (uint32_t)i_scan_of((uint8_t)tok[0]) << 8 | (uint8_t)tok[0];
        fprintf(stderr, "bgi: unknown key '%s' in NPCON_KEYS\n", tok);
    }
}

static void i_test_end(void)
{
    bgi_closegraph();
    exit(0);
}

int bgi_getch(void)
{
    uint32_t k;
    int a, s;
    if (i_pending >= 0)
    {
        s = i_pending;
        i_pending = -1;
        return s;
    }
    if (bgi_win_test())
    {
        k = i_script_key();
        if (k == 0)
            i_test_end();
    }
    else if (G.open && !G.hidden)
        k = bgi_win_key(1);
    else
        return i_con_getch();
    a = (int)(k & 0xFF), s = (int)((k >> 8) & 0xFF);
    if (a == 0)
    {
        i_pending = s;
        return 0;
    }
    return a;
}

int bgi_kbhit(void)
{
    if (i_pending >= 0)
        return 1;
    if (bgi_win_test())
    {
        /* every other call (the program draws in between); the end when the keys have run out */
        const char *s;
        if (++i_idle < 2)
            return 0;
        i_idle = 0;
        if (i_script == NULL)
            i_script = getenv("NPCON_KEYS") != NULL ? getenv("NPCON_KEYS") : "";
        s = i_script;
        while (*s == ' ')
            s++;
        while (strncmp(s, "dump", 4) == 0 && (s[4] == ' ' || s[4] == '\0'))
        {
            if (G.open)
                bgi_win_frame();
            s += 4;
            while (*s == ' ')
                s++;
            i_script = s;
        }
        if (*s == '\0')
            i_test_end();
        return 1;
    }
    if (G.open && !G.hidden)
        return bgi_win_peekkey() != 0;
    return i_con_kbhit();
}

void bgi_delay(unsigned ms)
{
    if (G.closing)
        bgi_quit();
    if (!bgi_win_test())
        i_sleep(ms);
}
