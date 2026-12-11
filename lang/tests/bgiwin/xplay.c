/*
 * AES-X
 * xplay.c: plays a window from outside, as linux\g5test.py wants (A11 G5) -- the BSDs' VMs
 * have no xdotool nor ImageMagick.  Events go to the window by XSendEvent; its pixels come
 * back by XGetImage.
 *
 *   xplay NAME STEP...      the top window whose name is NAME (waits up to 5 s for it)
 *     click:X,Y,B           button B (1 left, 2 middle, 3 right) pressed and released at X,Y
 *     key:KEYSYM[,MODS]     the key (XStringToKeysym's names: a, B, F1, Left, Return, Escape),
 *                           pressed and released; MODS: s Shift, c Control, a Alt (Mod1)
 *     close                 the window manager's close box: WM_DELETE_WINDOW
 *     pixel:X,Y             prints "pixel X,Y RRGGBB"
 *     shot:FILE             the window's picture into FILE (PPM)
 *     wait:MS
 * Each step 150 ms apart.
 */

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Display *d;

static void sleep_ms(long ms)
{
    struct timespec t;
    t.tv_sec = ms / 1000, t.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&t, NULL);
}

static Window find(Window w, const char *name)
{
    Window root, parent, *kids = NULL, got = 0;
    unsigned n = 0, i;
    char *s = NULL;
    if (XFetchName(d, w, &s) && s != NULL)
    {
        int same = strcmp(s, name) == 0;
        XFree(s);
        if (same)
            return w;
    }
    if (!XQueryTree(d, w, &root, &parent, &kids, &n))
        return 0;
    for (i = 0; i < n && got == 0; i++)
        got = find(kids[i], name);
    if (kids != NULL)
        XFree(kids);
    return got;
}

static int shift_of(unsigned long m)
{
    int s = 0;
    while (m != 0 && !(m & 1))
        m >>= 1, s++;
    return s;
}

static unsigned long rgb_of(XImage *img, Visual *v, int x, int y)
{
    unsigned long p = XGetPixel(img, x, y);
    return (((p & v->red_mask) >> shift_of(v->red_mask)) << 16) | (((p & v->green_mask) >> shift_of(v->green_mask)) << 8) |
           ((p & v->blue_mask) >> shift_of(v->blue_mask));
}

int main(int argc, char **argv)
{
    Window w = 0;
    XWindowAttributes wa;
    int i, tries;
    if (argc < 2 || (d = XOpenDisplay(NULL)) == NULL)
    {
        fprintf(stderr, "xplay: no display, or no NAME\n");
        return 2;
    }
    for (tries = 0; tries < 50 && w == 0; tries++)
    {
        w = find(DefaultRootWindow(d), argv[1]);
        if (w == 0)
            sleep_ms(100);
    }
    if (w == 0)
    {
        fprintf(stderr, "xplay: no window %s\n", argv[1]);
        return 1;
    }
    XGetWindowAttributes(d, w, &wa);
    for (i = 2; i < argc; i++)
    {
        const char *s = argv[i];
        XEvent e;
        memset(&e, 0, sizeof(e));
        if (strncmp(s, "click:", 6) == 0)
        {
            int x, y, b;
            if (sscanf(s + 6, "%d,%d,%d", &x, &y, &b) != 3)
                return 2;
            e.xbutton.type = ButtonPress;
            e.xbutton.display = d, e.xbutton.window = w, e.xbutton.root = DefaultRootWindow(d);
            e.xbutton.x = x, e.xbutton.y = y, e.xbutton.x_root = x, e.xbutton.y_root = y;
            e.xbutton.button = (unsigned)b, e.xbutton.same_screen = True;
            XSendEvent(d, w, True, ButtonPressMask, &e);
            XFlush(d);
            sleep_ms(100);
            e.xbutton.type = ButtonRelease;
            e.xbutton.state = b == 1 ? Button1Mask : b == 2 ? Button2Mask : Button3Mask;
            XSendEvent(d, w, True, ButtonReleaseMask, &e);
        }
        else if (strncmp(s, "key:", 4) == 0)
        {
            char name[64];
            const char *mods = strchr(s + 4, ',');
            size_t n = mods != NULL ? (size_t)(mods - (s + 4)) : strlen(s + 4);
            unsigned state = 0;
            KeySym ks;
            if (n >= sizeof(name))
                return 2;
            memcpy(name, s + 4, n);
            name[n] = 0;
            ks = XStringToKeysym(name);
            if (mods != NULL)
                state = (strchr(mods, 's') ? ShiftMask : 0) | (strchr(mods, 'c') ? ControlMask : 0) | (strchr(mods, 'a') ? Mod1Mask : 0);
            e.xkey.type = KeyPress;
            e.xkey.display = d, e.xkey.window = w, e.xkey.root = DefaultRootWindow(d);
            e.xkey.x = 1, e.xkey.y = 1, e.xkey.same_screen = True;
            e.xkey.keycode = XKeysymToKeycode(d, ks);
            e.xkey.state = state;
            if (ks == NoSymbol || e.xkey.keycode == 0)
            {
                fprintf(stderr, "xplay: no key %s\n", name);
                return 2;
            }
            XSendEvent(d, w, True, KeyPressMask, &e);
            e.xkey.type = KeyRelease;
            XSendEvent(d, w, True, KeyReleaseMask, &e);
        }
        else if (strcmp(s, "close") == 0)
        {
            e.xclient.type = ClientMessage;
            e.xclient.window = w;
            e.xclient.message_type = XInternAtom(d, "WM_PROTOCOLS", False);
            e.xclient.format = 32;
            e.xclient.data.l[0] = (long)XInternAtom(d, "WM_DELETE_WINDOW", False);
            e.xclient.data.l[1] = CurrentTime;
            XSendEvent(d, w, False, NoEventMask, &e);
        }
        else if (strncmp(s, "pixel:", 6) == 0)
        {
            int x, y;
            XImage *img;
            if (sscanf(s + 6, "%d,%d", &x, &y) != 2)
                return 2;
            img = XGetImage(d, w, x, y, 1, 1, AllPlanes, ZPixmap);
            if (img == NULL)
                return 1;
            printf("pixel %d,%d %06lX\n", x, y, rgb_of(img, wa.visual, 0, 0));
            XDestroyImage(img);
        }
        else if (strncmp(s, "shot:", 5) == 0)
        {
            XImage *img = XGetImage(d, w, 0, 0, (unsigned)wa.width, (unsigned)wa.height, AllPlanes, ZPixmap);
            FILE *f = fopen(s + 5, "wb");
            int x, y;
            if (img == NULL || f == NULL)
                return 1;
            fprintf(f, "P6\n%d %d\n255\n", wa.width, wa.height);
            for (y = 0; y < wa.height; y++)
                for (x = 0; x < wa.width; x++)
                {
                    unsigned long c = rgb_of(img, wa.visual, x, y);
                    fputc((int)(c >> 16) & 0xFF, f), fputc((int)(c >> 8) & 0xFF, f), fputc((int)c & 0xFF, f);
                }
            fclose(f);
            XDestroyImage(img);
        }
        else if (strncmp(s, "wait:", 5) == 0)
            sleep_ms(atol(s + 5));
        else
        {
            fprintf(stderr, "xplay: no step %s\n", s);
            return 2;
        }
        XFlush(d);
        fflush(stdout);
        sleep_ms(150);
    }
    XCloseDisplay(d);
    return 0;
}
